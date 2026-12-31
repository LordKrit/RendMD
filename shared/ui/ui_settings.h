// The settings pages (ui/settings/*.menu in SP, ui/MD_MP/settings/*.menu in MP).
//
// A page is an ordinary .menu file. A menu that has the keyword "settingsPage" is drawn and worked by ui_settings.c instead of
// ui_shared.c: a list that scrolls, switches, choice buttons, sliders with a number field, pictures and explanations.
// Every other menu is untouched. All keywords are explained at the top of the first page (ui/settings/gameplay.menu).

#pragma once

#define SETTINGS_RENDERERS 3

// what a setting has on top of the usual itemDef
typedef struct settingDef_s
{
	qboolean	row;			// stands in the list
	qboolean	advanced;		// only after "Show advanced settings"
	qboolean	restart;		// needs a video restart: waits until "Restart video now"
	qboolean	cards;			// drawn as big pictures
	qboolean	toggle;			// an ITEM_TYPE_MULTI with two choices, drawn as a switch (first choice = off)
	qboolean	upper;			// capital letters
	qboolean	important;		// a key that should be set
	qboolean	fit;			// small pictures (cursors)
	int			renderer;		// 1 Vanilla, 2 Rend2, 3 RendMD: belongs to this renderer only
	float		corner;			// round corners, in pixels at 1920 x 1080
	int			cornerMask;		// 1 top left, 2 top right, 4 bottom right, 8 bottom left
	const char* defval;			// default
	float		step;			// slider
	float		factor;			// slider: shown number = value * factor
	const char* unit;			// slider
	const char* showCvar;		// only shown while this cvar...
	const char* showVals;		// ...has one of these values
	const char* needCvar;		// greyed out unless this cvar...
	const char* needVals;		// ...has one of these values
	const char* needText;		// why
	const char* warnCvar;		// a warning while this cvar...
	const char* warnVals;
	const char* warnText;
	const char* more;			// second, longer text
	const char* live;			// a picture put together from the values
	const char* pad;			// a button of the controller
	int			numPics;		// one picture for each choice
	const char** pics;
	float* picFps;				// > 0: a sheet of 5 x 8 pictures that move
	float* picVals;				// sliders: the value the picture was made with
	int			numExplain;		// one text for each choice
	const char** explain;
	float* explainVals;			// sliders
	int			numExec;		// one console command for each choice
	const char** exec;
	int			numPresets;		// name, "cvar value cvar value ..."
	const char** presets;
} settingDef_t;

// what a settings page has on top of the usual menuDef
typedef struct settingsMenu_s
{
	const char* title;			// name of the page
	qboolean	changedPage;	// lists what is not on its default
	rectDef_t	list;			// the list
	float		listFull;		// its height without the bar for the video restart
	rectDef_t	info;			// picture and explanation
	itemDef_t* sel;				// chosen row
	float		scroll, scrollTo;
	qboolean	advanced;		// advanced settings are shown
} settingsMenu_t;

void	 Settings_Reset(void);
void	 Settings_Paint(menuDef_t* menu);
void	 Settings_HandleKey(menuDef_t* menu, int key, qboolean down);
void	 Settings_MouseMove(const menuDef_t* menu, float x, float y);
void	 Settings_Opened(menuDef_t* menu);
void	 Settings_Frame(void);
int		 Settings_GamepadKey(const menuDef_t* menu, int key);
const char* Settings_MenuAlias(const char* name);

void	 Settings_Script(const char* what);
void	 Settings_CheckMenu(menuDef_t* menu);
qboolean Settings_ItemKeyword(itemDef_t* item, const char* key, int handle);
qboolean Settings_MenuKeyword(menuDef_t* menu, const char* key, int handle);

settingDef_t* Settings_ItemData(itemDef_t* item);
settingsMenu_t* Settings_MenuData(menuDef_t* menu);

// in ui_shared.c
extern menuDef_t Menus[];
extern int menuCount;
void Display_SetKeyBindPending(qboolean pending);
