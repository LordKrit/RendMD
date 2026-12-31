/*
===========================================================================
MovieDuels launcher
===========================================================================

The team's launcher (MovieDuels-Launcher, a WPF program) built into the game's code, the way the SerenityJediEngine
launcher is: same art, same pages, same behaviour, but a plain Win32 + GDI+ exe that CMake builds with the game
(project "Launcher", MovieDuels-Launcher.exe). This is the team's new launcher of 2026-11-06 (the pages PLAY, NEWS,
ABOUT and SETTINGS, the update notice on the emblem, the news from MovieDuels-Launcher-News).

The window is the team's design (1920x1080 layers in art/) shown at 1088x612 units: the MovieDuels logo between two
bars, Vader on the left and Kylo Ren / Rey on the right, and a bottom bar with SINGLEPLAYER and MULTIPLAYER either side
of the emblem. The top bars hold the pages:

- PLAY: the art, SINGLEPLAYER and MULTIPLAYER either side of the emblem. Hovering a mode fades in its glow layer.
  SINGLEPLAYER starts MovieDuels-SP.x86_64.exe from the launcher's folder, passing the options as "+set" values, and
  closes the launcher. MULTIPLAYER opens the multiplayer card: Start multiplayer starts MovieDuels-MP.x86_64.exe the
  same way, Start server runs "Launcher-Server.bat" in its own console. The bat is built into the launcher
  (texts/Launcher-Server.bat, written to %TEMP% and run from the game folder) and execs Launcher-Server.cfg from
  MD/Update9.pk3, so players do not see either file (the launcher
  stays open, so the game can be started next to join it). Multiplayer needs Update 9 or later.
- NEWS: the team's articles from MovieDuels-Launcher-News (news.json), side by side: drag them, use the mouse wheel or
  the arrows; a click opens one. What was read is kept in a cache folder, so the news also show offline.
- ABOUT: links, About (the mod), FAQ, Team (texts/), and all Credits (the game's MD\ReadMe\ReadMe_Credits.txt,
  searchable).
- SETTINGS: Renderer, Display, Resolution, Controller (read from the config the game wrote last and written to the
  game's own configs); the launcher's Music and Check for updates (MovieDuels-Launcher.ini in Documents\My Games\
  MovieDuels-UD9); the installation (Jedi Academy, every game file of texts/GameFiles.txt, no outdated file of
  texts/OldGameFiles.txt, installed in Jedi Academy's GameData and not in base or Jedi Outcast, the MD folder's pk3s
  can be read), the add-ons, Open folder and Open config folder. The right column scrolls when it is long.
- The emblem: amber when the installation is wrong (the wrong folder, an outdated file, a missing game file; looked at
  each time the launcher opens; click: SETTINGS, which says what to do), red when a newer update is out (latest.json of
  MovieDuels-Launcher-News; click: what's new), else a click looks for an update. When a newer update than last time
  is installed, its files are checked once: the bars either side of the emblem fill up. The launcher downloads nothing.
- Which update the game's assets are: md_version.txt in a pk3 of MD ("9.1" for a re-upload with fixes), else the way
  the game does it (ui/main.menu "uiScript mdUpdate N"). Update numbers compare part by part (9 < 9.1 < 9.10 < 10).

The window is a layered window with per-pixel alpha: its shape (the rounded corners) is the art's own alpha. It is
DPI aware: everything is laid out in the WPF launcher's units (1/96 inch) and drawn at the screen's scale.
*/

#include <algorithm> // before gdiplus.h: with NOMINMAX its headers use std::min / std::max
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <mmsystem.h>
#include <winhttp.h>
#include <emmintrin.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwctype>
#include <functional>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <vector>

#include <minizip/unzip.h>

#include "md_text.h"
#include "resource.h"
#include "../../shared/rd-rend2/rend_name.h"
#include "win32/AutoVersion.h"

// minizip (lib/minizip/unzip.c) allocates through these; the engine has its own in z_memman_pc.cpp
extern "C" void* MovieDuels_minizip_malloc(const int size)
{
	return malloc(size > 0 ? static_cast<size_t>(size) : 1);
}

extern "C" void MovieDuels_minizip_free(void* to_free)
{
	free(to_free);
}

namespace
{
	using Gdiplus::Color;
	using Gdiplus::RectF;
	using Gdiplus::PointF;

	// the WPF window's size, in units (1/96 inch); the art is stretched over it
	constexpr float kUnitW = 1088.0f;
	constexpr float kUnitH = 612.0f;

	const wchar_t* const kSPExe = L"MovieDuels-SP.x86_64.exe";
	const wchar_t* const kMPExe = L"MovieDuels-MP.x86_64.exe";
	const wchar_t* const kDedExe = L"MovieDuels-DED.x86_64.exe";

	// the mod folder (fs_game) next to the exes
	const wchar_t* const kModFolder = L"MD";
	// the dedicated server batch file: built into the launcher (IDR_SERVER_BAT), written to %TEMP% under this name and
	// run from the game folder
	const wchar_t* const kServerBat = L"Launcher-Server.bat";

	// Release builds of the game only start when this is set on their process (shared/sys/sys_main.cpp
	// Sys_RequireLauncher: MD_LAUNCHER_ENV / MD_LAUNCHER_TOKEN); keep the two the same.
	const wchar_t* const kLauncherEnv = L"MOVIEDUELS_LAUNCHER";
	const wchar_t* const kLauncherToken = L"md-launcher-7f3a9c21";

	const wchar_t* const kIniName = L"MovieDuels-Launcher.ini";
	const wchar_t* const kHomeFolder = L"MovieDuels-UD9"; // the game's folder in My Games (HOMEPATH_NAME_WIN); Update 8 uses kOldHomeFolder
	const wchar_t* const kOldHomeFolder = L"MovieDuels";  // where the WPF launcher kept its ini
	const wchar_t* const kSPConfig = L"MovieDuels-SP.cfg";
	const wchar_t* const kMPConfig = L"MovieDuels-MP.cfg";

	const wchar_t* const kUrlModDB = L"https://www.moddb.com/mods/movie-duels";
	const wchar_t* const kUrlDiscord = L"https://discord.com/invite/PhQPy7j";
	const wchar_t* const kUrlYouTube = L"https://www.youtube.com/@MovieDuels";
	const wchar_t* const kUrlJKHub = L"https://jkhub.org/files/file/3860-star-wars-movie-duels/";
	const wchar_t* const kUrlNexus = L"https://www.nexusmods.com/starwarsjediknightjediacademy/mods/45";

	// what the team publishes for the launcher (MovieDuels/MovieDuels-Launcher-News): latest.json, news.json and the
	// articles; the launcher reads them, it downloads nothing else
	const wchar_t* const kNewsHost = L"raw.githubusercontent.com";
	const wchar_t* const kNewsPath = L"/MovieDuels/MovieDuels-Launcher-News/main/";
	constexpr DWORD kNetTimeoutMs = 8000;
	constexpr ULONGLONG kNewsRefreshMs = 5 * 60 * 1000; // a file read less than 5 minutes ago comes from the cache

	// background music: MCI plays the MP3 (from a temp file), PlaySound the menu sounds alongside
	const wchar_t* const kMusicAlias = L"md_launcher_music";
	constexpr int kMusicVolume = 600; // 0..1000

	// the MovieDuels update of assets without "uiScript mdUpdate" in their main menu
	constexpr int kDefaultUpdate = 9;

	// A MovieDuels update number: "9", or "9.1", "9.2" for a re-upload with fixes. Compared part by part, so 9.10 comes
	// after 9.9. The game itself only uses the whole number; the launcher reads the decimal one from md_version.txt
	// (DetectUpdate) and from latest.json.
	struct UpdateNumber
	{
		int major = 0;
		int minor = 0;
		std::wstring text = L"0"; // as written ("9.10" stays "9.10")

		static UpdateNumber Of(const int whole)
		{
			UpdateNumber n;
			n.major = whole;
			n.text = std::to_wstring(whole);
			return n;
		}

		// "9", "9.1" (a comma is taken as a point too); false when it is not a number like that
		static bool Parse(std::wstring s, UpdateNumber& out)
		{
			const size_t first = s.find_first_not_of(L" \t\r\n");
			const size_t last = s.find_last_not_of(L" \t\r\n");
			if (first == std::wstring::npos)
			{
				return false;
			}
			s = s.substr(first, last - first + 1);
			std::replace(s.begin(), s.end(), L',', L'.');
			const size_t dot = s.find(L'.');
			const std::wstring major_part = s.substr(0, dot);
			const std::wstring minor_part = dot == std::wstring::npos ? L"" : s.substr(dot + 1);
			const auto digits = [](const std::wstring& part)
				{
					return !part.empty() && part.size() <= 6 && std::all_of(part.begin(), part.end(), [](const wchar_t c) { return c >= L'0' && c <= L'9'; });
				};
			if (!digits(major_part) || (dot != std::wstring::npos && !digits(minor_part)))
			{
				return false;
			}
			out.major = std::stoi(major_part);
			out.minor = minor_part.empty() ? 0 : std::stoi(minor_part);
			out.text = out.minor > 0 ? std::to_wstring(out.major) + L"." + minor_part : std::to_wstring(out.major);
			return true;
		}

		// what the launcher shows: only the whole number ("Update 9" for 9.1 too; DH 2026-11-11)
		std::wstring Shown() const { return std::to_wstring(major); }

		bool operator<(const UpdateNumber& o) const { return major != o.major ? major < o.major : minor < o.minor; }
		bool operator>(const UpdateNumber& o) const { return o < *this; }
		bool operator==(const UpdateNumber& o) const { return major == o.major && minor == o.minor; }
		bool operator!=(const UpdateNumber& o) const { return !(*this == o); }
	};

	// colours from the art (the WPF launcher's brushes)
	const Color kWhiteText(255, 249, 249, 249);
	const Color kGoldText(255, 255, 204, 102);
	const Color kGold(230, 253, 178, 42);
	const Color kGoldBright(255, 255, 214, 120);
	const Color kSoftText(255, 201, 201, 205);
	const Color kDimText(255, 160, 160, 165);
	const Color kLine(26, 255, 255, 255);
	const Color kLine2(46, 255, 255, 255);
	const Color kCardBrush(240, 22, 22, 25);
	const Color kRed(255, 224, 38, 46);
	const Color kVersionGrey(55, 200, 200, 200); // #B8C8C8C8 at 30%

	const Color kGlow(255, 255, 170, 40); // the gold glow under the mouse

	// everything that moves runs on one timer while something moves
	constexpr UINT_PTR kAnimTimer = 1;
	constexpr UINT kFastTick = 15; // ms between frames while something fades or scrolls (one step of Windows' own timer)
	constexpr UINT kSlowTick = 33; // for what goes on all the time (the emblem's pulse, NEWS flashing)

	// the bars either side of the emblem (the fill while new files are checked), and a news card with its gap
	constexpr float kBarLeft = 132.0f, kBarLeftEnd = 505.0f, kBarRight = 583.0f, kBarRightEnd = 956.0f;
	constexpr float kBarTop = 541.0f, kBarHeight = 33.0f;
	constexpr float kCardStep = 566.0f;

	// window messages from the worker threads (lparam: a heap result the window takes over)
	constexpr UINT kMsgLatest = WM_APP + 1;
	constexpr UINT kMsgNews = WM_APP + 2;
	constexpr UINT kMsgImage = WM_APP + 3;
	constexpr UINT kMsgArticle = WM_APP + 4;
	constexpr UINT kMsgCheckProgress = WM_APP + 5;
	constexpr UINT kMsgCheckDone = WM_APP + 6;

	enum class Page { Play, News, Article, About, Settings, Multiplayer, ServerSetup };
	enum class Emblem { Idle, Checking, Available, Verify, Ready, Warning }; // Warning: game files are missing
	enum class Tab { Mod, Faq, Team, Credits };

	// resolutions SETTINGS cycles through (0 x 0 = the desktop resolution, r_mode -2)
	struct Resolution
	{
		int width;
		int height;
	};
	const Resolution kResolutions[] = { { 0, 0 },{ 1280, 720 },{ 1366, 768 },{ 1600, 900 },{ 1920, 1080 },{ 2560, 1440 },
		{ 3840, 2160 } };
	// the engine's fixed r_mode list (shared/sdl/sdl_window.cpp r_vidModes, r_mode 0..20)
	const Resolution kRModes[] = { { 320, 240 },{ 400, 300 },{ 512, 384 },{ 640, 480 },{ 800, 600 },{ 856, 480 },
		{ 960, 720 },{ 1024, 768 },{ 1152, 864 },{ 1280, 720 },{ 1280, 1024 },{ 1366, 768 },{ 1440, 900 },
		{ 1600, 900 },{ 1600, 1200 },{ 1680, 1050 },{ 1920, 1080 },{ 2048, 1536 },{ 2400, 600 },{ 2560, 1440 },
		{ 3840, 2160 } };

	struct Settings
	{
		int renderer = 1; // 0 Vanilla, 1 Rend2 (the default, DH 2026-12-26), 2 RendMD (rend_name.h)
		bool windowed = true;
		bool controller = true; // in_joystick (on by default, DH 2026-12-25)
		bool music = true;       // launcher background music (speaker button)
		Resolution resolution = { 0, 0 }; // { 0, 0 } = desktop
		bool check_updates = true; // look for a new update (latest.json) when the launcher opens
		UpdateNumber last_update;  // the update the launcher last saw installed (0 = never ran): a higher one gets checked
		std::wstring seen_news;    // ids of the news articles already shown, comma separated
	};

	// SET UP A SERVER's choices (MovieDuels-Launcher.ini [Server]); -1: what the game type's preset says
	struct ServerOptions
	{
		std::wstring hostname = L"MovieDuels";
		std::wstring motd;
		std::wstring password;       // g_password: empty = anyone can join
		std::wstring admin_password; // g_adminpassword: empty = no admin login
		std::wstring map;            // empty = the preset's map cycle
		int gametype = 0;            // kServerGametypes
		bool internet = true;        // dedicated 2 (listed on the master server), else 1 (LAN)
		int max_players = 16;
		int bots = -1;
		int time_limit = -1;
		int score_limit = -1;
		int friendly_fire = -1;      // -1 preset, 0 off, 1 on
		bool allow_npc = true;       // Missions: g_allowNPC 1 every NPC of the level, 0 only the NPCs the mission needs
		bool story_gear_auto = false; // Missions: automatically use story gear on Jedi Outcast maps
	};

	// the optional add-ons SETTINGS lists under ADDONS: installed when all their files are there
	struct Addon
	{
		const wchar_t* name;
		const wchar_t* page; // where to get it
		std::vector<const wchar_t*> files; // relative to the game folder
	};
	const Addon kAddons[] = {
		{ L"Jedi Outcast", L"https://www.moddb.com/mods/movie-duels/downloads/movie-duels-jedi-outcast-addon",
		// the add-on, and the player's own Jedi Outcast files copied into base under new names
		{ L"MD\\r_outcastaddon.pk3", L"base\\0-assets0.pk3", L"base\\0-assets1.pk3", L"base\\0-assets2.pk3", L"base\\0-assets5.pk3" } },
	{ L"TOTG S1: Dark Forces 2", L"https://www.moddb.com/mods/movie-duels/downloads/tales-of-the-galaxy-dark-forces-ii-duels",
		{ L"MD\\TOTG_DF2.pk3" } },
	};

	// what latest.json says
	struct Latest
	{
		UpdateNumber update; // "update": 9, or "9.1" for a fix release (a string keeps "9.10" as written)
		std::wstring title;
		std::vector<std::wstring> whats_new;
		std::wstring moddb = L"https://www.moddb.com/mods/movie-duels/downloads";
		std::wstring nexus = L"https://www.nexusmods.com/starwarsjediknightjediacademy/mods/45?tab=files";
		std::wstring article; // id of a news article about it
	};

	// an article of news.json
	struct Article
	{
		std::wstring id, tag, date, title, summary, image, file;
	};

	// the installation check
	// where Movie Duels was installed: the launcher sits next to the game exes and the MD folder, which belong in Jedi
	// Academy's GameData folder
	enum class Place
	{
		Ok,
		InsideBase,   // extracted into GameData\base instead of GameData
		JediOutcast,  // installed into Jedi Outcast's GameData
		NoJediAcademy // no Jedi Academy next to it (base\assets0-3.pk3 missing)
	};

	struct CheckResult
	{
		bool jedi_academy = false;
		int pk3_count = 0;
		Place place = Place::Ok;
		std::vector<std::wstring> old;     // outdated files (texts/OldGameFiles.txt) that are still there
		std::vector<std::wstring> missing; // game files (texts/GameFiles.txt) that are not there
		std::vector<std::wstring> broken;  // pk3s that can't be read
	};

	// the texts of ABOUT
	struct FaqItem
	{
		std::wstring question;
		std::vector<std::wstring> answer;
		bool open = false;
	};
	struct FaqGroup
	{
		std::wstring name;
		std::vector<FaqItem> items;
	};
	struct TeamGroup
	{
		std::wstring name;
		std::vector<std::pair<std::wstring, std::wstring>> people; // name, role (or empty)
	};
	struct CreditEntry
	{
		std::wstring name;
		std::wstring note; // "/Special thanks .../": shown as a note, not a card
		std::vector<std::pair<std::wstring, std::wstring>> fields;
		std::vector<std::wstring> links;
	};
	struct CreditGroup
	{
		std::wstring name;
		std::vector<CreditEntry> entries;
	};
	struct CreditSection
	{
		std::wstring name;
		std::vector<CreditGroup> groups;
	};

	// a value that moves to its target over a time (ms for the whole way)
	struct Fader
	{
		float value = 0.0f;
		float target = 0.0f;
		float ms = 200.0f;

		bool Moving() const { return value != target; }
		void Set(const float t, const float time) { target = t; ms = time; }
		void Snap(const float t) { value = target = t; }
		void Step(const float dt)
		{
			const float step = ms > 0.0f ? dt / ms : 1.0f;
			value = value < target ? (std::min)(target, value + step) : (std::max)(target, value - step);
		}
	};

	// a bitmap drawn 1:1 at a pixel position (glows, the art's layers cut to what they cover)
	struct Glow
	{
		std::unique_ptr<Gdiplus::Bitmap> bitmap;
		int x = 0;
		int y = 0;
	};

	// something under the mouse, collected while drawing (window units)
	struct HotRegion
	{
		RectF box;
		std::wstring key;
		std::function<void()> click;
		std::wstring tip;
		bool hover_sound = true;
	};

	// a scrolling part of a page
	struct Scroller
	{
		float offset = 0.0f;
		float target = 0.0f; // the wheel moves the target; the offset follows
		float max = 0.0f;
		RectF view;          // window units, set while drawing
		bool vertical = true;
	};

	// a run of text for the text layout: one look
	enum FontId { kFontLabel, kFontUI, kFontUISemi, kFontUIBold, kFontSymbols };
	struct TextRun
	{
		std::wstring text;
		FontId font = kFontUI;
		float size = 14.0f;
		Color color = Color(255, 217, 217, 220);
		bool italic = false;
		std::wstring link; // https address
		Color back = Color(0, 0, 0, 0); // a marked search match
	};
	// a word (or part of one) placed by the layout
	struct Placed
	{
		float x, y, w;
		size_t run;
		std::wstring text;
	};
	struct TextBox
	{
		std::vector<TextRun> runs;
		std::vector<Placed> words;
		float width = 0.0f;  // the widest line
		float height = 0.0f;
		float exact = 0.0f; // the height before it was put on whole pixels
		float line_height = 0.0f;
	};

	// a block of an article (its HTML, simplified)
	struct ArticleBlock
	{
		enum Kind { kText, kHeading2, kHeading3, kNote, kItem, kImage, kVideo } kind = kText;
		int list_depth = 0;
		int number = 0;  // an <ol> item's number (0: a bullet)
		TextBox text;
		std::wstring image; // kImage: the picture's path; kVideo: the video's picture (img.youtube.com)
		std::wstring video; // kVideo: the YouTube video's id
		float video_width = 480.0f; // kVideo: the width the iframe asks for (240-640)
		float y = 0.0f, h = 0.0f;
	};

	// an icon of the top bar that pops up under the mouse
	struct IconState
	{
		bool over = false;
		ULONGLONG since = 0;
		float from = 1.0f, scale = 1.0f, angle = 0.0f;
		float drawn_scale = 0.0f, drawn_angle = 0.0f; // of its picture
		bool drawn_glow = false;
	};

	// a picture drawn once (cut, faded), made again when the image behind it changes
	struct KeptPicture
	{
		Glow look;
		const void* picture = nullptr;
	};
	struct NewsCard : KeptPicture
	{
		bool fresh = false; // it says NEW
	};

	struct Launcher
	{
		HINSTANCE instance = nullptr;
		HWND hwnd = nullptr;
		std::wstring folder; // where the launcher (and the game exes) are
		Settings settings;
		ServerOptions server;  // SET UP A SERVER

		// the text field being typed in (TextField), -1 none
		int field = -1;
		size_t field_caret = 0, field_anchor = 0; // the text between them is selected
		float field_scroll = 0.0f;                // how far a long text is moved to the left
		float field_left = 0.0f, field_lefts[8] = {}; // where the texts start (window units), set while drawing
		std::vector<std::pair<std::wstring, size_t>> field_undo; // the text (and caret) before the last change
		ULONGLONG field_blink = 0, field_clicked = 0;
		bool field_drag = false, field_drawn = false;
		UpdateNumber md_update = UpdateNumber::Of(kDefaultUpdate); // the MovieDuels update of the game's assets (9, 9.1, ...)
		ULONGLONG start_tick = 0;

		std::wstring music_file; // the music written to %TEMP% for MCI
		bool music_open = false;

		// window size in pixels, and pixels per unit
		float scale = 1.0f;
		int width = 0;
		int height = 0;

		// the art at window size
		std::unique_ptr<Gdiplus::Bitmap> base; // the black backing and the background panel
		Glow art, glow_single, glow_multi, play_panel, logo, red_emblem, teal_emblem;
		std::vector<BYTE> bar_mask; // the play panel's alpha over the bars (the fill is cut to it)
		Gdiplus::Rect bar_rect;     // the bars' pixels
		std::unique_ptr<Gdiplus::Bitmap> icon[5]; // ModDB, Nexus, Discord, YouTube, JKHub (64 units)
		Glow icon_small[5], icon_big[5]; // as the top bar shows them: at rest, and popping up under the mouse
		IconState icon_state[5];
		Glow window_buttons[3][4]; // music, minimise, close: at rest, under the mouse; with the music off
		std::vector<BYTE> backdrop;    // the art of the last frame, copied while nothing fades
		float backdrop_key[4] = {};
		Glow wide_card, small_card;    // the pages' cards
		std::map<std::tuple<const void*, int, int>, std::unique_ptr<Gdiplus::Bitmap>> scaled; // pictures at the size they are drawn at
		std::map<std::array<int, 4>, mdtext::Mask> soft_boxes; // the glows and shadows of boxes, by size, corner and blur
		std::map<std::wstring, mdtext::Mask> soft_texts;       // and of texts

		// the layered window's pixels (32 bpp premultiplied DIB)
		HDC mem_dc = nullptr;
		HBITMAP dib = nullptr;
		HGDIOBJ old_bitmap = nullptr;
		void* bits = nullptr;

		// the mouse
		std::vector<HotRegion> hot;      // collected by the last frame
		std::wstring hover;              // key of the region under the mouse
		std::wstring pressed;
		bool tracking_mouse = false;
		PointF mouse = PointF(-1.0f, -1.0f);
		ULONGLONG hover_since = 0;       // for the tooltip
		std::wstring tip;
		bool tip_drawn = false;
		bool draw_again = false;  // the last frame isn't the end of a movement
		bool dot_drawn = false;   // the last frame showed NEWS flashing

		// the pages
		Page page = Page::Play;
		Fader art_fade;      // the art: 1 on PLAY, 0.14 on the other pages
		Fader play_fade;     // the bottom bar and its controls
		Fader page_fade;     // the open page fades in and moves up
		Fader glow_single_fade, glow_multi_fade;
		bool multiplayer_side = false; // the mode the mouse was on last stays lit

		// updates
		Emblem emblem = Emblem::Idle;
		bool have_latest = false;
		Latest latest;
		bool looking_for_update = false;
		bool update_asked = false;
		ULONGLONG look_started = 0;
		bool chip_dismissed = false;
		bool sheet_open = false;
		ULONGLONG sheet_since = 0; // it grows as it opens
		Glow sheet_look;           // drawn once
		bool sheet_ready = false, sheet_buttons = false;
		Fader red_fade, teal_fade;
		ULONGLONG emblem_since = 0; // the pulses and ripples run from here
		int ready_pulses = 0;
		ULONGLONG shock_start = 0;

		// the new files check (the bars) and the installation check (SETTINGS)
		bool checking_files = false;  // the bars are running
		bool check_running = false;   // a check thread runs
		bool check_for_bars = false;
		float fill_shown = 0.0f, fill_target = 0.0f;
		int checked_files = 0, total_files = 0;
		std::wstring checked_name;
		bool have_check = false;
		CheckResult last_check;
		std::vector<std::wstring> game_files;    // the pk3s a complete install has in MD (texts/GameFiles.txt)
		std::vector<std::wstring> missing_files; // game files not in MD: the emblem warns on PLAY
		std::vector<std::wstring> old_game_files; // outdated pk3s that must not be in MD (texts/OldGameFiles.txt)
		std::vector<std::wstring> old_files;     // outdated files still in MD: the emblem warns too
		bool jedi_academy = false, any_pk3 = false; // what SETTINGS shows of the installation (LookAtInstallation)
		std::vector<std::vector<std::wstring>> missing_addon_files; // of each of kAddons
		Place place = Place::Ok;                 // installed in the wrong folder: the emblem warns too
		bool bars_done = false;
		Color blade = Color(255, 12, 145, 128);
		Color blade_glow = Color(166, 40, 230, 200);
		Fader fill_fade;    // the fill layer
		Fader modes_fade;   // SINGLEPLAYER / MULTIPLAYER come back
		std::wstring status_left, status_right;
		bool settings_check_shown = false; // the progress row of SETTINGS
		float settings_check_bar = 0.0f;
		std::wstring settings_check_text;
		ULONGLONG settings_check_started = 0;

		// news
		std::vector<Article> articles;
		std::set<std::wstring> fresh_news; // articles not seen when the news were read (they say NEW)
		bool news_loading = false;
		bool news_failed = false;
		bool news_loaded = false;
		std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> pictures; // by path; null: could not be read
		std::set<std::wstring> pictures_asked;
		std::map<std::wstring, NewsCard> news_cards; // the cards in view, by article id
		std::map<std::wstring, KeptPicture> article_pictures;
		std::vector<BYTE> news_behind; // what is behind the gallery's two faded ends
		Scroller news_scroll;
		bool news_down = false, news_dragged = false;
		float news_start_x = 0.0f, news_start_offset = 0.0f, news_last_x = 0.0f, news_speed = 0.0f;
		ULONGLONG news_last_time = 0;
		bool news_animating = false;
		float news_from = 0.0f, news_to = 0.0f;
		ULONGLONG news_anim_start = 0;
		float wheel_sum = 0.0f;
		ULONGLONG wheel_lock = 0;

		// the open article
		int article_index = -1;
		int article_request = 0;
		bool article_loading = false;
		bool article_failed = false;
		std::vector<ArticleBlock> article_blocks;
		float article_height = 0.0f;
		Scroller article_scroll;

		// ABOUT
		Tab tab = Tab::Mod;
		std::vector<std::wstring> about_paragraphs, about_bullets;
		std::wstring about_small;
		std::vector<FaqGroup> faq;
		std::vector<TeamGroup> team;
		bool credits_loaded = false;
		std::vector<CreditSection> credits;
		std::wstring credits_query, credits_shown_query;
		ULONGLONG credits_typed = 0;
		Scroller mod_scroll, faq_scroll, team_scroll, credits_scroll, credits_nav_scroll;
		Scroller settings_scroll;            // the right column of SETTINGS, when the installation has a lot to report
		Scroller server_map_scroll;          // SET UP A SERVER: the open First map list
		bool server_map_open = false;
		float settings_right_height = 0.0f;  // its content, as the last frame drew it

		// the delayed things (WPF's DispatcherTimers)
		std::vector<std::pair<ULONGLONG, std::function<void()>>> later;
		bool timer_on = false;
		UINT tick = 0; // the timer's pace now: kFastTick or kSlowTick
		ULONGLONG last_tick = 0;

		// a short message
		std::wstring toast;
		Fader toast_fade;
		int toast_id = 0;

		// a scroll bar thumb being dragged
		Scroller* thumb_drag = nullptr;
		float thumb_grab = 0.0f;
	};

	Launcher g_launcher;

	void Render();
	void StartTimer();
	void ShowToast(const std::wstring& text);

	// ------------------------------------------------------------------------------------------
	// Resources
	// ------------------------------------------------------------------------------------------

	// The bytes of an RCDATA resource of the exe (valid while the program runs).
	bool GetResourceBytes(const int id, const void** bytes, DWORD* size)
	{
		const HRSRC res = FindResourceW(g_launcher.instance, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); // RT_RCDATA
		const HGLOBAL data = res ? LoadResource(g_launcher.instance, res) : nullptr;
		*bytes = data ? LockResource(data) : nullptr;
		*size = res ? SizeofResource(g_launcher.instance, res) : 0;
		return *bytes && *size;
	}

	// Loads a PNG from the exe's RCDATA resources.
	std::unique_ptr<Gdiplus::Bitmap> LoadImageResource(const int id)
	{
		const void* bytes;
		DWORD size;
		if (!GetResourceBytes(id, &bytes, &size))
		{
			return nullptr;
		}
		IStream* stream = SHCreateMemStream(static_cast<const BYTE*>(bytes), size);
		if (!stream)
		{
			return nullptr;
		}
		// the bitmap reads from the stream while it lives: copy it so the stream can go
		std::unique_ptr<Gdiplus::Bitmap> from_stream(Gdiplus::Bitmap::FromStream(stream));
		std::unique_ptr<Gdiplus::Bitmap> copy;
		if (from_stream && from_stream->GetLastStatus() == Gdiplus::Ok)
		{
			copy.reset(from_stream->Clone(0, 0, from_stream->GetWidth(), from_stream->GetHeight(), PixelFormat32bppPARGB));
		}
		from_stream.reset();
		stream->Release();
		return copy;
	}

	// ------------------------------------------------------------------------------------------
	// Sound
	// ------------------------------------------------------------------------------------------

	// Menu sounds: a newer one cuts off the one still playing, like in the game's menus.
	// wait: play it to the end first (for a click right before the launcher closes).
	void PlaySfx(const int id, const bool wait = false)
	{
		const void* bytes;
		DWORD size;
		if (GetResourceBytes(id, &bytes, &size))
		{
			PlaySoundW(static_cast<LPCWSTR>(bytes), nullptr, SND_MEMORY | SND_NODEFAULT | (wait ? SND_SYNC : SND_ASYNC));
		}
	}

	// MCI can only play music from a file: write it to %TEMP% once, then loop it. When a play
	// finishes, MCI sends MM_MCINOTIFY to the window, which starts it again (see WndProc).
	void PlayMusicFromStart(const HWND hwnd)
	{
		const std::wstring cmd = std::wstring(L"play ") + kMusicAlias + L" from 0 notify";
		mciSendStringW(cmd.c_str(), nullptr, 0, hwnd);
	}

	void StartMusic(const HWND hwnd)
	{
		if (g_launcher.music_open || !g_launcher.settings.music)
		{
			return;
		}
		if (g_launcher.music_file.empty())
		{
			const void* bytes;
			DWORD size;
			wchar_t temp[MAX_PATH] = {};
			if (!GetResourceBytes(IDR_MUSIC, &bytes, &size) || !GetTempPathW(MAX_PATH, temp))
			{
				return;
			}
			const std::wstring file = std::wstring(temp) + L"MovieDuels-Launcher-music.mp3";
			const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
			if (h != INVALID_HANDLE_VALUE)
			{
				DWORD written = 0;
				const bool ok = WriteFile(h, bytes, size, &written, nullptr) && written == size;
				CloseHandle(h);
				if (!ok)
				{
					DeleteFileW(file.c_str());
					return;
				}
			}
			else
			{
				// another launcher is playing it: the same file will do
				WIN32_FILE_ATTRIBUTE_DATA there = {};
				if (!GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &there) || there.nFileSizeHigh || there.nFileSizeLow != size)
				{
					return;
				}
			}
			g_launcher.music_file = file;
		}
		const std::wstring open = L"open \"" + g_launcher.music_file + L"\" type mpegvideo alias " + kMusicAlias;
		if (mciSendStringW(open.c_str(), nullptr, 0, nullptr) != 0)
		{
			return; // no MP3 playback on this PC: just no music
		}
		g_launcher.music_open = true;
		const std::wstring volume = std::wstring(L"setaudio ") + kMusicAlias + L" volume to " + std::to_wstring(kMusicVolume);
		mciSendStringW(volume.c_str(), nullptr, 0, nullptr);
		PlayMusicFromStart(hwnd);
	}

	void StopMusic()
	{
		if (g_launcher.music_open)
		{
			const std::wstring close = std::wstring(L"close ") + kMusicAlias;
			mciSendStringW(close.c_str(), nullptr, 0, nullptr);
			g_launcher.music_open = false;
		}
	}

	void DeleteMusicFile()
	{
		if (!g_launcher.music_file.empty())
		{
			DeleteFileW(g_launcher.music_file.c_str());
			g_launcher.music_file.clear();
		}
	}

	// ------------------------------------------------------------------------------------------
	// Settings (MovieDuels-Launcher.ini in Documents\My Games\MovieDuels-UD9, with the game's configs
	// and saves: a game installed under Program Files can't write next to its exe)
	// ------------------------------------------------------------------------------------------

	std::wstring DocumentsFolder()
	{
		wchar_t docs[MAX_PATH] = {};
		if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs)))
		{
			return L"";
		}
		return docs;
	}

	// the game's folder in My Games: Update 9 keeps its configs and saves apart from Update 8's
	const wchar_t* HomeFolderName()
	{
		return g_launcher.md_update.major < 9 ? kOldHomeFolder : kHomeFolder;
	}

	std::wstring IniPath()
	{
		static std::wstring path;
		if (path.empty())
		{
			const std::wstring docs = DocumentsFolder();
			if (!docs.empty())
			{
				std::wstring dir = docs + L"\\My Games";
				CreateDirectoryW(dir.c_str(), nullptr);
				const std::wstring old_ini = dir + L"\\" + kOldHomeFolder + L"\\" + kIniName;
				dir += L"\\" + std::wstring(HomeFolderName());
				CreateDirectoryW(dir.c_str(), nullptr);
				path = dir + L"\\" + kIniName;

				// the first time, take over the options from an ini next to the launcher (older launchers), else
				// from the WPF launcher's (in Update 9's My Games folder)
				const std::wstring launcher_ini = g_launcher.folder + L"\\" + kIniName;
				if (!PathFileExistsW(path.c_str()))
				{
					if (PathFileExistsW(launcher_ini.c_str()))
					{
						CopyFileW(launcher_ini.c_str(), path.c_str(), TRUE);
					}
					else if (PathFileExistsW(old_ini.c_str()) && old_ini != path)
					{
						CopyFileW(old_ini.c_str(), path.c_str(), TRUE);
					}
				}
			}
			else
			{
				path = g_launcher.folder + L"\\" + kIniName; // no Documents folder: next to the launcher
			}
		}
		return path;
	}

	void LoadGameConfig(); // below, with the other game config code

	void LoadServerOptions(); // with SET UP A SERVER

	void LoadSettings()
	{
		const std::wstring ini = IniPath();
		g_launcher.settings.renderer = (std::max)(0, (std::min)(2, static_cast<int>(GetPrivateProfileIntW(L"Options", L"Rend2", g_launcher.md_update.major < 9 ? 0 : 1, ini.c_str())))); // 0 and 1 as in older versions
		g_launcher.settings.windowed = GetPrivateProfileIntW(L"Options", L"Windowed", 0, ini.c_str()) != 0;
		g_launcher.settings.controller = GetPrivateProfileIntW(L"Options", L"Controller", 1, ini.c_str()) != 0;
		g_launcher.settings.music = GetPrivateProfileIntW(L"Options", L"Music", 1, ini.c_str()) != 0;
		g_launcher.settings.check_updates = GetPrivateProfileIntW(L"Options", L"CheckUpdates", 1, ini.c_str()) != 0;
		wchar_t last[32] = {};
		GetPrivateProfileStringW(L"Options", L"LastUpdate", L"0", last, 32, ini.c_str());
		if (!UpdateNumber::Parse(last, g_launcher.settings.last_update))
		{
			g_launcher.settings.last_update = UpdateNumber();
		}
		std::vector<wchar_t> seen(8192);
		GetPrivateProfileStringW(L"Options", L"SeenNews", L"", seen.data(), static_cast<DWORD>(seen.size()), ini.c_str());
		g_launcher.settings.seen_news = seen.data();
		LoadGameConfig(); // renderer, display, resolution, controller: what the game's config says
		LoadServerOptions();
	}

	void SaveSettings()
	{
		const std::wstring ini = IniPath();
		WritePrivateProfileStringW(L"Options", L"Rend2", std::to_wstring(g_launcher.settings.renderer).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Windowed", g_launcher.settings.windowed ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Controller", g_launcher.settings.controller ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"Music", g_launcher.settings.music ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"CheckUpdates", g_launcher.settings.check_updates ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Options", L"LastUpdate", g_launcher.settings.last_update.text.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Options", L"SeenNews", g_launcher.settings.seen_news.c_str(), ini.c_str());
	}

	// the launcher's own files (the news cache) live next to the ini
	std::wstring DataFolder()
	{
		std::wstring dir = IniPath();
		const size_t slash = dir.find_last_of(L'\\');
		return slash == std::wstring::npos ? g_launcher.folder : dir.substr(0, slash);
	}

	// ------------------------------------------------------------------------------------------
	// The game's own configs: renderer, display and resolution are read from the config the game uses (the one in
	// Documents\My Games\MovieDuels-UD9\MD when it exists, else the one in the install's MD folder) and written back
	// into both the SP and the MP config: only those "seta" lines are replaced (or added), every other line stays as
	// it was.
	// ------------------------------------------------------------------------------------------

	std::wstring HomeModFolder()
	{
		const std::wstring docs = DocumentsFolder();
		return docs.empty() ? L"" : docs + L"\\My Games\\" + HomeFolderName() + L"\\" + kModFolder;
	}

	// the config file of SP or MP: Documents first, then the install folder; when neither exists, the Documents one
	// (written on save; the game reads it when it starts)
	std::wstring ConfigPath(const bool multiplayer)
	{
		const wchar_t* const name = multiplayer ? kMPConfig : kSPConfig;
		const std::wstring home_dir = HomeModFolder();
		const std::wstring home = home_dir.empty() ? L"" : home_dir + L"\\" + name;
		const std::wstring install = g_launcher.folder + L"\\" + kModFolder + L"\\" + name;
		if (!home.empty() && PathFileExistsW(home.c_str()))
		{
			return home;
		}
		if (PathFileExistsW(install.c_str()))
		{
			return install;
		}
		return home.empty() ? install : home;
	}

	std::vector<std::string> ReadLines(const std::wstring& path)
	{
		std::vector<std::string> lines;
		FILE* f = nullptr;
		if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f)
		{
			return lines;
		}
		std::string text;
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof buf, f)) > 0)
		{
			text.append(buf, n);
		}
		fclose(f);
		size_t start = 0;
		while (start < text.size())
		{
			size_t end = text.find('\n', start);
			if (end == std::string::npos)
			{
				end = text.size();
			}
			std::string line = text.substr(start, end - start);
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}
			lines.push_back(line);
			start = end + 1;
		}
		return lines;
	}

	// the cvar name of a "seta name value" / "set name value" line, else ""
	std::string CfgLineCvar(const std::string& line, std::string* value)
	{
		size_t i = line.find_first_not_of(" \t");
		if (i == std::string::npos)
		{
			return "";
		}
		size_t word_end = line.find_first_of(" \t", i);
		if (word_end == std::string::npos)
		{
			return "";
		}
		const std::string cmd = line.substr(i, word_end - i);
		if (_stricmp(cmd.c_str(), "seta") && _stricmp(cmd.c_str(), "set"))
		{
			return "";
		}
		i = line.find_first_not_of(" \t", word_end);
		if (i == std::string::npos)
		{
			return "";
		}
		word_end = line.find_first_of(" \t", i);
		const std::string name = line.substr(i, word_end == std::string::npos ? std::string::npos : word_end - i);
		if (value)
		{
			value->clear();
			if (word_end != std::string::npos)
			{
				std::string v = line.substr(line.find_first_not_of(" \t", word_end) == std::string::npos ? line.size()
					: line.find_first_not_of(" \t", word_end));
				if (v.size() >= 2 && v.front() == '"')
				{
					const size_t close = v.find('"', 1);
					v = v.substr(1, close == std::string::npos ? std::string::npos : close - 1);
				}
				*value = v;
			}
		}
		return name;
	}

	bool ReadCfgValue(const std::vector<std::string>& lines, const char* cvar, std::string& value)
	{
		bool found = false;
		for (const std::string& line : lines)
		{
			std::string v;
			if (!_stricmp(CfgLineCvar(line, &v).c_str(), cvar))
			{
				value = v; // the last one wins, as when the game execs it
				found = true;
			}
		}
		return found;
	}

	// replaces the lines of these cvars (or adds them at the end); the rest of the file is kept as it was
	void WriteCfgValues(const std::wstring& path, const std::vector<std::pair<std::string, std::string>>& values)
	{
		std::vector<std::string> lines = ReadLines(path);
		for (const auto& kv : values)
		{
			const std::string line = "seta " + kv.first + " \"" + kv.second + "\"";
			bool replaced = false;
			for (std::string& l : lines)
			{
				if (!_stricmp(CfgLineCvar(l, nullptr).c_str(), kv.first.c_str()))
				{
					l = line;
					replaced = true;
				}
			}
			if (!replaced)
			{
				// keep a last empty line (the file's final newline) last
				if (!lines.empty() && lines.back().empty())
				{
					lines.insert(lines.end() - 1, line);
				}
				else
				{
					lines.push_back(line);
				}
			}
		}
		const size_t slash = path.find_last_of(L"\\/");
		if (slash != std::wstring::npos)
		{
			SHCreateDirectoryExW(nullptr, path.substr(0, slash).c_str(), nullptr);
		}
		FILE* f = nullptr;
		if (_wfopen_s(&f, path.c_str(), L"wb") != 0 || !f)
		{
			return; // read-only install folder or similar: the launcher still passes the values on the command line
		}
		for (size_t i = 0; i < lines.size(); i++)
		{
			fputs(lines[i].c_str(), f);
			if (i + 1 < lines.size() || !lines[i].empty())
			{
				fputs("\r\n", f);
			}
		}
		fclose(f);
	}

	ULONGLONG LastWrite(const std::wstring& path)
	{
		WIN32_FILE_ATTRIBUTE_DATA data = {};
		if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data))
		{
			return 0;
		}
		return (static_cast<ULONGLONG>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
	}

	// renderer, display, resolution and controller from the game's config that was written last (SP's or MP's: the
	// game that ran last, which writes its config when it quits). Without a config (a new install) they start as
	// Rend2, windowed, desktop resolution and controller on.
	void LoadGameConfig()
	{
		Settings& s = g_launcher.settings;
		const std::wstring sp = ConfigPath(false), mp = ConfigPath(true);
		const bool mp_first = LastWrite(mp) > LastWrite(sp);
		std::vector<std::string> lines = ReadLines(mp_first ? mp : sp);
		if (lines.empty())
		{
			lines = ReadLines(mp_first ? sp : mp);
		}
		if (lines.empty())
		{
			s.renderer = 1;
			s.windowed = true;
			s.resolution = { 0, 0 };
			s.controller = true;
			return;
		}
		std::string v;
		if (ReadCfgValue(lines, "in_joystick", v))
		{
			s.controller = atoi(v.c_str()) != 0;
		}
		if (ReadCfgValue(lines, "cl_renderer", v))
		{
			s.renderer = v.find(REND_LOOK_NAME) != std::string::npos ? 2 : v.find("rend2") != std::string::npos ? 1 : 0;
		}
		if (ReadCfgValue(lines, "r_fullscreen", v))
		{
			s.windowed = atoi(v.c_str()) == 0;
		}
		if (ReadCfgValue(lines, "r_mode", v))
		{
			const int mode = atoi(v.c_str());
			if (mode == -1)
			{
				std::string w, h;
				ReadCfgValue(lines, "r_customwidth", w);
				ReadCfgValue(lines, "r_customheight", h);
				s.resolution = { atoi(w.c_str()), atoi(h.c_str()) };
			}
			else if (mode >= 0 && mode < static_cast<int>(sizeof kRModes / sizeof kRModes[0]))
			{
				s.resolution = kRModes[mode];
			}
			else
			{
				s.resolution = { 0, 0 };
			}
			if (s.resolution.width <= 0 || s.resolution.height <= 0)
			{
				s.resolution = { 0, 0 };
			}
		}
	}

	const char* RendererName(const int renderer, const bool multiplayer)
	{
		static const char* const names[2][3] = {
			{ "MovieDuels-rdsp", "MovieDuels-rdsp-rend2", "MovieDuels-rdsp-" REND_LOOK_NAME },
			{ "MovieDuels-rdmp", "MovieDuels-rdmp-rend2", "MovieDuels-rdmp-" REND_LOOK_NAME } };
		return names[multiplayer ? 1 : 0][renderer];
	}

	// the cvars SETTINGS sets, for the SP or the MP config / command line
	std::vector<std::pair<std::string, std::string>> GameConfigValues(const bool multiplayer)
	{
		const Settings& s = g_launcher.settings;
		std::vector<std::pair<std::string, std::string>> values = {
			{ "cl_renderer", RendererName(s.renderer, multiplayer) },
			{ "com_rend2", s.renderer ? "1" : "0" },
			{ "r_fullscreen", s.windowed ? "0" : "1" },
			{ "in_joystick", s.controller ? "1" : "0" } };
		if (s.resolution.width > 0)
		{
			values.push_back({ "r_mode", "-1" });
			values.push_back({ "r_customwidth", std::to_string(s.resolution.width) });
			values.push_back({ "r_customheight", std::to_string(s.resolution.height) });
		}
		else
		{
			values.push_back({ "r_mode", "-2" });
		}
		return values;
	}

	void SaveGameConfig()
	{
		WriteCfgValues(ConfigPath(false), GameConfigValues(false));
		WriteCfgValues(ConfigPath(true), GameConfigValues(true));
	}

	// the next resolution of the list (from a resolution that is not in it: the first)
	void NextResolution()
	{
		Settings& s = g_launcher.settings;
		const int count = static_cast<int>(sizeof kResolutions / sizeof kResolutions[0]);
		int next = 0;
		for (int i = 0; i < count; i++)
		{
			if (kResolutions[i].width == s.resolution.width && kResolutions[i].height == s.resolution.height)
			{
				next = (i + 1) % count;
				break;
			}
		}
		s.resolution = kResolutions[next];
	}

	// the resolution before this one in the list
	void PreviousResolution()
	{
		Settings& s = g_launcher.settings;
		const int count = static_cast<int>(sizeof kResolutions / sizeof kResolutions[0]);
		int previous = 0;
		for (int i = 0; i < count; i++)
		{
			if (kResolutions[i].width == s.resolution.width && kResolutions[i].height == s.resolution.height)
			{
				previous = (i + count - 1) % count;
				break;
			}
		}
		s.resolution = kResolutions[previous];
	}

	// ------------------------------------------------------------------------------------------
	// Which MovieDuels version the installed assets are:
	//
	// 1. md_version.txt in a pk3 of the MD folder (in MD_Assets.pk3; a later patch pk3 can bring a newer one; one below 9
	//    is the MD 8 assets' and is skipped, like the game skips "mdUpdate 8"): the
	//    version as text, for example "9.1" for a re-upload of Update 9 with fixes. The first number in the file counts,
	//    so "Update 9.1" works too, and lines starting with "#" or "//" are notes.
	// 2. Without that file, the way the game finds it: the singleplayer main menu (ui/main.menu) says it with
	//    "uiScript mdUpdate 9", which sets the game's read-only md_update cvar. A main menu without that line is
	//    Update 9 (the game's default).
	//
	// Like the game, the file in the last pk3 (in name order) of the MD folder that has it is the one that counts.
	// ------------------------------------------------------------------------------------------

	// minizip opens files with fopen (the ANSI code page): a path with other characters goes as its short 8.3 name
	bool ToAnsi(const std::wstring& wide, std::string& ansi)
	{
		BOOL lossy = FALSE;
		const int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str(), -1, nullptr, 0, nullptr, &lossy);
		if (n <= 1 || lossy)
		{
			return false;
		}
		ansi.assign(static_cast<size_t>(n), '\0');
		if (WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide.c_str(), -1, &ansi[0], n, nullptr, &lossy) != n || lossy)
		{
			return false;
		}
		ansi.resize(static_cast<size_t>(n) - 1); // the terminator
		return true;
	}

	std::string ZipPath(const std::wstring& path)
	{
		std::string ansi;
		if (ToAnsi(path, ansi))
		{
			return ansi;
		}
		wchar_t short_path[MAX_PATH] = {};
		const DWORD len = GetShortPathNameW(path.c_str(), short_path, MAX_PATH);
		if (len > 0 && len < MAX_PATH && ToAnsi(short_path, ansi))
		{
			return ansi;
		}
		return "";
	}

	// A file's text from a pk3 (name with '/'), or false if it has none (or can't be read: not a zip, locked, ...).
	bool ReadEntry(const std::wstring& pk3, const char* name, std::string& text)
	{
		const std::string path = ZipPath(pk3);
		if (path.empty())
		{
			return false;
		}
		const unzFile zip = unzOpen(path.c_str());
		if (!zip)
		{
			return false;
		}
		bool ok = false;
		// 2: case-insensitive; pk3s made on Windows can have backslashes in their names
		std::string backslashed = name;
		std::replace(backslashed.begin(), backslashed.end(), '/', '\\');
		if (unzLocateFile(zip, name, 2) == UNZ_OK || (backslashed != name && unzLocateFile(zip, backslashed.c_str(), 2) == UNZ_OK))
		{
			unz_file_info info = {};
			if (unzGetCurrentFileInfo(zip, &info, nullptr, 0, nullptr, 0, nullptr, 0) == UNZ_OK
				&& info.uncompressed_size > 0 && info.uncompressed_size < 16 * 1024 * 1024
				&& unzOpenCurrentFile(zip) == UNZ_OK)
			{
				text.assign(static_cast<size_t>(info.uncompressed_size), '\0');
				const int read = unzReadCurrentFile(zip, &text[0], static_cast<unsigned>(text.size()));
				ok = read == static_cast<int>(text.size());
				unzCloseCurrentFile(zip);
			}
		}
		unzClose(zip);
		return ok;
	}

	// md_version.txt: the first number that isn't on a note line; false when there is none
	bool ParseVersionFile(const std::string& text, UpdateNumber& version)
	{
		static const std::regex number("\\d+(?:\\.\\d+)?");
		size_t start = 0;
		while (start < text.size())
		{
			size_t end = text.find('\n', start);
			if (end == std::string::npos)
			{
				end = text.size();
			}
			std::string line = text.substr(start, end - start);
			start = end + 1;
			const size_t first = line.find_first_not_of(" \t\r");
			if (first == std::string::npos)
			{
				continue;
			}
			line = line.substr(first);
			if (line[0] == '#' || line.compare(0, 2, "//") == 0)
			{
				continue;
			}
			std::smatch m;
			if (std::regex_search(line, m, number))
			{
				const std::string found = m.str();
				if (UpdateNumber::Parse(std::wstring(found.begin(), found.end()), version))
				{
					return true;
				}
			}
		}
		return false;
	}

	// "uiScript mdUpdate N" of a main menu; 0.0: it has none (Update 8's)
	UpdateNumber ParseUpdate(const std::string& menu)
	{
		static const std::regex md_update_line("uiScript\\s+\"?mdUpdate\"?\\s+\"?(\\d+)", std::regex::icase);
		size_t start = 0;
		while (start < menu.size())
		{
			size_t end = menu.find('\n', start);
			if (end == std::string::npos)
			{
				end = menu.size();
			}
			std::string code = menu.substr(start, end - start);
			const size_t comment = code.find("//");
			if (comment != std::string::npos)
			{
				code.resize(comment); // a commented-out line does not count
			}
			std::smatch m;
			if (std::regex_search(code, m, md_update_line))
			{
				const int update = atoi(m[1].str().c_str());
				if (update >= kDefaultUpdate)
				{
					return UpdateNumber::Of(update);
				}
			}
			start = end + 1;
		}
		return UpdateNumber();
	}

	UpdateNumber DetectUpdate()
	{
		const std::wstring dir = g_launcher.folder + L"\\" + kModFolder;
		std::vector<std::wstring> pk3s;
		WIN32_FIND_DATAW fd;
		const HANDLE find = FindFirstFileW((dir + L"\\*.pk3").c_str(), &fd);
		if (find == INVALID_HANDLE_VALUE)
		{
			return UpdateNumber::Of(kDefaultUpdate);
		}
		do
		{
			if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !_wcsicmp(PathFindExtensionW(fd.cFileName), L".pk3"))
			{
				pk3s.emplace_back(fd.cFileName);
			}
		} while (FindNextFileW(find, &fd));
		FindClose(find);

		// the last pk3 wins, so look at them from the last one back (ordinal, ignoring case: as the game sorts them,
		// '_' after the letters)
		std::sort(pk3s.begin(), pk3s.end(), [](const std::wstring& a, const std::wstring& b)
			{
				return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_GREATER_THAN;
			});
		// an installation without the multiplayer game may be Update 8 (which has none); else it is Update 9 at least
		const bool maybe_old = !PathFileExistsW((g_launcher.folder + L"\\" + kMPExe).c_str());
		UpdateNumber old;
		for (const std::wstring& name : pk3s)
		{
			std::string text;
			UpdateNumber version;
			if (!ReadEntry(dir + L"\\" + name, "md_version.txt", text) || !ParseVersionFile(text, version))
			{
				continue;
			}
			if (version.major >= kDefaultUpdate)
			{
				return version;
			}
			// below 9 it is the MD 8 assets' file (MD 9 ships MD_Assets.pk3 with "8.1"): ignored beside Update 9, as the
			// game ignores "uiScript mdUpdate 8"
			if (old.major == 0)
			{
				old = version;
			}
		}
		for (const std::wstring& name : pk3s)
		{
			std::string menu;
			if (ReadEntry(dir + L"\\" + name, "ui/main.menu", menu))
			{
				const UpdateNumber update = ParseUpdate(menu);
				return update.major > 0 ? update : !maybe_old ? UpdateNumber::Of(kDefaultUpdate) : old.major > 0 ? old : UpdateNumber::Of(8);
			}
		}
		return UpdateNumber::Of(kDefaultUpdate);
	}

	// ------------------------------------------------------------------------------------------
	// Text helpers
	// ------------------------------------------------------------------------------------------

	std::wstring FromUtf8(const std::string& s)
	{
		if (s.empty())
		{
			return L"";
		}
		const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
		std::wstring w(static_cast<size_t>(n), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
		return w;
	}

	// UTF-8 (without its BOM), or code page 1250 when it isn't UTF-8 (the installed ReadMe_Credits.txt is)
	std::wstring DecodeText(const std::string& bytes)
	{
		std::string s = bytes;
		if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF && static_cast<unsigned char>(s[1]) == 0xBB
			&& static_cast<unsigned char>(s[2]) == 0xBF)
		{
			s.erase(0, 3);
		}
		if (s.empty())
		{
			return L"";
		}
		const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
		if (n > 0)
		{
			std::wstring w(static_cast<size_t>(n), L'\0');
			MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
			return w;
		}
		const int m = MultiByteToWideChar(1250, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
		std::wstring w(static_cast<size_t>((std::max)(m, 0)), L'\0');
		if (m > 0)
		{
			MultiByteToWideChar(1250, 0, s.data(), static_cast<int>(s.size()), &w[0], m);
		}
		return w;
	}

	std::wstring Trim(const std::wstring& s)
	{
		const size_t a = s.find_first_not_of(L" \t\r\n");
		if (a == std::wstring::npos)
		{
			return L"";
		}
		const size_t b = s.find_last_not_of(L" \t\r\n");
		return s.substr(a, b - a + 1);
	}

	bool StartsWith(const std::wstring& s, const wchar_t* prefix, const bool ignore_case = false)
	{
		const size_t n = wcslen(prefix);
		if (s.size() < n)
		{
			return false;
		}
		return ignore_case ? _wcsnicmp(s.c_str(), prefix, n) == 0 : s.compare(0, n, prefix) == 0;
	}

	std::wstring Upper(std::wstring s)
	{
		if (!s.empty())
		{
			CharUpperBuffW(&s[0], static_cast<DWORD>(s.size()));
		}
		return s;
	}

	// where query is in text, ignoring case (-1: not there)
	int FindNoCase(const std::wstring& text, const std::wstring& query)
	{
		if (query.empty() || query.size() > text.size())
		{
			return -1;
		}
		const int at = FindStringOrdinal(FIND_FROMSTART, text.c_str(), static_cast<int>(text.size()), query.c_str(),
			static_cast<int>(query.size()), TRUE);
		return at;
	}

	std::vector<std::wstring> SplitLines(const std::wstring& text)
	{
		std::vector<std::wstring> lines;
		size_t start = 0;
		while (start <= text.size())
		{
			size_t end = text.find(L'\n', start);
			if (end == std::wstring::npos)
			{
				end = text.size();
			}
			std::wstring line = text.substr(start, end - start);
			if (!line.empty() && line.back() == L'\r')
			{
				line.pop_back();
			}
			lines.push_back(line);
			start = end + 1;
		}
		return lines;
	}

	bool ReadFileBytes(const std::wstring& path, std::string& data)
	{
		const HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		LARGE_INTEGER size = {};
		bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 64 * 1024 * 1024;
		if (ok)
		{
			data.assign(static_cast<size_t>(size.QuadPart), '\0');
			DWORD read = 0;
			ok = data.empty() || (ReadFile(h, &data[0], static_cast<DWORD>(data.size()), &read, nullptr) && read == data.size());
		}
		CloseHandle(h);
		return ok;
	}

	bool WriteFileBytes(const std::wstring& path, const std::string& data)
	{
		const HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		DWORD written = 0;
		const bool ok = data.empty() || (WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) && written == data.size());
		CloseHandle(h);
		return ok;
	}

	// the text of one of the exe's RCDATA resources (texts/)
	std::wstring ResourceText(const int id)
	{
		const void* bytes;
		DWORD size;
		if (!GetResourceBytes(id, &bytes, &size))
		{
			return L"";
		}
		return DecodeText(std::string(static_cast<const char*>(bytes), size));
	}

	// ------------------------------------------------------------------------------------------
	// A small JSON reader (latest.json, news.json)
	// ------------------------------------------------------------------------------------------

	struct Json
	{
		enum Type { kNull, kBool, kNumber, kString, kArray, kObject } type = kNull;
		double number = 0.0;
		std::wstring text;
		std::vector<Json> items;
		std::vector<std::pair<std::wstring, Json>> members;

		const Json* Get(const wchar_t* key) const
		{
			for (const auto& m : members)
			{
				if (m.first == key)
				{
					return &m.second;
				}
			}
			return nullptr;
		}

		// a member as text (a number too), trimmed; empty when missing
		std::wstring Str(const wchar_t* key) const
		{
			const Json* v = Get(key);
			if (!v)
			{
				return L"";
			}
			if (v->type == kString)
			{
				return Trim(v->text);
			}
			if (v->type == kNumber)
			{
				wchar_t buf[64];
				swprintf(buf, 64, L"%g", v->number);
				return buf;
			}
			return L"";
		}
	};

	class JsonParser
	{
	public:
		explicit JsonParser(const std::wstring& text) : s_(text) {}

		bool Parse(Json& out)
		{
			Skip();
			if (!Value(out, 0))
			{
				return false;
			}
			Skip();
			return pos_ == s_.size();
		}

	private:
		const std::wstring& s_;
		size_t pos_ = 0;

		void Skip()
		{
			while (pos_ < s_.size() && (s_[pos_] == L' ' || s_[pos_] == L'\t' || s_[pos_] == L'\r' || s_[pos_] == L'\n' || s_[pos_] == 0xFEFF))
			{
				pos_++;
			}
		}

		bool Word(const wchar_t* w)
		{
			const size_t n = wcslen(w);
			if (s_.compare(pos_, n, w) != 0)
			{
				return false;
			}
			pos_ += n;
			return true;
		}

		bool String(std::wstring& out)
		{
			if (pos_ >= s_.size() || s_[pos_] != L'"')
			{
				return false;
			}
			pos_++;
			while (pos_ < s_.size())
			{
				const wchar_t c = s_[pos_++];
				if (c == L'"')
				{
					return true;
				}
				if (c != L'\\')
				{
					out += c;
					continue;
				}
				if (pos_ >= s_.size())
				{
					return false;
				}
				const wchar_t e = s_[pos_++];
				switch (e)
				{
				case L'n': out += L'\n'; break;
				case L't': out += L'\t'; break;
				case L'r': out += L'\r'; break;
				case L'b': out += L'\b'; break;
				case L'f': out += L'\f'; break;
				case L'u':
					if (pos_ + 4 > s_.size())
					{
						return false;
					}
					out += static_cast<wchar_t>(wcstoul(s_.substr(pos_, 4).c_str(), nullptr, 16));
					pos_ += 4;
					break;
				default: out += e; break;
				}
			}
			return false;
		}

		bool Value(Json& out, const int depth)
		{
			if (depth > 32 || pos_ >= s_.size())
			{
				return false;
			}
			const wchar_t c = s_[pos_];
			if (c == L'{')
			{
				out.type = Json::kObject;
				pos_++;
				Skip();
				if (pos_ < s_.size() && s_[pos_] == L'}')
				{
					pos_++;
					return true;
				}
				for (;;)
				{
					Skip();
					std::wstring key;
					if (!String(key))
					{
						return false;
					}
					Skip();
					if (pos_ >= s_.size() || s_[pos_] != L':')
					{
						return false;
					}
					pos_++;
					Skip();
					Json value;
					if (!Value(value, depth + 1))
					{
						return false;
					}
					out.members.emplace_back(key, std::move(value));
					Skip();
					if (pos_ < s_.size() && s_[pos_] == L',')
					{
						pos_++;
						continue;
					}
					if (pos_ < s_.size() && s_[pos_] == L'}')
					{
						pos_++;
						return true;
					}
					return false;
				}
			}
			if (c == L'[')
			{
				out.type = Json::kArray;
				pos_++;
				Skip();
				if (pos_ < s_.size() && s_[pos_] == L']')
				{
					pos_++;
					return true;
				}
				for (;;)
				{
					Skip();
					Json value;
					if (!Value(value, depth + 1))
					{
						return false;
					}
					out.items.push_back(std::move(value));
					Skip();
					if (pos_ < s_.size() && s_[pos_] == L',')
					{
						pos_++;
						continue;
					}
					if (pos_ < s_.size() && s_[pos_] == L']')
					{
						pos_++;
						return true;
					}
					return false;
				}
			}
			if (c == L'"')
			{
				out.type = Json::kString;
				return String(out.text);
			}
			if (Word(L"true") || Word(L"false"))
			{
				out.type = Json::kBool;
				out.number = s_[pos_ - 1] == L'e' && s_[pos_ - 2] == L'u' ? 1.0 : 0.0;
				return true;
			}
			if (Word(L"null"))
			{
				out.type = Json::kNull;
				return true;
			}
			wchar_t* end = nullptr;
			out.number = wcstod(s_.c_str() + pos_, &end);
			if (end == s_.c_str() + pos_)
			{
				return false;
			}
			out.type = Json::kNumber;
			pos_ = static_cast<size_t>(end - s_.c_str());
			return true;
		}
	};

	bool ParseJson(const std::wstring& text, Json& out)
	{
		if (Trim(text).empty())
		{
			return false;
		}
		JsonParser parser(text);
		return parser.Parse(out) && out.type == Json::kObject; // a typo in the file: as if there was none
	}

	bool ParseLatest(const std::wstring& json, Latest& latest)
	{
		Json o;
		if (!ParseJson(json, o))
		{
			return false;
		}
		UpdateNumber update;
		if (!UpdateNumber::Parse(o.Str(L"update"), update))
		{
			return false;
		}
		latest = Latest();
		latest.update = update;
		latest.title = o.Str(L"title");
		if (latest.title.empty())
		{
			latest.title = L"Update " + latest.update.Shown();
		}
		latest.article = o.Str(L"article");
		if (!o.Str(L"moddb").empty())
		{
			latest.moddb = o.Str(L"moddb");
		}
		if (!o.Str(L"nexus").empty())
		{
			latest.nexus = o.Str(L"nexus");
		}
		const Json* lines = o.Get(L"whatsNew");
		if (lines && lines->type == Json::kArray)
		{
			for (const Json& line : lines->items)
			{
				const std::wstring text = Trim(line.text);
				if (line.type == Json::kString && !text.empty())
				{
					latest.whats_new.push_back(text);
				}
			}
		}
		return true;
	}

	std::vector<Article> ParseNews(const std::wstring& json)
	{
		std::vector<Article> articles;
		Json o;
		if (!ParseJson(json, o))
		{
			return articles;
		}
		const Json* items = o.Get(L"articles");
		if (!items || items->type != Json::kArray)
		{
			return articles;
		}
		for (const Json& a : items->items)
		{
			if (a.type != Json::kObject || a.Str(L"id").empty() || a.Str(L"title").empty())
			{
				continue;
			}
			Article article;
			article.id = a.Str(L"id");
			article.tag = a.Str(L"tag").empty() ? L"News" : a.Str(L"tag");
			article.date = a.Str(L"date");
			article.title = a.Str(L"title");
			article.summary = a.Str(L"summary");
			article.image = a.Str(L"image");
			article.file = a.Str(L"file");
			articles.push_back(article);
		}
		return articles;
	}

	// ------------------------------------------------------------------------------------------
	// Online: the files of MovieDuels-Launcher-News, with a cache next to the ini (called off the window's thread)
	// ------------------------------------------------------------------------------------------

	// a path of the news repository as host + path; a full https address stays as it is. Only https, and nothing
	// outside the news repository.
	bool ResolveUrl(const std::wstring& path, std::wstring& host, std::wstring& url_path)
	{
		if (path.empty())
		{
			return false;
		}
		if (StartsWith(path, L"https://", true))
		{
			const size_t slash = path.find(L'/', 8);
			host = path.substr(8, slash == std::wstring::npos ? std::wstring::npos : slash - 8);
			url_path = slash == std::wstring::npos ? L"/" : path.substr(slash);
			return !host.empty();
		}
		if (StartsWith(path, L"http:", true) || path.find(L"..") != std::wstring::npos)
		{
			return false;
		}
		host = kNewsHost;
		std::wstring p = path;
		while (!p.empty() && p[0] == L'/')
		{
			p.erase(0, 1);
		}
		url_path = std::wstring(kNewsPath) + p;
		return true;
	}

	std::wstring CacheFolder()
	{
		return DataFolder() + L"\\LauncherNews";
	}

	std::wstring CachePath(const std::wstring& host, const std::wstring& url_path)
	{
		std::wstring name;
		for (const wchar_t c : host + url_path)
		{
			name += iswalnum(c) || c == L'.' || c == L'-' ? c : L'_';
		}
		return CacheFolder() + L"\\" + name;
	}

	bool Download(const std::wstring& host, const std::wstring& url_path, std::string& data)
	{
		bool ok = false;
		const HINTERNET session = WinHttpOpen(L"MovieDuels-Launcher", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
			WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		if (!session)
		{
			return false;
		}
		WinHttpSetTimeouts(session, kNetTimeoutMs, kNetTimeoutMs, kNetTimeoutMs, kNetTimeoutMs);
		const HINTERNET connect = WinHttpConnect(session, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
		const HINTERNET request = connect ? WinHttpOpenRequest(connect, L"GET", url_path.c_str(), nullptr, WINHTTP_NO_REFERER,
			WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
		if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
			&& WinHttpReceiveResponse(request, nullptr))
		{
			DWORD status = 0, size = sizeof(status);
			WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
				&status, &size, WINHTTP_NO_HEADER_INDEX);
			if (status == 200)
			{
				ok = true;
				for (;;)
				{
					DWORD available = 0;
					if (!WinHttpQueryDataAvailable(request, &available))
					{
						ok = false;
						break;
					}
					if (available == 0)
					{
						break;
					}
					std::string chunk(available, '\0');
					DWORD read = 0;
					if (!WinHttpReadData(request, &chunk[0], available, &read))
					{
						ok = false;
						break;
					}
					data.append(chunk.data(), read);
					if (data.size() > 32 * 1024 * 1024)
					{
						ok = false;
						break;
					}
				}
			}
		}
		if (request)
		{
			WinHttpCloseHandle(request);
		}
		if (connect)
		{
			WinHttpCloseHandle(connect);
		}
		WinHttpCloseHandle(session);
		return ok;
	}

	// A file of the news repository. A file read less than 5 minutes ago comes from the cache (opening the launcher
	// again and again doesn't ask GitHub each time); without a connection the cache is used however old it is.
	// prefer_cache: pictures don't change, the cache comes first.
	bool GetBytes(const std::wstring& path, std::string& data, const bool prefer_cache = false)
	{
		std::wstring host, url_path;
		if (!ResolveUrl(path, host, url_path))
		{
			return false;
		}
		const std::wstring cached = CachePath(host, url_path);
		const ULONGLONG written = LastWrite(cached);
		if (written)
		{
			FILETIME now_ft;
			GetSystemTimeAsFileTime(&now_ft);
			const ULONGLONG now = (static_cast<ULONGLONG>(now_ft.dwHighDateTime) << 32) | now_ft.dwLowDateTime;
			const bool fresh = now > written && (now - written) / 10000 < kNewsRefreshMs;
			if ((prefer_cache || fresh) && ReadFileBytes(cached, data))
			{
				return true;
			}
		}
		data.clear();
		if (Download(host, url_path, data))
		{
			CreateDirectoryW(CacheFolder().c_str(), nullptr);
			WriteFileBytes(cached, data); // a failed read isn't cached, so "Try again" still asks
			return true;
		}
		data.clear();
		return written && ReadFileBytes(cached, data);
	}

	bool GetText(const std::wstring& path, std::wstring& text)
	{
		std::string data;
		if (!GetBytes(path, data))
		{
			return false;
		}
		text = DecodeText(data);
		return true;
	}

	// a picture from bytes (on the window's thread: GDI+ bitmaps stay on it)
	std::unique_ptr<Gdiplus::Bitmap> DecodePicture(const std::string& data)
	{
		if (data.empty())
		{
			return nullptr;
		}
		IStream* stream = SHCreateMemStream(reinterpret_cast<const BYTE*>(data.data()), static_cast<UINT>(data.size()));
		if (!stream)
		{
			return nullptr;
		}
		std::unique_ptr<Gdiplus::Bitmap> from_stream(Gdiplus::Bitmap::FromStream(stream));
		std::unique_ptr<Gdiplus::Bitmap> copy;
		if (from_stream && from_stream->GetLastStatus() == Gdiplus::Ok && from_stream->GetWidth() > 0)
		{
			copy.reset(from_stream->Clone(0, 0, from_stream->GetWidth(), from_stream->GetHeight(), PixelFormat32bppPARGB));
		}
		from_stream.reset();
		stream->Release();
		return copy;
	}

	// ------------------------------------------------------------------------------------------
	// The installation: Jedi Academy's base\assets0-3.pk3, and every pk3 of the MD folder opens as a zip (its file
	// list can be read), so a broken or half-copied download shows up. Nothing is changed.
	// ------------------------------------------------------------------------------------------

	bool HasJediAcademy()
	{
		for (const wchar_t* name : { L"assets0.pk3", L"assets1.pk3", L"assets2.pk3", L"assets3.pk3" })
		{
			if (!PathFileExistsW((g_launcher.folder + L"\\base\\" + name).c_str()))
			{
				return false;
			}
		}
		return true;
	}

	std::vector<std::wstring> Pk3Files()
	{
		std::vector<std::wstring> files;
		WIN32_FIND_DATAW fd;
		const HANDLE find = FindFirstFileW((g_launcher.folder + L"\\" + kModFolder + L"\\*.pk3").c_str(), &fd);
		if (find == INVALID_HANDLE_VALUE)
		{
			return files;
		}
		do
		{
			if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !_wcsicmp(PathFindExtensionW(fd.cFileName), L".pk3"))
			{
				files.emplace_back(fd.cFileName);
			}
		} while (FindNextFileW(find, &fd));
		FindClose(find);
		std::sort(files.begin(), files.end(), [](const std::wstring& a, const std::wstring& b)
			{
				return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_LESS_THAN;
			});
		return files;
	}

	std::vector<std::wstring> MissingAddonFiles(const Addon& addon)
	{
		std::vector<std::wstring> missing;
		for (const wchar_t* file : addon.files)
		{
			if (!PathFileExistsW((g_launcher.folder + L"\\" + file).c_str()))
			{
				missing.emplace_back(file);
			}
		}
		return missing;
	}

	// texts/GameFiles.txt: a name per line, "#" lines are notes; ".pk3" may be left out
	std::vector<std::wstring> ParseGameFiles(const std::wstring& text)
	{
		std::vector<std::wstring> names;
		size_t start = 0;
		while (start <= text.size())
		{
			size_t end = text.find(L'\n', start);
			if (end == std::wstring::npos)
			{
				end = text.size();
			}
			std::wstring line = text.substr(start, end - start);
			start = end + 1;
			const size_t first = line.find_first_not_of(L" \t\r\xFEFF");
			const size_t last = line.find_last_not_of(L" \t\r");
			if (first == std::wstring::npos || line[first] == L'#')
			{
				continue;
			}
			line = line.substr(first, last - first + 1);
			if (line.size() < 4 || _wcsicmp(line.c_str() + line.size() - 4, L".pk3"))
			{
				line += L".pk3";
			}
			names.push_back(line);
		}
		return names;
	}

	// the game files that are not in the MD folder (a quick look: only whether each file is there)
	std::vector<std::wstring> MissingGameFiles(const std::wstring& folder, const std::vector<std::wstring>& game_files)
	{
		std::vector<std::wstring> missing;
		for (const std::wstring& file : game_files)
		{
			if (!PathFileExistsW((folder + L"\\" + kModFolder + L"\\" + file).c_str()))
			{
				missing.push_back(file);
			}
		}
		return missing;
	}

	// the outdated files (texts/OldGameFiles.txt) that are still in the MD folder
	std::vector<std::wstring> FoundOldGameFiles(const std::wstring& folder, const std::vector<std::wstring>& old_game_files)
	{
		std::vector<std::wstring> found;
		for (const std::wstring& file : old_game_files)
		{
			if (PathFileExistsW((folder + L"\\" + kModFolder + L"\\" + file).c_str()))
			{
				found.push_back(file);
			}
		}
		return found;
	}

	// where Movie Duels was installed (folder: the launcher's, next to the game exes and the MD folder)
	Place CheckPlace(const std::wstring& folder)
	{
		const auto has = [&folder](const wchar_t* file) { return PathFileExistsW((folder + L"\\" + file).c_str()) != FALSE; };
		if (!_wcsicmp(PathFindFileNameW(folder.c_str()), L"base") || has(L"assets0.pk3"))
		{
			return Place::InsideBase;
		}
		if (has(L"jk2sp.exe") || has(L"jk2mp.exe") || (has(L"base\\assets5.pk3") && !has(L"base\\assets3.pk3")))
		{
			return Place::JediOutcast;
		}
		return HasJediAcademy() ? Place::Ok : Place::NoJediAcademy;
	}

	// progress posted as kMsgCheckProgress (wparam done, lparam total; the name in a heap string), the result as
	// kMsgCheckDone
	void RunFilesCheck(const HWND hwnd, const std::wstring folder, const std::vector<std::wstring> game_files,
		const std::vector<std::wstring> old_game_files)
	{
		auto* result = new CheckResult;
		result->jedi_academy = HasJediAcademy();
		result->place = CheckPlace(folder);
		result->old = FoundOldGameFiles(folder, old_game_files);
		result->missing = MissingGameFiles(folder, game_files);
		const std::vector<std::wstring> files = Pk3Files();
		result->pk3_count = static_cast<int>(files.size());
		for (size_t i = 0; i < files.size(); i++)
		{
			PostMessageW(hwnd, kMsgCheckProgress, i, reinterpret_cast<LPARAM>(new std::pair<int, std::wstring>(
				static_cast<int>(files.size()), files[i])));
			const std::string path = ZipPath(folder + L"\\" + kModFolder + L"\\" + files[i]);
			const unzFile zip = path.empty() ? nullptr : unzOpen(path.c_str());
			unz_global_info info = {};
			const bool ok = zip && unzGetGlobalInfo(zip, &info) == UNZ_OK && info.number_entry > 0;
			if (zip)
			{
				unzClose(zip);
			}
			if (!ok)
			{
				result->broken.push_back(files[i]); // not a zip, cut short, locked ...
			}
		}
		PostMessageW(hwnd, kMsgCheckProgress, files.size(), reinterpret_cast<LPARAM>(new std::pair<int, std::wstring>(
			static_cast<int>(files.size()), L"")));
		if (!PostMessageW(hwnd, kMsgCheckDone, 0, reinterpret_cast<LPARAM>(result)))
		{
			delete result;
		}
	}

	// ------------------------------------------------------------------------------------------
	// The texts of ABOUT, in the plain formats the team writes them in:
	//   texts/About.txt  a paragraph per line, "- " lines are a list, the last paragraph is the small print
	//   texts/FAQ.txt    "## Group", "Q: question", "A: answer" (more lines belong to the answer)
	//   texts/Team.txt   a heading line, then "- Name - Role" (team) or "- Name" (thanks)
	//   MD/ReadMe/ReadMe_Credits.txt (the game's own): **Section**, ==Group==, /Entry/, "Key: value" lines
	// Lines starting with "# " are notes for whoever edits the file and are not shown.
	// ------------------------------------------------------------------------------------------

	std::vector<std::wstring> ContentLines(const std::wstring& text)
	{
		std::vector<std::wstring> lines;
		for (const std::wstring& raw : SplitLines(text))
		{
			const std::wstring line = Trim(raw);
			if (!StartsWith(line, L"# ") && line != L"#")
			{
				lines.push_back(line);
			}
		}
		return lines;
	}

	void ParseAbout(const std::wstring& text)
	{
		Launcher& l = g_launcher;
		for (const std::wstring& line : ContentLines(text))
		{
			if (line.empty())
			{
				continue;
			}
			if (StartsWith(line, L"- "))
			{
				l.about_bullets.push_back(Trim(line.substr(2)));
			}
			else
			{
				l.about_paragraphs.push_back(line);
			}
		}
		// the last paragraph after the list is the small print (the disclaimer)
		if (l.about_paragraphs.size() > 1)
		{
			l.about_small = l.about_paragraphs.back();
			l.about_paragraphs.pop_back();
		}
	}

	void ParseFaq(const std::wstring& text)
	{
		std::vector<FaqGroup>& groups = g_launcher.faq;
		FaqItem* item = nullptr;
		for (const std::wstring& line : ContentLines(text))
		{
			if (StartsWith(line, L"## "))
			{
				groups.push_back(FaqGroup());
				groups.back().name = Trim(line.substr(3));
				item = nullptr;
			}
			else if (StartsWith(line, L"Q:"))
			{
				if (groups.empty())
				{
					groups.push_back(FaqGroup());
				}
				groups.back().items.push_back(FaqItem());
				item = &groups.back().items.back();
				item->question = Trim(line.substr(2));
			}
			else if (StartsWith(line, L"A:") && item)
			{
				item->answer.push_back(Trim(line.substr(2)));
			}
			else if (!line.empty() && item)
			{
				item->answer.push_back(line);
			}
		}
	}

	void ParseTeam(const std::wstring& text)
	{
		std::vector<TeamGroup>& groups = g_launcher.team;
		for (const std::wstring& line : ContentLines(text))
		{
			if (line.empty())
			{
				continue;
			}
			if (StartsWith(line, L"- "))
			{
				if (groups.empty())
				{
					groups.push_back(TeamGroup());
				}
				const std::wstring item = Trim(line.substr(2));
				const size_t dash = item.find(L" - ");
				if (dash != std::wstring::npos && dash > 0)
				{
					groups.back().people.emplace_back(Trim(item.substr(0, dash)), Trim(item.substr(dash + 3)));
				}
				else
				{
					groups.back().people.emplace_back(item, L"");
				}
			}
			else
			{
				groups.push_back(TeamGroup());
				groups.back().name = line;
			}
		}
		groups.erase(std::remove_if(groups.begin(), groups.end(), [](const TeamGroup& g) { return g.people.empty(); }), groups.end());
	}

	void ParseCredits(const std::wstring& text)
	{
		std::vector<CreditSection>& sections = g_launcher.credits;
		CreditEntry* entry = nullptr;
		for (const std::wstring& raw : SplitLines(text))
		{
			const std::wstring l = Trim(raw);
			if (l.empty())
			{
				entry = nullptr;
				continue;
			}
			if (l.size() > 4 && StartsWith(l, L"**") && l.compare(l.size() - 2, 2, L"**") == 0)
			{
				sections.push_back(CreditSection());
				sections.back().name = Trim(l.substr(2, l.size() - 4));
				sections.back().groups.push_back(CreditGroup());
				entry = nullptr;
				continue;
			}
			if (sections.empty())
			{
				continue; // the title line
			}
			CreditSection& section = sections.back();
			if (l.size() >= 4 && StartsWith(l, L"==") && l.compare(l.size() - 2, 2, L"==") == 0)
			{
				section.groups.push_back(CreditGroup());
				section.groups.back().name = Trim(l.substr(2, l.size() - 4));
				entry = nullptr;
				continue;
			}
			if (l.size() > 2 && l[0] == L'/' && l.back() == L'/')
			{
				const std::wstring name = Trim(l.substr(1, l.size() - 2));
				section.groups.back().entries.push_back(CreditEntry());
				if (StartsWith(name, L"Special thanks", true))
				{
					section.groups.back().entries.back().note = name;
					entry = nullptr;
				}
				else
				{
					entry = &section.groups.back().entries.back();
					entry->name = name;
				}
				continue;
			}
			if (!entry)
			{
				continue;
			}
			if (StartsWith(l, L"https://", true) || StartsWith(l, L"http://", true))
			{
				entry->links.push_back(l);
				continue;
			}
			const size_t colon = l.find(L':');
			if (colon != std::wstring::npos && colon > 0)
			{
				const std::wstring key = Trim(l.substr(0, colon)), value = Trim(l.substr(colon + 1));
				if (StartsWith(key, L"Link", true))
				{
					if (!value.empty())
					{
						entry->links.push_back(value);
					}
				}
				else if (!value.empty())
				{
					entry->fields.emplace_back(key, value);
				}
				continue;
			}
			entry->fields.emplace_back(L"", l);
		}
		for (CreditSection& s : sections)
		{
			s.groups.erase(std::remove_if(s.groups.begin(), s.groups.end(), [](const CreditGroup& g) { return g.entries.empty(); }), s.groups.end());
		}
		sections.erase(std::remove_if(sections.begin(), sections.end(), [](const CreditSection& s) { return s.groups.empty(); }), sections.end());
	}

	// the name of a link for its button: the site
	std::wstring LinkName(const std::wstring& url)
	{
		std::wstring host = url;
		const size_t scheme = host.find(L"://");
		if (scheme != std::wstring::npos)
		{
			host = host.substr(scheme + 3);
		}
		if (StartsWith(host, L"www.", true))
		{
			host = host.substr(4);
		}
		host = host.substr(0, host.find(L'/'));
		CharLowerBuffW(&host[0], static_cast<DWORD>(host.size()));
		if (host == L"jkhub.org")
		{
			return L"JKHub";
		}
		if (host == L"community.moviebattles.org")
		{
			return L"Movie Battles II";
		}
		if (host == L"mrwonko.de")
		{
			return L"JK3Files archive";
		}
		return host;
	}

	// "MODELS / SKINS [Prequel Trilogy]" -> group "Models / Skins", name "Prequel Trilogy"
	void SectionLabel(const std::wstring& name, std::wstring& group, std::wstring& label)
	{
		const size_t open = name.rfind(L'[');
		if (name.size() > 2 && name.back() == L']' && open != std::wstring::npos)
		{
			group = L"Models / Skins";
			label = name.substr(open + 1, name.size() - open - 2);
			return;
		}
		if (StartsWith(name, L"Weapons (") && name.back() == L')')
		{
			group = L"Weapons";
			label = name.substr(9, name.size() - 10);
			const std::wstring hilts = L"Lightsaber Hilts/Melee Weapons";
			const size_t at = label.find(hilts);
			if (at != std::wstring::npos)
			{
				label.replace(at, hilts.size(), L"Hilts and melee");
			}
			return;
		}
		if (!_wcsicmp(name.c_str(), L"Maps") || !_wcsicmp(name.c_str(), L"Missions"))
		{
			group = L"Maps & missions";
			label = name;
			return;
		}
		group = L"Other";
		label = name;
		const std::wstring source = L"Movie Duels Source Code";
		const size_t at = label.find(source);
		if (at != std::wstring::npos)
		{
			label.replace(at, source.size(), L"Source code");
		}
	}

	float ScrollBarWidth();
	void OpenUrl(const std::wstring& url); // the links (below, with the actions)

	// ------------------------------------------------------------------------------------------
	// Art at window size
	// ------------------------------------------------------------------------------------------

	std::unique_ptr<Gdiplus::Bitmap> NewSurface(const int width, const int height)
	{
		return std::make_unique<Gdiplus::Bitmap>((std::max)(1, width), (std::max)(1, height), PixelFormat32bppPARGB);
	}

	void SetQuality(Gdiplus::Graphics& g)
	{
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		// plain alpha blending, as WPF does it: "high quality" blends every pixel with gamma correction, which takes about
		// seven times as long and makes the half transparent parts of the art too bright
		g.SetCompositingQuality(Gdiplus::CompositingQualityDefault);
		g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
	}

	// Draws a whole image stretched over dest, at an opacity, optionally as black only (its alpha as a mask).
	void DrawStretched(Gdiplus::Graphics& g, Gdiplus::Image* image, const RectF& dest, const float opacity = 1.0f,
		const bool black = false)
	{
		if (!image || opacity <= 0.0f)
		{
			return;
		}
		const float c = black ? 0.0f : 1.0f;
		Gdiplus::ColorMatrix cm = {
			c, 0, 0, 0, 0,
			0, c, 0, 0, 0,
			0, 0, c, 0, 0,
			0, 0, 0, opacity, 0,
			0, 0, 0, 0, 1 };
		Gdiplus::ImageAttributes attributes;
		attributes.SetColorMatrix(&cm);
		attributes.SetWrapMode(Gdiplus::WrapModeTileFlipXY); // no dark seams at the edges when scaling
		g.DrawImage(image, dest, 0.0f, 0.0f, static_cast<Gdiplus::REAL>(image->GetWidth()),
			static_cast<Gdiplus::REAL>(image->GetHeight()), Gdiplus::UnitPixel, &attributes);
	}

	// A 1920x1080 layer of the design at window size, cut to the part it covers (drawing it then costs less).
	Glow WindowLayer(const int resource)
	{
		Glow layer;
		const std::unique_ptr<Gdiplus::Bitmap> image = LoadImageResource(resource);
		if (!image)
		{
			return layer;
		}
		// the part that shows something: most layers are nearly empty, and scaling the empty rest costs as much
		const int iw = static_cast<int>(image->GetWidth()), ih = static_cast<int>(image->GetHeight());
		Gdiplus::Rect rect(0, 0, iw, ih);
		Gdiplus::BitmapData data = {};
		int x0 = iw, y0 = ih, x1 = -1, y1 = -1;
		if (image->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data) == Gdiplus::Ok)
		{
			for (int y = 0; data.Scan0 && y < ih; y++)
			{
				const BYTE* row = static_cast<const BYTE*>(data.Scan0) + static_cast<ptrdiff_t>(y) * data.Stride;
				for (int x = 0; x < iw; x++)
				{
					if (row[x * 4 + 3])
					{
						x0 = (std::min)(x0, x);
						x1 = (std::max)(x1, x);
						y0 = (std::min)(y0, y);
						y1 = y;
					}
				}
			}
			image->UnlockBits(&data);
		}
		if (x1 < x0)
		{
			return layer;
		}
		const float kx = static_cast<float>(g_launcher.width) / iw, ky = static_cast<float>(g_launcher.height) / ih;
		layer.x = (std::max)(0, static_cast<int>(std::floor(x0 * kx)) - 3);
		layer.y = (std::max)(0, static_cast<int>(std::floor(y0 * ky)) - 3);
		const int right = (std::min)(g_launcher.width, static_cast<int>(std::ceil((x1 + 1) * kx)) + 3);
		const int bottom = (std::min)(g_launcher.height, static_cast<int>(std::ceil((y1 + 1) * ky)) + 3);
		layer.bitmap = NewSurface(right - layer.x, bottom - layer.y);
		Gdiplus::Graphics g(layer.bitmap.get());
		SetQuality(g);
		g.Clear(Color(0, 0, 0, 0));
		DrawStretched(g, image.get(), RectF(static_cast<float>(-layer.x), static_cast<float>(-layer.y), static_cast<float>(g_launcher.width),
			static_cast<float>(g_launcher.height)));
		return layer;
	}

	// The icons at the sizes they are drawn at: 24 in the top bar (at the place in the pixel grid WPF puts them), and
	// 64 for the pop under the mouse and the 32 of ABOUT. The pictures themselves (512 px) are not kept.
	void BuildIcon(const int i, const int resource)
	{
		Launcher& l = g_launcher;
		const std::unique_ptr<Gdiplus::Bitmap> image = LoadImageResource(resource);
		const float s = l.scale;
		const auto scaled = [&](const float left, const float top, const float size, const float opacity)
			{
				const int side = static_cast<int>(std::ceil(size));
				std::unique_ptr<Gdiplus::Bitmap> copy = NewSurface(side, side);
				Gdiplus::Graphics g(copy.get());
				SetQuality(g);
				g.Clear(Color(0, 0, 0, 0));
				DrawStretched(g, image.get(), RectF(left, top, size, size), opacity);
				return copy;
			};
		Glow& small_icon = l.icon_small[i];
		small_icon.x = static_cast<int>(std::nearbyint((32.0f + 30.0f * i) * s) + std::nearbyint(3.0f * s));
		small_icon.y = static_cast<int>(std::nearbyint(15.0f * s));
		small_icon.bitmap = scaled(0.0f, 0.0f, std::nearbyint(24.0f * s), 0.85f);
		l.icon[i] = scaled(0.0f, 0.0f, std::nearbyint(64.0f * s), 1.0f);
	}

	// Builds the art at the window's size, once (the window's scale does not change while it is open).
	void BuildArt()
	{
		Launcher& l = g_launcher;
		const int w = l.width;
		const int h = l.height;
		const float s = l.scale;
		const RectF full(0.0f, 0.0f, static_cast<Gdiplus::REAL>(w), static_cast<Gdiplus::REAL>(h));

		// the layers side by side with the rest (each has its own bitmaps): the window opens sooner
		const struct { Glow* layer; int resource; } layers[] = { { &l.art, IDR_IMG_PLAY_BACKGROUND },
			{ &l.glow_single, IDR_IMG_SINGLEPLAYER_GLOW },{ &l.glow_multi, IDR_IMG_MULTIPLAYER_GLOW },{ &l.play_panel, IDR_IMG_PLAY_PANEL },
			{ &l.logo, IDR_IMG_LOGO_GLOW },{ &l.red_emblem, IDR_IMG_DOWNLOAD },{ &l.teal_emblem, IDR_IMG_DOWNLOAD_READY } };
		const int icons[5] = { IDR_ICON_MODDB, IDR_ICON_NEXUS, IDR_ICON_DISCORD, IDR_ICON_YOUTUBE, IDR_ICON_JKHUB };
		std::vector<std::thread> workers;
		for (int i = 0; i < 5; i++)
		{
			workers.emplace_back([i, &icons]() { BuildIcon(i, icons[i]); });
		}
		for (const auto& job : layers)
		{
			workers.emplace_back([job]() { *job.layer = WindowLayer(job.resource); });
		}

		// base: the black backing (the team's Background Panel is glass, 81% opaque: the backing in the same rounded
		// shape, just inside the gold outline, makes the window solid) and the background panel
		l.base = NewSurface(w, h);
		{
			Gdiplus::Graphics g(l.base.get());
			SetQuality(g);
			g.Clear(Color(0, 0, 0, 0));
			g.ScaleTransform(s, s);
			Gdiplus::GraphicsPath backing;
			const RectF r(2.3f, 4.6f, kUnitW - 2.3f - 1.2f, kUnitH - 4.6f - 4.0f);
			const float d = 34.5f * 2;
			backing.AddArc(r.X, r.Y, d, d, 180, 90);
			backing.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
			backing.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
			backing.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
			backing.CloseFigure();
			const Gdiplus::SolidBrush black(Color(255, 0, 0, 0));
			g.FillPath(&black, &backing);
			g.ResetTransform();
			const std::unique_ptr<Gdiplus::Bitmap> background = LoadImageResource(IDR_IMG_BACKGROUND_PANEL);
			DrawStretched(g, background.get(), full);
		}
		for (std::thread& worker : workers)
		{
			worker.join();
		}

		// the play panel's alpha over the bars: the fill is cut to the bars' own shape, without the emblem's circle
		l.bar_rect = Gdiplus::Rect(static_cast<int>(kBarLeft * s), static_cast<int>(kBarTop * s),
			static_cast<int>((kBarRightEnd - kBarLeft) * s) + 1, static_cast<int>(kBarHeight * s) + 1);
		l.bar_mask.assign(static_cast<size_t>(l.bar_rect.Width) * l.bar_rect.Height, 0);
		if (l.play_panel.bitmap)
		{
			Gdiplus::Bitmap* panel = l.play_panel.bitmap.get();
			Gdiplus::Rect rect(0, 0, static_cast<INT>(panel->GetWidth()), static_cast<INT>(panel->GetHeight()));
			Gdiplus::BitmapData data = {};
			if (panel->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data) == Gdiplus::Ok)
			{
				for (int y = 0; data.Scan0 && y < l.bar_rect.Height; y++)
				{
					const int py = l.bar_rect.Y + y - l.play_panel.y;
					for (int x = 0; x < l.bar_rect.Width; x++)
					{
						const int px = l.bar_rect.X + x - l.play_panel.x;
						if (px >= 0 && py >= 0 && px < rect.Width && py < rect.Height)
						{
							l.bar_mask[static_cast<size_t>(y) * l.bar_rect.Width + x] =
								static_cast<const BYTE*>(data.Scan0)[static_cast<ptrdiff_t>(py) * data.Stride + static_cast<long long>(px) * 4 + 3];
						}
					}
				}
				panel->UnlockBits(&data);
			}
		}
	}

	void FreeArt()
	{
		Launcher& l = g_launcher;
		l.base.reset();
		for (Glow* layer : { &l.art, &l.glow_single, &l.glow_multi, &l.play_panel, &l.logo, &l.red_emblem, &l.teal_emblem, &l.wide_card,
			&l.small_card, &l.sheet_look })
		{
			layer->bitmap.reset();
		}
		for (int i = 0; i < 5; i++)
		{
			l.icon[i].reset();
			l.icon_big[i].bitmap.reset();
			l.icon_small[i].bitmap.reset();
		}
		for (auto& button : l.window_buttons)
		{
			for (Glow& look : button)
			{
				look.bitmap.reset();
			}
		}
		l.scaled.clear();
		l.news_cards.clear();
		l.article_pictures.clear();
		l.pictures.clear();
		mdtext::Stop();
	}

	// ------------------------------------------------------------------------------------------
	// Fonts and text: Albertus (the design's label font, in the exe) and Segoe UI, through DirectWrite (md_text.h)
	// ------------------------------------------------------------------------------------------

	void LoadFonts()
	{
		const void* bytes = nullptr;
		DWORD size = 0;
		GetResourceBytes(IDR_FONT_LABEL, &bytes, &size); // the exe's resource stays while it runs
		mdtext::Start(bytes, size);
	}

	mdtext::Face FaceOf(const FontId font)
	{
		return static_cast<mdtext::Face>(font); // the same order
	}

	// v in pixels; without the last digits, so that half a pixel stays exactly half a pixel
	float Whole(const float v)
	{
		return std::nearbyint(v * g_launcher.scale * 256.0f) / 256.0f;
	}

	// a length or place on whole pixels, in units, rounded as WPF's layout does it (halves to the even pixel)
	float R(const float v)
	{
		return std::nearbyint(Whole(v)) / g_launcher.scale;
	}

	int Px(const float v)
	{
		return static_cast<int>(std::nearbyint(Whole(v)));
	}

	// the height of a line of a font, in units
	float LineSpacing(const FontId font, const float size)
	{
		return size * mdtext::g_state.faces[font].line;
	}

	// the height of a text of one line (WPF's TextBlock)
	float LineHeight(const FontId font, const float size)
	{
		return R(LineSpacing(font, size));
	}

	float TextWidth(const FontId font, const float size, const std::wstring_view text, const bool italic = false)
	{
		return mdtext::Width(text, FaceOf(font), size * g_launcher.scale, italic) / g_launcher.scale;
	}

	TextRun Run(const std::wstring& text, const FontId font, const float size, const Color color)
	{
		TextRun r;
		r.text = text;
		r.font = font;
		r.size = size;
		r.color = color;
		return r;
	}

	// Lays the runs out in lines of at most width (words that don't fit go to the next line; "\n" starts one).
	// line_height 0: the first run's font's own.
	void LayoutText(TextBox& box, const float width, const float line_height = 0.0f, const bool centre = false)
	{
		box.words.clear();
		box.width = 0.0f;
		const float natural = box.runs.empty() ? 16.0f : LineSpacing(box.runs[0].font, box.runs[0].size);
		box.line_height = (std::max)(line_height, natural);
		float x = 0.0f, y = 0.0f;
		size_t line_start = 0;
		const auto end_line = [&]()
			{
				// the spaces at the end of the line go
				while (box.words.size() > line_start)
				{
					Placed& last = box.words.back();
					const size_t length = last.text.size();
					while (!last.text.empty() && last.text.back() == L' ')
					{
						last.text.pop_back();
					}
					if (!last.text.empty())
					{
						if (last.text.size() != length)
						{
							const TextRun& r = box.runs[last.run];
							last.w = TextWidth(r.font, r.size, last.text, r.italic);
						}
						break;
					}
					box.words.pop_back();
				}
				if (box.words.size() > line_start)
				{
					const float right = box.words.back().x + box.words.back().w;
					if (centre)
					{
						for (size_t i = line_start; i < box.words.size(); i++)
						{
							box.words[i].x += (width - right) / 2.0f;
						}
					}
					box.width = (std::max)(box.width, right);
				}
				line_start = box.words.size();
				x = 0.0f;
				y += box.line_height;
			};
		for (size_t r = 0; r < box.runs.size(); r++)
		{
			const TextRun& run = box.runs[r];
			const std::wstring& text = run.text;
			const std::vector<float> places = mdtext::Places(text, FaceOf(run.font), run.size * g_launcher.scale, run.italic);
			const auto length = [&](const size_t from, const size_t to) { return (places[to] - places[from]) / g_launcher.scale; };
			bool open = false; // the line has a piece of this run: it began at letter first
			size_t first = 0, i = 0;
			while (i < text.size())
			{
				if (text[i] == L'\n')
				{
					end_line();
					open = false;
					i++;
					continue;
				}
				// a word and the spaces after it
				size_t bare = i;
				while (bare < text.size() && text[bare] != L' ' && text[bare] != L'\n')
				{
					bare++;
				}
				size_t next = bare;
				while (next < text.size() && text[next] == L' ')
				{
					next++;
				}
				if (bare > i && x > 0.0f && x + length(i, bare) > width + 0.01f)
				{
					end_line();
					open = false;
				}
				if (open)
				{
					box.words.back().text.append(text, i, next - i);
				}
				else if (x > 0.0f || bare > i) // no spaces at the start of a line
				{
					box.words.push_back({ x, y, 0.0f, r, text.substr(i, next - i) });
					open = true;
					first = i;
				}
				if (open)
				{
					Placed& piece = box.words.back();
					piece.w = length(first, next);
					x = piece.x + piece.w;
				}
				i = next;
			}
		}
		end_line();
		box.exact = box.runs.empty() ? 0.0f : y;
		box.height = R(box.exact);
	}

	TextBox MakeText(const std::wstring& text, const FontId font, const float size, const Color color, const float width,
		const float line_height = 0.0f, const bool centre = false)
	{
		TextBox box;
		box.runs.push_back(Run(text, font, size, color));
		LayoutText(box, width, line_height, centre);
		return box;
	}

	// at most lines lines: the last one ends in "..."
	void CutText(TextBox& box, const int lines, const float width)
	{
		const float bottom = lines * box.line_height;
		if (box.height <= R(bottom) + 0.01f)
		{
			return;
		}
		box.words.erase(std::remove_if(box.words.begin(), box.words.end(), [&](const Placed& p) { return p.y >= bottom - 1.0f; }), box.words.end());
		box.height = R(bottom);
		if (!box.words.empty())
		{
			Placed& p = box.words.back();
			const TextRun& r = box.runs[p.run];
			while (!p.text.empty() && p.x + TextWidth(r.font, r.size, p.text + L'\x2026', r.italic) > width)
			{
				p.text.pop_back();
			}
			p.text += L'\x2026';
		}
	}

	// ------------------------------------------------------------------------------------------
	// Drawing (in units: the window's scale is applied here). Boxes, glows, texts and pictures go straight into the
	// window's pixels; GDI+ only draws the few lines and rings. The page being drawn can be moved (g_dy) and clipped
	// (g_clip): the mouse regions follow.
	// ------------------------------------------------------------------------------------------

	float g_dy = 0.0f;
	RectF g_clip(0.0f, 0.0f, kUnitW, kUnitH);
	float g_alpha = 1.0f; // the page's opacity

	// what is drawn into: the window, or a picture that is kept (premultiplied BGRA)
	struct Canvas
	{
		BYTE* bits = nullptr;
		int w = 0, h = 0;
		int x = 0, y = 0; // its place in the window
		Gdiplus::Graphics* g = nullptr;
	};
	Canvas g_canvas;

	struct Pixels
	{
		int x0, y0, x1, y1;
		bool Empty() const { return x1 <= x0 || y1 <= y0; }
	};

	// the pixels of an area that are drawn: inside the canvas and the page's clip
	Pixels Visible(const int x, const int y, const int w, const int h)
	{
		return { (std::max)({ x, g_canvas.x, Px(g_clip.X) }), (std::max)({ y, g_canvas.y, Px(g_clip.Y) }),
			(std::min)({ x + w, g_canvas.x + g_canvas.w, Px(g_clip.X + g_clip.Width) }),
			(std::min)({ y + h, g_canvas.y + g_canvas.h, Px(g_clip.Y + g_clip.Height) }) };
	}

	BYTE* PixelAt(const int x, const int y)
	{
		return g_canvas.bits + (static_cast<ptrdiff_t>(y - g_canvas.y) * g_canvas.w + (x - g_canvas.x)) * 4;
	}

	Color Alpha(const Color& c, const float a)
	{
		return Color(static_cast<BYTE>((std::max)(0.0f, (std::min)(1.0f, a)) * c.GetA() + 0.5f), c.GetR(), c.GetG(), c.GetB());
	}

	Color Mix(const Color& a, const Color& b, const float k)
	{
		return Color(static_cast<BYTE>(a.GetA() + (b.GetA() - a.GetA()) * k), static_cast<BYTE>(a.GetR() + (b.GetR() - a.GetR()) * k),
			static_cast<BYTE>(a.GetG() + (b.GetG() - a.GetG()) * k), static_cast<BYTE>(a.GetB() + (b.GetB() - a.GetB()) * k));
	}

	int Div255(const int v)
	{
		return (v + 128 + ((v + 128) >> 8)) >> 8;
	}

	// one pixel of a colour at an opacity (0..255) over what is there
	void Put(BYTE* d, const Color& c, const int a)
	{
		if (a <= 0)
		{
			return;
		}
		const int left = 255 - a;
		d[0] = static_cast<BYTE>(Div255(c.GetB() * a + d[0] * left));
		d[1] = static_cast<BYTE>(Div255(c.GetG() * a + d[1] * left));
		d[2] = static_cast<BYTE>(Div255(c.GetR() * a + d[2] * left));
		d[3] = static_cast<BYTE>(Div255(255 * a + d[3] * left));
	}

	// a row of one colour, four pixels at a time
	void PutRow(BYTE* d, int n, const Color& c, const int a)
	{
		if (a <= 0)
		{
			return;
		}
		const __m128i zero = _mm_setzero_si128(), left = _mm_set1_epi16(static_cast<short>(255 - a));
		const __m128i add = _mm_set_epi16(static_cast<short>(255 * a + 128), static_cast<short>(c.GetR() * a + 128), static_cast<short>(c.GetG() * a + 128),
			static_cast<short>(c.GetB() * a + 128), static_cast<short>(255 * a + 128), static_cast<short>(c.GetR() * a + 128),
			static_cast<short>(c.GetG() * a + 128), static_cast<short>(c.GetB() * a + 128));
		const auto half = [&](const __m128i v)
			{
				const __m128i t = _mm_add_epi16(_mm_mullo_epi16(v, left), add);
				return _mm_srli_epi16(_mm_add_epi16(t, _mm_srli_epi16(t, 8)), 8);
			};
		for (; n >= 4; n -= 4, d += 16)
		{
			const __m128i v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d));
			_mm_storeu_si128(reinterpret_cast<__m128i*>(d), _mm_packus_epi16(half(_mm_unpacklo_epi8(v, zero)), half(_mm_unpackhi_epi8(v, zero))));
		}
		for (; n > 0; n--, d += 4)
		{
			Put(d, c, a);
		}
	}

	// a row of a picture (premultiplied) at an opacity (0..256)
	void PutPixels(BYTE* d, const BYTE* s, int n, const int opacity)
	{
		const __m128i zero = _mm_setzero_si128(), full = _mm_set1_epi16(255), half = _mm_set1_epi16(128);
		const __m128i op = _mm_set1_epi16(static_cast<short>(opacity)), alphas = _mm_set1_epi32(static_cast<int>(0xFF000000));
		const auto blend = [&](__m128i sv, const __m128i dv)
			{
				if (opacity < 256)
				{
					sv = _mm_srli_epi16(_mm_mullo_epi16(sv, op), 8);
				}
				const __m128i a = _mm_shufflehi_epi16(_mm_shufflelo_epi16(sv, 0xFF), 0xFF);
				const __m128i t = _mm_add_epi16(_mm_mullo_epi16(dv, _mm_sub_epi16(full, a)), half);
				return _mm_add_epi16(sv, _mm_srli_epi16(_mm_add_epi16(t, _mm_srli_epi16(t, 8)), 8));
			};
		for (; n >= 4; n -= 4, d += 16, s += 16)
		{
			const __m128i sv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(s));
			if (_mm_movemask_epi8(_mm_cmpeq_epi8(sv, zero)) == 0xFFFF)
			{
				continue; // nothing there
			}
			if (opacity >= 256 && _mm_movemask_epi8(_mm_cmpeq_epi8(_mm_and_si128(sv, alphas), alphas)) == 0xFFFF)
			{
				_mm_storeu_si128(reinterpret_cast<__m128i*>(d), sv); // solid
				continue;
			}
			const __m128i dv = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d));
			_mm_storeu_si128(reinterpret_cast<__m128i*>(d), _mm_packus_epi16(blend(_mm_unpacklo_epi8(sv, zero), _mm_unpacklo_epi8(dv, zero)),
				blend(_mm_unpackhi_epi8(sv, zero), _mm_unpackhi_epi8(dv, zero))));
		}
		for (; n > 0; n--, d += 4, s += 4)
		{
			const int a = s[3] * opacity >> 8;
			for (int i = 0; i < 4; i++)
			{
				d[i] = static_cast<BYTE>((std::min)(255, (s[i] * opacity >> 8) + Div255(d[i] * (255 - a))));
			}
		}
	}

	// a picture 1:1 at a pixel position, at an opacity; round: cut to a rounded box of that corner radius (pixels)
	void Blit(Gdiplus::Bitmap* image, const int x, const int y, const float opacity = 1.0f)
	{
		const int op = static_cast<int>(opacity * 256.0f + 0.5f);
		if (!image || op <= 0)
		{
			return;
		}
		const int w = static_cast<int>(image->GetWidth()), h = static_cast<int>(image->GetHeight());
		const Pixels p = Visible(x, y, w, h);
		if (p.Empty())
		{
			return;
		}
		Gdiplus::Rect rect(0, 0, w, h);
		Gdiplus::BitmapData data = {};
		if (image->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &data) != Gdiplus::Ok)
		{
			return;
		}
		for (int row = p.y0; data.Scan0 && row < p.y1; row++)
		{
			PutPixels(PixelAt(p.x0, row), static_cast<const BYTE*>(data.Scan0) + static_cast<ptrdiff_t>(row - y) * data.Stride + (p.x0 - x) * 4,
				p.x1 - p.x0, (std::min)(256, op));
		}
		image->UnlockBits(&data);
	}

	void BlitLayer(const Glow& layer, const float opacity = 1.0f)
	{
		Blit(layer.bitmap.get(), layer.x, layer.y, opacity);
	}

	RectF Moved(const RectF& r)
	{
		return RectF(r.X, r.Y + g_dy, r.Width, r.Height);
	}

	bool Contains(const RectF& r, const PointF& p)
	{
		return p.X >= r.X && p.Y >= r.Y && p.X < r.X + r.Width && p.Y < r.Y + r.Height;
	}

	// whether anything between two heights of the page shows
	bool InView(const float y, const float h)
	{
		return y + g_dy < g_clip.Y + g_clip.Height && y + h + g_dy > g_clip.Y;
	}

	// GDI+ on the canvas, cut to the page's clip (for lines and rings); its scale is the units'
	Gdiplus::Graphics& G()
	{
		g_canvas.g->SetClip(g_clip);
		return *g_canvas.g;
	}

	// A region under the mouse (in the page's coordinates); returns whether the mouse is on it.
	bool Hot(const RectF& r, const std::wstring& key, std::function<void()> click = nullptr, const std::wstring& tip = L"",
		const bool hover_sound = true)
	{
		RectF box = Moved(r);
		RectF clipped;
		if (!RectF::Intersect(clipped, box, g_clip))
		{
			return false;
		}
		g_launcher.hot.push_back({ clipped, key, std::move(click), tip, hover_sound });
		return g_launcher.hover == key;
	}

	bool IsDown(const std::wstring& key)
	{
		return g_launcher.pressed == key && g_launcher.hover == key;
	}

	// ---- boxes ----

	// how much of a pixel a rounded box covers (0..1): x, y the pixel's middle from the box's middle
	float Covered(const float x, const float y, const float half_w, const float half_h, const float radius)
	{
		const float dx = std::fabs(x) - (half_w - radius), dy = std::fabs(y) - (half_h - radius);
		const float out = dx > 0.0f && dy > 0.0f ? std::sqrt(dx * dx + dy * dy) : (std::max)(dx, dy);
		return (std::max)(0.0f, (std::min)(1.0f, 0.5f - (out - radius)));
	}

	// a rounded box in pixels, from the colour top to the colour bottom; edge > 0: only its edge, that wide, inside it
	void RoundBox(const RectF& box, float radius, const Color& top, const Color& bottom, const float edge = 0.0f)
	{
		if (box.Width <= 0.0f || box.Height <= 0.0f || (top.GetA() == 0 && bottom.GetA() == 0) || g_alpha <= 0.0f)
		{
			return;
		}
		const float hw = box.Width / 2.0f, hh = box.Height / 2.0f, cx = box.X + hw, cy = box.Y + hh;
		radius = (std::min)(radius, (std::min)(hw, hh));
		const float inner = (std::max)(0.0f, radius - edge);
		const int x0 = static_cast<int>(std::floor(box.X)), y0 = static_cast<int>(std::floor(box.Y));
		const int x1 = static_cast<int>(std::ceil(box.X + box.Width)), y1 = static_cast<int>(std::ceil(box.Y + box.Height));
		const Pixels p = Visible(x0, y0, x1 - x0, y1 - y0);
		if (p.Empty())
		{
			return;
		}
		const int corner = static_cast<int>(std::ceil((std::max)(radius, edge))) + 1;
		const int left = (std::min)(x0 + corner, x1), right = (std::max)(left, x1 - corner);
		const bool gradient = top.GetValue() != bottom.GetValue();
		for (int y = p.y0; y < p.y1; y++)
		{
			const float fy = y + 0.5f - cy;
			const Color c = gradient ? Mix(top, bottom, (std::max)(0.0f, (std::min)(1.0f, (y + 0.5f - box.Y) / box.Height))) : top;
			const float a = c.GetA() * g_alpha;
			const auto cover = [&](const float fx)
				{
					float v = Covered(fx, fy, hw, hh, radius);
					if (edge > 0.0f && v > 0.0f)
					{
						v -= Covered(fx, fy, hw - edge, hh - edge, inner);
					}
					return static_cast<int>(v * a + 0.5f);
				};
			for (int x = p.x0; x < (std::min)(left, p.x1); x++)
			{
				Put(PixelAt(x, y), c, cover(x + 0.5f - cx));
			}
			const int m0 = (std::max)(left, p.x0), m1 = (std::min)(right, p.x1);
			if (m1 > m0)
			{
				PutRow(PixelAt(m0, y), m1 - m0, c, cover(0.0f));
			}
			for (int x = (std::max)(right, p.x0); x < p.x1; x++)
			{
				Put(PixelAt(x, y), c, cover(x + 0.5f - cx));
			}
		}
	}

	// a box's pixels: its edges on whole pixels, as WPF's layout rounds them
	RectF BoxPixels(const RectF& r)
	{
		const int x0 = Px(r.X), y0 = Px(r.Y + g_dy);
		return RectF(static_cast<float>(x0), static_cast<float>(y0), static_cast<float>((std::max)(1, Px(r.X + r.Width) - x0)),
			static_cast<float>((std::max)(1, Px(r.Y + r.Height + g_dy) - y0)));
	}

	// the thickness of an edge line of one unit (whole pixels)
	float Edge(const float width = 1.0f)
	{
		return (std::max)(1.0f, std::nearbyint(width * g_launcher.scale)) / g_launcher.scale;
	}

	void FillRoundGradient(const RectF& r, const float radius, const Color& top, const Color& bottom)
	{
		RoundBox(BoxPixels(r), radius * g_launcher.scale, top, bottom);
	}

	void FillRound(const RectF& r, const float radius, const Color& c)
	{
		RoundBox(BoxPixels(r), radius * g_launcher.scale, c, c);
	}

	void FillRect(const RectF& r, const Color& c)
	{
		RoundBox(BoxPixels(r), 0.0f, c, c);
	}

	// a WPF Border: the filling inside its edge, the edge's middle line on the corner radius
	void DrawBox(const RectF& r, const float radius, const Color& top, const Color& bottom, const Color& edge_colour, const float width = 1.0f)
	{
		const RectF box = BoxPixels(r);
		const float edge = Edge(width) * g_launcher.scale;
		const float corner = (std::min)(radius * g_launcher.scale, (std::min)(box.Width, box.Height) / 2.0f - edge / 2.0f);
		RoundBox(RectF(box.X + edge, box.Y + edge, box.Width - edge * 2.0f, box.Height - edge * 2.0f), (std::max)(0.0f, corner - edge / 2.0f), top, bottom);
		RoundBox(box, corner + edge / 2.0f, edge_colour, edge_colour, edge);
	}

	void DrawBox(const RectF& r, const float radius, const Color& fill, const Color& edge_colour, const float width = 1.0f)
	{
		DrawBox(r, radius, fill, fill, edge_colour, width);
	}

	void HLine(const float x, const float y, const float w, const Color& c = kLine)
	{
		FillRect(RectF(x, y, w, Edge()), c);
	}

	// ---- glows and shadows (WPF's DropShadowEffect: a gaussian of about a third of its blur radius) ----

	constexpr float kBlurSigma = 1.0f / 3.0f;

	// the effect takes its colour as linear light: the gold #FFAA28 glows orange (#FF6705)
	Color Linear(const Color& c)
	{
		const auto one = [](const BYTE v)
		{
			const float f = v / 255.0f;
			return static_cast<BYTE>((f <= 0.04045f ? f / 12.92f : std::pow((f + 0.055f) / 1.055f, 2.4f)) * 255.0f + 0.5f);
		};
		return Color(c.GetA(), one(c.GetR()), one(c.GetG()), one(c.GetB()));
	}

	// blurs coverage along both ways; shift: how far it moves right and down (parts of a pixel too)
	void Blur(std::vector<float>& a, const int w, const int h, const float sigma, const float shift)
	{
		const int reach = static_cast<int>(std::ceil(sigma * 3.0f + shift));
		std::vector<float> kernel(static_cast<size_t>(reach) * 2 + 1), line(static_cast<size_t>((std::max)(w, h)) + reach * 2);
		float sum = 0.0f;
		for (int i = -reach; i <= reach; i++)
		{
			const float d = i + shift;
			sum += kernel[static_cast<size_t>(i) + reach] = std::exp(-d * d / (2.0f * sigma * sigma));
		}
		for (float& k : kernel)
		{
			k /= sum;
		}
		const auto pass = [&](const int count, const int length, const size_t next, const size_t step)
			{
				for (int l = 0; l < count; l++)
				{
					float* row = a.data() + l * next;
					std::fill(line.begin(), line.end(), 0.0f);
					bool any = false;
					for (int i = 0; i < length; i++)
					{
						line[static_cast<size_t>(i) + reach] = row[i * step];
						any = any || row[i * step] > 0.0f;
					}
					if (!any)
					{
						continue;
					}
					for (int i = 0; i < length; i++)
					{
						float v = 0.0f;
						for (int k = 0; k <= reach * 2; k++)
						{
							v += line[static_cast<size_t>(i) + k] * kernel[k];
						}
						row[i * step] = v;
					}
				}
			};
		pass(h, w, static_cast<size_t>(w), 1);
		pass(w, h, 1, static_cast<size_t>(w));
	}

	// a mask in a colour, its start at a pixel position
	void PutMask(const mdtext::Mask& m, const int x, const int y, const Color& c, const float opacity)
	{
		const Pixels p = Visible(x + m.x, y + m.y, m.w, m.h);
		const int alpha = static_cast<int>(c.GetA() * opacity + 0.5f);
		if (p.Empty() || alpha <= 0)
		{
			return;
		}
		for (int row = p.y0; row < p.y1; row++)
		{
			const BYTE* from = m.a.data() + static_cast<size_t>(row - y - m.y) * m.w + (p.x0 - x - m.x);
			BYTE* to = PixelAt(p.x0, row);
			for (int i = p.x0; i < p.x1; i++, from++, to += 4)
			{
				if (*from)
				{
					Put(to, c, Div255(*from * alpha));
				}
			}
		}
	}

	// a blurred rounded box (kept: its corners; the middle repeats), dy units further down
	void BlurredBox(const RectF& r, const float radius, const Color& c, const float blur, const float dy = 0.0f)
	{
		const RectF box = BoxPixels(r);
		const float s = g_launcher.scale, sigma = blur * s * kBlurSigma;
		const int margin = static_cast<int>(std::ceil(sigma * 3.0f));
		const float rad = (std::min)(radius * s, (std::min)(box.Width, box.Height) / 2.0f);
		// a box at least this large has a middle that looks the same all along
		const int least = 2 * (margin + static_cast<int>(std::ceil(rad))) + 2;
		const int w = static_cast<int>(box.Width), h = static_cast<int>(box.Height);
		const int tw = (std::min)(w, least), th = (std::min)(h, least);
		mdtext::Mask& tile = g_launcher.soft_boxes[{ tw, th, static_cast<int>(rad * 8.0f), static_cast<int>(sigma * 8.0f) }];
		if (tile.a.empty())
		{
			tile.w = tw + margin * 2;
			tile.h = th + margin * 2;
			std::vector<float> a(static_cast<size_t>(tile.w) * tile.h);
			for (int y = 0; y < th; y++)
			{
				for (int x = 0; x < tw; x++)
				{
					a[static_cast<size_t>(y + margin) * tile.w + x + margin] = Covered(x + 0.5f - tw / 2.0f, y + 0.5f - th / 2.0f, tw / 2.0f, th / 2.0f, rad);
				}
			}
			Blur(a, tile.w, tile.h, sigma, 0.0f);
			tile.a.resize(a.size());
			for (size_t i = 0; i < a.size(); i++)
			{
				tile.a[i] = static_cast<BYTE>(a[i] * 255.0f + 0.5f);
			}
		}
		const int x0 = static_cast<int>(box.X) - margin, y0 = static_cast<int>(box.Y) - margin + Px(dy);
		const int full_w = w + margin * 2, full_h = h + margin * 2;
		const Pixels p = Visible(x0, y0, full_w, full_h);
		const int alpha = static_cast<int>(c.GetA() * g_alpha + 0.5f);
		if (p.Empty() || alpha <= 0)
		{
			return;
		}
		const int mid_x = tile.w / 2, mid_y = tile.h / 2;
		for (int y = p.y0; y < p.y1; y++)
		{
			const int from_y = y - y0;
			const int ty = from_y < mid_y ? from_y : (std::max)(mid_y, tile.h - (full_h - from_y));
			const BYTE* from = tile.a.data() + static_cast<size_t>(ty) * tile.w;
			const int m0 = (std::max)(p.x0, x0 + mid_x), m1 = (std::min)(p.x1, x0 + full_w - (tile.w - mid_x));
			for (int x = p.x0; x < (std::min)(p.x1, x0 + mid_x); x++)
			{
				Put(PixelAt(x, y), c, Div255(from[x - x0] * alpha));
			}
			if (m1 > m0)
			{
				PutRow(PixelAt(m0, y), m1 - m0, c, Div255(from[mid_x] * alpha));
			}
			for (int x = (std::max)(p.x0, x0 + full_w - (tile.w - mid_x)); x < p.x1; x++)
			{
				Put(PixelAt(x, y), c, Div255(from[tile.w - (x0 + full_w - x)] * alpha));
			}
		}
	}

	// a soft glow or shadow behind a rounded box
	void SoftBox(const RectF& r, const float radius, const Color& c, const float blur, const float dy = 0.0f)
	{
		BlurredBox(r, radius, Linear(c), blur, dy);
	}

	// draws into a picture of its own that is kept, covering an area of the window (in units)
	void DrawKept(Glow& kept, const RectF& area, const std::function<void()>& draw)
	{
		const float s = g_launcher.scale;
		kept.x = static_cast<int>(std::floor(area.X * s));
		kept.y = static_cast<int>(std::floor(area.Y * s));
		const int w = static_cast<int>(std::ceil((area.X + area.Width) * s)) - kept.x, h = static_cast<int>(std::ceil((area.Y + area.Height) * s)) - kept.y;
		kept.bitmap = NewSurface(w, h);
		std::vector<BYTE> bits(static_cast<size_t>(w) * h * 4);
		{
			const Canvas canvas = g_canvas;
			const RectF clip = g_clip;
			const float alpha = g_alpha, dy = g_dy;
			Gdiplus::Bitmap over(w, h, w * 4, PixelFormat32bppPARGB, bits.data());
			Gdiplus::Graphics g(&over);
			SetQuality(g);
			g.TranslateTransform(static_cast<Gdiplus::REAL>(-kept.x), static_cast<Gdiplus::REAL>(-kept.y));
			g.ScaleTransform(s, s);
			g_canvas = { bits.data(), w, h, kept.x, kept.y, &g };
			g_clip = area;
			g_clip.Inflate(1.0f, 1.0f);
			g_alpha = 1.0f;
			g_dy = 0.0f;
			draw();
			g.Flush(Gdiplus::FlushIntentionSync);
			g_canvas = canvas;
			g_clip = clip;
			g_alpha = alpha;
			g_dy = dy;
		}
		Gdiplus::Rect rect(0, 0, w, h);
		Gdiplus::BitmapData data = {};
		if (kept.bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &data) == Gdiplus::Ok)
		{
			for (int y = 0; data.Scan0 && y < h; y++)
			{
				memcpy(static_cast<BYTE*>(data.Scan0) + static_cast<ptrdiff_t>(y) * data.Stride, bits.data() + static_cast<size_t>(y) * w * 4, static_cast<size_t>(w) * 4);
			}
			kept.bitmap->UnlockBits(&data);
		}
	}

	// a page's card: dark glass, a thin edge and a shadow (drawn once, then copied)
	void DrawCardBack(const RectF& r)
	{
		Glow& card = r.Width > 800.0f ? g_launcher.wide_card : g_launcher.small_card;
		if (!card.bitmap)
		{
			RectF area(r.X - 30.0f, r.Y - 20.0f, r.Width + 60.0f, r.Height + 60.0f);
			RectF::Intersect(area, area, RectF(0.0f, 0.0f, kUnitW, kUnitH));
			DrawKept(card, area, [&]()
				{
					SoftBox(r, 24.0f, Color(115, 0, 0, 0), 30.0f, 10.0f);
					DrawBox(r, 24.0f, kCardBrush, kLine);
				});
		}
		Blit(card.bitmap.get(), card.x, card.y + Px(g_dy), g_alpha);
	}

	// ---- text ----

	// a text whose baseline starts at a pixel position (x may lie between two pixels)
	void PutText(const std::wstring_view text, const FontId font, const float size, const bool italic, const Color& c, const float x,
		const int baseline, const float opacity)
	{
		if (text.empty())
		{
			return;
		}
		const float left = std::floor(x + 0.0625f);
		mdtext::Line& line = mdtext::GetLine(text, FaceOf(font), size * g_launcher.scale, italic);
		PutMask(mdtext::GetMask(line, (std::max)(0.0f, x - left)), static_cast<int>(left), baseline, c, opacity);
	}

	// the pixel row of the baseline of a text whose top is at y (units)
	int BaselineOf(const float y, const FontId font, const float size, const float line = 0.0f)
	{
		return static_cast<int>(std::floor((y + g_dy + line + size * mdtext::g_state.faces[font].baseline) * g_launcher.scale + 0.502f));
	}

	// the text, cut with "..." when it is wider than width
	std::wstring Fitting(const std::wstring& text, const FontId font, const float size, const float width)
	{
		if (TextWidth(font, size, text) <= width + 0.5f)
		{
			return text;
		}
		size_t lo = 0, hi = text.size();
		while (lo < hi)
		{
			const size_t mid = (lo + hi + 1) / 2;
			if (TextWidth(font, size, text.substr(0, mid) + L'\x2026') <= width)
			{
				lo = mid;
			}
			else
			{
				hi = mid - 1;
			}
		}
		return text.substr(0, lo) + L'\x2026';
	}

	// one line of text with its top left at x, y
	void DrawAt(const std::wstring& text, const FontId font, const float size, const Color& c, const float x, const float y,
		const float width = 10000.0f)
	{
		if (!InView(y, LineSpacing(font, size) + 2.0f))
		{
			return;
		}
		PutText(Fitting(text, font, size, width), font, size, false, c, static_cast<float>(Px(x)), BaselineOf(y, font, size), g_alpha);
	}

	// one line of text in the middle of r's height, cut with "..." when it doesn't fit; align 0 left, 1 centre, 2 right
	void DrawLine(const std::wstring& text, const FontId font, const float size, const Color& c, const RectF& r, const int align = 0)
	{
		const float y = r.Y + R((r.Height - LineHeight(font, size)) / 2.0f);
		if (!InView(y, r.Height))
		{
			return;
		}
		const std::wstring shown = Fitting(text, font, size, r.Width);
		const float left = align == 0 ? 0.0f : R((r.Width - R(TextWidth(font, size, shown))) / (align == 1 ? 2.0f : 1.0f));
		PutText(shown, font, size, false, c, static_cast<float>(Px(r.X + left)), BaselineOf(y, font, size), g_alpha);
	}

	// A laid out text at x, y; its links are mouse regions (key: prefix + number).
	void DrawText(const TextBox& box, const float x, const float y, const std::wstring& key = L"")
	{
		for (size_t i = 0; i < box.words.size(); i++)
		{
			const Placed& p = box.words[i];
			if (!InView(y + p.y, box.line_height + 2.0f))
			{
				continue;
			}
			const TextRun& r = box.runs[p.run];
			// every run of a line stands on the first run's baseline
			const int baseline = BaselineOf(y, box.runs[0].font, box.runs[0].size, p.y);
			const RectF area(x + p.x, y + p.y, p.w, LineSpacing(r.font, r.size));
			if (r.back.GetA())
			{
				FillRect(area, r.back);
			}
			Color c = r.color;
			if (!r.link.empty())
			{
				const std::wstring url = r.link;
				if (Hot(area, key + L"link" + std::to_wstring(i), [url]() { OpenUrl(url); }, url, false))
				{
					c = kWhiteText;
				}
				// WPF underlines a link
				FillRect(RectF(x + p.x, (baseline + g_launcher.scale) / g_launcher.scale - g_dy, p.w, Edge()), c);
			}
			PutText(p.text, r.font, r.size, r.italic, c, Px(x) + p.x * g_launcher.scale, baseline, g_alpha);
		}
	}

	// a text's blurred shape (kept), shift pixels further right and down
	const mdtext::Mask& SoftText(const std::wstring& text, const FontId font, const float size, const float sigma, const float shift)
	{
		const std::wstring key = std::to_wstring(font) + L"|" + std::to_wstring(size) + L"|" + std::to_wstring(sigma) + L"|" + text;
		mdtext::Mask& soft = g_launcher.soft_texts[key];
		if (soft.a.empty())
		{
			const mdtext::Mask& m = mdtext::GetMask(mdtext::GetLine(text, FaceOf(font), size * g_launcher.scale, false), 0.0f);
			const int margin = static_cast<int>(std::ceil(sigma * 3.0f + shift));
			soft.x = m.x - margin;
			soft.y = m.y - margin;
			soft.w = m.w + margin * 2;
			soft.h = m.h + margin * 2;
			std::vector<float> a(static_cast<size_t>(soft.w) * soft.h);
			for (int y = 0; y < m.h; y++)
			{
				for (int x = 0; x < m.w; x++)
				{
					a[static_cast<size_t>(y + margin) * soft.w + x + margin] = m.a[static_cast<size_t>(y) * m.w + x] / 255.0f;
				}
			}
			Blur(a, soft.w, soft.h, sigma, shift);
			soft.a.resize(a.size());
			for (size_t i = 0; i < a.size(); i++)
			{
				soft.a[i] = static_cast<BYTE>((std::min)(1.0f, a[i]) * 255.0f + 0.5f);
			}
		}
		return soft;
	}

	enum class Lit { No, Yes, Soft }; // with a shadow; gold glow; the softer glow of the cards' titles

	// A label with its top left at x, y: with a soft shadow, or with a gold glow when lit.
	void DrawLabelAt(const std::wstring& text, const FontId font, const float size, const float x, const float y, const Lit lit, const Color& colour)
	{
		const float s = g_launcher.scale;
		const int left = Px(x), baseline = BaselineOf(y, font, size);
		if (lit == Lit::No)
		{
			// WPF DropShadowEffect: black, 1.5 units down-right, blur 2, 70%
			PutMask(SoftText(text, font, size, (std::max)(0.5f, 2.0f * s * kBlurSigma), 1.06f * s), left, baseline, Color(255, 0, 0, 0), 0.7f * g_alpha);
		}
		else
		{
			const bool soft = lit == Lit::Soft;
			PutMask(SoftText(text, font, size, (soft ? 10.0f : 12.0f) * s * kBlurSigma, 0.0f), left, baseline, Linear(kGlow), (soft ? 0.55f : 1.0f) * g_alpha);
		}
		PutText(text, font, size, false, colour, static_cast<float>(left), baseline, g_alpha);
	}

	// A label of the design's font in the middle of box (WPF's ContentPresenter): colour, or gold with a glow when lit;
	// pressed moves it down a unit.
	void DrawLabel(const std::wstring& text, const RectF& box, const float size, const bool lit, const bool down, const Color& colour = kWhiteText)
	{
		const float x = R(box.X) + R((box.Width - R(TextWidth(kFontLabel, size, text))) / 2.0f);
		const float y = R(box.Y) + R((box.Height - LineHeight(kFontLabel, size)) / 2.0f) + (down ? 1.0f : 0.0f);
		DrawLabelAt(text, kFontLabel, size, x, y, lit ? Lit::Yes : Lit::No, lit ? kGoldText : colour);
	}

	// ---- lines (GDI+) ----

	void Strokes(const std::initializer_list<std::initializer_list<PointF>>& lines, const float x, const float y, const Color& c, const float width,
		const bool round_ends = true, const bool closed = false)
	{
		Gdiplus::Pen pen(Alpha(c, g_alpha), width);
		if (round_ends)
		{
			pen.SetStartCap(Gdiplus::LineCapRound);
			pen.SetEndCap(Gdiplus::LineCapRound);
		}
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::Graphics& g = G();
		for (const auto& line : lines)
		{
			std::vector<PointF> points(line);
			for (PointF& p : points)
			{
				p.X += x;
				p.Y += y + g_dy;
			}
			if (closed)
			{
				g.DrawPolygon(&pen, points.data(), static_cast<INT>(points.size()));
			}
			else
			{
				g.DrawLines(&pen, points.data(), static_cast<INT>(points.size()));
			}
		}
		g.Flush(Gdiplus::FlushIntentionSync);
	}

	// ------------------------------------------------------------------------------------------
	// Buttons of the cards
	// ------------------------------------------------------------------------------------------

	// the width of an outlined pill: its text, the padding on both sides and the edge
	float PillWidth(const std::wstring& text, const float padding, const float size = 13.0f)
	{
		return R(R(TextWidth(kFontUISemi, size, text)) + padding * 2.0f + Edge() * 2.0f);
	}

	// outlined pill
	bool GhostButton(const RectF& r, const std::wstring& text, const std::wstring& key, std::function<void()> click,
		const std::wstring& tip = L"", const bool enabled = true, const float size = 13.0f)
	{
		const bool hover = Hot(r, key, enabled ? std::move(click) : nullptr, tip) && enabled;
		const float a = g_alpha;
		if (!enabled)
		{
			g_alpha *= 0.45f;
		}
		DrawBox(r, 17.0f, Color(89, 0, 0, 0), hover ? kGoldText : kLine2);
		if (!text.empty())
		{
			DrawLine(text, kFontUISemi, size, hover ? kGoldText : kWhiteText, r, 1);
		}
		g_alpha = a;
		return hover;
	}

	// a small framed link button ("Get it", a credit's site) with the outside-link arrow; with click it does that
	// instead of opening url (the tooltip), and has no arrow
	std::wstring LinkChipText(const std::wstring& text, const bool arrow)
	{
		return arrow ? text + L" \x2197" : text;
	}

	bool LinkChip(const RectF& r, const std::wstring& text, const std::wstring& key, const std::wstring& url, std::function<void()> click = nullptr)
	{
		const std::wstring shown = LinkChipText(text, !click);
		const bool hover = Hot(r, key, click ? std::move(click) : std::function<void()>([url]() { OpenUrl(url); }), url);
		DrawBox(r, 5.0f, hover ? Color(31, 255, 204, 102) : Color(89, 0, 0, 0), hover ? kGoldText : kLine2);
		DrawLine(shown, kFontUISemi, 11.0f, kGoldBright, r, 1);
		return hover;
	}

	float LinkChipWidth(const std::wstring& text, const bool arrow = true)
	{
		return PillWidth(LinkChipText(text, arrow), 8.0f, 11.0f);
	}

	float LinkChipHeight()
	{
		return R(21.0f);
	}

	// ---- the switches of SETTINGS and SET UP A SERVER: a dark box with pills in it ----

	const Color kPillTop(255, 255, 220, 138), kPillBottom(255, 242, 173, 54), kPillText(255, 28, 18, 4), kPillIdle(255, 200, 200, 204);

	// the box's room around its pills: the edge and 3 units
	float SegInset()
	{
		return Edge() + R(3.0f);
	}

	float SegHeight()
	{
		return R(26.0f + Edge() * 2.0f + 6.0f);
	}

	// one pill of a box: gold when it is chosen
	bool SegPill(const RectF& r, const std::wstring& text, const std::wstring& key, const bool on, std::function<void()> click)
	{
		const bool hover = Hot(r, key, std::move(click), L"", false);
		if (on)
		{
			FillRoundGradient(r, 13.0f, kPillTop, kPillBottom);
		}
		DrawLine(text, kFontUISemi, 12.5f, on ? kPillText : hover ? kGoldText : kPillIdle, r, 1);
		return hover;
	}

	// a switch with two or three choices, right-aligned at right and in the middle of a row's height
	void Switch(const float right, const float y, const float row_h, const std::initializer_list<const wchar_t*>& names, const int chosen,
		const std::wstring& key, const std::function<void(int)>& choose)
	{
		const float least = names.size() > 2 ? 66.0f : 78.0f;
		float pills = 0.0f;
		std::vector<float> widths;
		for (const wchar_t* name : names)
		{
			widths.push_back(R((std::max)(least, R(TextWidth(kFontUISemi, 12.5f, name)) + 20.0f)));
			pills += widths.back();
		}
		const float w = R(pills + Edge() * 2.0f + 6.0f), h = SegHeight();
		const RectF box(right - w, y + R((row_h - h) / 2.0f + 0.01f), w, h);
		DrawBox(box, 17.0f, Color(115, 0, 0, 0), kLine2);
		float x = box.X + SegInset();
		int i = 0;
		for (const wchar_t* name : names)
		{
			const int value = i;
			SegPill(RectF(x, box.Y + SegInset(), widths[i], 26.0f), name, key + std::to_wstring(i), i == chosen, [choose, value]() { choose(value); });
			x += widths[i];
			i++;
		}
	}

	// a value between < and >, right-aligned at right; tip and click: of the value itself. Returns the value's area.
	RectF Stepper(const float right, const float y, const float row_h, const float w, const std::wstring& text, const std::wstring& key,
		std::function<void()> prev, std::function<void()> next, const std::wstring& tip = L"", const std::wstring& prev_tip = L"",
		const std::wstring& next_tip = L"")
	{
		const float h = SegHeight();
		const RectF box(right - w, y + R((row_h - h) / 2.0f + 0.01f), w, h);
		DrawBox(box, 17.0f, Color(115, 0, 0, 0), kLine2);
		const float inset = SegInset(), top = box.Y + inset;
		const RectF p(box.X + inset, top, 26.0f, 26.0f), n(box.X + inset + (w - Edge() * 2.0f - 6.0f) - 26.0f, top, 26.0f, 26.0f);
		const RectF value(p.X + p.Width, top, n.X - p.X - p.Width, 26.0f);
		Hot(value, key + L"value", nullptr, tip, false);
		const bool hp = Hot(p, key + L"prev", std::move(prev), prev_tip, false);
		const bool hn = Hot(n, key + L"next", std::move(next), next_tip, false);
		DrawLine(L"\x2039", kFontUISemi, 15.0f, hp ? kGoldText : kPillIdle, p, 1);
		DrawLine(L"\x203A", kFontUISemi, 15.0f, hn ? kGoldText : kPillIdle, n, 1);
		DrawLine(text, kFontUISemi, 12.5f, kWhiteText, value, 1);
		return value;
	}

	// the gold button (Start server)
	bool GoldButton(const RectF& r, const std::wstring& text, const std::wstring& key, std::function<void()> click)
	{
		const bool hover = Hot(r, key, std::move(click));
		const float a = g_alpha;
		if (IsDown(key))
		{
			g_alpha *= 0.85f;
		}
		if (hover)
		{
			SoftBox(r, 18.0f, Alpha(kGlow, 0.55f), 10.0f);
		}
		FillRoundGradient(r, 18.0f, kPillTop, kPillBottom);
		DrawLine(text, kFontUISemi, 13.5f, kPillText, r, 1);
		g_alpha = a;
		return hover;
	}


	// ------------------------------------------------------------------------------------------
	// Pictures
	// ------------------------------------------------------------------------------------------

	// Draws a part of a picture over dest (units): scaled once, then copied. Into a kept picture: not kept a second time.
	void DrawScaled(Gdiplus::Bitmap* image, const RectF& dest, const float sx, const float sy, const float sw, const float sh, const float opacity)
	{
		if (!image || opacity <= 0.0f)
		{
			return;
		}
		const int x = Px(dest.X), y = Px(dest.Y);
		const int w = (std::max)(1, Px(dest.X + dest.Width) - x), h = (std::max)(1, Px(dest.Y + dest.Height) - y);
		const bool window = g_canvas.bits == g_launcher.bits;
		std::unique_ptr<Gdiplus::Bitmap> once;
		std::unique_ptr<Gdiplus::Bitmap>& copy = window ? g_launcher.scaled[{ image, w, h }] : once;
		if (!copy)
		{
			copy = NewSurface(w, h);
			Gdiplus::Graphics c(copy.get());
			SetQuality(c);
			Gdiplus::ImageAttributes attributes;
			attributes.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
			c.DrawImage(image, RectF(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h)), sx, sy, sw, sh, Gdiplus::UnitPixel, &attributes);
		}
		Blit(copy.get(), x, y, opacity);
	}

	// ------------------------------------------------------------------------------------------
	// Scrolling: a part of a page that the wheel (or its thumb) moves
	// ------------------------------------------------------------------------------------------

	std::vector<Scroller*> g_scrollers; // collected by the frame, for the wheel

	// the room the thumb takes at the right of a scrolled part
	float ScrollBarWidth()
	{
		return R(7.0f);
	}

	// starts drawing a scrolled part: clip to view; returns the content's top (view top - offset, on a whole pixel)
	float BeginScroll(Scroller& s, const RectF& view, const float content, RectF& saved_clip)
	{
		s.view = Moved(view);
		s.max = (std::max)(0.0f, content - view.Height);
		s.max = s.max < 0.05f ? 0.0f : s.max;
		s.target = (std::max)(0.0f, (std::min)(s.target, s.max));
		s.offset = (std::max)(0.0f, (std::min)(s.offset, s.max));
		g_scrollers.push_back(&s);
		saved_clip = g_clip;
		RectF::Intersect(g_clip, g_clip, s.view);
		return view.Y - R(s.offset);
	}

	void EndScroll(Scroller& s, const RectF& saved_clip, const std::wstring& key)
	{
		g_clip = saved_clip;
		if (s.max <= 0.0f)
		{
			return;
		}
		// the slim thumb on the right
		const RectF view(s.view.X, s.view.Y - g_dy, s.view.Width, s.view.Height);
		const float h = (std::max)(24.0f, view.Height * view.Height / (view.Height + s.max));
		const float y = view.Y + (view.Height - h) * (s.offset / s.max);
		const float w = ScrollBarWidth();
		const RectF thumb(view.X + view.Width - w, y, w, h);
		const bool hover = Hot(RectF(thumb.X - 3.0f, thumb.Y, w + 3.0f, thumb.Height), key + L"thumb", nullptr, L"", false);
		FillRound(thumb, 3.5f, hover || g_launcher.thumb_drag == &s ? Color(85, 255, 255, 255) : Color(51, 255, 255, 255));
	}

	// moves the scrollers towards their targets; true while one moves
	bool StepScrollers(const float dt)
	{
		bool moving = false;
		for (Scroller* s : { &g_launcher.article_scroll, &g_launcher.mod_scroll, &g_launcher.faq_scroll, &g_launcher.team_scroll,
			&g_launcher.credits_scroll, &g_launcher.credits_nav_scroll, &g_launcher.settings_scroll, &g_launcher.server_map_scroll })
		{
			if (s->offset != s->target)
			{
				const float k = (std::min)(1.0f, dt / 70.0f);
				s->offset += (s->target - s->offset) * k;
				if (std::fabs(s->target - s->offset) < 0.5f)
				{
					s->offset = s->target;
				}
				moving = true;
			}
		}
		return moving;
	}

	// ------------------------------------------------------------------------------------------
	// Time, toasts, links
	// ------------------------------------------------------------------------------------------

	ULONGLONG Now()
	{
		return GetTickCount64();
	}

	void After(const ULONGLONG ms, std::function<void()> action)
	{
		g_launcher.later.emplace_back(Now() + ms, std::move(action));
		StartTimer();
	}

	void ShowToast(const std::wstring& text)
	{
		Launcher& l = g_launcher;
		const int id = ++l.toast_id;
		l.toast = text;
		l.toast_fade.Set(1.0f, 200.0f);
		After(3400, [id]()
			{
				if (id == g_launcher.toast_id)
				{
					g_launcher.toast_fade.Set(0.0f, 250.0f);
				}
			});
		StartTimer();
	}

	// only web pages: a link from the news can't start anything else
	void OpenUrl(const std::wstring& url)
	{
		if (url.empty() || !StartsWith(url, L"https://", true))
		{
			return;
		}
		PlaySfx(IDR_SND_CLICK);
		ShellExecuteW(g_launcher.hwnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}

	void OpenFolder(const std::wstring& path)
	{
		ShellExecuteW(g_launcher.hwnd, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}

	// multiplayer is played with Update 9 and later
	bool HasMultiplayer()
	{
		return g_launcher.md_update.major >= 9;
	}

	// ------------------------------------------------------------------------------------------
	// Pages
	// ------------------------------------------------------------------------------------------

	void MarkNewsRead();
	void ShowUpdate();
	void FocusField(int field);
	void SaveServerOptions();
	void FindMissingFiles();
	void LookAtInstallation();

	void SetPage(const Page next, const bool quiet = false)
	{
		Launcher& l = g_launcher;
		if (!quiet)
		{
			PlaySfx(next == Page::Play || (next == Page::News && l.page == Page::Article)
				|| (next == Page::Multiplayer && l.page == Page::ServerSetup) ? IDR_SND_BACK : IDR_SND_CLICK);
		}
		if (l.page == Page::ServerSetup && next != Page::ServerSetup)
		{
			SaveServerOptions();
		}
		const bool changed = next != l.page;
		l.page = next;
		l.sheet_open = false;
		FocusField(-1);
		l.server_map_open = false;
		if (changed && next != Page::Play)
		{
			l.page_fade.Snap(0.0f);
			l.page_fade.Set(1.0f, 240.0f); // the page fades in and moves up a little
		}
		// the art is the PLAY page; the other pages dim it and leave the bottom bar out
		const bool play = next == Page::Play;
		l.art_fade.Set(play ? 1.0f : 0.14f, 300.0f * 0.86f);
		l.play_fade.Set(play ? 1.0f : 0.0f, 240.0f);
		if (next == Page::News || next == Page::Article)
		{
			MarkNewsRead();
		}
		if (next == Page::Settings)
		{
			LookAtInstallation();
		}
		else if (next == Page::Play)
		{
			FindMissingFiles(); // the warning goes once they are there
		}
		ShowUpdate();
		StartTimer();
	}

	// ------------------------------------------------------------------------------------------
	// Updates: the emblem, its window, the bars
	// ------------------------------------------------------------------------------------------

	bool UpdateAvailable()
	{
		const Launcher& l = g_launcher;
		return l.have_latest && l.latest.update > l.md_update && l.settings.check_updates && !l.checking_files;
	}

	void SetEmblem(const Emblem state)
	{
		Launcher& l = g_launcher;
		if (l.emblem != state)
		{
			l.emblem_since = Now();
		}
		l.emblem = state;
		l.red_fade.Set(state == Emblem::Available || state == Emblem::Warning ? 1.0f : 0.0f, 350.0f);
		l.teal_fade.Set(state == Emblem::Verify || state == Emblem::Ready ? 1.0f : 0.0f, 350.0f);
		StartTimer();
	}

	std::wstring MissingText()
	{
		const size_t n = g_launcher.missing_files.size();
		return std::to_wstring(n) + (n == 1 ? L" game file is missing" : L" game files are missing");
	}

	std::wstring OldText()
	{
		const size_t n = g_launcher.old_files.size();
		return std::to_wstring(n) + (n == 1 ? L" old file needs to be removed" : L" old files need to be removed");
	}

	// the most important problem with the installation, or "": the wrong folder, then outdated files, then missing ones
	std::wstring ProblemText()
	{
		const Launcher& l = g_launcher;
		switch (l.place)
		{
		case Place::InsideBase: return L"Movie Duels is inside the base folder";
		case Place::JediOutcast: return L"Movie Duels is installed in Jedi Outcast";
		case Place::NoJediAcademy: return L"Jedi Academy wasn't found next to Movie Duels";
		case Place::Ok: break;
		}
		return !l.old_files.empty() ? OldText() : !l.missing_files.empty() ? MissingText() : L"";
	}

	// something is wrong with the installation (not while the bars check the new files): the emblem warns
	bool FilesMissing()
	{
		return !g_launcher.checking_files && !ProblemText().empty();
	}

	// what the reminder and the tooltip add after the problem
	std::wstring ProblemClick()
	{
		return g_launcher.place != Place::Ok ? L". Click for details." : L". Click to see which.";
	}

	// looks at the installation again without reading the pk3s (milliseconds: each time the launcher opens, on
	// SETTINGS, after a check): the folder it is in, outdated files and missing game files
	void FindMissingFiles()
	{
		Launcher& l = g_launcher;
		l.place = CheckPlace(l.folder);
		l.old_files = FoundOldGameFiles(l.folder, l.old_game_files);
		l.missing_files = MissingGameFiles(l.folder, l.game_files);
	}

	// what SETTINGS lists: looked at when the page opens, after a check and when the window is used again
	void LookAtInstallation()
	{
		Launcher& l = g_launcher;
		FindMissingFiles();
		l.jedi_academy = HasJediAcademy();
		l.any_pk3 = !Pk3Files().empty();
		l.missing_addon_files.clear();
		for (const Addon& addon : kAddons)
		{
			l.missing_addon_files.push_back(MissingAddonFiles(addon));
		}
	}

	std::wstring EmblemTip()
	{
		const Launcher& l = g_launcher;
		switch (l.emblem)
		{
		case Emblem::Checking: return L"Checking for updates...";
		case Emblem::Available: return L""; // the reminder says it
		case Emblem::Verify: return L"Checking the new files...";
		case Emblem::Ready: return L"Ready!";
		case Emblem::Warning: return ProblemText() + L". Click for details.";
		default:
			return l.settings.check_updates ? L"Update " + l.md_update.Shown() + L": you're up to date. Click to check again."
				: L"Click to check for updates";
		}
	}

	// the emblem from the update state (the rest of ShowUpdate is drawn from the state)
	void ShowUpdate()
	{
		Launcher& l = g_launcher;
		if (l.emblem != Emblem::Checking && l.emblem != Emblem::Ready)
		{
			SetEmblem(l.checking_files ? Emblem::Verify : FilesMissing() ? Emblem::Warning : UpdateAvailable() ? Emblem::Available
				: Emblem::Idle);
		}
	}

	struct LatestResult
	{
		bool ok = false;
		Latest latest;
	};

	void LookForUpdate(const bool asked)
	{
		Launcher& l = g_launcher;
		if (l.looking_for_update)
		{
			return;
		}
		l.looking_for_update = true;
		l.update_asked = asked;
		l.look_started = Now();
		// the gold ring turns while it looks, unless the bars are running (then the emblem is theirs)
		if (!l.checking_files && l.emblem != Emblem::Ready)
		{
			SetEmblem(Emblem::Checking);
		}
		const HWND hwnd = l.hwnd;
		std::thread([hwnd]()
			{
				auto* result = new LatestResult;
				std::wstring json;
				result->ok = GetText(L"latest.json", json) && ParseLatest(json, result->latest);
				if (!PostMessageW(hwnd, kMsgLatest, 0, reinterpret_cast<LPARAM>(result)))
				{
					delete result;
				}
			}).detach();
	}

	void LatestArrived(LatestResult* result)
	{
		Launcher& l = g_launcher;
		const bool ok = result->ok;
		if (ok)
		{
			l.latest = result->latest;
			l.have_latest = true;
		}
		delete result;
		const auto finish = [ok]()
			{
				Launcher& m = g_launcher;
				m.looking_for_update = false;
				if (m.emblem == Emblem::Checking)
				{
					m.emblem = Emblem::Idle;
				}
				ShowUpdate();
				if (UpdateAvailable())
				{
					PlaySfx(IDR_SND_HOVER);
				}
				else if (m.update_asked)
				{
					ShowToast(!ok ? L"Failed to check for updates."
						: L"Update " + m.md_update.Shown() + L" is the latest. You're up to date.");
				}
				Render();
			};
		// the ring shows long enough to be seen
		const ULONGLONG spent = Now() - l.look_started;
		if (l.emblem == Emblem::Checking && spent < 800)
		{
			After(800 - spent, finish);
		}
		else
		{
			finish();
		}
	}

	void OpenArticle(int index);
	int ArticleById(const std::wstring& id)
	{
		for (size_t i = 0; i < g_launcher.articles.size(); i++)
		{
			if (!id.empty() && g_launcher.articles[i].id == id)
			{
				return static_cast<int>(i);
			}
		}
		return -1;
	}

	void EmblemClick()
	{
		Launcher& l = g_launcher;
		if (l.emblem == Emblem::Warning)
		{
			SetPage(Page::Settings); // what is wrong and what to do
		}
		else if (l.emblem == Emblem::Available)
		{
			PlaySfx(IDR_SND_CLICK);
			if (l.sheet_open)
			{
				l.sheet_open = false;
			}
			else
			{
				l.sheet_open = true;
				l.sheet_since = Now();
				l.sheet_ready = false;
				l.sheet_look.bitmap.reset();
				l.chip_dismissed = true;
				StartTimer();
			}
		}
		else if (l.emblem == Emblem::Idle)
		{
			PlaySfx(IDR_SND_CLICK);
			LookForUpdate(true);
		}
	}

	// ---- the bars: they fill from the emblem outwards while the new files are checked ----

	void StartFilesCheck(const bool for_bars)
	{
		Launcher& l = g_launcher;
		l.check_running = true;
		l.check_for_bars = for_bars;
		const HWND hwnd = l.hwnd;
		const std::wstring folder = l.folder;
		const std::vector<std::wstring> game_files = l.game_files;
		const std::vector<std::wstring> old_game_files = l.old_game_files;
		std::thread([hwnd, folder, game_files, old_game_files]() { RunFilesCheck(hwnd, folder, game_files, old_game_files); }).detach();
	}

	// a newer update than last time is installed: check its files once, with the bars
	void CheckNewFiles()
	{
		Launcher& l = g_launcher;
		l.checking_files = true;
		l.bars_done = false;
		l.fill_shown = l.fill_target = 0.0f;
		l.checked_files = l.total_files = 0;
		l.checked_name.clear();
		l.blade = Color(255, 12, 145, 128);
		l.blade_glow = Color(166, 40, 230, 200);
		l.fill_fade.Snap(1.0f);
		l.modes_fade.Snap(0.0f);
		l.have_check = false;
		ShowUpdate();
		StartFilesCheck(true);
		StartTimer();
	}

	void FilesChecked()
	{
		Launcher& l = g_launcher;
		l.bars_done = true;
		const bool unlocked = HasMultiplayer() && l.settings.last_update.major < 9;
		l.settings.last_update = l.md_update;
		SaveSettings();
		l.missing_files = l.last_check.missing;
		l.old_files = l.last_check.old;
		l.place = l.last_check.place;
		const std::wstring problem = ProblemText();
		const bool missing = !problem.empty();
		const size_t broken = l.last_check.broken.size() + l.missing_files.size() + l.old_files.size() + (l.place != Place::Ok ? 1 : 0);
		l.status_left = broken == 0 ? L"UPDATE " + l.md_update.Shown() + L" IS READY"
			: std::to_wstring(broken) + (broken == 1 ? L" FILE" : L" FILES") + L" TO LOOK AT";
		l.status_right = broken == 0 ? L"All files checked" : missing ? problem + L". See Settings" : L"See Settings";
		if (broken > 0)
		{
			l.blade = Color(255, 85, 85, 90);
			l.blade_glow = Color(0, 0, 0, 0);
		}
		else
		{
			SetEmblem(Emblem::Ready);
			l.shock_start = Now();
		}
		PlaySfx(IDR_SND_CLICK);

		// the bars fade, the modes come back
		After(2300, [unlocked, broken, missing]()
			{
				Launcher& m = g_launcher;
				m.fill_fade.Set(0.0f, 500.0f);
				m.checking_files = false;
				if (m.emblem == Emblem::Ready)
				{
					After(3600, []()
						{
							if (g_launcher.emblem == Emblem::Ready)
							{
								g_launcher.emblem = Emblem::Idle;
								ShowUpdate();
							}
						});
				}
				ShowUpdate();
				m.modes_fade.Snap(0.0f);
				m.modes_fade.Set(1.0f, 550.0f);
				const std::wstring n = m.md_update.Shown();
				ShowToast(missing ? ProblemText() + L". Settings shows what to do."
					: broken > 0 ? std::to_wstring(broken) + L" of the new files could not be read. Settings shows which."
					: unlocked ? L"Update " + n + L" is ready. Multiplayer is now available!" : L"Update " + n + L" is ready. Have fun!");
			});
	}

	// the shown fill follows the check, but takes at least 2.5 s, so the bars can be seen filling
	void StepFill(const float dt)
	{
		Launcher& l = g_launcher;
		if (!l.checking_files || l.bars_done)
		{
			return;
		}
		l.fill_shown = (std::min)(l.fill_target, l.fill_shown + dt / 2500.0f);
		l.status_left = L"CHECKING THE NEW FILES   " + std::to_wstring(static_cast<int>(l.fill_shown * 100)) + L" %";
		l.status_right = !l.checked_name.empty() ? std::wstring(kModFolder) + L"/" + l.checked_name
			: l.total_files > 0 ? std::to_wstring(l.checked_files) + L" of " + std::to_wstring(l.total_files) + L" files" : L"";
		if (l.fill_shown >= 1.0f && l.have_check)
		{
			FilesChecked();
		}
	}

	void CheckProgress(const int done, std::pair<int, std::wstring>* info)
	{
		Launcher& l = g_launcher;
		const int total = info->first;
		const std::wstring name = info->second;
		delete info;
		if (l.check_for_bars)
		{
			l.checked_files = done;
			l.total_files = total;
			l.checked_name = name;
			l.fill_target = total > 0 ? static_cast<float>(done) / total : 1.0f;
		}
		else
		{
			l.settings_check_bar = total > 0 ? static_cast<float>(done) / total : 1.0f;
			l.settings_check_text = L"CHECKING FILES  " + std::to_wstring(total > 0 ? done * 100 / total : 100) + L" %   \x00B7   "
				+ (name.empty() ? std::to_wstring(total) + L" of " + std::to_wstring(total) : name);
		}
	}

	void CheckDone(CheckResult* result)
	{
		Launcher& l = g_launcher;
		l.last_check = *result;
		delete result;
		l.have_check = true;
		l.check_running = false;
		if (l.check_for_bars)
		{
			l.fill_target = 1.0f;
			return;
		}
		const auto finish = []()
			{
				Launcher& m = g_launcher;
				m.settings_check_bar = 1.0f;
				LookAtInstallation(); // also what the list above shows
				const size_t broken = m.last_check.broken.size();
				const size_t missing = m.last_check.missing.size();
				std::wstring list;
				for (const std::wstring& file : m.last_check.missing)
				{
					list += (list.empty() ? L"" : L", ") + file;
				}
				std::wstring old;
				for (const std::wstring& file : m.last_check.old)
				{
					old += (old.empty() ? L"" : L", ") + file;
				}
				const size_t olds = m.last_check.old.size();
				m.settings_check_text = m.last_check.place == Place::InsideBase
					? L"Movie Duels is inside the base folder. Move the launcher, the game exes and the MD folder into GameData."
					: m.last_check.place == Place::JediOutcast
					? L"Movie Duels is installed in Jedi Outcast. Install it into Jedi Academy's GameData folder."
					: !m.last_check.jedi_academy ? L"Jedi Academy was not found next to the MD folder."
					: olds > 0 ? L"Remove " + std::wstring(olds == 1 ? L"this old file" : L"these old files") + L" from the MD folder: " + old
					+ L". They clash with the current version."
					: missing > 0 ? std::to_wstring(missing) + (missing == 1 ? L" game file is" : L" game files are") + L" missing: " + list
					+ L". Install the update again from ModDB."
					: broken > 0 ? std::to_wstring(broken) + (broken == 1 ? L" file" : L" files") + L" can't be read. Get them again from ModDB."
					: L"Everything is installed: all " + std::to_wstring(m.game_files.size()) + L" game files found and readable.";
				m.missing_files = m.last_check.missing;
				m.old_files = m.last_check.old;
				m.place = m.last_check.place;
				PlaySfx(IDR_SND_CLICK);
				ShowUpdate();
				Render();
			};
		const ULONGLONG spent = Now() - l.settings_check_started;
		if (spent < 1000)
		{
			After(1000 - spent, finish);
		}
		else
		{
			finish();
		}
	}

	void CheckInstallation()
	{
		Launcher& l = g_launcher;
		if (l.checking_files)
		{
			ShowToast(L"The new files are being checked already.");
			return;
		}
		if (l.check_running)
		{
			return;
		}
		PlaySfx(IDR_SND_CLICK);
		l.settings_check_shown = true;
		l.settings_check_bar = 0.0f;
		l.settings_check_text = L"Checking the files...";
		l.settings_check_started = Now();
		StartFilesCheck(false);
	}

	// ------------------------------------------------------------------------------------------
	// NEWS
	// ------------------------------------------------------------------------------------------

	struct TextResult
	{
		bool ok = false;
		int request = 0;
		std::wstring text;
	};

	struct ImageResult
	{
		std::wstring path;
		std::string bytes;
	};

	std::set<std::wstring> SeenNews()
	{
		std::set<std::wstring> seen;
		size_t start = 0;
		const std::wstring& s = g_launcher.settings.seen_news;
		while (start < s.size())
		{
			size_t end = s.find(L',', start);
			if (end == std::wstring::npos)
			{
				end = s.size();
			}
			if (end > start)
			{
				seen.insert(s.substr(start, end - start));
			}
			start = end + 1;
		}
		return seen;
	}

	int UnreadNews()
	{
		const std::set<std::wstring> seen = SeenNews();
		int unread = 0;
		for (const Article& a : g_launcher.articles)
		{
			unread += seen.count(a.id) ? 0 : 1;
		}
		return unread;
	}

	void MarkNewsRead()
	{
		Launcher& l = g_launcher;
		if (l.articles.empty() || UnreadNews() == 0)
		{
			return;
		}
		// keep the ids that are still published, so the list doesn't grow forever
		std::wstring ids;
		for (const Article& a : l.articles)
		{
			ids += (ids.empty() ? L"" : L",") + a.id;
		}
		l.settings.seen_news = ids;
		SaveSettings();
	}

	// the pictures, one after the other, in their own thread
	void LoadPictures(const std::vector<std::wstring>& paths)
	{
		Launcher& l = g_launcher;
		std::vector<std::wstring> wanted;
		for (const std::wstring& p : paths)
		{
			if (!p.empty() && !l.pictures_asked.count(p))
			{
				l.pictures_asked.insert(p);
				wanted.push_back(p);
			}
		}
		if (wanted.empty())
		{
			return;
		}
		const HWND hwnd = l.hwnd;
		std::thread([hwnd, wanted]()
			{
				for (const std::wstring& path : wanted)
				{
					auto* result = new ImageResult;
					result->path = path;
					GetBytes(path, result->bytes, true);
					if (!PostMessageW(hwnd, kMsgImage, 0, reinterpret_cast<LPARAM>(result)))
					{
						delete result;
					}
				}
			}).detach();
	}

	void LoadNews()
	{
		Launcher& l = g_launcher;
		if (l.news_loading)
		{
			return;
		}
		l.news_loading = true;
		l.news_failed = false;
		const HWND hwnd = l.hwnd;
		std::thread([hwnd]()
			{
				auto* result = new TextResult;
				result->ok = GetText(L"news.json", result->text);
				if (!PostMessageW(hwnd, kMsgNews, 0, reinterpret_cast<LPARAM>(result)))
				{
					delete result;
				}
			}).detach();
	}

	void NewsArrived(TextResult* result)
	{
		Launcher& l = g_launcher;
		l.news_loading = false;
		l.news_loaded = true;
		l.news_failed = !result->ok;
		l.articles = ParseNews(result->text);
		delete result;
		const std::set<std::wstring> seen = SeenNews();
		l.fresh_news.clear();
		for (const Article& a : l.articles)
		{
			if (!seen.count(a.id))
			{
				l.fresh_news.insert(a.id);
			}
		}
		if (l.page == Page::News)
		{
			MarkNewsRead();
		}
		std::vector<std::wstring> images;
		for (const Article& a : l.articles)
		{
			images.push_back(a.image);
		}
		LoadPictures(images);
		ShowUpdate(); // "What's new" in the update window needs the articles
		StartTimer();  // the NEWS button flashes for unread articles
	}

	float NewsMax()
	{
		const size_t n = g_launcher.articles.size();
		const float content = n == 0 ? 0.0f : 28.0f + n * kCardStep - 18.0f + 10.0f;
		return (std::max)(0.0f, content - 1080.0f);
	}

	float NearestCard(const float offset)
	{
		const float max = NewsMax();
		float best = 0.0f;
		for (size_t i = 0; i < g_launcher.articles.size(); i++)
		{
			const float stop = (std::min)(max, i * kCardStep);
			if (std::fabs(stop - offset) < std::fabs(best - offset))
			{
				best = stop;
			}
		}
		return best;
	}

	void ScrollNewsTo(const float offset)
	{
		Launcher& l = g_launcher;
		l.news_from = l.news_scroll.offset;
		l.news_to = offset;
		l.news_anim_start = Now();
		l.news_animating = true;
		StartTimer();
	}

	void StepNewsScroll()
	{
		Launcher& l = g_launcher;
		if (!l.news_animating)
		{
			return;
		}
		const float q = (std::min)(1.0f, static_cast<float>(Now() - l.news_anim_start) / 340.0f);
		const float ease = 1.0f - std::pow(1.0f - q, 3.0f);
		l.news_scroll.offset = l.news_from + (l.news_to - l.news_from) * ease;
		if (q >= 1.0f)
		{
			l.news_animating = false;
		}
	}

	void StepNews(const int direction)
	{
		Launcher& l = g_launcher;
		const float from = l.news_animating ? l.news_to : l.news_scroll.offset;
		const float to = NearestCard(from + direction * kCardStep);
		if (std::fabs(to - from) < 1.0f)
		{
			return;
		}
		PlaySfx(IDR_SND_HOVER);
		ScrollNewsTo(to);
	}

	// ---- an article: its HTML, simplified. Only the simple parts are used, so an article is quick to write and
	// nothing in it can run: <h2> <h3> <p> <p class="note"> <ul>/<ol> <li> <b>/<strong> <i>/<em> <a href> <br>
	// <img src>. Other tags are skipped (their text stays), <script> and <style> are dropped with their content.

	std::wstring HtmlDecode(const std::wstring& s)
	{
		std::wstring out;
		for (size_t i = 0; i < s.size(); i++)
		{
			if (s[i] != L'&')
			{
				out += s[i];
				continue;
			}
			const size_t semi = s.find(L';', i);
			if (semi == std::wstring::npos || semi - i > 10)
			{
				out += s[i];
				continue;
			}
			const std::wstring name = s.substr(i + 1, semi - i - 1);
			wchar_t c = 0;
			if (name == L"amp") c = L'&';
			else if (name == L"lt") c = L'<';
			else if (name == L"gt") c = L'>';
			else if (name == L"quot") c = L'"';
			else if (name == L"apos") c = L'\'';
			else if (name == L"nbsp") c = L' ';
			else if (name == L"mdash") c = 0x2014;
			else if (name == L"ndash") c = 0x2013;
			else if (name == L"hellip") c = 0x2026;
			else if (name == L"rsquo") c = 0x2019;
			else if (name == L"lsquo") c = 0x2018;
			else if (name == L"rdquo") c = 0x201D;
			else if (name == L"ldquo") c = 0x201C;
			else if (name == L"middot") c = 0x00B7;
			else if (!name.empty() && name[0] == L'#')
			{
				c = static_cast<wchar_t>(name.size() > 1 && (name[1] == L'x' || name[1] == L'X') ? wcstoul(name.c_str() + 2, nullptr, 16)
					: wcstoul(name.c_str() + 1, nullptr, 10));
			}
			if (!c)
			{
				out += s[i];
				continue;
			}
			out += c;
			i = semi;
		}
		return out;
	}

	std::wstring HtmlAttribute(const std::wstring& attrs, const wchar_t* name)
	{
		static const std::wregex attr(L"([a-zA-Z-]+)\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s>]+))");
		for (std::wsregex_iterator it(attrs.begin(), attrs.end(), attr), end; it != end; ++it)
		{
			if (!_wcsicmp((*it)[1].str().c_str(), name))
			{
				const std::wstring v = (*it)[2].matched ? (*it)[2].str() : (*it)[3].matched ? (*it)[3].str() : (*it)[4].str();
				return Trim(HtmlDecode(v));
			}
		}
		return L"";
	}

	const Color kArticleText(255, 220, 220, 223);

	// the id of a YouTube video address (embed/, watch?v=, shorts/, youtu.be/; www., m., youtube-nocookie), or ""
	std::wstring YouTubeId(const std::wstring& src)
	{
		static const std::wregex youtube(L"^https://(?:www\\.|m\\.)?(?:youtube(?:-nocookie)?\\.com/(?:embed/|watch\\?v=|shorts/)|youtu\\.be/)([A-Za-z0-9_-]{11})",
			std::regex::icase);
		std::wsmatch m;
		return std::regex_search(src, m, youtube) ? m[1].str() : L"";
	}

	std::wstring YouTubePicture(const std::wstring& id)
	{
		return L"https://img.youtube.com/vi/" + id + L"/maxresdefault.jpg";
	}

	std::wstring YouTubeWatch(const std::wstring& id)
	{
		return L"https://www.youtube.com/watch?v=" + id;
	}

	// the article's blocks from its HTML; the text is laid out later (LayoutArticle)
	std::vector<ArticleBlock> ParseArticle(const std::wstring& html)
	{
		std::vector<ArticleBlock> blocks;
		ArticleBlock* block = nullptr;
		std::vector<int> lists; // >0: the next number of an <ol>, 0: <ul>
		bool bold = false, italic = false;
		std::wstring link;
		std::wstring skip;
		const auto new_block = [&](const ArticleBlock::Kind kind) -> ArticleBlock*
			{
				blocks.push_back(ArticleBlock());
				ArticleBlock* b = &blocks.back();
				b->kind = kind;
				b->list_depth = static_cast<int>(lists.size());
				if (kind == ArticleBlock::kItem && !lists.empty() && lists.back() > 0)
				{
					b->number = lists.back()++;
				}
				bold = italic = false;
				link.clear();
				return b;
			};
		const auto add_text = [&](std::wstring text)
			{
				if (!block)
				{
					if (Trim(text).empty())
					{
						return; // the space between blocks
					}
					block = new_block(lists.empty() ? ArticleBlock::kText : ArticleBlock::kItem);
				}
				if (block->text.runs.empty())
				{
					const size_t first = text.find_first_not_of(L' ');
					text = first == std::wstring::npos ? L"" : text.substr(first);
				}
				if (text.empty())
				{
					return;
				}
				TextRun r;
				r.text = text;
				const bool heading = block->kind == ArticleBlock::kHeading2 || block->kind == ArticleBlock::kHeading3;
				r.font = heading ? kFontLabel : bold ? kFontUIBold : kFontUI;
				r.size = block->kind == ArticleBlock::kHeading2 ? 24.0f : block->kind == ArticleBlock::kHeading3 ? 19.0f
					: block->kind == ArticleBlock::kNote ? 13.0f : 15.0f;
				r.color = heading ? kWhiteText : kArticleText;
				r.italic = italic;
				if (!link.empty())
				{
					r.link = link;
					r.color = kGoldBright;
				}
				block->text.runs.push_back(r);
			};

		static const std::wregex token(L"<!--[\\s\\S]*?-->|<(/?)([a-zA-Z][a-zA-Z0-9]*)([^>]*)>|([^<]+)");
		for (std::wsregex_iterator it(html.begin(), html.end(), token), end; it != end; ++it)
		{
			const std::wsmatch& m = *it;
			if (StartsWith(m.str(), L"<!--"))
			{
				continue;
			}
			const bool closing = m[1].length() > 0;
			std::wstring tag = m[2].str();
			CharLowerBuffW(tag.empty() ? nullptr : &tag[0], static_cast<DWORD>(tag.size()));
			if (!skip.empty())
			{
				if (closing && tag == skip)
				{
					skip.clear();
				}
				continue;
			}
			if (m[4].matched)
			{
				// whitespace collapses to one space
				std::wstring text, raw = HtmlDecode(m[4].str());
				for (const wchar_t c : raw)
				{
					const bool space = c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
					if (space)
					{
						if (text.empty() || text.back() != L' ')
						{
							text += L' ';
						}
					}
					else
					{
						text += c;
					}
				}
				add_text(text);
				continue;
			}
			const std::wstring attrs = m[3].str();
			if (tag == L"script" || tag == L"style")
			{
				if (!closing && (attrs.empty() || attrs.back() != L'/'))
				{
					skip = tag;
				}
			}
			else if (tag == L"p" || tag == L"div" || tag == L"h1" || tag == L"h2" || tag == L"h3" || tag == L"h4")
			{
				if (closing)
				{
					block = nullptr;
				}
				else
				{
					ArticleBlock::Kind kind = tag == L"h1" || tag == L"h2" ? ArticleBlock::kHeading2
						: tag == L"h3" || tag == L"h4" ? ArticleBlock::kHeading3 : ArticleBlock::kText;
					if (tag == L"p" && HtmlAttribute(attrs, L"class").find(L"note") != std::wstring::npos)
					{
						kind = ArticleBlock::kNote;
					}
					if (kind == ArticleBlock::kText && !lists.empty())
					{
						kind = ArticleBlock::kItem;
					}
					block = new_block(kind);
				}
			}
			else if (tag == L"ul" || tag == L"ol")
			{
				if (closing)
				{
					if (!lists.empty())
					{
						lists.pop_back();
					}
				}
				else
				{
					lists.push_back(tag == L"ol" ? 1 : 0);
				}
				block = nullptr;
			}
			else if (tag == L"li")
			{
				block = closing ? nullptr : new_block(ArticleBlock::kItem);
			}
			else if (tag == L"br")
			{
				add_text(L"\n");
			}
			else if (tag == L"b" || tag == L"strong")
			{
				bold = !closing;
			}
			else if (tag == L"i" || tag == L"em")
			{
				italic = !closing;
			}
			else if (tag == L"a")
			{
				const std::wstring href = closing ? L"" : HtmlAttribute(attrs, L"href");
				link = StartsWith(href, L"https://", true) ? href : L"";
			}
			else if (tag == L"img" && !closing)
			{
				const std::wstring src = HtmlAttribute(attrs, L"src");
				if (!src.empty())
				{
					ArticleBlock* b = new_block(ArticleBlock::kImage);
					b->image = src;
					block = nullptr;
				}
			}
			else if (tag == L"iframe" && !closing)
			{
				// a YouTube embed (the code of YouTube's Share button): the video's picture with a play button, a click
				// opens it in the browser (playing it here would need a browser engine). Other iframes: a link.
				const std::wstring src = HtmlAttribute(attrs, L"src");
				const std::wstring id = YouTubeId(src);
				if (!id.empty())
				{
					ArticleBlock* b = new_block(ArticleBlock::kVideo);
					b->video = id;
					b->image = YouTubePicture(id);
					const int width = _wtoi(HtmlAttribute(attrs, L"width").c_str());
					b->video_width = static_cast<float>((std::max)(240, (std::min)(640, width > 0 ? width : 480)));
					block = nullptr;
				}
				else if (StartsWith(src, L"https://", true))
				{
					block = new_block(ArticleBlock::kText);
					link = src;
					add_text(L"Open the embedded page \x2197");
					block = nullptr;
				}
			}
		}
		if (blocks.empty())
		{
			blocks.push_back(ArticleBlock());
			blocks.back().text.runs.push_back(Run(L"This article is empty.", kFontUI, 15.0f, kArticleText));
		}
		return blocks;
	}

	float ArticleWidth() // the card less its edge, the text's margins (48 each side) and the scroll bar
	{
		return 1014.0f - 96.0f - Edge() * 2.0f - ScrollBarWidth();
	}

	// lays the blocks out one under the other (pictures: their size, at most 320 high)
	void LayoutArticle()
	{
		Launcher& l = g_launcher;
		const float width = ArticleWidth();
		float y = 0.0f;
		for (ArticleBlock& b : l.article_blocks)
		{
			float top = 0.0f, bottom = 10.0f, indent = 0.0f;
			switch (b.kind)
			{
			case ArticleBlock::kHeading2:
			case ArticleBlock::kHeading3:
				top = 6.0f;
				bottom = 6.0f;
				LayoutText(b.text, width, b.kind == ArticleBlock::kHeading2 ? 32.0f : 26.0f);
				break;
			case ArticleBlock::kNote:
				LayoutText(b.text, width - 24.0f - Edge() * 2.0f, 19.5f);
				b.text.height += 16.0f + Edge() * 2.0f; // its padding and edge
				break;
			case ArticleBlock::kItem:
				indent = 22.0f * (std::max)(1, b.list_depth);
				bottom = 4.0f;
				LayoutText(b.text, width - indent, 22.5f);
				break;
			case ArticleBlock::kImage:
			{
				top = 4.0f;
				bottom = 12.0f;
				const auto found = l.pictures.find(b.image);
				float h = 0.0f;
				if (found != l.pictures.end() && found->second)
				{
					const float iw = static_cast<float>(found->second->GetWidth()), ih = static_cast<float>(found->second->GetHeight());
					const float k = (std::min)({ 1.0f, width / iw, 320.0f / ih });
					h = ih * k;
				}
				b.text.height = h;
				if (h == 0.0f)
				{
					top = bottom = 0.0f;
				}
				break;
			}
			case ArticleBlock::kVideo:
				top = 4.0f;
				bottom = 14.0f;
				b.text.height = std::round(b.video_width * 9.0f / 16.0f); // 16:9, shown also before (or without) its picture
				break;
			default:
				LayoutText(b.text, width, 22.5f);
				break;
			}
			b.y = y + top; // not on whole pixels: only a line's baseline is
			b.h = b.kind == ArticleBlock::kNote || b.kind == ArticleBlock::kImage || b.kind == ArticleBlock::kVideo ? b.text.height : b.text.exact;
			y = b.y + b.h + bottom;
		}
		l.article_height = y;
	}

	void OpenArticle(const int index)
	{
		Launcher& l = g_launcher;
		if (index < 0 || index >= static_cast<int>(l.articles.size()))
		{
			return;
		}
		l.article_index = index;
		l.article_blocks.clear();
		l.article_pictures.clear();
		l.article_height = 0.0f;
		l.article_loading = true;
		l.article_failed = false;
		l.article_scroll.offset = l.article_scroll.target = 0.0f;
		const int request = ++l.article_request;
		SetPage(Page::Article, true);
		const std::wstring file = l.articles[index].file;
		const HWND hwnd = l.hwnd;
		std::thread([hwnd, file, request]()
			{
				auto* result = new TextResult;
				result->request = request;
				result->ok = !file.empty() && GetText(file, result->text);
				if (!PostMessageW(hwnd, kMsgArticle, 0, reinterpret_cast<LPARAM>(result)))
				{
					delete result;
				}
			}).detach();
	}

	void ArticleArrived(TextResult* result)
	{
		Launcher& l = g_launcher;
		if (result->request != l.article_request || l.article_index < 0)
		{
			delete result; // another article was opened meanwhile
			return;
		}
		l.article_loading = false;
		if (!result->ok)
		{
			l.article_failed = true;
			ArticleBlock summary, failed;
			summary.text.runs.push_back(Run(l.articles[l.article_index].summary, kFontUI, 15.0f, kArticleText));
			failed.text.runs.push_back(Run(L"The full article could not be loaded. Is the PC online?", kFontUI, 15.0f, kDimText));
			l.article_blocks = { summary, failed };
		}
		else
		{
			l.article_blocks = ParseArticle(result->text);
			std::vector<std::wstring> images;
			for (const ArticleBlock& b : l.article_blocks)
			{
				if (b.kind == ArticleBlock::kImage || b.kind == ArticleBlock::kVideo)
				{
					images.push_back(b.image);
				}
			}
			LoadPictures(images);
		}
		delete result;
		LayoutArticle();
	}

	void ImageArrived(ImageResult* result)
	{
		Launcher& l = g_launcher;
		l.pictures[result->path] = DecodePicture(result->bytes);
		l.scaled.clear(); // its keys are the pictures' addresses
		for (const Article& a : l.articles)
		{
			if (a.image == result->path)
			{
				l.news_cards.erase(a.id); // drawn again, with it
			}
		}
		l.article_pictures.clear();
		delete result;
		if (!l.article_blocks.empty())
		{
			LayoutArticle();
		}
	}

	// ------------------------------------------------------------------------------------------
	// Starting the game
	// ------------------------------------------------------------------------------------------

	bool StartGame(const HWND hwnd, const bool multiplayer)
	{
		const std::wstring exe = g_launcher.folder + L"\\" + (multiplayer ? kMPExe : kSPExe);
		if (!PathFileExistsW(exe.c_str()))
		{
			const std::wstring msg = L"Could not find " + exe + L"\n\nThe launcher must be in the MovieDuels game folder.";
			MessageBoxW(hwnd, msg.c_str(), L"MovieDuels", MB_OK | MB_ICONERROR);
			return false;
		}

		// "+set" on the command line overrides the values in the configs (they are the configs' own values unless
		// SETTINGS changed them, and then it wrote them into the configs too)
		std::wstring cmd = L"\"" + exe + L"\"";
		for (const auto& kv : GameConfigValues(multiplayer))
		{
			cmd += L" +set " + std::wstring(kv.first.begin(), kv.first.end()) + L" " + std::wstring(kv.second.begin(), kv.second.end());
		}

		SetEnvironmentVariableW(kLauncherEnv, kLauncherToken); // the game inherits it: lets a release build start

		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi = {};
		std::wstring cmd_buffer = cmd; // CreateProcessW may write into it
		if (!CreateProcessW(exe.c_str(), &cmd_buffer[0], nullptr, nullptr, FALSE, 0, nullptr, g_launcher.folder.c_str(), &si, &pi))
		{
			MessageBoxW(hwnd, (L"Could not start " + exe).c_str(), L"MovieDuels", MB_OK | MB_ICONERROR);
			return false;
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}

	// Writes the dedicated server batch file (IDR_SERVER_BAT) to %TEMP%\<kServerBat>. Empty string on failure.
	std::wstring WriteServerBatToTemp()
	{
		const void* bytes;
		DWORD size;
		wchar_t temp[MAX_PATH] = {};
		if (!GetResourceBytes(IDR_SERVER_BAT, &bytes, &size) || !GetTempPathW(MAX_PATH, temp))
		{
			return {};
		}
		const std::wstring file = std::wstring(temp) + kServerBat;
		const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return {};
		}
		// cmd wants CR LF
		std::string text;
		for (const char* c = static_cast<const char*>(bytes); c < static_cast<const char*>(bytes) + size; c++)
		{
			if (*c != '\r')
			{
				text += *c == '\n' ? "\r\n" : std::string(1, *c);
			}
		}
		DWORD written = 0;
		const bool ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && written == text.size();
		CloseHandle(h);
		if (!ok)
		{
			DeleteFileW(file.c_str());
			return {};
		}
		return file;
	}

	// Runs the dedicated server batch file in a console window of its own. The batch file is built into the launcher
	// (IDR_SERVER_BAT, texts/Launcher-Server.bat) so players do not see or edit it: it is written to %TEMP% and run with
	// the game folder as the current folder. It restarts the server when it crashes; closing its window stops it.
	// config: the cfg the server execs (SET UP A SERVER: Launcher-Host.cfg); internet: dedicated 2, else 1 (LAN). The
	// bat reads both from MD_SERVER_CFG / MD_SERVER_DED, which the server's cmd inherits.
	bool StartServer(const HWND hwnd, const std::wstring& config, const bool internet)
	{
		const std::wstring dedExe = g_launcher.folder + L"\\" + kDedExe;
		if (!PathFileExistsW(dedExe.c_str()))
		{
			const std::wstring msg = L"Could not find " + dedExe + L"\n\nThe launcher must be in the MovieDuels game folder.";
			MessageBoxW(hwnd, msg.c_str(), L"MovieDuels", MB_OK | MB_ICONERROR);
			return false;
		}
		const std::wstring bat = WriteServerBatToTemp();
		if (bat.empty())
		{
			MessageBoxW(hwnd, L"Could not write the server batch file to the temp folder.", L"MovieDuels", MB_OK | MB_ICONERROR);
			return false;
		}
		wchar_t comspec[MAX_PATH] = {};
		const DWORD len = GetEnvironmentVariableW(L"ComSpec", comspec, MAX_PATH);
		if (len == 0 || len >= MAX_PATH)
		{
			comspec[0] = L'\0';
			if (GetSystemDirectoryW(comspec, MAX_PATH) == 0)
			{
				return false;
			}
			wcscat_s(comspec, L"\\cmd.exe");
		}
		// cmd /c ""<bat>"": the outer quotes are cmd's, the inner ones keep the spaces in the path
		std::wstring cmd = L"\"" + std::wstring(comspec) + L"\" /c \"\"" + bat + L"\"\"";
		SetEnvironmentVariableW(kLauncherEnv, kLauncherToken); // the server inherits it, as the game does
		SetEnvironmentVariableW(L"MD_SERVER_CFG", config.c_str());
		SetEnvironmentVariableW(L"MD_SERVER_DED", internet ? L"2" : L"1");
		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi = {};
		if (!CreateProcessW(comspec, &cmd[0], nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, g_launcher.folder.c_str(), &si, &pi))
		{
			MessageBoxW(hwnd, (L"Could not start the server (" + bat + L")").c_str(), L"MovieDuels", MB_OK | MB_ICONERROR);
			return false;
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		return true;
	}

	// SINGLEPLAYER / Start multiplayer: start the game and close
	void Play(const bool multiplayer)
	{
		PlaySfx(IDR_SND_CLICK, true); // the launcher closes right after
		if (StartGame(g_launcher.hwnd, multiplayer))
		{
			DestroyWindow(g_launcher.hwnd);
		}
	}

	void MusicToggle()
	{
		Launcher& l = g_launcher;
		l.settings.music = !l.settings.music;
		SaveSettings();
		PlaySfx(IDR_SND_CLICK);
		if (l.settings.music)
		{
			StartMusic(l.hwnd);
		}
		else
		{
			StopMusic();
		}
	}

	// an option changed: remember it (renderer, display, resolution, controller also go into the game's configs)
	void OptionChanged(const bool game_config)
	{
		PlaySfx(IDR_SND_CLICK);
		SaveSettings();
		if (game_config)
		{
			SaveGameConfig();
		}
	}

	// what the launcher does once it is open: check the files of a newly installed update, look for an update and
	// for news
	void StartUp()
	{
		Launcher& l = g_launcher;
		if (l.settings.last_update > UpdateNumber() && l.md_update > l.settings.last_update)
		{
			CheckNewFiles();
		}
		else if (l.settings.last_update != l.md_update)
		{
			l.settings.last_update = l.md_update; // the first run: nothing to compare with
			SaveSettings();
		}
		if (l.settings.check_updates)
		{
			LookForUpdate(false);
		}
		LoadNews();
	}

	// ------------------------------------------------------------------------------------------
	// PLAY: the bars, the modes, the emblem
	// ------------------------------------------------------------------------------------------

	float EaseInOut(const float q)
	{
		return q * q * (3.0f - 2.0f * q);
	}

	// draws an image over r, filling it and cut to it (WPF Stretch UniformToFill), at an opacity; corner: from its top
	// left (a WPF image wider than its place), else its middle
	void DrawCover(Gdiplus::Bitmap* image, const RectF& r_in, const float opacity, const bool corner = false)
	{
		if (!image)
		{
			return;
		}
		const RectF r = Moved(r_in);
		const float iw = static_cast<float>(image->GetWidth()), ih = static_cast<float>(image->GetHeight());
		const float k = (std::max)(r.Width / iw, r.Height / ih);
		const float sw = r.Width / k, sh = r.Height / k;
		DrawScaled(image, r, corner ? 0.0f : (iw - sw) / 2.0f, corner ? 0.0f : (ih - sh) / 2.0f, sw, sh, opacity * g_alpha);
	}

	// the fill of the bars while the new files are checked: a lightsaber blade from the emblem outwards, cut to the
	// bars' shape
	void DrawFill(const float opacity)
	{
		Launcher& l = g_launcher;
		if (opacity <= 0.0f || l.bar_mask.empty())
		{
			return;
		}
		const float p = (std::max)(0.0f, (std::min)(1.0f, l.fill_shown));
		const float left_w = (kBarLeftEnd - kBarLeft) * p, right_w = (kBarRightEnd - kBarRight) * p;
		// the glow under the blades (WPF BlurEffect 22)
		if (l.blade_glow.GetA() && p > 0.0f)
		{
			g_alpha = opacity;
			BlurredBox(RectF(kBarLeftEnd - left_w, 547.0f, left_w, 22.0f), 0.0f, l.blade_glow, 22.0f);
			BlurredBox(RectF(kBarRight, 547.0f, right_w, 22.0f), 0.0f, l.blade_glow, 22.0f);
			g_alpha = 1.0f;
		}
		const Gdiplus::Rect& br = l.bar_rect;
		const float s = l.scale;
		const int lx0 = static_cast<int>((kBarLeftEnd - left_w - kBarLeft) * s), lx1 = static_cast<int>((kBarLeftEnd - kBarLeft) * s);
		const int rx0 = static_cast<int>((kBarRight - kBarLeft) * s), rx1 = static_cast<int>((kBarRight + right_w - kBarLeft) * s);
		const Color c = l.blade, white(255, 255, 255, 255);
		const Color dark(255, static_cast<BYTE>(c.GetR() * 0.62f), static_cast<BYTE>(c.GetG() * 0.62f), static_cast<BYTE>(c.GetB() * 0.62f));
		const Color bright = Mix(c, white, 0.3f);
		const Pixels area = Visible(br.X, br.Y, br.Width, br.Height);
		for (int y = area.y0; y < area.y1; y++)
		{
			// the blade's colour with a dark edge and a bright middle line
			const float v = static_cast<float>(y - br.Y) / (std::max)(1, br.Height - 1);
			const Color col = v < 0.32f ? Mix(dark, c, v / 0.32f) : v < 0.5f ? Mix(c, bright, (v - 0.32f) / 0.18f)
				: v < 0.68f ? Mix(bright, c, (v - 0.5f) / 0.18f) : Mix(c, dark, (v - 0.68f) / 0.32f);
			const BYTE* mask = l.bar_mask.data() + static_cast<size_t>(y - br.Y) * br.Width;
			for (const auto& part : { std::pair<int, int>(lx0, lx1), std::pair<int, int>(rx0, rx1) })
			{
				for (int x = (std::max)(part.first, area.x0 - br.X); x < (std::min)(part.second, area.x1 - br.X); x++)
				{
					Put(PixelAt(br.X + x, y), col, static_cast<int>(mask[x] * opacity));
				}
			}
		}
	}

	void DrawRing(const float cx, const float cy, const float radius, const Color& c, const float width)
	{
		const Gdiplus::Pen pen(Alpha(c, g_alpha), width);
		Gdiplus::Graphics& g = G();
		g.DrawEllipse(&pen, cx - radius, cy - radius + g_dy, radius * 2, radius * 2);
		g.Flush(Gdiplus::FlushIntentionSync);
	}

	// the emblem's pulse: a soft ring, strongest at 78% of its radius
	void DrawPulse(const float cx, const float cy, const float radius, const Color& c, const float opacity)
	{
		const float s = g_launcher.scale, x = cx * s, y = cy * s, r = radius * s;
		const Pixels p = Visible(static_cast<int>(x - r), static_cast<int>(y - r), static_cast<int>(r * 2.0f) + 2, static_cast<int>(r * 2.0f) + 2);
		for (int py = p.y0; py < p.y1; py++)
		{
			for (int px = p.x0; px < p.x1; px++)
			{
				const float dx = px + 0.5f - x, dy = py + 0.5f - y, q = std::sqrt(dx * dx + dy * dy) / r;
				if (q > 0.62f && q < 1.0f)
				{
					const float k = q < 0.78f ? (q - 0.62f) / 0.16f : (1.0f - q) / 0.22f;
					Put(PixelAt(px, py), c, static_cast<int>(k * opacity * c.GetA() + 0.5f));
				}
			}
		}
	}

	void DrawEmblem()
	{
		Launcher& l = g_launcher;
		const float cx = 544.0f, cy = 558.0f;
		const float t = static_cast<float>(Now() - l.emblem_since) / 1000.0f;
		const bool slow = l.emblem == Emblem::Available || l.emblem == Emblem::Warning;
		if (slow || (l.emblem == Emblem::Ready && t < 3.6f))
		{
			// the pulse, red: slow and forever; missing files: the same in amber, without ripples; ready: three quick teal
			// ones
			const float half = slow ? 0.9f : 0.6f;
			const float way = std::fmod(t, half * 2.0f) / half;
			const float pulse = 0.2f + 0.8f * std::sin((way <= 1.0f ? way : 2.0f - way) * 1.5707963f);
			DrawPulse(cx, cy, 44.0f, l.emblem == Emblem::Warning ? Color(230, 255, 170, 40)
				: l.emblem == Emblem::Available ? Color(217, 255, 40, 50) : Color(217, 50, 240, 210), pulse * g_alpha);
			if (l.emblem == Emblem::Available)
			{
				// two ripples
				for (int i = 0; i < 2; i++)
				{
					const float rt = t - i * 0.9f;
					if (rt < 0.0f)
					{
						continue;
					}
					const float q = std::fmod(rt, 1.8f) / 1.8f;
					DrawRing(cx, cy, 39.0f * (1.0f + 0.55f * q), Alpha(Color(204, 255, 70, 80), 0.75f * (1.0f - q)), 2.0f * (1.0f + 0.55f * q));
				}
			}
		}
		if (l.emblem == Emblem::Checking)
		{
			// a gold arc turns while the launcher looks for an update
			Gdiplus::Pen round(Alpha(kGoldText, g_alpha), 2.5f);
			round.SetStartCap(Gdiplus::LineCapRound);
			round.SetEndCap(Gdiplus::LineCapRound);
			Gdiplus::Graphics& g = G();
			g.DrawArc(&round, cx - 42.0f, cy - 42.0f + g_dy, 84.0f, 84.0f, std::fmod(t * 360.0f, 360.0f) - 90.0f, 80.0f);
			g.Flush(Gdiplus::FlushIntentionSync);
		}
		if (l.shock_start)
		{
			const float q = static_cast<float>(Now() - l.shock_start) / 950.0f;
			if (q < 1.0f)
			{
				DrawRing(cx, cy, 40.0f * (0.9f + 4.6f * q), Alpha(Color(255, 47, 214, 191), 1.0f - q), 3.0f);
			}
		}
		Hot(RectF(504.0f, 518.0f, 80.0f, 80.0f), L"emblem", EmblemClick, EmblemTip());
	}

	void DrawPlayControls()
	{
		Launcher& l = g_launcher;
		const bool play = l.page == Page::Play;
		if (l.checking_files)
		{
			// what the bars show while the new files are checked
			const auto status = [](const std::wstring& text, const FontId font, const float size, const Color& c, const float x, const float y)
				{
					const std::wstring shown = Fitting(text, font, size, 360.0f);
					DrawLabelAt(shown, font, size, x + (360.0f - TextWidth(font, size, shown)) / 2.0f, y, Lit::No, c);
				};
			status(l.status_left, kFontUISemi, 14.0f, kWhiteText, 140.0f, 549.0f);
			status(l.status_right, kFontUI, 13.0f, Color(235, 249, 249, 249), 588.0f, 550.0f);
		}
		else
		{
			const float a = g_alpha;
			g_alpha *= l.modes_fade.value;
			if (play)
			{
				const RectF single(140.0f, 544.0f, 360.0f, 28.0f), multi(588.0f, 544.0f, 360.0f, 28.0f);
				const bool sp = Hot(single, L"single", []() { Play(false); });
				const bool mp = Hot(multi, L"multi", []()
					{
						PlaySfx(IDR_SND_CLICK);
						if (!HasMultiplayer())
						{
							ShowToast(L"Multiplayer is coming soon.");
							return;
						}
						SetPage(Page::Multiplayer, true);
					}, HasMultiplayer() ? L"" : L"Multiplayer is unavailable.");
				DrawLabel(L"SINGLEPLAYER", single, 20.0f, sp, IsDown(L"single"));
				if (HasMultiplayer())
				{
					DrawLabel(L"MULTIPLAYER", multi, 20.0f, mp, IsDown(L"multi"));
				}
				else
				{
					// a lock before the word
					const float w = R(TextWidth(kFontLabel, 20.0f, L"MULTIPLAYER")), x = multi.X + R((multi.Width - w - 18.0f) / 2.0f);
					DrawLabel(L"MULTIPLAYER", RectF(x + 18.0f, multi.Y, w, multi.Height), 20.0f, mp, IsDown(L"multi"));
					const Color c = mp ? kGoldText : kWhiteText;
					const float y = multi.Y + 7.5f;
					Gdiplus::GraphicsPath bow;
					bow.AddLine(x + 3.0f, y + 6.0f + g_dy, x + 3.0f, y + 4.0f + g_dy);
					bow.AddArc(x + 3.0f, y + 0.5f + g_dy, 7.0f, 7.0f, 180.0f, 180.0f);
					bow.AddLine(x + 10.0f, y + 4.0f + g_dy, x + 10.0f, y + 6.0f + g_dy);
					const Gdiplus::Pen pen(Alpha(c, g_alpha), 1.6f);
					G().DrawPath(&pen, &bow);
					G().Flush(Gdiplus::FlushIntentionSync);
					FillRound(RectF(x + 1.0f, y + 6.0f, 11.0f, 8.0f), 1.6f, c);
				}
			}
			g_alpha = a;
		}
		if (play)
		{
			DrawEmblem();
			// the reminder above the emblem: missing files (amber, always) or a new update (red, until its window was opened)
			const bool missing = FilesMissing();
			if ((missing || (UpdateAvailable() && !l.chip_dismissed)) && !l.sheet_open)
			{
				const std::wstring text = missing ? ProblemText() + ProblemClick() : l.latest.title + L" is out! Click to see what's new.";
				const float w = PillWidth(text, 14.0f);
				const RectF r(R((kUnitW - w) / 2.0f), 484.0f, w, 28.0f);
				Hot(r, L"chip", EmblemClick);
				SoftBox(r, 14.0f, missing ? Color(153, 224, 138, 26) : Color(153, 224, 38, 46), 14.0f);
				DrawBox(r, 14.0f, missing ? Color(255, 224, 138, 26) : Color(255, 214, 34, 43), missing ? Color(255, 156, 85, 8) : Color(255, 150, 17, 26),
					Color(77, 255, 255, 255));
				DrawLine(text, kFontUISemi, 13.0f, Color(255, 255, 255, 255), r, 1);
			}
		}
	}

	// ------------------------------------------------------------------------------------------
	// The top: the pages, the social icons, the window buttons
	// ------------------------------------------------------------------------------------------

	// The icon's size and turn at a time after the mouse came (over) or left: it pops to 1.28 and settles at 1.14 with a
	// small swing; going back takes 150 ms. True while it still moves.
	bool IconPop(IconState& i, const ULONGLONG now)
	{
		const float t = static_cast<float>(now - i.since) / 1000.0f;
		if (!i.over)
		{
			const float q = (std::min)(1.0f, t / 0.15f);
			i.scale = i.from + (1.0f - i.from) * q;
			i.angle = 0.0f;
			return q < 1.0f;
		}
		if (t < 0.18f)
		{
			const float q = t / 0.18f;
			i.scale = i.from + (1.28f - i.from) * q;
			i.angle = -6.0f * q;
			return true;
		}
		const float q = (std::min)(1.0f, (t - 0.18f) / 0.24f), left = 1.0f - q;
		const float back = 1.0f - (left * left * left - left * 0.6f * std::sin(left * 3.14159265f)); // BackEase, amplitude 0.6
		i.scale = 1.28f + (1.14f - 1.28f) * back;
		i.angle = -6.0f * left;
		return q < 1.0f;
	}

	bool IconsMoving()
	{
		const ULONGLONG now = Now();
		for (const IconState& i : g_launcher.icon_state)
		{
			if (now - i.since < (i.over ? 420u : 150u) + 40u)
			{
				return true;
			}
		}
		return false;
	}

	void DrawIcon(const int index, const bool hover)
	{
		Launcher& l = g_launcher;
		IconState& state = l.icon_state[index];
		const ULONGLONG now = Now();
		if (state.over != hover)
		{
			state.from = state.scale;
			state.over = hover;
			state.since = now;
			StartTimer();
		}
		const bool moving = IconPop(state, now);
		if (!hover && !moving)
		{
			BlitLayer(l.icon_small[index]);
			return;
		}
		Glow& big = l.icon_big[index];
		if (!big.bitmap || state.drawn_scale != state.scale || state.drawn_angle != state.angle || state.drawn_glow != hover)
		{
			state.drawn_scale = state.scale;
			state.drawn_angle = state.angle;
			state.drawn_glow = hover;
			const float cx = R(32.0f + 30.0f * index) + R(3.0f) + 12.0f, cy = R(15.0f) + 12.0f;
			DrawKept(big, RectF(cx - 32.0f, cy - 32.0f, 64.0f, 64.0f), [&]()
				{
					const auto draw = [&]()
						{
							Gdiplus::Graphics& g = *g_canvas.g;
							const Gdiplus::GraphicsState saved = g.Save();
							g.TranslateTransform(cx, cy);
							g.RotateTransform(state.angle);
							g.ScaleTransform(state.scale, state.scale);
							DrawStretched(g, l.icon[index].get(), RectF(-12.0f, -12.0f, 24.0f, 24.0f), hover ? 1.0f : 0.85f);
							g.Restore(saved);
							g.Flush(Gdiplus::FlushIntentionSync);
						};
					draw();
					if (hover)
					{
						// its own shape, blurred, behind it
						mdtext::Mask soft;
						soft.w = g_canvas.w;
						soft.h = g_canvas.h;
						const size_t count = static_cast<size_t>(soft.w) * soft.h;
						std::vector<float> a(count);
						for (size_t p = 0; p < count; p++)
						{
							a[p] = g_canvas.bits[p * 4 + 3] / 255.0f;
						}
						Blur(a, soft.w, soft.h, 12.0f * l.scale * kBlurSigma, 0.0f);
						soft.a.resize(count);
						for (size_t p = 0; p < count; p++)
						{
							soft.a[p] = static_cast<BYTE>(a[p] * 255.0f + 0.5f);
						}
						memset(g_canvas.bits, 0, count * 4);
						PutMask(soft, g_canvas.x, g_canvas.y, Linear(kGlow), 1.0f);
						draw();
					}
				});
		}
		BlitLayer(big);
	}

	void DrawNav()
	{
		Launcher& l = g_launcher;
		struct Nav
		{
			const wchar_t* text;
			float x, w;
			Page page;
		};
		const Nav navs[] = { { L"PLAY", 62.0f, 100.0f, Page::Play },{ L"NEWS", 178.0f, 100.0f, Page::News },
			{ L"ABOUT", 790.0f, 100.0f, Page::About },{ L"SETTINGS", 905.0f, 120.0f, Page::Settings } };
		const int unread = UnreadNews();
		for (const Nav& n : navs)
		{
			const RectF r(R(n.x), R(59.0f), n.w, 28.0f);
			const bool on = n.page == Page::Play ? l.page == Page::Play || l.page == Page::Multiplayer || l.page == Page::ServerSetup
				: n.page == Page::News ? l.page == Page::News || l.page == Page::Article : l.page == n.page;
			bool dot = false;
			std::wstring tip;
			if (n.page == Page::Play && UpdateAvailable() && !on)
			{
				dot = true;
				tip = l.latest.title + L" is out!";
			}
			if (n.page == Page::News && unread > 0)
			{
				dot = true;
				tip = unread == 1 ? L"1 new article" : std::to_wstring(unread) + L" new articles";
			}
			const Page target = n.page;
			const bool hover = Hot(r, std::wstring(L"nav") + n.text, [target]()
				{
					if (target != g_launcher.page)
					{
						SetPage(target);
					}
				}, tip);
			Color colour = kWhiteText;
			if (n.page == Page::News && unread > 0)
			{
				// the NEWS button flashes while there are articles a player hasn't seen
				const float q = std::fmod(static_cast<float>(Now() - l.start_tick) / 1100.0f, 1.0f);
				colour = Mix(kWhiteText, kGoldText, 0.5f - 0.5f * std::cos(q * 6.2831853f));
			}
			DrawLabel(n.text, r, 19.0f, hover || on, IsDown(std::wstring(L"nav") + n.text), colour);
			if (on)
			{
				const RectF line(r.X + 12.0f, r.Y + r.Height - 2.0f, r.Width - 24.0f, 2.0f);
				SoftBox(line, 1.0f, kGlow, 12.0f);
				FillRound(line, 1.0f, kGoldText);
			}
			if (dot)
			{
				const RectF d(r.X + r.Width - 20.0f, r.Y + 2.0f, 10.0f, 10.0f);
				SoftBox(d, 5.0f, kRed, 10.0f);
				FillRound(d, 5.0f, kRed);
			}
		}

		// the social icons top left: under the mouse they pop up, with the gold glow
		const wchar_t* tips[5] = { L"ModDB", L"Nexus Mods", L"Discord", L"YouTube", L"JKHub" };
		const wchar_t* urls[5] = { kUrlModDB, kUrlNexus, kUrlDiscord, kUrlYouTube, kUrlJKHub };
		for (int i = 0; i < 5; i++)
		{
			const std::wstring url = urls[i];
			DrawIcon(i, Hot(RectF(32.0f + 30.0f * i, 12.0f, 30.0f, 30.0f), std::wstring(L"icon") + tips[i], [url]() { OpenUrl(url); }, tips[i]));
		}
	}

	void DrawWindowButtons()
	{
		Launcher& l = g_launcher;
		const float xs[3] = { 978.0f, 1006.0f, 1034.0f };
		const wchar_t* keys[3] = { L"wmusic", L"wmin", L"wclose" };
		const wchar_t* tips[3] = { L"Music", L"Minimise", L"Close" };
		for (int i = 0; i < 3; i++)
		{
			const float x = xs[i], y = 16.0f;
			std::function<void()> click;
			if (i == 0)
			{
				click = MusicToggle;
			}
			else if (i == 1)
			{
				click = []() { PlaySfx(IDR_SND_CLICK); ShowWindow(g_launcher.hwnd, SW_MINIMIZE); };
			}
			else
			{
				click = []() { PlaySfx(IDR_SND_BACK, true); DestroyWindow(g_launcher.hwnd); };
			}
			const bool hover = Hot(RectF(x, y, 22.0f, 22.0f), keys[i], click, tips[i], false);
			// drawn once for each look
			Glow& kept = l.window_buttons[i][(hover ? 1 : 0) + (i == 0 && !l.settings.music ? 2 : 0)];
			if (!kept.bitmap)
			{
				const Color c = hover ? kGoldBright : kGold;
				const bool music = l.settings.music;
				DrawKept(kept, RectF(x - 1.0f, y - 1.0f, 24.0f, 24.0f), [&]()
					{
						Gdiplus::Graphics& g = G();
						const Gdiplus::SolidBrush fill(Color(150, 0, 0, 0));
						g.FillEllipse(&fill, x + 1.0f, y + 1.0f, 20.0f, 20.0f);
						const Gdiplus::Pen ring(c, 2.0f);
						g.DrawEllipse(&ring, x + 1.0f, y + 1.0f, 20.0f, 20.0f);
						if (i == 0)
						{
							// a speaker: waves when the music is on, a cross when it is off
							Strokes({ { { 5.5f, 9.0f }, { 8.5f, 9.0f }, { 12.0f, 6.0f }, { 12.0f, 16.0f }, { 8.5f, 13.0f }, { 5.5f, 13.0f } } }, x, y, c, 1.5f, false, true);
							if (music)
							{
								const Gdiplus::Pen wave(c, 1.5f);
								g.DrawArc(&wave, x + 14.0f - 2.4495f - 3.5f, y + 7.5f, 7.0f, 7.0f, -45.58f, 91.17f);
								g.DrawArc(&wave, x + 15.5f - 4.1533f - 6.5f, y + 4.5f, 13.0f, 13.0f, -50.28f, 100.57f);
							}
							else
							{
								Strokes({ { { 14.0f, 9.0f }, { 18.0f, 13.0f } }, { { 18.0f, 9.0f }, { 14.0f, 13.0f } } }, x, y, c, 1.5f, false);
							}
						}
						else if (i == 1)
						{
							Strokes({ { { 6.0f, 11.0f }, { 16.0f, 11.0f } } }, x, y, c, 2.0f, false);
						}
						else
						{
							Strokes({ { { 6.5f, 6.5f }, { 15.5f, 15.5f } }, { { 15.5f, 6.5f }, { 6.5f, 15.5f } } }, x, y, c, 2.0f, false);
						}
					});
			}
			BlitLayer(kept);
		}
	}

	// ------------------------------------------------------------------------------------------
	// NEWS
	// ------------------------------------------------------------------------------------------

	Gdiplus::Bitmap* Picture(const std::wstring& path)
	{
		const auto found = g_launcher.pictures.find(path);
		return found != g_launcher.pictures.end() ? found->second.get() : nullptr;
	}

	// changes every pixel of the canvas by a factor of its place (0..1)
	template <class F> void Fade(const F& factor)
	{
		for (int y = 0; y < g_canvas.h; y++)
		{
			BYTE* p = g_canvas.bits + static_cast<size_t>(y) * g_canvas.w * 4;
			for (int x = 0; x < g_canvas.w; x++, p += 4)
			{
				const int k = static_cast<int>(factor(x + g_canvas.x, y + g_canvas.y) * 256.0f + 0.5f);
				if (k < 256)
				{
					for (int i = 0; i < 4; i++)
					{
						p[i] = static_cast<BYTE>(p[i] * k >> 8);
					}
				}
			}
		}
	}

	// cuts the canvas to a rounded box (units)
	void CutRound(const RectF& r, const float radius)
	{
		const RectF box = BoxPixels(r);
		const float hw = box.Width / 2.0f, hh = box.Height / 2.0f;
		Fade([&](const int x, const int y) { return Covered(x + 0.5f - box.X - hw, y + 0.5f - box.Y - hh, hw, hh, radius * g_launcher.scale); });
	}

	constexpr float kNewsTop = 116.0f, kNewsHeight = 450.0f, kCardWidth = 548.0f;

	// a card of the gallery: the picture fading into it, TAG  DATE, the title and the summary
	void DrawNewsCard(const Article& a, const bool fresh)
	{
		const RectF card(0.0f, kNewsTop, kCardWidth, kNewsHeight);
		const float edge = Edge(2.0f), inner = card.Width - edge * 2.0f, top = R(card.Y) + edge, bottom = R(card.Y + card.Height) - edge;
		const Color back(255, 11, 11, 13);
		FillRect(card, back);
		DrawCover(Picture(a.image), RectF(edge, top, inner, 318.0f), 1.0f, true);
		// the picture fades into the card
		const float fade = top + 168.0f, fade_h = 160.0f * 0.88f;
		RoundBox(BoxPixels(RectF(edge, fade, inner, fade_h)), 0.0f, Color(0, 11, 11, 13), back);
		FillRect(RectF(edge, fade + fade_h, inner, bottom - fade - fade_h), back);
		CutRound(RectF(edge / 2.0f, top - edge / 2.0f, card.Width - edge, card.Height - edge), 12.0f);
		if (fresh)
		{
			const float w = R(TextWidth(kFontUIBold, 11.0f, L"NEW"));
			const RectF pill(edge + 14.0f, top + 14.0f, w + 20.0f, R(LineHeight(kFontUIBold, 11.0f) + 6.0f));
			FillRound(pill, 12.0f, kRed);
			DrawAt(L"NEW", kFontUIBold, 11.0f, Color(255, 255, 255, 255), pill.X + 10.0f, pill.Y + R(3.0f - 0.01f));
		}
		// the words stand at the bottom
		const float x = edge + 20.0f, w = inner - 40.0f;
		const TextBox title = MakeText(a.title, kFontLabel, 22.0f, kWhiteText, w);
		TextBox summary = MakeText(a.summary, kFontUI, 14.0f, Color(255, 207, 207, 210), w, 19.5f);
		CutText(summary, 6, w);
		TextBox meta;
		meta.runs.push_back(Run(Upper(a.tag), kFontUISemi, 11.0f, kGoldText));
		meta.runs.push_back(Run(L"   " + Upper(a.date), kFontUI, 11.0f, kDimText));
		LayoutText(meta, w);
		float y = bottom - R(15.0f) - (R(6.0f + summary.exact) - R(6.0f));
		DrawText(summary, x, y);
		y -= 6.0f + title.height;
		DrawText(title, x, y);
		y -= R(5.0f) + meta.height;
		DrawText(meta, x, y);
	}

	void DrawNewsPage()
	{
		Launcher& l = g_launcher;
		const RectF page(4.0f, kNewsTop, 1080.0f, kNewsHeight);
		if (l.articles.empty())
		{
			const std::wstring text = l.news_loading || !l.news_loaded ? L"Looking for news..."
				: l.news_failed ? L"Could not load the news. Is the PC online?" : L"No news yet.";
			const bool retry = l.news_loaded && !l.news_loading;
			const float y = page.Y + (page.Height - 21.5f - (retry ? 48.0f : 0.0f)) / 2.0f;
			const float tw = TextWidth(kFontUI, 14.5f, text);
			DrawAt(text, kFontUI, 14.5f, kDimText, page.X + (page.Width - tw) / 2.0f, y);
			if (retry)
			{
				const float w = PillWidth(L"Try again", 16.0f);
				GhostButton(RectF(R(kUnitW / 2.0f - w / 2.0f), R(y + 21.5f + 14.0f), w, 34.0f), L"Try again", L"newsretry", []()
					{
						PlaySfx(IDR_SND_CLICK);
						LoadNews();
					});
			}
			return;
		}
		l.news_scroll.max = NewsMax();
		l.news_scroll.view = Moved(page);
		const RectF saved = g_clip;
		RectF::Intersect(g_clip, g_clip, Moved(page));
		Hot(page, L"newsarea", nullptr, L"", false);

		// the gallery fades out at both ends: what is behind them comes back over the cards
		// (from the first card's edge, or from the page's when the gallery is moved)
		const float first = page.X + 28.0f - l.news_scroll.offset, last = first + (l.articles.size() - 1) * kCardStep + kCardWidth;
		const int left = Px((std::max)(page.X, first)), right = Px((std::min)(page.X + page.Width, last));
		const float fade_width = (std::max)(1.0f, (right - left) * 0.0185f);
		const int fade = static_cast<int>(std::ceil(fade_width));
		const Pixels area = Visible(left, Px(page.Y + g_dy) - Px(20.0f), right - left, Px(page.Height) + Px(40.0f));
		const int rows = area.Empty() ? 0 : area.y1 - area.y0;
		std::vector<BYTE>& behind = l.news_behind;
		behind.resize(static_cast<size_t>(fade) * rows * 8);
		for (int y = 0; y < rows; y++)
		{
			memcpy(behind.data() + static_cast<size_t>(y) * fade * 8, PixelAt(area.x0, area.y0 + y), static_cast<size_t>(fade) * 4);
			memcpy(behind.data() + static_cast<size_t>(y) * fade * 8 + static_cast<size_t>(fade) * 4, PixelAt(area.x1 - fade, area.y0 + y), static_cast<size_t>(fade) * 4);
		}

		for (size_t i = 0; i < l.articles.size(); i++)
		{
			const Article& a = l.articles[i];
			const float x = page.X + 28.0f + i * kCardStep - l.news_scroll.offset;
			if (x > page.X + page.Width || x + kCardWidth < page.X)
			{
				l.news_cards.erase(a.id); // out of view: its pictures are drawn again when it comes back
				continue;
			}
			const RectF card(x, page.Y, kCardWidth, page.Height);
			const int index = static_cast<int>(i);
			const bool hover = Hot(card, L"news" + a.id, [index]()
				{
					if (!g_launcher.news_dragged)
					{
						PlaySfx(IDR_SND_CLICK);
						OpenArticle(index);
					}
				});
			// drawn once, then copied with its edge: moving the gallery costs little
			const bool fresh = l.fresh_news.count(a.id) > 0;
			NewsCard& kept = l.news_cards[a.id];
			const void* picture = Picture(a.image);
			if (kept.picture != picture || kept.fresh != fresh)
			{
				kept = NewsCard();
				kept.picture = picture;
				kept.fresh = fresh;
			}
			Glow& look = kept.look;
			if (!look.bitmap)
			{
				DrawKept(look, RectF(0.0f, kNewsTop, kCardWidth, kNewsHeight), [&]() { DrawNewsCard(a, fresh); });
			}
			if (hover)
			{
				SoftBox(card, 12.0f, Alpha(kGlow, 0.55f), 10.0f);
			}
			Blit(look.bitmap.get(), Px(x) + look.x, look.y + Px(g_dy), g_alpha);
			const float edge = Edge(2.0f);
			const Color line = hover ? kGoldText : Color(224, 255, 255, 255);
			RoundBox(BoxPixels(card), (12.0f + edge / 2.0f) * l.scale, line, line, edge * l.scale);
		}

		for (int y = 0; y < rows; y++)
		{
			for (int side = 0; side < 2; side++)
			{
				BYTE* p = PixelAt(side ? area.x1 - fade : area.x0, area.y0 + y);
				const BYTE* b = behind.data() + static_cast<size_t>(y) * fade * 8 + static_cast<size_t>(side) * fade * 4;
				for (int x = 0; x < fade; x++, p += 4, b += 4)
				{
					const int k = (std::min)(256, static_cast<int>((side ? fade - x - 0.5f : x + 0.5f) * 256.0f / fade_width));
					for (int c = 0; c < 4; c++)
					{
						p[c] = static_cast<BYTE>((p[c] * k + b[c] * (256 - k)) >> 8);
					}
				}
			}
		}
		g_clip = saved;

		// the arrows
		for (int side = 0; side < 2; side++)
		{
			if (side ? l.news_scroll.offset < l.news_scroll.max - 8.0f : l.news_scroll.offset > 8.0f)
			{
				const RectF r(side ? page.X + page.Width - 50.0f : page.X + 8.0f, page.Y + 204.0f, 42.0f, 42.0f);
				const bool hover = GhostButton(r, L"", side ? L"newsright" : L"newsleft", [side]() { StepNews(side ? 1 : -1); },
					side ? L"More articles" : L"Previous articles");
				const float a = side ? 2.0f : 8.0f, b = side ? 8.0f : 2.0f;
				Strokes({ { { a, 1.0f }, { b, 7.5f }, { a, 14.0f } } }, r.X + 16.0f, r.Y + R(13.33f), hover ? kGoldText : kWhiteText, 2.4f);
			}
		}
	}

	// a YouTube video of an article: its picture (16:9, rounded), a play button (red under the mouse), "Watch on
	// YouTube"; a click opens the video in the browser
	void DrawVideo(const ArticleBlock& b, const RectF& r, const std::wstring& key)
	{
		const std::wstring url = YouTubeWatch(b.video);
		const bool hover = Hot(r, key + L"video", [url]() { OpenUrl(url); }, url, false);
		KeptPicture& kept = g_launcher.article_pictures[key];
		Gdiplus::Bitmap* picture = Picture(b.image);
		if (!kept.look.bitmap || kept.picture != picture)
		{
			kept.picture = picture;
			const RectF own(0.0f, 0.0f, r.Width, r.Height);
			DrawKept(kept.look, own, [&]()
				{
					FillRect(own, Color(255, 16, 16, 18));
					DrawCover(picture, own, 1.0f);
					// darker towards the bottom (from 55 %), under the words
					RoundBox(BoxPixels(RectF(0.0f, own.Height * 0.55f, own.Width, own.Height * 0.45f)), 0.0f, Color(0, 0, 0, 0), Color(176, 0, 0, 0));
					CutRound(own, 10.0f);
				});
		}
		Blit(kept.look.bitmap.get(), Px(r.X), Px(r.Y + g_dy), g_alpha);
		const RectF play(r.X + (r.Width - 68.0f) / 2.0f, r.Y + (r.Height - 48.0f) / 2.0f, 68.0f, 48.0f);
		FillRound(play, 12.0f, hover ? Color(255, 255, 0, 0) : Color(230, 33, 33, 33));
		const Gdiplus::SolidBrush white(Alpha(Color(255, 255, 255, 255), g_alpha));
		const float px = play.X + (68.0f - 18.0f) / 2.0f + 2.0f, py = play.Y + g_dy + (48.0f - 22.0f) / 2.0f;
		const PointF triangle[] = { { px, py },{ px + 18.0f, py + 11.0f },{ px, py + 22.0f } };
		G().FillPolygon(&white, triangle, 3);
		G().Flush(Gdiplus::FlushIntentionSync);
		DrawAt(L"Watch on YouTube \x2197", kFontUISemi, 13.0f, Color(255, 255, 255, 255), r.X + 14.0f,
			r.Y + r.Height - 11.0f - LineHeight(kFontUISemi, 13.0f));
	}

	void DrawArticlePage()
	{
		Launcher& l = g_launcher;
		const RectF card(R(37.0f), 118.0f, 1014.0f, 448.0f);
		DrawCardBack(card);
		if (l.article_index < 0 || l.article_index >= static_cast<int>(l.articles.size()))
		{
			return;
		}
		const Article& a = l.articles[l.article_index];
		const float edge = Edge();
		const RectF inner(card.X + edge, card.Y + edge, card.Width - edge * 2.0f, card.Height - edge * 2.0f);
		// the picture across the top, fading out
		Gdiplus::Bitmap* picture = Picture(a.image);
		if (picture)
		{
			KeptPicture& kept = l.article_pictures[L"top"];
			if (!kept.look.bitmap || kept.picture != picture)
			{
				kept.picture = picture;
				const RectF strip(inner.X, inner.Y, inner.Width, 150.0f);
				DrawKept(kept.look, strip, [&]()
					{
						DrawCover(picture, strip, 1.0f);
						const float y0 = strip.Y * l.scale, h = strip.Height * l.scale;
						Fade([&](int, const int y)
							{
								return 0.7529f * (std::max)(0.0f, (std::min)(1.0f, (1.0f - (y + 0.5f - y0) / h) / 0.7f));
							});
						CutRound(inner, 23.0f);
					});
			}
			Blit(kept.look.bitmap.get(), kept.look.x, kept.look.y + Px(g_dy), g_alpha);
		}

		// the text: meta, title and the article's blocks, scrolled
		const float x = inner.X + 48.0f;
		const TextBox meta = MakeText(Upper(a.tag + L"  \x00B7  " + a.date), kFontUISemi, 12.0f, kGoldText, ArticleWidth(), 22.5f);
		const TextBox title = MakeText(a.title, kFontLabel, 30.0f, kWhiteText, ArticleWidth());
		const float title_y = 22.5f + 22.5f + 3.0f;
		const float head = title_y + (title.words.empty() ? 0.0f : title.words.back().y) + title.line_height + 12.0f;
		const RectF view(inner.X, inner.Y + 64.0f, inner.Width, inner.Height - 64.0f);
		RectF clip_saved;
		const float top = BeginScroll(l.article_scroll, view, head + l.article_height + 24.0f, clip_saved);
		DrawText(meta, x, top + 22.5f);
		DrawText(title, x, top + title_y);
		const float body = top + head;
		if (l.article_loading)
		{
			DrawAt(L"Loading...", kFontUI, 14.5f, kDimText, x, body);
		}
		for (size_t i = 0; i < l.article_blocks.size(); i++)
		{
			const ArticleBlock& b = l.article_blocks[i];
			const float by = body + b.y;
			if (!InView(by, b.h + 4.0f))
			{
				continue;
			}
			const std::wstring key = L"art" + std::to_wstring(i);
			switch (b.kind)
			{
			case ArticleBlock::kNote:
				DrawBox(RectF(x, by, ArticleWidth(), b.h), 0.0f, Color(20, 255, 204, 102), Color(64, 255, 204, 102));
				DrawText(b.text, x + Edge() + 12.0f, by + Edge() + 8.0f, key);
				break;
			case ArticleBlock::kItem:
			{
				const float indent = 22.0f * (std::max)(1, b.list_depth);
				const std::wstring marker = b.number > 0 ? std::to_wstring(b.number) + L"." : mdtext::g_state.dot;
				const FontId font = b.number > 0 ? kFontUI : kFontSymbols;
				PutText(marker, font, 15.0f, false, kArticleText, (x + indent - 11.25f - TextWidth(font, 15.0f, marker)) * l.scale,
					BaselineOf(by, kFontUI, 15.0f), g_alpha);
				DrawText(b.text, x + indent, by, key);
				break;
			}
			case ArticleBlock::kImage:
			{
				Gdiplus::Bitmap* image = Picture(b.image);
				if (image && b.h > 0.0f)
				{
					const float iw = static_cast<float>(image->GetWidth()), ih = static_cast<float>(image->GetHeight());
					DrawScaled(image, Moved(RectF(x, by, b.h * iw / ih, b.h)), 0.0f, 0.0f, iw, ih, g_alpha);
				}
				break;
			}
			case ArticleBlock::kVideo:
				DrawVideo(b, RectF(x, by, b.video_width, b.h), key);
				break;
			default:
				DrawText(b.text, x, by, key);
				break;
			}
		}
		EndScroll(l.article_scroll, clip_saved, L"article");
		const std::wstring back = L"\x2039  All news";
		const float w = R(R(TextWidth(kFontUISemi, 13.0f, back)) + 25.0f + edge * 2.0f);
		const RectF button(inner.X + 16.0f, inner.Y + 14.0f, w, 30.0f);
		const bool hover = GhostButton(button, L"", L"allnews", []() { SetPage(Page::News); });
		DrawAt(back, kFontUISemi, 13.0f, hover ? kGoldText : kWhiteText, button.X + edge + R(11.0f), button.Y + R((30.0f - LineHeight(kFontUISemi, 13.0f)) / 2.0f));
	}

	// ------------------------------------------------------------------------------------------
	// Text fields: the credits search and the fields of SET UP A SERVER. One is typed in at a time (Launcher::field).
	// ------------------------------------------------------------------------------------------

	enum TextField { kFieldName, kFieldMotd, kFieldPassword, kFieldAdmin, kServerFieldCount, kFieldSearch = kServerFieldCount };
	const wchar_t* const kFieldKey = L"field"; // + the field: its region under the mouse

	std::wstring& FieldText(const int field)
	{
		ServerOptions& o = g_launcher.server;
		switch (field)
		{
		case kFieldName: return o.hostname;
		case kFieldMotd: return o.motd;
		case kFieldPassword: return o.password;
		case kFieldAdmin: return o.admin_password;
		default: return g_launcher.credits_query;
		}
	}

	size_t FieldMax(const int field)
	{
		return field == kFieldMotd ? 100 : field == kFieldSearch ? 60 : 48;
	}

	bool FieldSecret(const int field)
	{
		return field == kFieldPassword || field == kFieldAdmin;
	}

	// what may go into a server field: the config writes it between quotes, so no quotes or ; (a new command), no
	// control characters
	bool ServerTextChar(const wchar_t c)
	{
		return c >= 32 && c != L'"' && c != L';' && c != 127;
	}

	bool FieldChar(const int field, const wchar_t c)
	{
		return field == kFieldSearch ? c >= 32 && c != 127 : ServerTextChar(c);
	}

	// what the field shows: a password as dots
	std::wstring FieldShown(const int field)
	{
		const std::wstring& text = FieldText(field);
		return FieldSecret(field) ? std::wstring(text.size(), L'\x25CF') : text;
	}

	constexpr float kFieldFont = 13.0f;

	float FieldX(const int field, const size_t at)
	{
		return TextWidth(kFontUI, kFieldFont, std::wstring_view(FieldShown(field)).substr(0, at));
	}

	// the place between two letters nearest to a mouse position (units)
	size_t FieldAt(const int field, const float x)
	{
		const float at = x - g_launcher.field_left;
		const size_t length = FieldText(field).size();
		size_t best = 0;
		float before = 0.0f;
		for (size_t i = 1; i <= length; i++)
		{
			const float right = FieldX(field, i);
			if (at < (before + right) / 2.0f)
			{
				break;
			}
			best = i;
			before = right;
		}
		return best;
	}

	// starts typing in a field (its caret at the end); -1: ends it
	void FocusField(const int field)
	{
		Launcher& l = g_launcher;
		if (l.field == field)
		{
			return;
		}
		l.field = field;
		l.field_caret = l.field_anchor = field < 0 ? 0 : FieldText(field).size();
		l.field_scroll = 0.0f;
		l.field_undo.clear();
		l.field_blink = Now();
		StartTimer();
	}

	// the caret shows for half of the blink time Windows is set to
	bool CaretShown()
	{
		const UINT blink = GetCaretBlinkTime();
		return blink == 0 || blink == INFINITE || (Now() - g_launcher.field_blink) / blink % 2 == 0;
	}

	void MoveCaret(const size_t to, const bool select)
	{
		Launcher& l = g_launcher;
		l.field_caret = to;
		if (!select)
		{
			l.field_anchor = to;
		}
		l.field_blink = Now();
	}

	void FieldChanged()
	{
		Launcher& l = g_launcher;
		l.field_blink = Now();
		if (l.field == kFieldSearch)
		{
			l.credits_typed = Now(); // it searches a moment after the last key
		}
		StartTimer();
	}

	// puts a text in place of the selection (or at the caret), without what the field doesn't take
	void FieldInsert(const std::wstring_view text)
	{
		Launcher& l = g_launcher;
		std::wstring& all = FieldText(l.field);
		const size_t from = (std::min)(l.field_caret, l.field_anchor), to = (std::max)(l.field_caret, l.field_anchor);
		l.field_undo = { { all, l.field_caret } };
		all.erase(from, to - from);
		size_t at = from;
		for (const wchar_t c : text)
		{
			if (all.size() >= FieldMax(l.field))
			{
				break;
			}
			if (FieldChar(l.field, c))
			{
				all.insert(all.begin() + static_cast<ptrdiff_t>(at++), c);
			}
		}
		l.field_caret = l.field_anchor = at;
		FieldChanged();
	}

	// the start of the word before a place, or the start of the next one
	size_t WordFrom(const std::wstring& text, size_t at, const bool back)
	{
		if (back)
		{
			while (at > 0 && text[at - 1] == L' ')
			{
				at--;
			}
			while (at > 0 && text[at - 1] != L' ')
			{
				at--;
			}
			return at;
		}
		while (at < text.size() && text[at] != L' ')
		{
			at++;
		}
		while (at < text.size() && text[at] == L' ')
		{
			at++;
		}
		return at;
	}

	void CopyText(const std::wstring& text)
	{
		if (text.empty() || !OpenClipboard(g_launcher.hwnd))
		{
			return;
		}
		EmptyClipboard();
		if (const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t)))
		{
			if (void* p = GlobalLock(memory))
			{
				memcpy(p, text.c_str(), (text.size() + 1) * sizeof(wchar_t));
				GlobalUnlock(memory);
			}
			if (!SetClipboardData(CF_UNICODETEXT, memory))
			{
				GlobalFree(memory);
			}
		}
		CloseClipboard();
	}

	std::wstring PastedText()
	{
		std::wstring text;
		if (OpenClipboard(g_launcher.hwnd))
		{
			const HANDLE data = GetClipboardData(CF_UNICODETEXT);
			if (const wchar_t* p = data ? static_cast<const wchar_t*>(GlobalLock(data)) : nullptr)
			{
				text.assign(p, wcsnlen(p, GlobalSize(data) / sizeof(wchar_t)));
				GlobalUnlock(data);
			}
			CloseClipboard();
		}
		return text;
	}

	// a key pressed while a field is typed in; true: it was for the field
	bool FieldKey(const WPARAM key)
	{
		Launcher& l = g_launcher;
		if (l.field < 0)
		{
			return false;
		}
		const std::wstring text = FieldText(l.field);
		const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0, alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
		const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0 && !alt; // AltGr is Ctrl + Alt
		const bool secret = FieldSecret(l.field), selected = l.field_caret != l.field_anchor;
		const size_t from = (std::min)(l.field_caret, l.field_anchor), to = (std::max)(l.field_caret, l.field_anchor);
		switch (key)
		{
		case VK_LEFT:
			MoveCaret(selected && !shift && !ctrl ? from : ctrl ? (secret ? 0 : WordFrom(text, l.field_caret, true))
				: l.field_caret - (l.field_caret > 0 ? 1 : 0), shift);
			break;
		case VK_RIGHT:
			MoveCaret(selected && !shift && !ctrl ? to : ctrl ? (secret ? text.size() : WordFrom(text, l.field_caret, false))
				: (std::min)(text.size(), l.field_caret + 1), shift);
			break;
		case VK_HOME:
		case VK_UP:
			MoveCaret(0, shift);
			break;
		case VK_END:
		case VK_DOWN:
			MoveCaret(text.size(), shift);
			break;
		case VK_BACK:
		case VK_DELETE:
			if (!selected)
			{
				const bool back = key == VK_BACK;
				l.field_anchor = ctrl ? (secret ? (back ? 0 : text.size()) : WordFrom(text, l.field_caret, back))
					: back ? l.field_caret - (l.field_caret > 0 ? 1 : 0) : (std::min)(text.size(), l.field_caret + 1);
			}
			if (l.field_caret != l.field_anchor)
			{
				FieldInsert(L"");
			}
			break;
		case VK_TAB: // Tab, Shift+Tab: the next / previous field
			if (l.field < kServerFieldCount)
			{
				FocusField((l.field + (shift ? kServerFieldCount - 1 : 1)) % kServerFieldCount);
			}
			break;
		case VK_RETURN:
			if (l.field < kServerFieldCount)
			{
				FocusField(-1);
			}
			break;
		case L'A':
			if (ctrl)
			{
				l.field_anchor = 0;
				MoveCaret(text.size(), true);
			}
			break;
		case L'C':
		case L'X':
			if (ctrl && selected && !secret) // a password isn't copied
			{
				CopyText(text.substr(from, to - from));
				if (key == L'X')
				{
					FieldInsert(L"");
				}
			}
			break;
		case L'V':
			if (ctrl)
			{
				FieldInsert(PastedText());
			}
			break;
		case L'Z': // takes back the last change; again: does it again
			if (ctrl && !l.field_undo.empty())
			{
				const auto before = l.field_undo.front();
				l.field_undo = { { text, l.field_caret } };
				FieldText(l.field) = before.first;
				MoveCaret((std::min)(before.second, before.first.size()), false);
				FieldChanged();
			}
			break;
		default:
			return false;
		}
		return true;
	}

	// the mouse button on a field: the caret goes there; a second click takes the word
	void FieldMouseDown(const int field)
	{
		Launcher& l = g_launcher;
		const bool second = l.field == field && Now() - l.field_clicked < GetDoubleClickTime();
		FocusField(field);
		l.field_left = l.field_lefts[field];
		const size_t at = FieldAt(field, l.mouse.X);
		if (second)
		{
			const std::wstring& text = FieldText(field);
			size_t a = at, b = at;
			while (!FieldSecret(field) && a > 0 && text[a - 1] != L' ')
			{
				a--;
			}
			while (b < text.size() && (FieldSecret(field) || text[b] != L' '))
			{
				b++;
			}
			l.field_anchor = FieldSecret(field) ? 0 : a;
			MoveCaret(b, true);
		}
		else
		{
			MoveCaret(at, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
			l.field_drag = true;
		}
		l.field_clicked = second ? 0 : Now();
	}

	void DrawField(const RectF& box, const int field, const wchar_t* hint, const Color& hint_colour)
	{
		Launcher& l = g_launcher;
		const bool search = field == kFieldSearch, focus = l.field == field;
		Hot(box, kFieldKey + std::to_wstring(field), nullptr, L"", false);
		DrawBox(box, search ? 16.0f : 17.0f, Color(115, 0, 0, 0), focus && !search ? kGoldText : kLine2);
		const RectF inside(box.X + 14.0f, box.Y, box.Width - 28.0f, box.Height);
		const float line = LineHeight(kFontUI, kFieldFont), y = box.Y + R((box.Height - line) / 2.0f);
		const std::wstring shown = FieldShown(field);
		if (shown.empty() && (search || !focus))
		{
			DrawAt(hint, kFontUI, kFieldFont, hint_colour, box.X + 16.0f, y);
		}
		// the caret stays in view
		float scroll = 0.0f;
		const float caret = focus ? FieldX(field, l.field_caret) : 0.0f, thin = 1.0f / l.scale;
		if (focus)
		{
			const float full = TextWidth(kFontUI, kFieldFont, shown) + thin;
			scroll = l.field_scroll;
			scroll = (std::min)(scroll, caret);
			scroll = (std::max)(scroll, caret + thin - inside.Width);
			scroll = (std::max)(0.0f, (std::min)(scroll, full - inside.Width));
			l.field_scroll = scroll;
		}
		const float left = inside.X - scroll;
		l.field_lefts[field] = left;
		const RectF saved = g_clip;
		RectF::Intersect(g_clip, g_clip, Moved(inside));
		if (!shown.empty())
		{
			PutText(shown, kFontUI, kFieldFont, false, kWhiteText, std::nearbyint(left * l.scale), BaselineOf(y, kFontUI, kFieldFont), g_alpha);
		}
		if (focus)
		{
			if (l.field_caret != l.field_anchor)
			{
				const float a = FieldX(field, (std::min)(l.field_caret, l.field_anchor)), b = FieldX(field, (std::max)(l.field_caret, l.field_anchor));
				const DWORD c = GetSysColor(COLOR_HIGHLIGHT);
				FillRect(RectF(left + a, y, b - a, line), Color(102, GetRValue(c), GetGValue(c), GetBValue(c)));
			}
			l.field_drawn = CaretShown();
			if (l.field_drawn)
			{
				FillRect(RectF(left + caret, y, thin, line), kGoldText);
			}
		}
		g_clip = saved;
	}

	// ------------------------------------------------------------------------------------------
	// ABOUT
	// ------------------------------------------------------------------------------------------

	const Color kBodyText(255, 217, 217, 220);

	// the wide card of ABOUT, SETTINGS and SET UP A SERVER, and what is inside its edge
	RectF WideCard()
	{
		return RectF(R(37.0f), 118.0f, 1014.0f, 448.0f);
	}

	// the area of ABOUT's own page: right of the links (the credits take the whole card)
	RectF AboutMain()
	{
		const RectF card = WideCard();
		const float left = card.X + Edge() + (g_launcher.tab == Tab::Credits ? 18.0f : 294.0f);
		const float right = card.X + card.Width - Edge() - 16.0f, top = card.Y + Edge() + 14.0f;
		return RectF(left, top, right - left, card.Y + card.Height - Edge() - 14.0f - top);
	}

	constexpr float kTabHeight = 37.0f;

	// the part under the tabs
	RectF AboutView()
	{
		RectF view = AboutMain();
		const float head = R(kTabHeight) + Edge() + 12.0f;
		view.Y += head;
		view.Height -= head;
		return view;
	}

	float DrawHeading(const std::wstring& text, const float x, const float y, const float size = 12.0f)
	{
		DrawAt(text, kFontUISemi, size, kDimText, x, y);
		return LineHeight(kFontUISemi, size);
	}

	// a row that is a button: a gold tint under the mouse or while it is the chosen one
	void RowBack(const RectF& r, const bool hover, const bool on = false)
	{
		if (hover || on)
		{
			DrawBox(r, 10.0f, on ? Color(33, 255, 204, 102) : Color(20, 255, 204, 102), hover ? Color(82, 255, 204, 102) : Color(0, 0, 0, 0));
		}
	}

	void DrawAboutLinks()
	{
		Launcher& l = g_launcher;
		const RectF card = WideCard();
		const float x = card.X + Edge() + 18.0f, w = 238.0f, h = R(53.0f);
		float y = card.Y + Edge() + 18.0f;
		y += DrawHeading(L"FIND US", x, y) + R(9.0f);
		struct Link
		{
			const wchar_t* name;
			const wchar_t* sub;
			const wchar_t* url;
			int icon;
		};
		const Link links[] = { { L"ModDB", L"Download", kUrlModDB, 0 },{ L"Nexus Mods", L"Download", kUrlNexus, 1 },
			{ L"Discord", L"Community and help", kUrlDiscord, 2 },{ L"YouTube", L"Trailers and guides", kUrlYouTube, 3 },
			{ L"JKHub", L"Files and forum", kUrlJKHub, 4 } };
		for (const Link& link : links)
		{
			const RectF r(x, y, w, h);
			const std::wstring url = link.url;
			RowBack(r, Hot(r, std::wstring(L"link") + link.name, [url]() { OpenUrl(url); }, url));
			Gdiplus::Bitmap* icon = l.icon[link.icon].get();
			const float ix = x + Edge() + 10.0f;
			DrawScaled(icon, Moved(RectF(ix, y + R((h - 32.0f) / 2.0f), 32.0f, 32.0f)), 0.0f, 0.0f, static_cast<float>(icon->GetWidth()),
				static_cast<float>(icon->GetHeight()), g_alpha);
			const float tx = ix + 32.0f + R(11.0f), name_h = LineHeight(kFontUISemi, 14.0f);
			const float ty = y + R((h - name_h - LineHeight(kFontUI, 12.0f)) / 2.0f);
			DrawAt(link.name, kFontUISemi, 14.0f, kWhiteText, tx, ty);
			DrawAt(link.sub, kFontUI, 12.0f, kDimText, tx, ty + name_h);
			y += h + R(3.0f);
		}
		const RectF main = AboutMain();
		FillRect(RectF(card.X + Edge() + 272.0f, main.Y, Edge(), main.Height), kLine);
	}

	void DrawTabs()
	{
		Launcher& l = g_launcher;
		const RectF main = AboutMain();
		const float h = R(kTabHeight), text_y = main.Y + R((h - LineHeight(kFontLabel, 18.0f)) / 2.0f);
		HLine(main.X, main.Y + h, main.Width);
		float x = main.X;
		const struct
		{
			const wchar_t* text;
			Tab tab;
		} tabs[] = { { L"ABOUT", Tab::Mod },{ L"FAQ", Tab::Faq },{ L"TEAM", Tab::Team },{ L"CREDITS", Tab::Credits } };
		for (const auto& t : tabs)
		{
			const float w = R(TextWidth(kFontLabel, 18.0f, t.text));
			const Tab tab = t.tab;
			const bool hover = Hot(RectF(x, main.Y, w, h), std::wstring(L"tab") + t.text, [tab]()
				{
					PlaySfx(IDR_SND_CLICK);
					Launcher& m = g_launcher;
					m.tab = tab;
					FocusField(-1);
					if (tab == Tab::Credits && !m.credits_loaded)
					{
						m.credits_loaded = true;
						std::string data;
						if (ReadFileBytes(m.folder + L"\\" + kModFolder + L"\\ReadMe\\ReadMe_Credits.txt", data))
						{
							ParseCredits(DecodeText(data));
						}
					}
				});
			const bool on = l.tab == t.tab;
			DrawAt(t.text, kFontLabel, 18.0f, on || hover ? kGoldText : Color(255, 189, 189, 193), x, text_y);
			if (on)
			{
				const RectF line(x, main.Y + h + R(1.0f) - 2.0f, w, 2.0f);
				SoftBox(line, 0.0f, kGlow, 12.0f);
				FillRect(line, kGoldText);
			}
			x += w + 20.0f;
		}
	}

	// About: the mod; the small print sits at the bottom
	void DrawModTab()
	{
		Launcher& l = g_launcher;
		const RectF view = AboutView();
		// laid out once: the texts don't change
		struct Part
		{
			TextBox text;
			bool bullet;
			float y;
		};
		static std::vector<Part> parts;
		static TextBox small_print;
		static float height = 0.0f;
		const auto lay_out = [&](const float w)
			{
				parts.clear();
				float y = 0.0f;
				for (const std::wstring& p : l.about_paragraphs)
				{
					parts.push_back({ MakeText(p, kFontUI, 14.5f, kBodyText, w, 21.5f), false, y });
					y += parts.back().text.height + 12.0f;
				}
				for (const std::wstring& b : l.about_bullets)
				{
					parts.push_back({ MakeText(b, kFontUI, 14.5f, kBodyText, w - R(19.0f), 21.5f), true, y });
					y += parts.back().text.height + R(3.0f);
				}
				small_print = MakeText(l.about_small, kFontUI, 11.5f, Color(255, 136, 136, 141), w, 15.5f);
				height = y + 12.0f + small_print.height;
			};
		if (parts.empty())
		{
			lay_out(view.Width - 12.0f);
			if (height > view.Height)
			{
				lay_out(view.Width - 12.0f - ScrollBarWidth());
			}
		}
		const float content = (std::max)(view.Height, height);
		RectF saved;
		const float top = BeginScroll(l.mod_scroll, view, content, saved);
		for (const Part& p : parts)
		{
			if (p.bullet)
			{
				DrawAt(L"\x2022", kFontUI, 14.5f, kBodyText, view.X, top + p.y);
			}
			DrawText(p.text, view.X + (p.bullet ? R(19.0f) : 0.0f), top + p.y);
		}
		DrawText(small_print, view.X, top + content - small_print.height);
		EndScroll(l.mod_scroll, saved, L"mod");
	}

	void DrawFaqTab()
	{
		Launcher& l = g_launcher;
		const RectF view = AboutView();
		const float x = view.X, w = view.Width - 12.0f - ScrollBarWidth(), qw = w - 8.0f;
		const float line = Edge(), mark = R(TextWidth(kFontUISemi, 18.0f, L"+"));
		// laid out once; an open answer adds its height
		struct Answer
		{
			TextBox text;
			bool bullet;
			float y;
		};
		struct Row
		{
			FaqItem* item; // null: a group's name
			std::wstring name;
			TextBox question;
			std::vector<Answer> answers;
			float head, body, before, after;
		};
		static std::vector<Row> rows;
		if (rows.empty())
		{
			for (FaqGroup& group : l.faq)
			{
				if (!group.name.empty())
				{
					Row row = {};
					row.name = Upper(group.name);
					row.before = rows.empty() ? 0.0f : 18.0f;
					row.head = LineHeight(kFontUISemi, 12.0f);
					row.after = R(2.0f);
					rows.push_back(std::move(row));
				}
				for (FaqItem& item : group.items)
				{
					Row row = {};
					row.item = &item;
					row.question = MakeText(item.question, kFontUISemi, 14.0f, kWhiteText, qw - mark - 12.0f);
					row.head = (std::max)(R(39.0f), row.question.height + 12.0f);
					row.after = line;
					float y = 0.0f;
					for (const std::wstring& text : item.answer)
					{
						const bool bullet = StartsWith(text, L"- ");
						Answer a = { MakeText(bullet ? text.substr(2) : text, kFontUI, 13.5f, kSoftText, w - (bullet ? 18.0f : 0.0f), 19.5f), bullet, y };
						y += (std::max)(a.text.height, bullet ? R(21.5f) : 0.0f) + R(bullet ? 3.0f : 6.0f);
						row.answers.push_back(std::move(a));
					}
					row.body = y + 8.0f;
					rows.push_back(std::move(row));
				}
			}
		}
		float height = 0.0f;
		for (const Row& row : rows)
		{
			height += row.before + row.head + (row.item && row.item->open ? row.body : 0.0f) + row.after;
		}
		RectF saved;
		float y = BeginScroll(l.faq_scroll, view, height, saved);
		int number = 0;
		for (Row& row : rows)
		{
			y += row.before;
			const float all = row.head + (row.item && row.item->open ? row.body : 0.0f) + row.after;
			number++;
			if (!InView(y, all))
			{
				y += all;
				continue;
			}
			if (!row.item)
			{
				DrawHeading(row.name, x, y);
				y += all;
				continue;
			}
			FaqItem* item = row.item;
			const bool hover = Hot(RectF(x, y, qw, row.head), L"faq" + std::to_wstring(number), [item]()
				{
					PlaySfx(IDR_SND_CLICK);
					item->open = !item->open;
				});
			const float room = row.head - 12.0f;
			row.question.runs[0].color = item->open || hover ? kGoldText : kWhiteText;
			DrawText(row.question, x, y + 6.0f + R((room - row.question.height) / 2.0f));
			DrawAt(item->open ? L"\x00D7" : L"+", kFontUISemi, 18.0f, kGoldText, x + qw - 2.0f - mark, y + 6.0f + R((room - LineHeight(kFontUISemi, 18.0f)) / 2.0f));
			if (item->open)
			{
				for (const Answer& a : row.answers)
				{
					const float ay = y + row.head + a.y;
					if (a.bullet)
					{
						DrawAt(L"\x2022", kFontUI, 13.5f, kBodyText, x, ay);
					}
					DrawText(a.text, x + (a.bullet ? 18.0f : 0.0f), ay);
				}
			}
			y += all;
			HLine(x, y - line, w);
		}
		EndScroll(l.faq_scroll, saved, L"faq");
	}

	void DrawTeamTab()
	{
		Launcher& l = g_launcher;
		const RectF view = AboutView();
		const float x = view.X, w = view.Width - 12.0f - ScrollBarWidth(), column = w / 3.0f;
		const float name_h = LineHeight(kFontUISemi, 13.5f), role_h = LineHeight(kFontUI, 11.5f);
		// laid out once
		struct Part
		{
			TextBox text;
			float x, y;
		};
		static std::vector<Part> parts;
		static float height = 0.0f;
		if (parts.empty())
		{
			float y = 0.0f;
			for (const TeamGroup& group : l.team)
			{
				const float above = parts.empty() ? 0.0f : 6.0f;
				y += above;
				parts.push_back({ MakeText(Upper(group.name), kFontUISemi, 12.0f, kDimText, w), 0.0f, y });
				y += parts.back().text.height + R(above + 9.0f) - R(above);
				const bool roles = std::any_of(group.people.begin(), group.people.end(), [](const auto& p) { return !p.second.empty(); });
				if (roles)
				{
					const float cell = name_h + role_h + R(9.0f);
					for (size_t i = 0; i < group.people.size(); i++)
					{
						const float cx = R(x + static_cast<float>(i % 3) * column) - x, cy = y + static_cast<float>(i / 3) * cell;
						parts.push_back({ MakeText(Fitting(group.people[i].first, kFontUISemi, 13.5f, column - 12.0f), kFontUISemi, 13.5f, kWhiteText, w), cx, cy });
						if (!group.people[i].second.empty())
						{
							parts.push_back({ MakeText(Fitting(group.people[i].second, kFontUI, 11.5f, column - 12.0f), kFontUI, 11.5f, kDimText, w), cx, cy + name_h });
						}
					}
					y += static_cast<float>((group.people.size() + 2) / 3) * cell + 12.0f;
				}
				else
				{
					std::wstring names;
					for (const auto& p : group.people)
					{
						names += (names.empty() ? L"" : L", ") + p.first;
					}
					parts.push_back({ MakeText(names, kFontUI, 13.5f, Color(255, 188, 188, 193), w, 20.0f), 0.0f, y });
					y += parts.back().text.height + 14.0f;
				}
			}
			height = y;
		}
		RectF saved;
		const float top = BeginScroll(l.team_scroll, view, height, saved);
		for (const Part& p : parts)
		{
			DrawText(p.text, x + p.x, top + p.y);
		}
		EndScroll(l.team_scroll, saved, L"team");
	}

	// ---- Credits: built once per search ----

	struct CreditCardView
	{
		const CreditEntry* entry = nullptr;
		TextBox name;
		std::vector<TextBox> fields;
		struct Link
		{
			std::wstring url, text;
			float x, y, w; // in the card
		};
		std::vector<Link> links;
		float h = 0.0f;
	};
	struct CreditItem
	{
		enum Kind { kTitle, kGroup, kNote, kRow, kEmpty } kind = kTitle;
		std::wstring text;
		TextBox note;
		std::vector<CreditCardView> cards;
		float y = 0.0f, h = 0.0f;
	};
	struct CreditNav
	{
		bool heading = false;
		std::wstring label;
		int count = 0;
		int section = 0; // index into g_credit_titles
	};
	struct CreditTitle
	{
		std::wstring title;
		float y = 0.0f;
		std::vector<std::pair<float, std::wstring>> groups;
	};
	std::vector<CreditItem> g_credit_items;
	std::vector<CreditNav> g_credit_nav;
	std::vector<CreditTitle> g_credit_titles;
	float g_credits_height = 0.0f;
	int g_credits_total = 0;

	constexpr float kCreditNavWidth = 196.0f;
	const Color kFieldKeyText(255, 142, 142, 148);

	// the list of the cards: its left and width (without the thumb and the gap before it)
	RectF CreditsList()
	{
		RectF view = AboutView();
		view.X += kCreditNavWidth + 16.0f;
		view.Width -= kCreditNavWidth + 16.0f;
		return view;
	}

	float CreditsListWidth()
	{
		return CreditsList().Width - 10.0f - ScrollBarWidth();
	}

	// a card: its width, and the edge and padding before its text
	float CreditCardWidth()
	{
		return R(CreditsListWidth() / 3.0f - 8.0f);
	}

	// the text with the search match marked
	TextBox Marked(const std::wstring& key, const std::wstring& text, const std::wstring& query, const FontId font, const float size,
		const Color& c, const float width)
	{
		TextBox box;
		if (!key.empty())
		{
			box.runs.push_back(Run(key + L": ", kFontUI, size, kFieldKeyText));
		}
		const int at = FindNoCase(text, query);
		if (at < 0)
		{
			box.runs.push_back(Run(text, font, size, c));
		}
		else
		{
			box.runs.push_back(Run(text.substr(0, at), font, size, c));
			TextRun hit = Run(text.substr(at, query.size()), font, size, c);
			hit.back = Color(82, 255, 204, 102);
			box.runs.push_back(hit);
			box.runs.push_back(Run(text.substr(at + query.size()), font, size, c));
		}
		LayoutText(box, width);
		return box;
	}

	// the space above a card's links (WPF's wrap panel lands on the pixel above)
	float LinksGap()
	{
		return std::floor(5.0f * g_launcher.scale) / g_launcher.scale;
	}

	CreditCardView MakeCreditCard(const CreditEntry& e, const std::wstring& query)
	{
		const float left = Edge() + R(11.0f), inner = CreditCardWidth() - Edge() * 2.0f - R(11.0f) * 2.0f;
		CreditCardView card;
		card.entry = &e;
		card.name = Marked(L"", e.name, query, kFontUISemi, 13.5f, kWhiteText, inner);
		float y = Edge() + R(9.0f) + card.name.height + R(3.0f);
		for (const auto& f : e.fields)
		{
			card.fields.push_back(Marked(f.first, f.second, query, kFontUI, 12.0f, Color(255, 208, 208, 212), inner));
			y += card.fields.back().height;
		}
		float x = 0.0f, row = y + LinksGap();
		for (const std::wstring& url : e.links)
		{
			if (!StartsWith(url, L"https://", true))
			{
				continue;
			}
			const std::wstring text = LinkName(url);
			const float w = LinkChipWidth(text);
			if (x > 0.0f && x + w > inner)
			{
				x = 0.0f;
				row += LinkChipHeight();
			}
			card.links.push_back({ url, text, left + x, row, w });
			x += w + R(5.0f);
			y = row + LinkChipHeight();
		}
		card.h = y + R(9.0f) + Edge();
		return card;
	}

	void BuildCredits()
	{
		Launcher& l = g_launcher;
		const std::wstring query = Trim(l.credits_query);
		l.credits_shown_query = l.credits_query;
		g_credit_items.clear();
		g_credit_nav.clear();
		g_credit_titles.clear();
		g_credits_total = 0;
		const float list_w = CreditsListWidth(), title_h = 6.0f + LineHeight(kFontLabel, 19.0f) + R(7.0f) + Edge();
		float y = 0.0f;
		std::wstring last_group = L"\x0001";
		int heading_index = -1;
		for (const CreditSection& section : l.credits)
		{
			std::wstring group_name, label;
			SectionLabel(section.name, group_name, label);
			std::vector<CreditItem> body;
			std::vector<std::pair<float, std::wstring>> group_heads; // relative y
			float by = 0.0f;
			int count = 0;
			for (const CreditGroup& group : section.groups)
			{
				std::vector<const CreditEntry*> entries;
				for (const CreditEntry& e : group.entries)
				{
					bool hit = query.empty();
					if (!hit && e.note.empty())
					{
						hit = FindNoCase(e.name, query) >= 0;
						for (const auto& f : e.fields)
						{
							hit = hit || FindNoCase(f.second, query) >= 0;
						}
					}
					if (hit)
					{
						entries.push_back(&e);
					}
				}
				if (entries.empty())
				{
					continue;
				}
				if (!group.name.empty())
				{
					by += 12.0f;
					CreditItem head;
					head.kind = CreditItem::kGroup;
					head.text = Upper(group.name);
					head.y = by;
					head.h = LineHeight(kFontUISemi, 11.0f);
					group_heads.emplace_back(by, group.name);
					by += head.h + R(12.0f + 7.0f) - 12.0f;
					body.push_back(std::move(head));
				}
				std::vector<CreditCardView> cards;
				for (const CreditEntry* e : entries)
				{
					if (!e->note.empty())
					{
						CreditItem note;
						note.kind = CreditItem::kNote;
						note.note = MakeText(e->note, kFontUI, 12.5f, Color(255, 232, 216, 181), list_w - Edge() * 2.0f - R(11.0f) * 2.0f);
						note.y = by;
						note.h = note.note.height + (Edge() + R(7.0f)) * 2.0f;
						by += note.h + 8.0f;
						body.push_back(std::move(note));
						continue;
					}
					count++;
					cards.push_back(MakeCreditCard(*e, query));
				}
				// three cards a row; all of a group are as tall as its tallest
				float tallest = 0.0f;
				for (const CreditCardView& card : cards)
				{
					tallest = (std::max)(tallest, card.h);
				}
				for (size_t i = 0; i < cards.size(); i += 3)
				{
					CreditItem part;
					part.kind = CreditItem::kRow;
					part.y = by;
					part.h = tallest;
					for (size_t j = i; j < cards.size() && j < i + 3; j++)
					{
						part.cards.push_back(std::move(cards[j]));
					}
					body.push_back(std::move(part));
					by += tallest + 8.0f;
				}
			}
			if (group_name != last_group)
			{
				CreditNav head;
				head.heading = true;
				head.label = Upper(group_name);
				g_credit_nav.push_back(head);
				heading_index = static_cast<int>(g_credit_nav.size()) - 1;
				last_group = group_name;
			}
			if (count == 0)
			{
				continue;
			}
			g_credit_nav[heading_index].count += count; // a heading shows when one of its sections does
			g_credits_total += count;
			const std::wstring title = group_name == L"Models / Skins" || group_name == L"Weapons" ? group_name + L": " + label : label;
			CreditNav nav;
			nav.label = label;
			nav.count = count;
			nav.section = static_cast<int>(g_credit_titles.size());
			g_credit_nav.push_back(nav);
			CreditTitle t;
			t.title = title;
			t.y = y;
			CreditItem heading;
			heading.kind = CreditItem::kTitle;
			heading.text = title;
			heading.y = y;
			heading.h = title_h;
			g_credit_items.push_back(std::move(heading));
			const float body_top = y + title_h + 8.0f;
			for (CreditItem& item : body)
			{
				item.y += body_top;
				g_credit_items.push_back(std::move(item));
			}
			for (auto& gh : group_heads)
			{
				t.groups.emplace_back(gh.first + body_top, gh.second);
			}
			y = body_top + by + 16.0f;
			g_credit_titles.push_back(std::move(t));
		}
		if (g_credits_total == 0 && !l.credits.empty())
		{
			CreditItem empty;
			empty.kind = CreditItem::kEmpty;
			empty.text = L"Nothing found for \x201C" + query + L"\x201D.";
			empty.y = 40.0f;
			empty.h = R(21.5f);
			g_credit_items.push_back(std::move(empty));
			y = 62.0f;
		}
		g_credits_height = y + 300.0f; // the last section can scroll to the top
		l.credits_scroll.offset = l.credits_scroll.target = 0.0f;
	}

	void DrawCreditsNav(const int current)
	{
		Launcher& l = g_launcher;
		const RectF all = AboutView();
		const RectF view(all.X, all.Y, kCreditNavWidth - Edge(), all.Height);
		FillRect(RectF(all.X + view.Width, all.Y, Edge(), all.Height), kLine);
		const float head_h = LineHeight(kFontUISemi, 10.5f);
		// a heading's own height with the space around it
		const auto heading = [&](const bool first) { return R((first ? 2.0f : 10.0f) + 3.0f) + head_h; };
		float h = 0.0f;
		bool first = true;
		for (const CreditNav& n : g_credit_nav)
		{
			if (n.count > 0)
			{
				h += n.heading ? heading(first) : 30.0f;
				first = false;
			}
		}
		const float row_w = view.Width - 6.0f - (h > view.Height ? ScrollBarWidth() : 0.0f), text_h = LineHeight(kFontUI, 13.0f);
		RectF saved;
		float y = BeginScroll(l.credits_nav_scroll, view, h, saved);
		first = true;
		for (const CreditNav& n : g_credit_nav)
		{
			if (n.count == 0)
			{
				continue;
			}
			if (n.heading)
			{
				DrawHeading(n.label, view.X + R(9.0f), y + R(first ? 2.0f : 10.0f), 10.5f);
				y += heading(first);
				first = false;
				continue;
			}
			const RectF r(view.X, y, row_w, 30.0f);
			y += 30.0f;
			if (!InView(r.Y, r.Height))
			{
				continue;
			}
			const int section = n.section;
			const bool hover = Hot(r, L"cnav" + std::to_wstring(section), [section]()
				{
					PlaySfx(IDR_SND_CLICK);
					Scroller& s = g_launcher.credits_scroll;
					s.target = (std::min)(s.max, g_credit_titles[section].y);
					StartTimer();
				}, L"", false);
			RowBack(r, hover, section == current);
			const std::wstring number = std::to_wstring(n.count);
			const float ty = r.Y + R((r.Height - text_h) / 2.0f), left = r.X + Edge() + R(9.0f);
			const float right = r.X + r.Width - Edge() - (R(18.0f) - R(9.0f)) - R(TextWidth(kFontUI, 11.5f, number));
			DrawAt(n.label, kFontUI, 13.0f, kPillIdle, left, ty, right - left);
			DrawAt(number, kFontUI, 11.5f, Color(255, 119, 119, 124), right, ty);
		}
		EndScroll(l.credits_nav_scroll, saved, L"cnav");
	}

	void DrawCreditCard(const CreditCardView& card, const RectF& r, const std::wstring& key)
	{
		const bool hover = Hot(r, key, nullptr, L"", false);
		if (hover)
		{
			SoftBox(r, 10.0f, Alpha(kGlow, 0.55f), 10.0f);
		}
		DrawBox(r, 10.0f, hover ? Color(15, 255, 204, 102) : Color(9, 255, 255, 255), hover ? Color(179, 255, 204, 102) : kLine);
		const float x = r.X + Edge() + R(11.0f);
		float y = r.Y + Edge() + R(9.0f);
		DrawText(card.name, x, y);
		y += card.name.height + R(3.0f);
		for (const TextBox& f : card.fields)
		{
			DrawText(f, x, y);
			y += f.height;
		}
		int n = 0;
		for (const CreditCardView::Link& link : card.links)
		{
			LinkChip(RectF(r.X + link.x, r.Y + link.y, link.w, LinkChipHeight()), link.text, key + L"l" + std::to_wstring(n++), link.url);
		}
	}

	void DrawCreditsTab()
	{
		Launcher& l = g_launcher;
		const RectF main = AboutMain();
		if (l.credits.empty())
		{
			const RectF view = AboutView();
			DrawText(MakeText(L"The credits are in MD\\ReadMe\\ReadMe_Credits.txt of the game folder, which wasn't found.", kFontUI, 14.5f,
				kDimText, view.Width - 30.0f, 21.5f), view.X, view.Y);
			return;
		}
		if ((l.credits_shown_query != l.credits_query && Now() - l.credits_typed >= 150) || g_credit_items.empty())
		{
			BuildCredits();
		}
		// the search, on the tab row
		const float tab_h = R(kTabHeight), right = main.X + main.Width;
		DrawField(RectF(right - 270.0f, main.Y + R((tab_h - 32.0f) / 2.0f), 270.0f, 32.0f), kFieldSearch, L"Search a name or an author", kFieldKeyText);
		const std::wstring count = std::to_wstring(g_credits_total) + (Trim(l.credits_shown_query).empty() ? L" entries" : L" found");
		DrawAt(count, kFontUI, 12.0f, kDimText, right - 270.0f - 14.0f - R(TextWidth(kFontUI, 12.0f, count)),
			main.Y + R((tab_h - LineHeight(kFontUI, 12.0f)) / 2.0f));

		// the section in view (for the list on the left and the pinned heading)
		int current = 0;
		const float offset = l.credits_scroll.offset;
		for (size_t i = 0; i < g_credit_titles.size() && g_credit_titles[i].y <= offset + 6.0f; i++)
		{
			current = static_cast<int>(i);
		}
		DrawCreditsNav(current);

		// the cards
		const RectF view = CreditsList();
		const float list_w = CreditsListWidth(), card_w = CreditCardWidth();
		RectF saved;
		const float top = BeginScroll(l.credits_scroll, view, g_credits_height, saved);
		for (size_t i = 0; i < g_credit_items.size(); i++)
		{
			const CreditItem& item = g_credit_items[i];
			const float y = top + item.y;
			if (y + g_dy >= g_clip.Y + g_clip.Height)
			{
				break; // the rest is further down
			}
			if (!InView(y, item.h + 6.0f))
			{
				continue;
			}
			switch (item.kind)
			{
			case CreditItem::kTitle:
				DrawAt(item.text, kFontLabel, 19.0f, kGoldText, view.X, y + 6.0f, list_w);
				HLine(view.X, y + item.h - Edge(), list_w);
				break;
			case CreditItem::kGroup:
				DrawHeading(item.text, view.X, y, 11.0f);
				break;
			case CreditItem::kNote:
				DrawBox(RectF(view.X, y, list_w, item.h), 8.0f, Color(18, 255, 204, 102), Color(51, 255, 204, 102));
				DrawText(item.note, view.X + Edge() + R(11.0f), y + Edge() + R(7.0f));
				break;
			case CreditItem::kEmpty:
				DrawAt(item.text, kFontUI, 14.5f, kDimText, view.X + R((list_w - TextWidth(kFontUI, 14.5f, item.text)) / 2.0f), y);
				break;
			default:
				for (size_t c = 0; c < item.cards.size(); c++)
				{
					DrawCreditCard(item.cards[c], RectF(R(view.X + static_cast<float>(c) * list_w / 3.0f), y, card_w, item.h),
						L"ccard" + std::to_wstring(i) + L"." + std::to_wstring(c));
				}
				break;
			}
		}
		EndScroll(l.credits_scroll, saved, L"credits");

		// the heading of the section in view stays at the top (with the group in view)
		if (g_credit_titles.empty() || offset <= g_credit_titles[current].y + 2.0f)
		{
			return;
		}
		const CreditTitle& t = g_credit_titles[current];
		std::wstring group;
		for (const auto& gh : t.groups)
		{
			if (gh.first <= offset + 40.0f)
			{
				group = gh.second;
			}
		}
		const float line_h = LineHeight(kFontLabel, 19.0f);
		const RectF bar(view.X, view.Y, view.Width - 20.0f, 6.0f + line_h + R(7.0f) + Edge());
		FillRect(bar, Color(255, 21, 21, 24));
		HLine(bar.X, bar.Y + bar.Height - Edge(), bar.Width);
		DrawAt(t.title, kFontLabel, 19.0f, kGoldText, bar.X, bar.Y + 6.0f, bar.Width);
		if (!group.empty())
		{
			const float w = R(TextWidth(kFontLabel, 19.0f, t.title));
			DrawAt(L"   \x00B7   " + Upper(group), kFontUISemi, 11.0f, kDimText, bar.X + w, bar.Y + 6.0f + R((line_h - LineHeight(kFontUISemi, 11.0f)) / 2.0f),
				bar.Width - w);
		}
	}

	void DrawAboutPage()
	{
		DrawCardBack(WideCard());
		if (g_launcher.tab != Tab::Credits)
		{
			DrawAboutLinks();
		}
		DrawTabs();
		switch (g_launcher.tab)
		{
		case Tab::Mod: DrawModTab(); break;
		case Tab::Faq: DrawFaqTab(); break;
		case Tab::Team: DrawTeamTab(); break;
		case Tab::Credits: DrawCreditsTab(); break;
		}
	}

	// ------------------------------------------------------------------------------------------
	// SETTINGS
	// ------------------------------------------------------------------------------------------

	// the two columns of SETTINGS and SET UP A SERVER
	struct Columns
	{
		float left, right, width;
	};

	Columns CardColumns()
	{
		const RectF card = WideCard();
		const float left = card.X + Edge() + 28.0f, width = R((card.Width - Edge() * 2.0f - 56.0f - 30.0f) / 2.0f);
		return { left, left + width + 30.0f, width };
	}

	// a row's name and what it does, a line under it; returns the height its controls are centred in
	float SettingRow(const float x, const float y, const float w, const float h, const wchar_t* title, const wchar_t* sub, const bool line)
	{
		const float room = h - (line ? Edge() : 0.0f), title_h = LineHeight(kFontUISemi, 14.5f);
		const float top = y + R((room - title_h - LineHeight(kFontUI, 12.0f)) / 2.0f);
		DrawAt(title, kFontUISemi, 14.5f, kWhiteText, x, top);
		DrawAt(sub, kFontUI, 12.0f, kDimText, x, top + title_h);
		if (line)
		{
			HLine(x, y + room, w);
		}
		return room;
	}

	constexpr float kInstallRow = 30.0f;

	// a row with a mark, a name and what was found; link: a "Get it" button that opens the page, or with
	// "folder:MD" a button (link_text) that opens that folder of the game
	void InstallRow(const float x, const float y, const float w, const wchar_t* state, const std::wstring& name, const std::wstring& text,
		const float name_w, const std::wstring& link = L"", const std::wstring& link_text = L"Get it")
	{
		if (!InView(y, kInstallRow))
		{
			return;
		}
		const std::wstring s = state;
		const Color c = s == L"ok" ? Color(255, 47, 214, 191) : s == L"warn" ? kGoldText : s == L"skip" ? kDimText : Color(255, 255, 143, 122);
		const RectF mark(x, y + 6.0f, 18.0f, 18.0f);
		FillRound(mark, 9.0f, Alpha(c, 48.0f / 255.0f));
		DrawLine(s == L"ok" ? L"\x2713" : s == L"warn" ? L"!" : s == L"skip" ? L"\x2013" : L"\x2715", kFontUIBold, 11.0f, c, mark, 1);
		const float nx = x + 18.0f + R(9.0f), text_y = y + R((kInstallRow - LineHeight(kFontUISemi, 12.5f)) / 2.0f);
		DrawAt(name, kFontUISemi, 12.5f, kWhiteText, nx, text_y, name_w);
		float right = x + w;
		if (!link.empty())
		{
			const bool folder = link.compare(0, 7, L"folder:") == 0;
			const float cw = LinkChipWidth(link_text, !folder);
			const RectF chip(right - cw, y + R((kInstallRow - LinkChipHeight()) / 2.0f), cw, LinkChipHeight());
			if (folder)
			{
				const std::wstring target = g_launcher.folder + L"\\" + link.substr(7);
				LinkChip(chip, link_text, L"get" + name, target, [target]()
					{
						PlaySfx(IDR_SND_CLICK);
						OpenFolder(target);
					});
			}
			else
			{
				LinkChip(chip, link_text, L"get" + name, link);
			}
			right -= cw + 8.0f;
		}
		const float dx = nx + name_w;
		Hot(RectF(dx, y, right - dx, kInstallRow), L"detail" + name, nullptr, text, false);
		DrawAt(text, kFontUI, 12.0f, Color(255, 185, 185, 190), dx, text_y, right - dx);
	}

	std::wstring Joined(const std::vector<std::wstring>& names, const size_t most = 1000)
	{
		std::wstring list;
		for (size_t i = 0; i < names.size() && i < most; i++)
		{
			list += (i ? L", " : L"") + names[i];
		}
		return list;
	}

	void DrawSettingsPage()
	{
		Launcher& l = g_launcher;
		Settings& s = l.settings;
		const RectF card = WideCard();
		DrawCardBack(card);
		const Columns col = CardColumns();
		const float lx = col.left, rx = col.right, cw = col.width, top = card.Y + Edge() + 24.0f;
		const float row = 66.0f, small_row = R(53.0f);

		// GAME: read from and written to the game's configs
		float y = top;
		y += DrawHeading(L"GAME", lx, y) + R(9.0f);
		float room = SettingRow(lx, y, cw, row, L"Renderer", L"RendMD adds film-like light to Rend2", true);
		Switch(lx + cw, y, room, { L"Vanilla", L"Rend2", L"RendMD" }, s.renderer, L"rend", [](const int renderer)
			{
				if (g_launcher.settings.renderer != renderer)
				{
					g_launcher.settings.renderer = renderer;
					OptionChanged(true);
				}
			});
		y += row;
		room = SettingRow(lx, y, cw, row, L"Display", L"How the game window opens", true);
		Switch(lx + cw, y, room, { L"Fullscreen", L"Windowed" }, s.windowed ? 1 : 0, L"disp", [](const int i)
			{
				if (g_launcher.settings.windowed != (i == 1))
				{
					g_launcher.settings.windowed = i == 1;
					OptionChanged(true);
				}
			});
		y += row;
		room = SettingRow(lx, y, cw, row, L"Resolution", L"Desktop uses your screen's resolution", true);
		Stepper(lx + cw, y, room, 26.0f * 2.0f + 92.0f + 6.0f + Edge() * 2.0f,
			s.resolution.width > 0 ? std::to_wstring(s.resolution.width) + L" x " + std::to_wstring(s.resolution.height) : L"Desktop", L"res",
			[]() { PreviousResolution(); OptionChanged(true); }, []() { NextResolution(); OptionChanged(true); }, L"", L"Previous resolution",
			L"Next resolution");
		y += row;
		room = SettingRow(lx, y, cw, row, L"Controller", L"Play with a gamepad or joystick", false);
		Switch(lx + cw, y, room, { L"Off", L"On" }, s.controller ? 1 : 0, L"pad", [](const int i)
			{
				if (g_launcher.settings.controller != (i == 1))
				{
					g_launcher.settings.controller = i == 1;
					OptionChanged(true);
				}
			});

		// LAUNCHER, INSTALLATION and ADDONS: the right column scrolls when the installation has a lot to report
		const RectF view(rx, top, cw + 12.0f, card.Y + card.Height - Edge() - 24.0f - top);
		const float rw = l.settings_right_height > view.Height + 0.05f ? cw - ScrollBarWidth() : cw;
		RectF saved_clip;
		const float right_top = BeginScroll(l.settings_scroll, view, l.settings_right_height, saved_clip);
		y = right_top;
		y += DrawHeading(L"LAUNCHER", rx, y) + R(9.0f);
		room = SettingRow(rx, y, rw, small_row, L"Music", L"Play background music", true);
		Switch(rx + rw, y, room, { L"Off", L"On" }, s.music ? 1 : 0, L"music", [](const int i)
			{
				if (g_launcher.settings.music != (i == 1))
				{
					MusicToggle();
				}
			});
		y += small_row;
		room = SettingRow(rx, y, rw, small_row, L"Check for updates", L"Every time the launcher opens", true);
		Switch(rx + rw, y, room, { L"Off", L"On" }, s.check_updates ? 1 : 0, L"upd", [](const int i)
			{
				Launcher& m = g_launcher;
				const bool on = i == 1;
				if (m.settings.check_updates != on)
				{
					m.settings.check_updates = on;
					OptionChanged(false);
					if (on && !m.have_latest)
					{
						LookForUpdate(false);
					}
					ShowUpdate();
				}
			});
		y += small_row + R(13.0f);

		// INSTALLATION: what was found, and what the last check said
		constexpr float kNames = 94.0f;
		y += DrawHeading(L"INSTALLATION", rx, y) + R(13.0f + 3.0f) - R(13.0f);
		if (l.place == Place::InsideBase)
		{
			InstallRow(rx, y, rw, L"bad", L"Jedi Academy", L"Movie Duels is inside base. Move the launcher, the game exes and the MD folder into GameData.", kNames);
		}
		else if (l.place == Place::JediOutcast)
		{
			InstallRow(rx, y, rw, L"bad", L"Jedi Academy", L"This is Jedi Outcast's folder. Install Movie Duels into Jedi Academy's GameData folder.", kNames);
		}
		else
		{
			const bool ja = l.jedi_academy;
			InstallRow(rx, y, rw, ja ? L"ok" : L"bad", L"Jedi Academy", ja ? L"Found: base\\assets0-3.pk3"
				: L"Not found. Install Movie Duels into Jedi Academy's GameData folder.", kNames);
		}
		y += kInstallRow;
		const std::wstring update = L"Update " + l.md_update.Shown();
		if (!l.any_pk3)
		{
			InstallRow(rx, y, rw, L"bad", L"Movie Duels", L"No pk3 files in the MD folder", kNames);
		}
		else if (!l.missing_files.empty())
		{
			InstallRow(rx, y, rw, L"bad", L"Movie Duels", MissingText() + L": " + Joined(l.missing_files), kNames);
		}
		else if (l.have_check && !l.last_check.broken.empty())
		{
			InstallRow(rx, y, rw, L"warn", L"Movie Duels", update + L" \x00B7 can't read " + Joined(l.last_check.broken, 3)
				+ (l.last_check.broken.size() > 3 ? L" ..." : L""), kNames);
		}
		else
		{
			InstallRow(rx, y, rw, L"ok", L"Movie Duels", update + L" \x00B7 all " + std::to_wstring(l.game_files.size()) + L" game files found"
				+ (l.have_check ? L" and readable" : L""), kNames);
		}
		y += kInstallRow;
		if (!l.old_files.empty())
		{
			InstallRow(rx, y, rw, L"bad", L"Old files", L"Remove from MD: " + Joined(l.old_files), kNames, std::wstring(L"folder:") + kModFolder, L"Open MD folder");
			y += kInstallRow;
		}
		if (l.settings_check_shown)
		{
			y += 8.0f;
			const RectF bar(rx, y, rw, 6.0f);
			FillRound(bar, 3.0f, Color(26, 255, 255, 255));
			if (l.settings_check_bar > 0.0f)
			{
				// from dark to bright teal along its length
				const RectF saved = g_clip;
				const float w = (std::max)(6.0f, rw * l.settings_check_bar);
				for (int x = Px(rx); x < Px(rx + w); x++)
				{
					RectF::Intersect(g_clip, saved, RectF(static_cast<float>(x) / l.scale, 0.0f, 1.0f / l.scale, kUnitH));
					FillRound(RectF(rx, y, w, 6.0f), 3.0f, Mix(Color(255, 12, 145, 128), Color(255, 111, 245, 226), (x / l.scale - rx) / w));
				}
				g_clip = saved;
			}
			y += 6.0f + R(5.0f);
			// up to two lines (a list of missing files can be long: all of it in the tooltip)
			TextBox text = MakeText(l.settings_check_text, kFontUI, 12.0f, Color(255, 196, 196, 200), rw);
			const bool cut = text.height > LineHeight(kFontUI, 12.0f) + 0.05f;
			CutText(text, 2, rw);
			Hot(RectF(rx, y, rw, text.height), L"checktext", nullptr, cut ? l.settings_check_text : L"", false);
			DrawText(text, rx, y);
			y += (std::max)(LineHeight(kFontUI, 12.0f), text.height);
		}
		y += 8.0f;
		const struct
		{
			const wchar_t* text;
			const wchar_t* key;
			std::wstring tip;
			std::function<void()> click;
		} buttons[] = { { L"Check installation", L"checkinst", L"", CheckInstallation },
			{ L"Open folder", L"openfolder", L"The game folder", []() { PlaySfx(IDR_SND_CLICK); OpenFolder(g_launcher.folder); } },
			{ L"Open config folder", L"openconfig", L"Documents\\My Games\\" + std::wstring(HomeFolderName()) + L"\\MD: the game's configs and saves", []()
				{
					// the game writes it the first time it runs
					PlaySfx(IDR_SND_CLICK);
					const std::wstring config = HomeModFolder();
					if (config.empty() || !PathIsDirectoryW(config.c_str()))
					{
						ShowToast(L"The config folder is made when the game runs for the first time.");
						return;
					}
					OpenFolder(config);
				} } };
		float bx = rx;
		for (const auto& b : buttons)
		{
			const float w = PillWidth(b.text, 13.0f);
			GhostButton(RectF(bx, y, w, 30.0f), b.text, b.key, b.click, b.tip, b.click && (b.key[0] != L'c' || !l.check_running));
			bx += w + 8.0f;
		}
		y += 30.0f;

		// ADDONS: installed, partly there, or where to get them
		constexpr float kAddonNames = 150.0f;
		y += 16.0f;
		y += DrawHeading(L"ADDONS", rx, y) + R(3.0f);
		for (size_t i = 0; i < l.missing_addon_files.size(); i++)
		{
			const Addon& addon = kAddons[i];
			const std::vector<std::wstring>& missing = l.missing_addon_files[i];
			if (missing.empty())
			{
				InstallRow(rx, y, rw, L"ok", addon.name, L"Installed", kAddonNames);
			}
			else if (missing.size() == addon.files.size())
			{
				InstallRow(rx, y, rw, L"skip", addon.name, L"Not installed", kAddonNames, addon.page);
			}
			else
			{
				InstallRow(rx, y, rw, L"warn", addon.name, L"Missing " + Joined(missing), kAddonNames, addon.page);
			}
			y += kInstallRow;
		}
		const float height = y - right_top;
		EndScroll(l.settings_scroll, saved_clip, L"settings");
		if (std::fabs(height - l.settings_right_height) > 0.5f)
		{
			l.settings_right_height = height; // the next frame scrolls with it
			l.draw_again = true;
			StartTimer();
		}
	}

	// ------------------------------------------------------------------------------------------
	// SET UP A SERVER (2026-12-05): MULTIPLAYER > Set up a server. The host picks a game type (a preset: one server
	// config per game type, Launcher-<type>-Server.cfg in the MD folder's pk3s, each with its game type, limits, bots
	// and map cycle, each a whole server config) and the server's own settings. Start server writes
	// Launcher-Host.cfg (Documents\My Games\MovieDuels-UD9\MD, where the server reads configs too): it execs the
	// preset, sets what the host chose, then starts the first map (the preset's cycle, or the map the host typed).
	// The preset only defines its cycle (d1, d2, ...) and does not start it, so nothing it sets comes after the
	// host's choices. The choices are kept in MovieDuels-Launcher.ini [Server].
	// ------------------------------------------------------------------------------------------

	const wchar_t* const kHostConfig = L"Launcher-Host.cfg";

	struct ServerGametype
	{
		const wchar_t* name;
		const wchar_t* config; // the preset
		int gametype;          // g_gametype (bg_public.h)
		const wchar_t* about;
		const wchar_t* score;  // the cvar of its score limit ("" none)
	};

	// the game types MovieDuels plays in MP (ui/MD_MP/gameinfo.txt), in the menu's order
	const ServerGametype kServerGametypes[] = {
		{ L"Free For All", L"Launcher-FFA-Server.cfg", 0, L"Everyone against everyone", L"fraglimit" },
		{ L"Team FFA", L"Launcher-TFFA-Server.cfg", 6, L"Two teams, the most kills wins", L"fraglimit" },
		{ L"Capture the Flag", L"Launcher-CTF-Server.cfg", 8, L"Take the other team's flag to your base", L"capturelimit" },
		{ L"Missions", L"Launcher-SP-Server.cfg", 5, L"The single player missions, together against the NPCs", L"" },
	};
	constexpr int kServerGametypeCount = static_cast<int>(sizeof(kServerGametypes) / sizeof(kServerGametypes[0]));

	// the maps of each game type (the .arena files of scriptsmp, generated 2026-12-10; the JKO maps in FFA / TEAM with ext_data/mp_ents 2026-12-19): map, the name the menu shows
	struct ServerMap
	{
		const wchar_t* map;
		const wchar_t* name;
	};
	const ServerMap kMapsFFA[] = {
		{ L"pit", L"Saber Training Pit" },
		{ L"duel_dotf", L"Theed Generator Complex" },
		{ L"duel_theed", L"Naboo Theed" },
		{ L"duel_tradefed", L"Trade Federation Ship" },
		{ L"duel_mos_espa", L"mos espa" },
		{ L"duel_geonosis_hangar", L"geonosis hangar" },
		{ L"duel_kamino_lp", L"kamino Landing Pad" },
		{ L"duel_kamino", L"kamino Facility" },
		{ L"duel_tusken", L"tusken Camp" },
		{ L"duel_coruscantlp", L"Coruscant Landing Pad" },
		{ L"duel_coruscantcity", L"coruscantcity" },
		{ L"duel_invisible_hand", L"The Invisible hand" },
		{ L"duel_jeditemple", L"jeditemple" },
		{ L"duel_mus_both", L"mustafar Mining Facility" },
		{ L"duel_mustafar", L"Mustafar" },
		{ L"duel_mygeeto", L"Mygeeto" },
		{ L"duel_senate", L"Senate" },
		{ L"duel_utapau", L"Utapau" },
		{ L"duel_jt_training", L"Jedi Training" },
		{ L"duel_office", L"Senete Office" },
		{ L"duel_luke", L"Luke Homestead" },
		{ L"duel_deathstar", L"Deathstar" },
		{ L"duel_tantiveiv", L"Tantivei IV" },
		{ L"duel_tatooine_outpost", L"Tatooine Outpost" },
		{ L"duel_carbon", L"Carbon Chamber" },
		{ L"duel_cloudcity", L"Cloudcity" },
		{ L"duel_executor", L"The Executor" },
		{ L"duel_hoth", L"Hoth" },
		{ L"duel_emperor", L"Emperor" },
		{ L"duel_jabba", L"Jabba" },
		{ L"duel_jabba_night", L"Jabba Night" },
		{ L"duel_sarlacc", L"Sarlacc" },
		{ L"duel_dark_palace", L"Dark Palace" },
		{ L"duel_yavin", L"Yavin" },
		{ L"duel_sithcatacombs", L"Sith Catacombs" },
		{ L"duel_starforge", L"Starforge" },
		{ L"duel_sulon_star", L"Sulon Star" },
		{ L"duel_vengeance", L"Vengeance" },
		{ L"duel_crait", L"Crait" },
		{ L"duel_eravana", L"Eravana" },
		{ L"duel_exegol", L"Exegol" },
		{ L"duel_jakku", L"Jakku" },
		{ L"duel_star_base", L"Star Base" },
		{ L"duel_star_basef", L"Star Base F" },
		{ L"duel_khofar", L"khofar" },
		{ L"mp/ffa1", L"Vjun Sentinel" },
		{ L"mp/ffa2", L"Korriban Tombs" },
		{ L"mp/ffa3", L"Tatooine City" },
		{ L"mp/ffa4", L"Rift Sanctuary" },
		{ L"mp/ffa5", L"Taspir" },
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ffa_bespin", L"Bespin Streets" },
		{ L"ffa_deathstar", L"Death Star" },
		{ L"ffa_imperial", L"Star Destroyer" },
		{ L"ffa_ns_hideout", L"Garbage Facility" },
		{ L"ffa_ns_streets", L"Nar Shaddaa Streets" },
		{ L"ffa_yavin", L"Massassi Temple" },
		{ L"ffa_raven", L"Imperial Labs: Raven" },
		{ L"mp/duel1", L"Bespin Courtyard" },
		{ L"mp/duel2", L"Generator Room" },
		{ L"mp/duel3", L"Imperial Shaft" },
		{ L"mp/duel4", L"Imperial Control Room" },
		{ L"mp/duel5", L"Taspir Landing" },
		{ L"mp/duel6", L"Yavin Training Area" },
		{ L"mp/duel7", L"Rancor Pit" },
		{ L"mp/duel8", L"Abandoned City" },
		{ L"mp/duel9", L"Hoth Canyon" },
		{ L"mp/duel10", L"Vjun Fuel Processing" },
		{ L"duel_bespin", L"Bespin Air Vanes" },
		{ L"duel_hangar", L"Hangar Bay 72" },
		{ L"duel_temple", L"Ceremonial Hall" },
		{ L"duel_training", L"Lightsaber Training" },
		{ L"duel_bay", L"Imperial Shuttle Bay" },
		{ L"duel_jedi", L"Battleground Jedi 2.0" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"deathstar_trench_v1", L"Deathstar Trench 1" },
		{ L"mp/siege_destroyer2", L"Star Destroyer Assault" },
		{ L"artus_topside", L"Artus Topside" },
		{ L"yavin_temple", L"Yavin Temple" },
		{ L"bespin_streets", L"Bespin Streets" },
		{ L"Bespin_Platform", L"Bespin Platform" },
		{ L"doom_shields", L"Doomgiver Shields" },
		{ L"yavin_courtyard", L"Yavin Courtyard" },
		{ L"yavin_final", L"Yavin Final" },
		{ L"valley", L"Valley of the Jedi" },
	};
	const ServerMap kMapsTFFA[] = {
		{ L"pit", L"Saber Training Pit" },
		{ L"duel_dotf", L"Theed Generator Complex" },
		{ L"duel_theed", L"Naboo Theed" },
		{ L"duel_tradefed", L"Trade Federation Ship" },
		{ L"duel_mos_espa", L"mos espa" },
		{ L"duel_geonosis_hangar", L"geonosis hangar" },
		{ L"duel_kamino_lp", L"kamino Landing Pad" },
		{ L"duel_kamino", L"kamino Facility" },
		{ L"duel_tusken", L"tusken Camp" },
		{ L"duel_coruscantlp", L"Coruscant Landing Pad" },
		{ L"duel_coruscantcity", L"coruscantcity" },
		{ L"duel_invisible_hand", L"The Invisible hand" },
		{ L"duel_jeditemple", L"jeditemple" },
		{ L"duel_mus_both", L"mustafar Mining Facility" },
		{ L"duel_mustafar", L"Mustafar" },
		{ L"duel_mygeeto", L"Mygeeto" },
		{ L"duel_senate", L"Senate" },
		{ L"duel_utapau", L"Utapau" },
		{ L"duel_jt_training", L"Jedi Training" },
		{ L"duel_office", L"Senete Office" },
		{ L"duel_luke", L"Luke Homestead" },
		{ L"duel_deathstar", L"Deathstar" },
		{ L"duel_tantiveiv", L"Tantivei IV" },
		{ L"duel_tatooine_outpost", L"Tatooine Outpost" },
		{ L"duel_carbon", L"Carbon Chamber" },
		{ L"duel_cloudcity", L"Cloudcity" },
		{ L"duel_executor", L"The Executor" },
		{ L"duel_hoth", L"Hoth" },
		{ L"duel_emperor", L"Emperor" },
		{ L"duel_jabba_night", L"Jabba Night" },
		{ L"duel_sarlacc", L"Sarlacc" },
		{ L"duel_dark_palace", L"Dark Palace" },
		{ L"duel_yavin", L"Yavin" },
		{ L"duel_sithcatacombs", L"Sith Catacombs" },
		{ L"duel_starforge", L"Starforge" },
		{ L"duel_sulon_star", L"Sulon Star" },
		{ L"duel_vengeance", L"Vengeance" },
		{ L"duel_crait", L"Crait" },
		{ L"duel_eravana", L"Eravana" },
		{ L"duel_exegol", L"Exegol" },
		{ L"duel_jakku", L"Jakku" },
		{ L"duel_star_base", L"Star Base" },
		{ L"duel_star_basef", L"Star Base F" },
		{ L"duel_khofar", L"khofar" },
		{ L"mp/ffa1", L"Vjun Sentinel" },
		{ L"mp/ffa2", L"Korriban Tombs" },
		{ L"mp/ffa3", L"Tatooine City" },
		{ L"mp/ffa4", L"Rift Sanctuary" },
		{ L"mp/ffa5", L"Taspir" },
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ffa_bespin", L"Bespin Streets" },
		{ L"ffa_deathstar", L"Death Star" },
		{ L"ffa_imperial", L"Star Destroyer" },
		{ L"ffa_ns_hideout", L"Garbage Facility" },
		{ L"ffa_ns_streets", L"Nar Shaddaa Streets" },
		{ L"ffa_yavin", L"Massassi Temple" },
		{ L"ffa_raven", L"Imperial Labs: Raven" },
		{ L"mp/duel1", L"Bespin Courtyard" },
		{ L"mp/duel2", L"Generator Room" },
		{ L"mp/duel3", L"Imperial Shaft" },
		{ L"mp/duel4", L"Imperial Control Room" },
		{ L"mp/duel5", L"Taspir Landing" },
		{ L"mp/duel6", L"Yavin Training Area" },
		{ L"mp/duel7", L"Rancor Pit" },
		{ L"mp/duel8", L"Abandoned City" },
		{ L"mp/duel9", L"Hoth Canyon" },
		{ L"mp/duel10", L"Vjun Fuel Processing" },
		{ L"duel_bespin", L"Bespin Air Vanes" },
		{ L"duel_hangar", L"Hangar Bay 72" },
		{ L"duel_temple", L"Ceremonial Hall" },
		{ L"duel_training", L"Lightsaber Training" },
		{ L"duel_bay", L"Imperial Shuttle Bay" },
		{ L"duel_jedi", L"Battleground Jedi 2.0" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"deathstar_trench_v1", L"Deathstar Trench 1" },
		{ L"mp/siege_destroyer2", L"Star Destroyer Assault" },
		{ L"artus_topside", L"Artus Topside" },
		{ L"yavin_temple", L"Yavin Temple" },
		{ L"bespin_streets", L"Bespin Streets" },
		{ L"Bespin_Platform", L"Bespin Platform" },
		{ L"doom_shields", L"Doomgiver Shields" },
		{ L"yavin_courtyard", L"Yavin Courtyard" },
		{ L"yavin_final", L"Yavin Final" },
		{ L"valley", L"Valley of the Jedi" },
		{ L"mp/siege_hoth", L"Hoth Attack" },
		{ L"mp/siege_desert", L"Desert Rescue" },
		{ L"mp/siege_korriban", L"Korriban Valley" },
		{ L"mp/siege_destroyer", L"Star Destroyer Assault" },
	};
	const ServerMap kMapsCTF[] = {
		{ L"mp/ctf1", L"Imperial Drop Zone" },
		{ L"mp/ctf2", L"Hoth Wasteland" },
		{ L"mp/ctf3", L"Yavin Hilltops" },
		{ L"mp/ctf4", L"Coruscant Streets" },
		{ L"mp/ctf5", L"Factory" },
		{ L"ctf_yavin", L"Temple Tournament" },
		{ L"ctf_ns_streets", L"Warring Factions" },
		{ L"ctf_imperial", L"Garrison 27-D" },
		{ L"ctf_bespin", L"Bespin Exhaust Shafts" },
		{ L"deathstar_trench_v1", L"Deathstar Trench 1" },
	};
	const ServerMap kMapsMissions[] = {
		{ L"md_ladder_kor", L"Saber Training Pit" },
		{ L"md_jt", L"Operation Knightfall" },
		{ L"t1_danger", L"JA - Danger" },
		{ L"t1_fatal", L"JA - Fatal" },
		{ L"t1_rail", L"JA - Rail" },
		{ L"t1_sour", L"JA - Sour" },
		{ L"t1_surprise", L"JA - Surprise" },
		{ L"hoth2", L"JA - Hoth Part 1" },
		{ L"hoth3", L"JA - Hoth Part 2" },
		{ L"t2_dpred", L"JA - Dpredicament" },
		{ L"t2_rancor", L"JA - Rancor" },
		{ L"t2_rogue", L"JA - Coruscant" },
		{ L"t2_trip", L"JA - Zonju V" },
		{ L"t2_wedge", L"JA - Wedge" },
		{ L"vjun1", L"JA - Vjun 1" },
		{ L"vjun2", L"JA - Vjun 2" },
		{ L"vjun3", L"JA - Vjun 3" },
		{ L"t3_bounty", L"JA - Bounty" },
		{ L"t3_byss", L"JA - Byss" },
		{ L"t3_hevil", L"JA - Hevil" },
		{ L"t3_rift", L"JA - Rift" },
		{ L"t3_stamp", L"JA - Stamp" },
		{ L"taspir1", L"JA - Taspir Part 1" },
		{ L"taspir2", L"JA - Taspir Part 2" },
		{ L"kor1", L"JA - Korriban 1" },
		{ L"kor2", L"JA - Korriban 2" },
		{ L"demo", L"JO - Alzoc III" },
		{ L"kejim_post", L"JO - Kejim Post" },
		{ L"kejim_base", L"JO - Kejim Base" },
		{ L"artus_mine", L"JO - Artus Mine" },
		{ L"artus_detention", L"JO - Artus Detention" },
		{ L"artus_topside", L"JO - Artus Topside" },
		{ L"yavin_temple", L"JO - Yavin Temple" },
		{ L"yavin_trial", L"JO - Yavin Trial" },
		{ L"ns_streets", L"JO - Nar Shaddaa Streets" },
		{ L"ns_hideout", L"JO - Nar Shaddaa Hideout" },
		{ L"ns_starpad", L"JO - Nar Shaddaa Starpad" },
		{ L"bespin_undercity", L"JO - Bespin Undercity" },
		{ L"bespin_streets", L"JO - Bespin Streets" },
		{ L"Bespin_Platform", L"JO - Bespin Platform" },
		{ L"cairn_bay", L"JO - Cairn Bay" },
		{ L"cairn_assembly", L"JO - Cairn Assembly" },
		{ L"cairn_reactor", L"JO - Cairn Reactor" },
		{ L"cairn_dock1", L"JO - Cairn Dock" },
		{ L"doom_comm", L"JO - Doomgiver Comms" },
		{ L"doom_detention", L"JO - Doomgiver Detention" },
		{ L"doom_shields", L"JO - Doomgiver Shields" },
		{ L"yavin_swamp", L"JO - Yavin Swamp" },
		{ L"yavin_canyon", L"JO - Yavin Canyon" },
		{ L"yavin_courtyard", L"JO - Yavin Courtyard" },
		{ L"yavin_final", L"JO - Yavin Final" },
		{ L"valley", L"JO - Valley of the Jedi" },
	};

	// the maps of each of kServerGametypes, in its order
	struct ServerMapList
	{
		const ServerMap* maps;
		int count;
	};
	const ServerMapList kServerMapLists[] = {
		{ kMapsFFA, static_cast<int>(sizeof(kMapsFFA) / sizeof(kMapsFFA[0])) },
		{ kMapsTFFA, static_cast<int>(sizeof(kMapsTFFA) / sizeof(kMapsTFFA[0])) },
		{ kMapsCTF, static_cast<int>(sizeof(kMapsCTF) / sizeof(kMapsCTF[0])) },
		{ kMapsMissions, static_cast<int>(sizeof(kMapsMissions) / sizeof(kMapsMissions[0])) },
	};
	static_assert(sizeof(kServerMapLists) / sizeof(kServerMapLists[0]) == sizeof(kServerGametypes) / sizeof(kServerGametypes[0]),
		"a map list for each game type");

	// where the map is in the list of the game type, -1 not in it
	int ServerMapIndex(const int gametype, const std::wstring& map)
	{
		const ServerMapList& list = kServerMapLists[gametype];
		for (int i = 0; i < list.count; i++)
		{
			if (_wcsicmp(list.maps[i].map, map.c_str()) == 0)
			{
				return i;
			}
		}
		return -1;
	}

	// what First map shows
	std::wstring ServerMapName(const int gametype, const std::wstring& map)
	{
		const int i = map.empty() ? -1 : ServerMapIndex(gametype, map);
		return i < 0 ? L"Preset map cycle" : std::wstring(kServerMapLists[gametype].maps[i].name);
	}

	// First map < >: the previous / next of the game type's list (the preset's map cycle first)
	void StepServerMap(const int dir)
	{
		ServerOptions& o = g_launcher.server;
		const ServerMapList& list = kServerMapLists[o.gametype];
		const int count = list.count + 1;
		const int at = o.map.empty() ? 0 : ServerMapIndex(o.gametype, o.map) + 1;
		const int next = (at + dir + count) % count;
		o.map = next == 0 ? std::wstring() : std::wstring(list.maps[next - 1].map);
	}

	// Game type < >: a map that isn't in the new game type's list goes back to the preset's map cycle
	void StepServerGametype(const int dir)
	{
		ServerOptions& o = g_launcher.server;
		o.gametype = (o.gametype + dir + kServerGametypeCount) % kServerGametypeCount;
		if (ServerMapIndex(o.gametype, o.map) < 0)
		{
			o.map.clear();
		}
	}

	// the most players the chosen game type allows: Missions (GT_SINGLE_PLAYER) is for up to 4 players together
	int ServerMaxPlayersLimit()
	{
		return kServerGametypes[g_launcher.server.gametype].gametype == 5 ? 4 : 32;
	}

	// Missions (GT_SINGLE_PLAYER): no bots, the level's NPCs instead (Allow NPCs)
	bool ServerIsMissions()
	{
		return ServerMaxPlayersLimit() == 4;
	}

	int ServerMaxPlayers()
	{
		return (std::min)(g_launcher.server.max_players, ServerMaxPlayersLimit());
	}

	// the choices of the steppers; -1 = what the preset says
	const int kServerBots[] = { -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 15 };
	const int kServerTimes[] = { -1, 0, 5, 10, 15, 20, 25, 30, 40, 45, 60, 90, 120 };
	const int kServerScores[] = { -1, 0, 1, 2, 3, 5, 8, 10, 15, 20, 25, 30, 40, 50, 75, 100 };

	void LoadServerOptions()
	{
		const std::wstring ini = IniPath();
		ServerOptions& o = g_launcher.server;
		wchar_t buf[256] = {};
		GetPrivateProfileStringW(L"Server", L"Name", L"MovieDuels", buf, 256, ini.c_str());
		o.hostname = buf;
		GetPrivateProfileStringW(L"Server", L"Motd", L"", buf, 256, ini.c_str());
		o.motd = buf;
		GetPrivateProfileStringW(L"Server", L"Password", L"", buf, 256, ini.c_str());
		o.password = buf;
		GetPrivateProfileStringW(L"Server", L"AdminPassword", L"", buf, 256, ini.c_str());
		o.admin_password = buf;
		GetPrivateProfileStringW(L"Server", L"Map", L"", buf, 256, ini.c_str());
		o.map = buf;
		o.gametype = (std::max)(0, (std::min)(kServerGametypeCount - 1, static_cast<int>(GetPrivateProfileIntW(L"Server", L"GameType", 0, ini.c_str()))));
		if (ServerMapIndex(o.gametype, o.map) < 0)
		{
			o.map.clear(); // only a map of the game type's list (the .arena files); else the preset's map cycle
		}
		o.internet = GetPrivateProfileIntW(L"Server", L"Internet", 1, ini.c_str()) != 0;
		o.max_players = (std::max)(2, (std::min)(32, static_cast<int>(GetPrivateProfileIntW(L"Server", L"MaxPlayers", 16, ini.c_str()))));
		o.bots = static_cast<int>(GetPrivateProfileIntW(L"Server", L"Bots", -1, ini.c_str()));
		o.time_limit = static_cast<int>(GetPrivateProfileIntW(L"Server", L"TimeLimit", -1, ini.c_str()));
		o.score_limit = static_cast<int>(GetPrivateProfileIntW(L"Server", L"ScoreLimit", -1, ini.c_str()));
		o.friendly_fire = (std::max)(-1, (std::min)(1, static_cast<int>(GetPrivateProfileIntW(L"Server", L"FriendlyFire", -1, ini.c_str()))));
		o.allow_npc = GetPrivateProfileIntW(L"Server", L"AllowNPC", 1, ini.c_str()) != 0;
		o.story_gear_auto = GetPrivateProfileIntW(L"Server", L"StoryGearAuto", 0, ini.c_str()) != 0;
		for (int field = 0; field < kServerFieldCount; field++)
		{
			std::wstring& s = FieldText(field);
			s.erase(std::remove_if(s.begin(), s.end(), [](const wchar_t c) { return !ServerTextChar(c); }), s.end());
			if (s.size() > FieldMax(field))
			{
				s.resize(FieldMax(field));
			}
		}
	}

	void SaveServerOptions()
	{
		const std::wstring ini = IniPath();
		const ServerOptions& o = g_launcher.server;
		WritePrivateProfileStringW(L"Server", L"Name", o.hostname.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Motd", o.motd.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Password", o.password.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"AdminPassword", o.admin_password.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Map", o.map.c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"GameType", std::to_wstring(o.gametype).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Internet", o.internet ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Server", L"MaxPlayers", std::to_wstring(o.max_players).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"Bots", std::to_wstring(o.bots).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"TimeLimit", std::to_wstring(o.time_limit).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"ScoreLimit", std::to_wstring(o.score_limit).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"FriendlyFire", std::to_wstring(o.friendly_fire).c_str(), ini.c_str());
		WritePrivateProfileStringW(L"Server", L"AllowNPC", o.allow_npc ? L"1" : L"0", ini.c_str());
		WritePrivateProfileStringW(L"Server", L"StoryGearAuto", o.story_gear_auto ? L"1" : L"0", ini.c_str());
	}

	// a cfg value: UTF-8, between quotes (the characters that would break it never get in: ServerTextChar)
	std::string CfgValue(const std::wstring& s)
	{
		std::wstring clean;
		for (const wchar_t c : s)
		{
			if (ServerTextChar(c))
			{
				clean += c;
			}
		}
		if (clean.empty())
		{
			return "\"\"";
		}
		const int n = WideCharToMultiByte(CP_UTF8, 0, clean.c_str(), -1, nullptr, 0, nullptr, nullptr);
		std::string out(n > 0 ? n - 1 : 0, '\0');
		if (n > 1)
		{
			WideCharToMultiByte(CP_UTF8, 0, clean.c_str(), -1, &out[0], n, nullptr, nullptr);
		}
		return "\"" + out + "\"";
	}

	std::string NarrowAscii(const wchar_t* s)
	{
		std::string out;
		for (; *s; s++)
		{
			out += static_cast<char>(*s < 128 ? *s : '?');
		}
		return out;
	}

	// Writes Launcher-Host.cfg where the server reads configs (the Documents MD folder; the install's MD folder when
	// there is no Documents folder). Empty string on failure, else the file.
	std::wstring WriteHostConfig()
	{
		const ServerOptions& o = g_launcher.server;
		const ServerGametype& type = kServerGametypes[o.gametype];
		std::string cfg;
		cfg += "// Launcher-Host.cfg: written by the launcher (MULTIPLAYER > Set up a server) every time it starts a server.\n";
		cfg += "// Edits here are lost: the launcher writes it again. The server's settings are in the preset it execs\n";
		cfg += "// (Launcher-" "<type>-Server.cfg in the MD folder's pk3s).\n\n";
		cfg += "exec " + NarrowAscii(type.config) + "\n\n";
		cfg += "// the host's choices\n";
		cfg += "seta sv_hostname " + CfgValue(Trim(o.hostname).empty() ? L"MovieDuels" : o.hostname) + "\n";
		if (!o.motd.empty())
		{
			cfg += "seta g_motd " + CfgValue(o.motd) + "\n"; // empty: the preset's
		}
		cfg += "seta g_password " + CfgValue(o.password) + "\n";
		cfg += "seta g_needpass " + std::string(o.password.empty() ? "0" : "1") + "\n";
		cfg += "seta g_adminpassword " + CfgValue(o.admin_password) + "\n";
		cfg += "seta sv_maxclients " + std::to_string(ServerMaxPlayers()) + "\n"; // Missions: no more than 4
		if (o.friendly_fire >= 0)
		{
			cfg += "seta g_friendlyfire " + std::to_string(o.friendly_fire) + "\n";
		}
		if (ServerIsMissions())
		{
			cfg += "seta bot_minplayers 0\n"; // no bots on the missions
			cfg += "seta g_missionBots 0\n";  // (nor bots filling the squad)
			cfg += "seta g_missionMaxPlayers " + std::to_string(ServerMaxPlayers()) + "\n"; // the squad: the players
			cfg += "seta g_allowNPC " + std::string(o.allow_npc ? "1" : "0") + "\n";
			cfg += "seta g_missionStoryGearAuto " + std::string(o.story_gear_auto ? "1" : "0") + "\n";
			// (no line for the cutscenes and the intros: a server skips them whatever the settings say, and written here
			// they went into the host's profile and switched the cutscenes off in his own SOLO games - 2026-12-21)
		}
		else if (o.bots >= 0)
		{
			cfg += "seta bot_minplayers " + std::to_string(o.bots) + "\n";
		}
		if (o.time_limit >= 0)
		{
			cfg += "seta timelimit " + std::to_string(o.time_limit) + "\n";
		}
		if (o.score_limit >= 0 && type.score[0])
		{
			cfg += "seta " + NarrowAscii(type.score) + " " + std::to_string(o.score_limit) + "\n";
		}
		cfg += "\n// start: the map the host chose, else the preset's map cycle\n";
		if (!o.map.empty() && ServerMapIndex(o.gametype, o.map) >= 0)
		{
			std::string map = CfgValue(o.map);
			map = map.substr(1, map.size() - 2); // map takes the name without quotes
			cfg += "map " + map + "\n";
		}
		else
		{
			cfg += "vstr d1\n";
		}

		std::wstring dir = HomeModFolder();
		if (!dir.empty())
		{
			SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr); // the game makes it the first time it runs
		}
		if (dir.empty() || !PathIsDirectoryW(dir.c_str()))
		{
			dir = g_launcher.folder + L"\\" + kModFolder;
		}
		const std::wstring file = dir + L"\\" + kHostConfig;
		const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (h == INVALID_HANDLE_VALUE)
		{
			return {};
		}
		DWORD written = 0;
		const bool ok = WriteFile(h, cfg.data(), static_cast<DWORD>(cfg.size()), &written, nullptr) && written == cfg.size();
		CloseHandle(h);
		return ok ? file : std::wstring();
	}

	// steps through a list of values (wraps around)
	int StepIn(const int* list, const int count, const int value, const int dir)
	{
		int at = 0;
		for (int i = 0; i < count; i++)
		{
			if (list[i] == value)
			{
				at = i;
				break;
			}
		}
		return list[(at + dir + count) % count];
	}

	std::wstring PresetOr(const int value, const wchar_t* none, const wchar_t* unit = L"")
	{
		return value < 0 ? L"Preset" : value == 0 ? std::wstring(none) : std::to_wstring(value) + unit;
	}

	void StartHostedServer()
	{
		Launcher& l = g_launcher;
		FocusField(-1);
		SaveServerOptions();
		const std::wstring file = WriteHostConfig();
		if (file.empty())
		{
			PlaySfx(IDR_SND_BACK);
			MessageBoxW(l.hwnd, (L"Could not write the server's config (Launcher-Host.cfg) to " + HomeModFolder()).c_str(), L"MovieDuels", MB_OK | MB_ICONERROR);
			return;
		}
		PlaySfx(IDR_SND_CLICK);
		if (StartServer(l.hwnd, kHostConfig, l.server.internet)) // the launcher stays open, to start the game and join
		{
			// back to the start game page, as Back does - to join the server from there (Jace 2026-12-17, as the SJE launcher)
			SetPage(Page::Multiplayer, true);
			ShowToast(L"The server opens in its own window. You can join it now.");
		}
	}

	constexpr float kMapRow = 30.0f;

	// the open First map list, over the page: the preset's map cycle, then the maps of the game type (the wheel scrolls)
	void DrawServerMapList()
	{
		Launcher& l = g_launcher;
		const ServerMapList& list = kServerMapLists[l.server.gametype];
		const int count = list.count + 1;
		const float edge = Edge() + 6.0f, view_h = (std::min)(312.0f - edge * 2.0f, count * kMapRow);
		Hot(RectF(-2000.0f, -2000.0f, 6000.0f, 6000.0f), L"srvmapclose", []() { g_launcher.server_map_open = false; }, L"", false);
		const RectF box(R(623.0f), 266.0f, 400.0f, view_h + edge * 2.0f);
		DrawBox(box, 12.0f, Color(255, 14, 14, 18), kLine2);
		Hot(box, L"srvmapbox", nullptr, L"", false); // the list's edge doesn't close it
		const int chosen = l.server.map.empty() ? 0 : ServerMapIndex(l.server.gametype, l.server.map) + 1;
		RectF saved_clip;
		const RectF view(box.X + edge, box.Y + edge, box.Width - edge * 2.0f, view_h);
		const float top = BeginScroll(l.server_map_scroll, view, count * kMapRow, saved_clip);
		const float row_w = view.Width - (l.server_map_scroll.max > 0.0f ? ScrollBarWidth() : 0.0f);
		for (int i = 0; i < count; i++)
		{
			const RectF r(view.X, top + i * kMapRow, row_w, kMapRow);
			if (!InView(r.Y, r.Height))
			{
				continue;
			}
			const bool hover = Hot(r, L"srvmaprow" + std::to_wstring(i), [i]()
				{
					PlaySfx(IDR_SND_CLICK);
					ServerOptions& o = g_launcher.server;
					o.map = i == 0 ? std::wstring() : std::wstring(kServerMapLists[o.gametype].maps[i - 1].map);
					g_launcher.server_map_open = false;
				}, L"", false);
			if (i == chosen || hover)
			{
				FillRound(r, 8.0f, i == chosen ? Color(70, 255, 204, 102) : Color(28, 255, 255, 255));
			}
			const std::wstring map = i == 0 ? L"" : list.maps[i - 1].map;
			const float map_w = map.empty() ? 0.0f : R(TextWidth(kFontUI, 11.0f, map));
			DrawAt(i == 0 ? L"Preset map cycle" : list.maps[i - 1].name, kFontUISemi, 12.5f, i == chosen ? kGoldText : hover ? kWhiteText : kPillIdle,
				r.X + 12.0f, r.Y + R((kMapRow - LineHeight(kFontUISemi, 12.5f)) / 2.0f), r.Width - 36.0f - map_w);
			DrawAt(map, kFontUI, 11.0f, kDimText, r.X + r.Width - 12.0f - map_w, r.Y + R((kMapRow - LineHeight(kFontUI, 11.0f)) / 2.0f));
		}
		EndScroll(l.server_map_scroll, saved_clip, L"srvmap");
	}

	void DrawServerPage()
	{
		Launcher& l = g_launcher;
		ServerOptions& o = l.server;
		const ServerGametype& type = kServerGametypes[o.gametype];
		const RectF card = WideCard();
		DrawCardBack(card);
		const Columns col = CardColumns();
		const float lx = col.left, rx = col.right, cw = col.width, top = card.Y + Edge() + 16.0f;
		const float row = 54.0f, field_w = 232.0f, value_w = 158.0f;
		const std::wstring preset = L"Preset: what the game type's preset sets";
		const auto step = [&](const float y, const float room, const float w, const std::wstring& text, const wchar_t* key, void (*by)(int), const std::wstring& tip)
			{
				return Stepper(rx + cw, y, room, w, text, key, [by]() { PlaySfx(IDR_SND_CLICK); by(-1); }, [by]() { PlaySfx(IDR_SND_CLICK); by(1); }, tip);
			};

		// SERVER
		float y = top + DrawHeading(L"SERVER", lx, top) + R(9.0f);
		const struct
		{
			const wchar_t* title;
			const wchar_t* sub;
			int field;
			const wchar_t* hint;
		} fields[] = { { L"Server name", L"What players see in the server list", kFieldName, L"MovieDuels" },
			{ L"Message of the day", L"Shown to players when they join", kFieldMotd, L"Preset" },
			{ L"Server password", L"Empty: anyone can join", kFieldPassword, L"None" },
			{ L"Admin password", L"For the admin login. Empty: no admin", kFieldAdmin, L"None" } };
		for (const auto& f : fields)
		{
			const float room = SettingRow(lx, y, cw, row, f.title, f.sub, true);
			DrawField(RectF(lx + cw - field_w, y + R((room - 34.0f) / 2.0f), field_w, 34.0f), f.field, f.hint, kDimText);
			y += row;
		}
		float room = SettingRow(lx, y, cw, row, L"Visibility", L"Internet: listed on the master server", true);
		Switch(lx + cw, y, room, { L"LAN", L"Internet" }, o.internet ? 1 : 0, L"srvnet", [](const int i)
			{
				if (g_launcher.server.internet != (i == 1))
				{
					PlaySfx(IDR_SND_CLICK);
					g_launcher.server.internet = i == 1;
				}
			});
		y += row;
		room = SettingRow(lx, y, cw, row, L"Max players", ServerIsMissions() ? L"Up to 4 players in Missions" : L"Players and bots together", false);
		Stepper(lx + cw, y, room, value_w, std::to_wstring(ServerMaxPlayers()), L"srvmax",
			[]() { PlaySfx(IDR_SND_CLICK); int& m = g_launcher.server.max_players; m = ServerMaxPlayers(); m = m <= 2 ? ServerMaxPlayersLimit() : m - 1; },
			[]() { PlaySfx(IDR_SND_CLICK); int& m = g_launcher.server.max_players; m = ServerMaxPlayers(); m = m >= ServerMaxPlayersLimit() ? 2 : m + 1; });

		// GAME
		y = top + DrawHeading(L"GAME", rx, top) + R(9.0f);
		room = SettingRow(rx, y, cw, row, L"Game type", type.about, true);
		step(y, room, field_w, type.name, L"srvtype", StepServerGametype, std::wstring(L"Preset: ") + type.config);
		y += row;
		room = SettingRow(rx, y, cw, row, L"First map", L"The maps of this game type", true);
		const RectF map = step(y, room, field_w, ServerMapName(o.gametype, o.map), L"srvmap", StepServerMap, L"");
		Hot(map, L"srvmapopen", []()
			{
				PlaySfx(IDR_SND_CLICK);
				Launcher& m = g_launcher;
				m.server_map_open = true;
				const int at = m.server.map.empty() ? 0 : ServerMapIndex(m.server.gametype, m.server.map) + 1;
				m.server_map_scroll.max = 1.0e6f; // set by the first frame
				m.server_map_scroll.target = m.server_map_scroll.offset = (std::max)(0.0f, (at - 5) * kMapRow); // the chosen one in view
			}, L"Click for the list. The preset's cycle carries on after the map only if it is in the cycle.", false);
		y += row;
		if (ServerIsMissions())
		{
			// no bots on the missions: the level's own NPCs (g_allowNPC)
			room = SettingRow(rx, y, cw, row, L"Allow NPCs", L"Off: only the NPCs the mission needs", true);
			Switch(rx + cw, y, room, { L"Off", L"On" }, o.allow_npc ? 1 : 0, L"srvnpc", [](const int i)
				{
					if (g_launcher.server.allow_npc != (i == 1))
					{
						PlaySfx(IDR_SND_CLICK);
						g_launcher.server.allow_npc = i == 1;
					}
				});
		}
		else
		{
			room = SettingRow(rx, y, cw, row, L"Bots", L"Bots fill the server up to this many players", true);
			step(y, room, value_w, PresetOr(o.bots, L"None"), L"srvbots", [](const int by)
				{
					int& v = g_launcher.server.bots;
					v = StepIn(kServerBots, static_cast<int>(std::size(kServerBots)), v, by);
				}, preset);
		}
		y += row;
		room = SettingRow(rx, y, cw, row, L"Time limit", L"Minutes per map", true);
		step(y, room, value_w, PresetOr(o.time_limit, L"None", L" min"), L"srvtime", [](const int by)
			{
				int& v = g_launcher.server.time_limit;
				v = StepIn(kServerTimes, static_cast<int>(std::size(kServerTimes)), v, by);
			}, preset);
		y += row;
		if (ServerIsMissions())
		{
			room = SettingRow(rx, y, cw, row, L"Story gear", L"Automatically use story gear on Jedi Outcast missions", true);
			Switch(rx + cw, y, room, { L"Off", L"On" }, o.story_gear_auto ? 1 : 0, L"srvstorygear", [](const int i)
				{
					if (g_launcher.server.story_gear_auto != (i == 1))
					{
						PlaySfx(IDR_SND_CLICK);
						g_launcher.server.story_gear_auto = i == 1;
					}
				});
		}
		else
		{
			const std::wstring score = type.score;
			const wchar_t* title = score == L"capturelimit" ? L"Capture limit" : score == L"duel_fraglimit" ? L"Duel rounds" : L"Score limit";
			const wchar_t* sub = score.empty() ? L"This game type has no score limit" : score == L"capturelimit" ? L"Flags to win the map"
				: score == L"duel_fraglimit" ? L"Wins to take the map" : L"Kills to win the map";
			room = SettingRow(rx, y, cw, row, title, sub, true);
			if (score.empty())
			{
				DrawLine(L"\x2014", kFontUISemi, 12.5f, kDimText, RectF(rx + cw - value_w, y, value_w, room), 1);
			}
			else
			{
				step(y, room, value_w, PresetOr(o.score_limit, L"None"), L"srvscore", [](const int by)
					{
						int& v = g_launcher.server.score_limit;
						v = StepIn(kServerScores, static_cast<int>(std::size(kServerScores)), v, by);
					}, preset);
			}
		}
		y += row;
		room = SettingRow(rx, y, cw, row, L"Friendly fire", L"Teammates can hurt each other", false);
		step(y, room, value_w, o.friendly_fire < 0 ? L"Preset" : o.friendly_fire ? L"On" : L"Off", L"srvff", [](const int by)
			{
				int& v = g_launcher.server.friendly_fire;
				v = (v + 1 + by + 3) % 3 - 1;
			}, preset);

		// Back, Defaults and Start server
		const float by = card.Y + card.Height - Edge() - 12.0f - 34.0f;
		const float back_w = PillWidth(L"Back", 20.0f);
		GhostButton(RectF(lx, by, back_w, 34.0f), L"Back", L"srvback", []() { SetPage(Page::Multiplayer); });
		GhostButton(RectF(lx + back_w + 8.0f, by, PillWidth(L"Defaults", 20.0f), 34.0f), L"Defaults", L"srvreset", []()
			{
				PlaySfx(IDR_SND_CLICK);
				FocusField(-1);
				const int gametype = g_launcher.server.gametype;
				g_launcher.server = ServerOptions();
				g_launcher.server.gametype = gametype; // the game type stays
			}, L"Everything but the game type back to its default");
		const float start_w = R(TextWidth(kFontUISemi, 13.5f, L"Start server")) + 56.0f, start_x = rx + cw - start_w;
		GoldButton(RectF(start_x, by, start_w, 34.0f), L"Start server", L"srvstart", StartHostedServer);
		DrawLine(std::wstring(L"Preset: ") + type.config, kFontUI, 12.0f, kDimText, RectF(rx, by, start_x - 16.0f - rx, 34.0f), 2);

		if (l.server_map_open)
		{
			DrawServerMapList();
		}
	}

	// ------------------------------------------------------------------------------------------
	// MULTIPLAYER: Start multiplayer (the game) and Set up a server (SET UP A SERVER: the host's choices, then the
	// dedicated server in its own window; the launcher stays open to join it)
	// ------------------------------------------------------------------------------------------

	void DrawMultiplayerPage()
	{
		const RectF card(220.0f, 180.0f, 648.0f, 320.0f);
		DrawCardBack(card);
		const float left = card.X + Edge() + 28.0f, width = card.Width - (Edge() + 28.0f) * 2.0f;
		float y = card.Y + Edge() + 22.0f;
		const std::wstring head = L"Multiplayer";
		DrawLabelAt(head, kFontLabel, 25.0f, left + R((width - R(TextWidth(kFontLabel, 25.0f, head))) / 2.0f), y, Lit::Soft, kGoldText);
		y += LineHeight(kFontLabel, 25.0f) + 18.0f;
		const float cell = width / 2.0f, tw = R(cell - 8.0f), pad = Edge() + 16.0f, inner = tw - pad * 2.0f;
		const struct
		{
			const wchar_t* title;
			const wchar_t* text;
			const wchar_t* key;
			void (*click)();
		} tiles[] = { { L"Start multiplayer", L"Open the game and join a server or play with friends.", L"startmp", []() { Play(true); } },
			{ L"Set up a server", L"Choose the game type, the name, passwords and more, then host it in its own window.", L"startserver",
				[]() { SetPage(Page::ServerSetup); } } };
		static TextBox titles[2], texts[2]; // laid out once
		for (int i = 0; i < 2; i++)
		{
			const RectF r(R(left + i * (cell + 8.0f)), y, tw, 150.0f);
			const bool hover = Hot(r, tiles[i].key, tiles[i].click);
			DrawBox(r, 14.0f, hover ? Color(20, 255, 204, 102) : Color(10, 255, 255, 255), hover ? kGoldText : kLine2);
			if (titles[i].runs.empty())
			{
				titles[i] = MakeText(tiles[i].title, kFontLabel, 20.0f, kWhiteText, inner, 0.0f, true);
				texts[i] = MakeText(tiles[i].text, kFontUI, 13.5f, Color(255, 196, 196, 200), inner, 21.5f, true);
			}
			titles[i].runs[0].color = hover ? kGoldText : kWhiteText;
			const float ty = y + pad + R((r.Height - pad * 2.0f - titles[i].height - 8.0f - texts[i].height) / 2.0f);
			DrawText(titles[i], r.X + pad, ty);
			DrawText(texts[i], r.X + pad, ty + titles[i].height + 8.0f);
		}
		y += 150.0f + 16.0f;
		const float bw = PillWidth(L"Back", 20.0f);
		GhostButton(RectF(left + R((width - bw - 8.0f) / 2.0f), y, bw, 34.0f), L"Back", L"mpback", []() { SetPage(Page::Play); });
	}

	// ------------------------------------------------------------------------------------------
	// On top: the update window, the short messages, the corner texts, the tooltip
	// ------------------------------------------------------------------------------------------

	// The update window: "<TITLE> IS OUT!", what's new and Close.
	void DrawUpdateSheet()
	{
		Launcher& l = g_launcher;
		if (!l.sheet_open || !l.have_latest)
		{
			l.sheet_look.bitmap.reset();
			l.sheet_ready = false;
			return;
		}
		const float x = 234.0f, y = 186.0f, w = 620.0f, left = x + Edge() + 22.0f, inner = w - (Edge() + 22.0f) * 2.0f;
		// laid out when it opens
		static TextBox title;
		static std::vector<TextBox> lines;
		if (!l.sheet_ready)
		{
			l.sheet_ready = true;
			title = MakeText(Upper(l.latest.title) + L" IS OUT!", kFontLabel, 24.0f, kGoldText, 5000.0f);
			lines.clear();
			for (size_t i = 0; i < l.latest.whats_new.size() && i < 6; i++)
			{
				lines.push_back(MakeText(l.latest.whats_new[i], kFontUI, 13.5f, Color(255, 221, 221, 221), inner - 18.0f, 19.0f));
			}
		}
		const float line_gap = R(3.0f), sub_h = LineHeight(kFontUI, 13.0f), sub_gap = R(3.0f), after_sub = R(12.0f) - R(3.0f), button_h = 36.0f;
		float lines_h = 0.0f;
		for (const TextBox& line : lines)
		{
			lines_h += line.height + line_gap;
		}
		const float h = Edge() * 2.0f + 18.0f + title.height + sub_gap + sub_h + after_sub + lines_h + 10.0f + button_h + 16.0f;
		const RectF box(x, y, w, h);

		// it opens: it grows a little past its size and settles (220 ms), and fades in (180 ms)
		const float t = static_cast<float>(Now() - l.sheet_since), q = (std::min)(1.0f, t / 220.0f);
		const auto draw = [&]()
			{
				SoftBox(box, 18.0f, Color(191, 0, 0, 0), 40.0f, 8.0f);
				DrawBox(box, 18.0f, Color(247, 18, 18, 21), Color(128, 255, 90, 90));
				float cy = y + Edge() + 18.0f;
				DrawLabelAt(title.words.empty() ? L"" : title.words[0].text, kFontLabel, 24.0f, left, cy, Lit::Soft, kGoldText);
				cy += title.height + sub_gap;
				DrawAt(L"Get it from ModDB or Nexus Mods", kFontUI, 13.0f, Color(255, 185, 185, 190), left, cy);
				cy += sub_h + after_sub;
				for (const TextBox& line : lines)
				{
					DrawAt(L"\x2022", kFontUI, 13.5f, kSoftText, left, cy);
					DrawText(line, left + 18.0f, cy);
					cy += line.height + line_gap;
				}
			};
		const float by = y + h - Edge() - 16.0f - button_h;
		const int article = ArticleById(l.latest.article);
		const auto buttons = [&]()
			{
				if (article >= 0)
				{
					GhostButton(RectF(left, by + R((button_h - 34.0f) / 2.0f), PillWidth(L"What's new", 20.0f), 34.0f), L"What's new", L"sheetnews", [article]()
						{
							PlaySfx(IDR_SND_CLICK);
							OpenArticle(article);
						});
				}
				const float cw = R(TextWidth(kFontUISemi, 13.5f, L"Close")) + 12.0f;
				const RectF close(left + inner - 8.0f - cw, by, cw, button_h);
				const bool hover = Hot(close, L"sheetlater", []()
					{
						PlaySfx(IDR_SND_BACK);
						g_launcher.sheet_open = false; // the emblem stays red
					});
				DrawAt(L"Close", kFontUISemi, 13.5f, hover ? kWhiteText : kDimText, close.X + 6.0f, by + R((button_h - LineHeight(kFontUISemi, 13.5f)) / 2.0f));
			};
		Hot(box, L"sheet", nullptr, L"", false);
		if (!l.sheet_look.bitmap)
		{
			const RectF area(x - 44.0f, y - 36.0f, w + 88.0f, h + 92.0f);
			DrawKept(l.sheet_look, area, [&]()
				{
					draw();
					if (q < 1.0f)
					{
						buttons(); // they grow with it
					}
				});
			l.sheet_buttons = q < 1.0f;
		}
		if (q < 1.0f)
		{
			const float left_over = 1.0f - q;
			const float ease = 1.0f - (left_over * left_over * left_over - left_over * 0.3f * std::sin(left_over * 3.14159265f)); // BackEase
			const float scale = 0.94f + 0.06f * ease, s = l.scale;
			const float ox = (x + w / 2.0f) * s, oy = (y + h) * s; // from the middle of its bottom
			Gdiplus::Graphics& g = G();
			const Gdiplus::GraphicsState saved = g.Save();
			g.ResetTransform();
			g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
			const float iw = static_cast<float>(l.sheet_look.bitmap->GetWidth()), ih = static_cast<float>(l.sheet_look.bitmap->GetHeight());
			DrawStretched(g, l.sheet_look.bitmap.get(), RectF(ox + (l.sheet_look.x - ox) * scale, oy + (l.sheet_look.y - oy) * scale, iw * scale, ih * scale),
				(std::min)(1.0f, t / 180.0f));
			g.Restore(saved);
			g.Flush(Gdiplus::FlushIntentionSync);
			l.draw_again = true;
			return;
		}
		if (l.sheet_buttons)
		{
			l.sheet_look.bitmap.reset(); // it stands: once more without the buttons, which change under the mouse
			l.sheet_buttons = false;
			DrawKept(l.sheet_look, RectF(x - 44.0f, y - 36.0f, w + 88.0f, h + 92.0f), draw);
		}
		BlitLayer(l.sheet_look);
		buttons();
	}

	void DrawToast()
	{
		const Launcher& l = g_launcher;
		if (l.toast_fade.value <= 0.0f)
		{
			return;
		}
		g_alpha = l.toast_fade.value;
		const float w = PillWidth(L"", 16.0f) + R(TextWidth(kFontUI, 13.5f, l.toast));
		const RectF r(R((kUnitW - w) / 2.0f), 438.0f, w, 36.0f);
		DrawBox(r, 18.0f, Color(242, 10, 10, 12), kLine2);
		DrawLine(l.toast, kFontUI, 13.5f, kWhiteText, r, 1);
		g_alpha = 1.0f;
	}

	void DrawCorners()
	{
		const Launcher& l = g_launcher;
		const float y = R(583.0f);
		float x = 30.0f;
		const auto put = [&](const std::wstring& text, const FontId font, const Color& c)
			{
				DrawAt(text, font, 11.0f, c, x, y);
				x += TextWidth(font, 11.0f, text);
			};
		std::wstring version = L"Update " + l.md_update.Shown();
		const bool missing = FilesMissing(), available = !missing && UpdateAvailable();
		put(version + (missing || available ? L"  \x00B7  " : L""), kFontUI, kVersionGrey);
		if (missing)
		{
			put(ProblemText(), kFontUISemi, Alpha(Color(255, 255, 170, 40), 0.3f));
		}
		else if (available)
		{
			put(l.latest.title + L" available", kFontUISemi, Alpha(kGoldBright, 0.3f));
		}
		const std::wstring build = L"" VERSION_STRING;
		DrawAt(build, kFontUI, 11.0f, kVersionGrey, kUnitW - 30.0f - R(TextWidth(kFontUI, 11.0f, build)), y);
	}

	constexpr ULONGLONG kTipDelay = 500;

	void DrawTooltip()
	{
		Launcher& l = g_launcher;
		if (l.tip.empty() || Now() - l.hover_since < kTipDelay || l.news_down || l.thumb_drag)
		{
			return;
		}
		l.tip_drawn = true;
		const float line = LineHeight(kFontUI, 12.0f), h = line + 8.0f + Edge() * 2.0f;
		const std::wstring text = Fitting(l.tip, kFontUI, 12.0f, kUnitW - 60.0f);
		const float w = R(TextWidth(kFontUI, 12.0f, text)) + 18.0f + Edge() * 2.0f;
		float x = l.mouse.X, y = l.mouse.Y + 20.0f;
		x = R((std::max)(6.0f, (std::min)(x, kUnitW - w - 10.0f)));
		y = R(y + h > kUnitH - 6.0f ? l.mouse.Y - h - 6.0f : y);
		const RectF r(x, y, w, h);
		FillRect(r, Color(255, 0, 0, 0));
		DrawBox(r, 0.0f, Color(255, 0, 0, 0), kLine2);
		DrawAt(text, kFontUI, 12.0f, kWhiteText, r.X + Edge() + 9.0f, r.Y + Edge() + 4.0f);
	}

	// ------------------------------------------------------------------------------------------
	// The frame
	// ------------------------------------------------------------------------------------------

	void Render()
	{
		Launcher& l = g_launcher;
		if (!l.bits || IsIconic(l.hwnd))
		{
			return;
		}
		l.hot.clear();
		g_scrollers.clear();
		g_dy = 0.0f;
		g_clip = RectF(0.0f, 0.0f, kUnitW, kUnitH);
		g_alpha = 1.0f;
		l.draw_again = false;
		l.dot_drawn = UnreadNews() > 0;
		{
			Gdiplus::Bitmap canvas(l.width, l.height, l.width * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(l.bits));
			Gdiplus::Graphics g(&canvas);
			SetQuality(g);
			g.ScaleTransform(l.scale, l.scale);
			g_canvas = { static_cast<BYTE*>(l.bits), l.width, l.height, 0, 0, &g };

			// the art only changes while something fades: otherwise it is copied from the last frame
			const float play = l.play_fade.value;
			const float key[4] = { l.art_fade.value, l.glow_single_fade.value * play, l.glow_multi_fade.value * play, play };
			const size_t bytes = static_cast<size_t>(l.width) * l.height * 4;
			if (l.backdrop.size() == bytes && std::equal(key, key + 4, l.backdrop_key))
			{
				memcpy(l.bits, l.backdrop.data(), bytes);
			}
			else
			{
				// bottom layer first
				memset(l.bits, 0, bytes);
				Blit(l.base.get(), 0, 0);
				BlitLayer(l.art, key[0]);
				BlitLayer(l.glow_single, key[1]);
				BlitLayer(l.glow_multi, key[2]);
				BlitLayer(l.play_panel, key[3]);
				l.backdrop.assign(static_cast<const BYTE*>(l.bits), static_cast<const BYTE*>(l.bits) + bytes);
				std::copy(key, key + 4, l.backdrop_key);
			}
			DrawFill(l.fill_fade.value * play);
			BlitLayer(l.red_emblem, l.red_fade.value * play);
			BlitLayer(l.teal_emblem, l.teal_fade.value * play);
			BlitLayer(l.logo);

			// the bottom bar (PLAY)
			if (play > 0.0f)
			{
				g_alpha = play;
				DrawPlayControls();
				g_alpha = 1.0f;
			}

			// the page: it fades in and moves up a little
			if (l.page != Page::Play)
			{
				g_alpha = l.page_fade.value;
				g_dy = R(10.0f * (1.0f - EaseInOut(l.page_fade.value)));
				switch (l.page)
				{
				case Page::News: DrawNewsPage(); break;
				case Page::Article: DrawArticlePage(); break;
				case Page::About: DrawAboutPage(); break;
				case Page::Settings: DrawSettingsPage(); break;
				case Page::Multiplayer: DrawMultiplayerPage(); break;
				case Page::ServerSetup: DrawServerPage(); break;
				default: break;
				}
				g_alpha = 1.0f;
				g_dy = 0.0f;
				g_clip = RectF(0.0f, 0.0f, kUnitW, kUnitH);
			}

			DrawNav();
			DrawWindowButtons();
			DrawCorners();
			DrawUpdateSheet();
			DrawToast();
			DrawTooltip();
			g_canvas = Canvas();
		}

		// the tooltip of what is under the mouse now (its text can change, e.g. "1 new article")
		if (!l.hover.empty())
		{
			for (const HotRegion& r : l.hot)
			{
				if (r.key == l.hover)
				{
					l.tip = r.tip;
					break;
				}
			}
		}

		const HDC screen = GetDC(nullptr);
		POINT src = { 0, 0 };
		SIZE size = { l.width, l.height };
		BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
		UpdateLayeredWindow(l.hwnd, screen, nullptr, &size, l.mem_dc, &src, 0, &blend, ULW_ALPHA);
		ReleaseDC(nullptr, screen);
	}

	// the scroller a thumb key belongs to
	Scroller* ScrollerOfThumb(const std::wstring& key)
	{
		Launcher& l = g_launcher;
		const struct
		{
			const wchar_t* key;
			Scroller* s;
		} thumbs[] = { { L"articlethumb", &l.article_scroll },{ L"modthumb", &l.mod_scroll },{ L"faqthumb", &l.faq_scroll },
			{ L"teamthumb", &l.team_scroll },{ L"creditsthumb", &l.credits_scroll },{ L"cnavthumb", &l.credits_nav_scroll },
			{ L"settingsthumb", &l.settings_scroll },{ L"srvmapthumb", &l.server_map_scroll } };
		for (const auto& t : thumbs)
		{
			if (key == t.key)
			{
				return t.s;
			}
		}
		return nullptr;
	}

	bool CreateSurface()
	{
		BITMAPINFO bi = {};
		bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
		bi.bmiHeader.biWidth = g_launcher.width;
		bi.bmiHeader.biHeight = -g_launcher.height; // top-down
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		const HDC screen = GetDC(nullptr);
		g_launcher.mem_dc = CreateCompatibleDC(screen);
		g_launcher.dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &g_launcher.bits, nullptr, 0);
		ReleaseDC(nullptr, screen);
		if (!g_launcher.mem_dc || !g_launcher.dib)
		{
			return false;
		}
		g_launcher.old_bitmap = SelectObject(g_launcher.mem_dc, g_launcher.dib);
		return true;
	}

	void FreeSurface()
	{
		if (g_launcher.mem_dc)
		{
			SelectObject(g_launcher.mem_dc, g_launcher.old_bitmap);
			DeleteDC(g_launcher.mem_dc);
			g_launcher.mem_dc = nullptr;
		}
		if (g_launcher.dib)
		{
			DeleteObject(g_launcher.dib);
			g_launcher.dib = nullptr;
		}
		g_launcher.bits = nullptr;
	}

	// The window's size: the WPF launcher's units at the screen's scale (100% = 96 dpi), made smaller if that does
	// not fit the screen.
	void ChooseScale()
	{
		const HDC screen = GetDC(nullptr);
		float scale = screen ? static_cast<float>(GetDeviceCaps(screen, LOGPIXELSX)) / 96.0f : 1.0f;
		if (screen)
		{
			ReleaseDC(nullptr, screen);
		}
		RECT work = {};
		if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0))
		{
			const float fit = (std::min)(static_cast<float>(work.right - work.left) / kUnitW,
				static_cast<float>(work.bottom - work.top) / kUnitH);
			scale = (std::min)(scale, fit);
		}
		g_launcher.scale = (std::max)(0.5f, scale);
		g_launcher.width = static_cast<int>(kUnitW * g_launcher.scale + 0.5f);
		g_launcher.height = static_cast<int>(kUnitH * g_launcher.scale + 0.5f);
	}

	// ------------------------------------------------------------------------------------------
	// Everything that moves
	// ------------------------------------------------------------------------------------------

	void StartTimer()
	{
		Launcher& l = g_launcher;
		if (!l.timer_on && l.hwnd)
		{
			l.timer_on = true;
			l.last_tick = Now();
			l.tick = kFastTick;
			SetTimer(l.hwnd, kAnimTimer, l.tick, nullptr);
		}
	}

	// whether a fader is on its way
	bool Fading()
	{
		Launcher& l = g_launcher;
		for (const Fader* f : { &l.art_fade, &l.play_fade, &l.page_fade, &l.glow_single_fade, &l.glow_multi_fade,
			&l.red_fade, &l.teal_fade, &l.fill_fade, &l.modes_fade, &l.toast_fade })
		{
			if (f->Moving())
			{
				return true;
			}
		}
		return false;
	}

	// whether the next frame looks different
	bool Animating()
	{
		if (Fading())
		{
			return true;
		}
		const Launcher& l = g_launcher;
		const ULONGLONG now = Now();
		const bool play = l.page == Page::Play;
		return (play && (l.emblem == Emblem::Checking || l.emblem == Emblem::Available || l.emblem == Emblem::Warning
			|| (l.emblem == Emblem::Ready && now - l.emblem_since < 3600)))
			|| (l.shock_start && now - l.shock_start < 1000)
			|| UnreadNews() > 0 || l.dot_drawn || l.checking_files || l.news_animating || l.draw_again || IconsMoving()
			|| (l.field >= 0 && CaretShown() != l.field_drawn)
			|| (l.page == Page::About && l.tab == Tab::Credits && l.credits_shown_query != l.credits_query)
			|| (!l.tip.empty() && !l.tip_drawn && now - l.hover_since >= kTipDelay);
	}

	void Tick()
	{
		Launcher& l = g_launcher;
		const ULONGLONG now = Now();
		const float dt = static_cast<float>(std::min<ULONGLONG>(100, now - l.last_tick));
		l.last_tick = now;

		// hovering a mode lights up its side of the art (the side the mouse was on last stays lit)
		const bool play = l.page == Page::Play && !l.checking_files;
		l.glow_single_fade.Set(play && !l.multiplayer_side ? 1.0f : 0.0f, 180.0f);
		l.glow_multi_fade.Set(play && l.multiplayer_side ? 1.0f : 0.0f, 180.0f);

		for (Fader* f : { &l.art_fade, &l.play_fade, &l.page_fade, &l.glow_single_fade, &l.glow_multi_fade,
			&l.red_fade, &l.teal_fade, &l.fill_fade, &l.modes_fade, &l.toast_fade })
		{
			f->Step(dt);
		}
		StepFill(dt);
		StepNewsScroll();
		const bool scrolling = StepScrollers(dt);

		// the delayed things whose time has come
		std::vector<std::function<void()>> due;
		for (auto it = l.later.begin(); it != l.later.end();)
		{
			if (it->first <= now)
			{
				due.push_back(std::move(it->second));
				it = l.later.erase(it);
			}
			else
			{
				++it;
			}
		}
		for (auto& action : due)
		{
			action();
		}

		// quick frames only for movements: the endless pulses don't need them, and the launcher may stay open for long
		const bool moving = scrolling || Fading() || l.draw_again || IconsMoving() || l.news_animating || l.checking_files || l.emblem == Emblem::Checking
			|| (l.shock_start && now - l.shock_start < 1000);
		const UINT tick = moving ? kFastTick : kSlowTick;
		if (l.tick != tick)
		{
			l.tick = tick;
			SetTimer(l.hwnd, kAnimTimer, tick, nullptr);
		}

		const bool animating = Animating() || scrolling || !due.empty();
		if (animating)
		{
			Render();
		}
		else if (l.later.empty() && !l.check_running && !l.looking_for_update && l.field < 0 && (l.tip.empty() || l.tip_drawn)
			&& (l.page != Page::About || l.tab != Tab::Credits || l.credits_shown_query == l.credits_query))
		{
			KillTimer(l.hwnd, kAnimTimer);
			l.timer_on = false;
			Render(); // the last frame
		}
	}

	// ------------------------------------------------------------------------------------------
	// The mouse and the keys
	// ------------------------------------------------------------------------------------------

	PointF ToUnits(const int x, const int y)
	{
		return PointF(x / g_launcher.scale, y / g_launcher.scale);
	}

	const HotRegion* RegionAt(const PointF& p)
	{
		const auto& hot = g_launcher.hot;
		for (auto it = hot.rbegin(); it != hot.rend(); ++it)
		{
			if (Contains(it->box, p))
			{
				return &*it;
			}
		}
		return nullptr;
	}

	void UpdateHover(const bool sound)
	{
		Launcher& l = g_launcher;
		const HotRegion* region = RegionAt(l.mouse);
		const std::wstring key = region ? region->key : L"";
		if (key == l.hover)
		{
			return;
		}
		l.hover = key;
		l.hover_since = Now();
		l.tip = region ? region->tip : L"";
		l.tip_drawn = false;
		if (key == L"single" || key == L"multi")
		{
			l.multiplayer_side = key == L"multi"; // its side of the art lights up (Tick), and stays lit
			StartTimer();
		}
		if (sound && region && region->click && region->hover_sound)
		{
			PlaySfx(IDR_SND_HOVER);
		}
		if (!l.tip.empty())
		{
			StartTimer();
		}
		Render();
	}

	bool IsNewsKey(const std::wstring& key)
	{
		return key == L"newsarea" || (StartsWith(key, L"news") && key != L"newsleft" && key != L"newsright" && key != L"newsretry");
	}

	void EndNewsDrag()
	{
		Launcher& l = g_launcher;
		if (!l.news_down)
		{
			return;
		}
		l.news_down = false;
		if (!l.news_dragged)
		{
			return;
		}
		if (Now() - l.news_last_time > 90)
		{
			l.news_speed = 0.0f; // held still before letting go: no throw
		}
		ScrollNewsTo(NearestCard(l.news_scroll.offset + l.news_speed * 220.0f));
	}

	void GoBack(const HWND hwnd)
	{
		Launcher& l = g_launcher;
		if (l.field == kFieldSearch && !l.credits_query.empty())
		{
			l.field_caret = l.field_anchor = 0;
			l.credits_query.clear();
			l.credits_typed = 0;
		}
		else if (l.sheet_open)
		{
			PlaySfx(IDR_SND_BACK);
			l.sheet_open = false;
		}
		else if (l.server_map_open)
		{
			l.server_map_open = false; // Esc closes the First map list first
		}
		else if (l.page == Page::ServerSetup && l.field >= 0)
		{
			FocusField(-1); // and ends the typing
		}
		else if (l.page == Page::ServerSetup)
		{
			SetPage(Page::Multiplayer);
		}
		else if (l.page == Page::Article)
		{
			SetPage(Page::News);
		}
		else if (l.page != Page::Play)
		{
			SetPage(Page::Play);
		}
		else
		{
			PlaySfx(IDR_SND_BACK, true);
			DestroyWindow(hwnd);
			return;
		}
		Render();
	}

	LRESULT CALLBACK WndProc(const HWND hwnd, const UINT msg, const WPARAM wparam, const LPARAM lparam)
	{
		Launcher& l = g_launcher;
		switch (msg)
		{
		case WM_NCHITTEST:
		{
			// drag the window by anything that is not a button
			POINT pt = { GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) };
			ScreenToClient(hwnd, &pt);
			return RegionAt(ToUnits(pt.x, pt.y)) || l.news_down || l.thumb_drag ? HTCLIENT : HTCAPTION;
		}
		case WM_NCLBUTTONDBLCLK:
			return 0; // no maximise by double-clicking the art
		case WM_NCLBUTTONDOWN:
			if (l.field >= 0)
			{
				FocusField(-1);
				Render();
			}
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		case WM_SETCURSOR:
			if (LOWORD(lparam) == HTCLIENT)
			{
				const HotRegion* region = RegionAt(l.mouse);
				LPCWSTR cursor = IDC_ARROW;
				if (l.news_dragged && l.news_down)
				{
					cursor = IDC_SIZEWE;
				}
				else if (region && StartsWith(region->key, kFieldKey))
				{
					cursor = IDC_IBEAM;
				}
				else if (region && region->click && region->key != L"srvmapclose") // off the open First map list
				{
					cursor = IDC_HAND;
				}
				SetCursor(LoadCursorW(nullptr, cursor));
				return TRUE;
			}
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		case WM_MOUSEMOVE:
		{
			if (!l.tracking_mouse)
			{
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
				l.tracking_mouse = TrackMouseEvent(&tme) != FALSE;
			}
			l.mouse = ToUnits(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			if (l.thumb_drag)
			{
				Scroller& s = *l.thumb_drag;
				const float h = (std::max)(24.0f, s.view.Height * s.view.Height / (s.view.Height + s.max));
				const float room = s.view.Height - h;
				if (room > 0.0f)
				{
					const float q = (l.mouse.Y - l.thumb_grab - s.view.Y) / room;
					s.offset = s.target = (std::max)(0.0f, (std::min)(1.0f, q)) * s.max;
				}
				Render();
				return 0;
			}
			if (l.field_drag && l.field >= 0)
			{
				MoveCaret(FieldAt(l.field, l.mouse.X), true); // selects
				Render();
				return 0;
			}
			if (l.news_down)
			{
				const float x = l.mouse.X;
				if (!l.news_dragged && std::fabs(x - l.news_start_x) > 5.0f)
				{
					l.news_dragged = true;
					SetCapture(hwnd);
				}
				if (l.news_dragged)
				{
					l.news_scroll.offset = (std::max)(0.0f, (std::min)(NewsMax(), l.news_start_offset - (x - l.news_start_x)));
					const ULONGLONG now = Now();
					const float dt = (std::max)(1.0f, static_cast<float>(now - l.news_last_time));
					l.news_speed = 0.7f * l.news_speed + 0.3f * (l.news_last_x - x) / dt;
					l.news_last_x = x;
					l.news_last_time = now;
					Render();
					return 0;
				}
			}
			UpdateHover(true);
			return 0;
		}
		case WM_MOUSELEAVE:
			l.tracking_mouse = false;
			if (!l.news_down && !l.thumb_drag)
			{
				l.pressed.clear();
				l.mouse = PointF(-1.0f, -1.0f);
				UpdateHover(false);
			}
			return 0;
		case WM_LBUTTONDOWN:
		{
			l.mouse = ToUnits(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			const HotRegion* region = RegionAt(l.mouse);
			l.pressed = region ? region->key : L"";
			if (StartsWith(l.pressed, kFieldKey))
			{
				FieldMouseDown(_wtoi(l.pressed.c_str() + wcslen(kFieldKey)));
			}
			else
			{
				FocusField(-1); // a click anywhere but a field ends the typing
			}
			SetCapture(hwnd);
			if (Scroller* s = ScrollerOfThumb(l.pressed))
			{
				const float h = (std::max)(24.0f, s->view.Height * s->view.Height / (s->view.Height + s->max));
				const float top = s->view.Y + (s->view.Height - h) * (s->max > 0.0f ? s->offset / s->max : 0.0f);
				l.thumb_drag = s;
				l.thumb_grab = l.mouse.Y - top;
			}
			else if (l.page == Page::News && IsNewsKey(l.pressed))
			{
				l.news_animating = false;
				l.news_down = true;
				l.news_dragged = false;
				l.news_start_x = l.news_last_x = l.mouse.X;
				l.news_start_offset = l.news_scroll.offset;
				l.news_last_time = Now();
				l.news_speed = 0.0f;
			}
			Render();
			return 0;
		}
		case WM_LBUTTONUP:
		{
			ReleaseCapture();
			l.field_drag = false;
			l.mouse = ToUnits(GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam));
			const bool dragged = l.news_down && l.news_dragged;
			EndNewsDrag();
			l.news_dragged = false;
			if (l.thumb_drag)
			{
				l.thumb_drag = nullptr;
				l.pressed.clear();
				Render();
				return 0;
			}
			const HotRegion* region = RegionAt(l.mouse);
			const std::wstring pressed = l.pressed;
			l.pressed.clear();
			if (dragged || !region || region->key != pressed || !region->click)
			{
				Render(); // released somewhere else, or the end of a drag (a drag doesn't open the card)
				return 0;
			}
			const std::function<void()> click = region->click; // the regions are rebuilt by the click's frame
			click();
			Render();
			UpdateHover(false);
			return 0;
		}
		case WM_MOUSEWHEEL:
		{
			POINT pt = { GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam) };
			ScreenToClient(hwnd, &pt);
			const PointF p = ToUnits(pt.x, pt.y);
			const float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wparam));
			if (l.page == Page::News && Contains(l.news_scroll.view, p) && !l.articles.empty())
			{
				// one wheel notch = one card; a touchpad's many small steps add up first
				l.wheel_sum += delta;
				if (Now() < l.wheel_lock || std::fabs(l.wheel_sum) < 40.0f)
				{
					return 0;
				}
				const int direction = l.wheel_sum < 0 ? 1 : -1; // wheel down: the next card
				l.wheel_sum = 0.0f;
				l.wheel_lock = Now() + 260;
				StepNews(direction);
				return 0;
			}
			for (auto it = g_scrollers.rbegin(); it != g_scrollers.rend(); ++it)
			{
				Scroller* s = *it;
				if (Contains(s->view, p) && s->max > 0.0f)
				{
					s->target = (std::max)(0.0f, (std::min)(s->max, s->target - delta / 120.0f * 64.0f));
					StartTimer();
					break;
				}
			}
			return 0;
		}
		case WM_CHAR:
			if (l.field >= 0 && FieldChar(l.field, static_cast<wchar_t>(wparam)))
			{
				const wchar_t c = static_cast<wchar_t>(wparam);
				FieldInsert(std::wstring_view(&c, 1));
				Render();
			}
			return 0;
		case WM_KEYDOWN:
			if (wparam == VK_ESCAPE)
			{
				GoBack(hwnd);
			}
			else if (FieldKey(wparam))
			{
				Render();
			}
			else if (l.page == Page::News && (wparam == VK_LEFT || wparam == VK_RIGHT))
			{
				StepNews(wparam == VK_LEFT ? -1 : 1);
			}
			return 0;
		case WM_TIMER:
			if (wparam == kAnimTimer)
			{
				Tick();
			}
			return 0;
		case kMsgLatest:
			LatestArrived(reinterpret_cast<LatestResult*>(lparam));
			Render();
			return 0;
		case kMsgNews:
			NewsArrived(reinterpret_cast<TextResult*>(lparam));
			Render();
			return 0;
		case kMsgImage:
			ImageArrived(reinterpret_cast<ImageResult*>(lparam));
			Render();
			return 0;
		case kMsgArticle:
			ArticleArrived(reinterpret_cast<TextResult*>(lparam));
			Render();
			return 0;
		case kMsgCheckProgress:
			CheckProgress(static_cast<int>(wparam), reinterpret_cast<std::pair<int, std::wstring>*>(lparam));
			StartTimer();
			Render();
			return 0;
		case kMsgCheckDone:
			CheckDone(reinterpret_cast<CheckResult*>(lparam));
			StartTimer();
			Render();
			return 0;
		case MM_MCINOTIFY:
			// the music reached its end: play it again (loop)
			if (wparam == MCI_NOTIFY_SUCCESSFUL && l.music_open)
			{
				PlayMusicFromStart(hwnd);
			}
			return 0;
		case WM_ACTIVATE:
			if (LOWORD(wparam) != WA_INACTIVE && l.page == Page::Settings)
			{
				LookAtInstallation(); // files may have been added or removed meanwhile
				ShowUpdate();
				StartTimer();
			}
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		case WM_SIZE:
			if (wparam == SIZE_RESTORED)
			{
				Render();
			}
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		case WM_DESTROY:
			KillTimer(hwnd, kAnimTimer);
			StopMusic();
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProcW(hwnd, msg, wparam, lparam);
		}
	}
}

int WINAPI wWinMain(_In_ const HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ const int show) // SAL as winbase.h (C28251)
{
	// the window is drawn at the screen's scale itself (as the WPF launcher was), not stretched by Windows
	SetProcessDPIAware();

	Launcher& l = g_launcher;
	l.instance = instance;
	l.start_tick = Now();

	wchar_t path[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, path, MAX_PATH);
	PathRemoveFileSpecW(path);
	l.folder = path;

	// which update is installed (it reads the pk3s), the texts and the fonts beside the art: the window opens sooner
	std::thread detect([&l]() { l.md_update = DetectUpdate(); });
	std::thread texts([&l]()
		{
			ParseAbout(ResourceText(IDR_TEXT_ABOUT));
			ParseFaq(ResourceText(IDR_TEXT_FAQ));
			ParseTeam(ResourceText(IDR_TEXT_TEAM));
			l.game_files = ParseGameFiles(ResourceText(IDR_TEXT_GAMEFILES));
			l.old_game_files = ParseGameFiles(ResourceText(IDR_TEXT_OLDGAMEFILES));
		});
	std::thread fonts(LoadFonts);

	Gdiplus::GdiplusStartupInput gdiplus_input;
	ULONG_PTR gdiplus_token = 0;
	Gdiplus::GdiplusStartup(&gdiplus_token, &gdiplus_input, nullptr);
	ChooseScale();
	BuildArt();
	detect.join();
	texts.join();
	fonts.join();
	LoadSettings();
	FindMissingFiles(); // each time the launcher opens: the warning on PLAY (amber emblem) when the installation is wrong

	// the PLAY page at once
	l.art_fade.Snap(1.0f);
	l.play_fade.Snap(1.0f);
	l.page_fade.Snap(1.0f);
	l.modes_fade.Snap(1.0f);
	l.glow_single_fade.Snap(1.0f);

	WNDCLASSEXW wc = { sizeof(wc) };
	wc.lpfnWndProc = WndProc;
	wc.hInstance = instance;
	// the icon at the sizes Windows asks for (large: taskbar / Alt+Tab, small: the title), taken from the .ico's own
	// 16-256 px pictures instead of one 32 px picture scaled
	wc.hIcon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_LAUNCHER), IMAGE_ICON,
		GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
	wc.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_LAUNCHER), IMAGE_ICON,
		GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = L"MovieDuelsLauncher";
	RegisterClassExW(&wc);

	// centred on the work area, borderless and layered (the art has its own frame and window buttons)
	RECT work = {};
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
	const int x = work.left + (work.right - work.left - l.width) / 2;
	const int y = work.top + (work.bottom - work.top - l.height) / 2;
	l.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_APPWINDOW, wc.lpszClassName, L"MovieDuels",
		WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, x, y, l.width, l.height, nullptr, nullptr, instance, nullptr);
	if (!l.hwnd || !CreateSurface())
	{
		FreeSurface();
		FreeArt();
		Gdiplus::GdiplusShutdown(gdiplus_token);
		return 1;
	}
	ShowUpdate();
	Render();
	ShowWindow(l.hwnd, show);
	StartMusic(l.hwnd);
	StartUp();
	Render();

	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	DeleteMusicFile();
	FreeSurface();
	FreeArt(); // before GDI+ goes
	Gdiplus::GdiplusShutdown(gdiplus_token);
	return 0;
}