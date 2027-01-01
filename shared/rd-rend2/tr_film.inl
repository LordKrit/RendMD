/*
========================================================================
RendMD film mode (rmd_film 1): lamps like on a film set, air that carries their light, a film camera's lens and stock,
and pictures made of many samples (film_render, film_still). Part of tr_aaa.cpp.

rendmd/<map>/film.cfg, then rendmd/film.cfg for every map. A file is a list of looks:
  look <name>
  house <rooms> [sky]                         how much of the map's own light stays
  light <name> x y z  tx ty tz  r g b  power  [angle a] [soft s] [size s] [square] [haze h] [flicker f] [noshadow] [off]
        a lamp at x y z that shines at t. power: 1 = lights a white wall at t white. angle: width of its cone, soft: how much of it fades,
        size: half width of the lamp, big lamps make soft shadows. Only for sets that are built round their lamps, as the studio is
  haze <density> <floor z> <fall-off> <forward 0..0.9> <r g b own glow> <clouds 0..1> [wind x y z]
  lens <f-stop, 0 none> <focus, 0 = the figure> <oval 1..2> <glow> <halation> <streaks> <colour fringe>
  map <people> <shadows> <beams>              a look without lamps of its own is lit by the lamps of the map (tr_film_map.inl): how much of them
  rays <bounce> <mirrors>                     how much of the light that bounces and of mirrors the ray tracing brings, 1 = as in nature
  grade <stops> <auto 0..1> <contrast> <saturation> <shadow r g b> <light r g b> <grain> <vignette> <bars, e.g. 2.39, 0 none>
In the console the same lines, lamps apart, work on the look that is on: film haze 0.0004
========================================================================
*/
static const int FILM_LAMPS = 8;
#ifdef __has_include
#if __has_include("tr_film_lamps.inl")
#define FILM_LAMPS_OWN	// a file for lamps of one's own, not part of RendMD
#endif
#endif
struct lamp_t { char name[24]; vec3_t at, to, color; float power, angle, soft, size, haze, flicker; bool square, noShadow, off; int way; };	// way: 0, it stays where it is
struct look_t
{
	char name[32]; float house, houseSky; lamp_t lamp[FILM_LAMPS]; int lamps;
	float haze[4], glow[3], clouds, wind[3];
	float figures, shades, beams;	// without lamps of its own a look uses the map's: how much of them on people, in their shadows, in the air
	float bounce, mirror, fstop, focus, oval, bloom, halation, streak, fringe;
	float stops, autoExp, contrast, saturation, shadow[3], light[3], grain, vignette, bars;
	bool own;
};
#include "tr_film_time.inl"
struct lit_t { vec3_t at, ax[3], color; float ci, co, tanh, size, haze, reach, power; bool square, own, hidden; float dim; int layer; int fig; vec3_t fx[3]; float ftan, freach; };	// layer: its shadow map; fig: a second one, only the people in it and close to them; own: not a lamp of the map; hidden: nothing to see at its place; dim: how much weaker it was made on people
static struct
{
	bool shaders; std::vector<look_t> looks; int at; bool read, failed; cvar_t* on, * pick, * rays, * tune, * quality, * shadowSize, * res, * bars, * blurNear, * blurFar;
	GLuint a, b, shadow, noise, haze, haze2, streak[2], acc, work8; FBO_t* fbo[FILM_LAMPS * 2]; int size, w, h; bool attached;
	lit_t lit[FILM_LAMPS]; int lits; vec3_t target; float yaw; int targetFrame; float dist;
	bool map; float fig, around, grid, front;	// lit by the lamps of the map; how far the people stand apart; the light all round them; what the rays leave of the light grid's part
	// recording
	int rec, sample, samples, frames, lastTime; double t0, fps, shutter, weight, len; char dir[64]; char keep[3][32]; int startReal; bool closed, saveNow; float lens[2];
} s_film;
#ifdef FILM_LAMPS_OWN
static bool FilmOwnWord(lamp_t* p, const char* w); static void FilmOwnPlace(const lamp_t& p, vec3_t at, vec3_t to); static void FilmOwnRead(); static void FilmOwnRegister(); static int FilmOwnLamps(const trRefdef_t* rd, int n, int most); static const char* FilmOwnSave(const lamp_t& p);
#endif

static void FilmDefault(look_t* l, const char* name)
{
	memset(l, 0, sizeof(*l)); Q_strncpyz(l->name, name, sizeof(l->name));
	l->house = l->houseSky = l->bounce = l->mirror = l->figures = l->shades = l->beams = 1.0f; l->haze[2] = 0.002f; l->haze[3] = 0.55f; l->clouds = 0.5f; l->oval = 1.0f; l->bloom = 0.05f; l->contrast = 1.0f; l->saturation = 1.0f; l->vignette = 0.3f;
	VectorSet(l->shadow, 1.0f, 1.0f, 1.0f); VectorSet(l->light, 1.0f, 1.0f, 1.0f); VectorSet(l->wind, 6.0f, 3.0f, 1.5f);
}
static lamp_t* FilmLamp(look_t* l, const char* name, const bool make)
{
	for (int i = 0; i < l->lamps; i++) if (!Q_stricmp(l->lamp[i].name, name)) return l->lamp + i;
	if (!make || l->lamps >= FILM_LAMPS) return nullptr;
	lamp_t* p = l->lamp + l->lamps++; memset(p, 0, sizeof(*p)); Q_strncpyz(p->name, name, sizeof(p->name));
	p->angle = 50.0f; p->soft = 0.35f; p->size = 8.0f; p->haze = 1.0f; p->power = 2.0f; VectorSet(p->color, 1.0f, 1.0f, 1.0f); return p;
}
static bool FilmLine(look_t* l, const char arg[][32], const int n)	// arg[0] is the key
{
	const auto f = [&](const int i, const float d = 0.0f) { return i < n ? static_cast<float>(atof(arg[i])) : d; };
	const char* k = arg[0];
	if (!Q_stricmp(k, "house")) { l->house = f(1, 1.0f); l->houseSky = f(2, l->house); }
	else if (!Q_stricmp(k, "haze"))
	{
		for (int i = 0; i < 4 && 1 + i < n; i++) l->haze[i] = f(1 + i);
		if (n > 7) VectorSet(l->glow, f(5), f(6), f(7));
		if (n > 8) l->clouds = f(8);
		if (n > 11) VectorSet(l->wind, f(9), f(10), f(11));
	}
	else if (!Q_stricmp(k, "lens")) { float* v[7] = { &l->fstop, &l->focus, &l->oval, &l->bloom, &l->halation, &l->streak, &l->fringe }; for (int i = 0; i < 7 && 1 + i < n; i++) *v[i] = f(1 + i); l->oval = Com_Clamp(1.0f, 2.5f, l->oval); }
	else if (!Q_stricmp(k, "grade"))
	{
		float* v[13] = { &l->stops, &l->autoExp, &l->contrast, &l->saturation, l->shadow, l->shadow + 1, l->shadow + 2, l->light, l->light + 1, l->light + 2, &l->grain, &l->vignette, &l->bars };
		for (int i = 0; i < 13 && 1 + i < n; i++) *v[i] = f(1 + i);
	}
	else if (!Q_stricmp(k, "map")) { l->figures = f(1, 1.0f); l->shades = f(2, 1.0f); l->beams = f(3, 1.0f); }
	else if (!Q_stricmp(k, "rays")) { l->bounce = f(1, 1.0f); l->mirror = f(2, 1.0f); }
	else if (!Q_stricmp(k, "light") && n > 1)
	{
		lamp_t* p = FilmLamp(l, arg[1], true); if (!p) return false;
		int i = 2; const auto num = [&](const int a) { return a < n && (arg[a][0] == '-' || arg[a][0] == '.' || (arg[a][0] >= '0' && arg[a][0] <= '9')); };
		float* v[10] = { p->at, p->at + 1, p->at + 2, p->to, p->to + 1, p->to + 2, p->color, p->color + 1, p->color + 2, &p->power };
		if (num(2)) for (int j = 0; j < 10 && num(i); j++) *v[j] = f(i++);
		for (; i < n; i++)
		{
			const char* w = arg[i];
#ifdef FILM_LAMPS_OWN
			if (FilmOwnWord(p, w)) continue;
#endif
			if (!Q_stricmp(w, "square")) p->square = true; else if (!Q_stricmp(w, "round")) p->square = false;
			else if (!Q_stricmp(w, "noshadow")) p->noShadow = true; else if (!Q_stricmp(w, "shadow")) p->noShadow = false;
			else if (!Q_stricmp(w, "off")) p->off = true; else if (!Q_stricmp(w, "on")) p->off = false;
			else if (!Q_stricmp(w, "del")) { *p = l->lamp[--l->lamps]; return true; }
			else if (!Q_stricmp(w, "angle")) { const float x = f(++i); p->angle = Com_Clamp(2.0f, 150.0f, x); } else if (!Q_stricmp(w, "soft")) { const float x = f(++i); p->soft = Com_Clamp(0.01f, 1.0f, x); }
			else if (!Q_stricmp(w, "size")) { const float x = f(++i); p->size = Q_max(0.1f, x); } else if (!Q_stricmp(w, "haze")) p->haze = f(++i); else if (!Q_stricmp(w, "flicker")) p->flicker = f(++i);
			else if (!Q_stricmp(w, "power")) p->power = f(++i);
			else if (!Q_stricmp(w, "color") && i + 3 < n) { VectorSet(p->color, f(i + 1), f(i + 2), f(i + 3)); i += 3; }
			else if (!Q_stricmp(w, "pos") && i + 3 < n) { VectorSet(p->at, f(i + 1), f(i + 2), f(i + 3)); i += 3; }
			else if (!Q_stricmp(w, "aim") && i + 3 < n) { VectorSet(p->to, f(i + 1), f(i + 2), f(i + 3)); i += 3; }
			else ri.Printf(PRINT_ALL, "film: light has no \"%s\"\n", w);
		}
	}
	else return false;
	return true;
}
static void FilmRead(const char* file, const bool own)
{
	void* buf = nullptr; if (ri.FS_ReadFile(file, &buf) <= 0 || !buf) return;
	const char* p = static_cast<const char*>(buf); RMD_BeginParse();
	for (;;)
	{
		const char* t = COM_ParseExt(&p, qtrue); if (!t[0]) break;
		char arg[40][32] = {}; int n = 1; Q_strncpyz(arg[0], t, 32);
		while ((t = COM_ParseExt(&p, qfalse))[0]) if (n < 40) Q_strncpyz(arg[n++], t, 32);
		if (!Q_stricmp(arg[0], "look")) { look_t l; FilmDefault(&l, arg[1]); l.own = own; s_film.looks.push_back(l); }
		else if (s_film.looks.empty() || !FilmLine(&s_film.looks.back(), arg, n)) ri.Printf(PRINT_WARNING, "%s: \"%s\" not understood\n", file, arg[0]);
	}
	RMD_EndParse(); ri.FS_FreeFile(buf);
}
static look_t* FilmLook()
{
	if (!s_film.read)
	{
		s_film.read = true; s_film.looks.clear(); s_film.at = 0; s_film.targetFrame = -1;
		FilmRead(va("rendmd/%s/film.cfg", s_map), true); FilmRead("rendmd/film.cfg", false);
#ifdef FILM_LAMPS_OWN
		FilmOwnRead();
#endif
		if (s_film.looks.empty()) { look_t l; FilmDefault(&l, "plain"); l.autoExp = 1.0f; s_film.looks.push_back(l); }
	}
	if (s_film.pick->modified)
	{	// picked in the menu
		s_film.pick->modified = qfalse;
		if (!Q_stricmp(s_film.pick->string, "auto")) s_film.at = 0;	// the map's own first look, or the first of all
		else if (s_film.pick->string[0]) for (size_t i = 0; i < s_film.looks.size(); i++) if (!Q_stricmp(s_film.looks[i].name, s_film.pick->string)) { s_film.at = static_cast<int>(i); s_history = Q_min(s_history, 1); break; }
	}
	return &s_film.looks[s_film.at];
}
static bool FilmOn() { return s_active && s_film.on && s_film.on->integer > 0 && !s_film.failed && !tr.msaaResolveFbo && !s_cubemapPass; }
static bool FilmTaa() { return V(V_TAA) > 0.0f || (FilmOn() && !s_film.rec); }
static bool FilmRec() { return FilmOn() && s_film.rec != 0; }
// how long a blade is seen in one picture, in ms: film's 1/48 s, or what a recording was asked for
static float FilmBladeShutter() { return FilmOn() && s_film.rec == 1 && s_film.fps > 0.0 ? Com_Clamp(1.0f, 60.0f, static_cast<float>(s_film.shutter / 360.0 * 1000.0 / s_film.fps)) : 20.8f; }
// what light has to be to come out of the film camera as it was painted (see FilmGrade), 0 = the film mode is not on
static look_t* FilmLook(); static float MapStops(); static float AdaptMin(); static float AdaptMax();
extern float s_adaptNow;
static float FilmPainted()
{
	if (!FilmOn() || !s_film.attached) return 0.0f;
	const look_t* l = FilmLook();
	const bool autoExp = r_autoExposure->integer || r_forceAutoExposure->integer;
	if (s_film.map) return 1.0f / Q_max(0.05f, powf(2.0f, l->stops + V(V_EXPOSURE) + MapStops()) * (autoExp ? Com_Clamp(AdaptMin(), AdaptMax(), s_adaptNow) : 2.0f));
	return 1.0f / Q_max(0.05f, powf(2.0f, l->stops + V(V_EXPOSURE)) * (autoExp ? 1.0f + (Com_Clamp(0.5f, 5.0f, s_adaptNow) - 1.0f) * Com_Clamp(0.0f, 1.0f, l->autoExp) : 1.0f));
}

// ---- console
static void FilmStop(const char* why)
{
	if (!s_film.rec) return;
	const int rec = s_film.rec; s_film.rec = 0;
	if (rec == 1) { ri.Cvar_Set("fixedtime", s_film.keep[0]); ri.Cvar_Set("com_maxfps", s_film.keep[1]); } else ri.Cvar_Set("cl_paused", s_film.keep[2]);
	s_history = 0;
	ri.Printf(PRINT_ALL, "film: %s, %i pictures in films/%s, %.1f s\n", why, s_film.frames, s_film.dir, (ri.Milliseconds() - s_film.startReal) * 0.001f);
}
static void FilmStart(const int kind, const char* name)
{
	if (!FilmOn()) { ri.Printf(PRINT_ALL, "film: rmd_film is off (or rmd_msaa is on)\n"); return; }
	FilmStop("stopped");
	Q_strncpyz(s_film.dir, name && name[0] ? name : "film", sizeof(s_film.dir));
	const char* cv[3] = { "fixedtime", "com_maxfps", "cl_paused" }; for (int i = 0; i < 3; i++) Q_strncpyz(s_film.keep[i], ri.Cvar_VariableString(cv[i]), 32);
	s_film.rec = kind; s_film.sample = s_film.frames = 0; s_film.weight = 0.0; s_film.t0 = -1.0; s_film.startReal = ri.Milliseconds(); s_film.closed = s_film.saveNow = false; s_film.lastTime = -1;
	if (kind == 1) { ri.Cvar_Set("fixedtime", "1"); ri.Cvar_Set("com_maxfps", "0"); } else ri.Cvar_Set("cl_paused", "1");
}
static void FilmRender_f()
{	// film_render <name> [seconds, 0 = until film_stop] [pictures a second] [shutter in degrees]
	const int n = ri.Cmd_Argc();
	s_film.len = n > 2 ? atof(ri.Cmd_Argv(2)) : 0.0; s_film.fps = n > 3 ? Com_Clamp(1.0f, 120.0f, atof(ri.Cmd_Argv(3))) : 24.0; s_film.shutter = n > 4 ? Com_Clamp(10.0f, 360.0f, atof(ri.Cmd_Argv(4))) : 180.0;
	FilmStart(1, n > 1 ? ri.Cmd_Argv(1) : "film");
}
static void FilmStill_f()
{	// film_still <name> [samples]: the game stands still while the picture gets better
	const int n = ri.Cmd_Argc(); s_film.samples = n > 2 ? Q_max(1, atoi(ri.Cmd_Argv(2))) : 128; FilmStart(2, n > 1 ? ri.Cmd_Argv(1) : "still");
}
static void FilmStop_f() { FilmStop("stopped"); }
static void FilmLook_f()
{
	FilmLook(); const int n = static_cast<int>(s_film.looks.size()); const char* a = ri.Cmd_Argc() > 1 ? ri.Cmd_Argv(1) : "list";
	if (!Q_stricmp(a, "next")) s_film.at = (s_film.at + 1) % n; else if (!Q_stricmp(a, "prev")) s_film.at = (s_film.at + n - 1) % n;
	else if (!Q_stricmp(a, "reload")) { const int was = s_film.at; s_film.read = false; s_film.shaders = true; FilmLook(); s_film.at = Q_min(was, static_cast<int>(s_film.looks.size()) - 1); }
	else if (Q_stricmp(a, "list")) { bool hit = false; for (int i = 0; i < n && !hit; i++) if (!Q_stricmp(s_film.looks[i].name, a)) { s_film.at = i; hit = true; } if (!hit) ri.Printf(PRINT_ALL, "film: no look \"%s\"\n", a); }
	else for (int i = 0; i < n; i++) ri.Printf(PRINT_ALL, "%s %s%s\n", i == s_film.at ? "->" : "  ", s_film.looks[i].name, s_film.looks[i].own ? "  (this map)" : "");
	ri.Printf(PRINT_ALL, "film look: %s\n", FilmLook()->name); s_history = Q_min(s_history, 1);
}
static void Film_f()
{
	look_t* l = FilmLook(); const int n = Q_min(ri.Cmd_Argc() - 1, 40); char arg[40][32] = {};
	for (int i = 0; i < n; i++) Q_strncpyz(arg[i], ri.Cmd_Argv(i + 1), 32);
#ifndef FILM_LAMPS_OWN
	if (n > 0 && !Q_stricmp(arg[0], "light")) { ri.Printf(PRINT_ALL, "film: the light comes from the map, a set's own lamps stand in its film.cfg\n"); return; }
#endif
	if (n > 0 && FilmLine(l, arg, n)) return;
	ri.Printf(PRINT_ALL, "film haze|lens|grade|map|rays|house ...  (as in film.cfg)   film_look next|prev|list|reload|<name>   film_save   film_render <name> [seconds] [fps] [shutter]   film_still <name> [samples]   film_stop\n");
	for (int i = 0; i < l->lamps; i++) { const lamp_t& p = l->lamp[i]; ri.Printf(PRINT_ALL, "  %-10s at %.0f %.0f %.0f to %.0f %.0f %.0f  colour %.2f %.2f %.2f power %.2f angle %.0f size %.0f%s\n", p.name, p.at[0], p.at[1], p.at[2], p.to[0], p.to[1], p.to[2], p.color[0], p.color[1], p.color[2], p.power, p.angle, p.size, p.off ? " off" : ""); }
}
#ifdef FILM_LAMPS_OWN
#define FILM_WAY(p) FilmOwnSave(p)
#else
#define FILM_WAY(p) ""
#endif
static void FilmSave_f()
{
	const look_t* cur = FilmLook(); std::string s = "// made by film_save\n";
	for (look_t& l : s_film.looks)
	{
		if (&l != cur && !l.own) continue;
		l.own = true; s += va("look %s\nhouse %g %g\n", l.name, l.house, l.houseSky);
		s += va("haze %g %g %g %g %g %g %g %g %g %g %g\n", l.haze[0], l.haze[1], l.haze[2], l.haze[3], l.glow[0], l.glow[1], l.glow[2], l.clouds, l.wind[0], l.wind[1], l.wind[2]);
		s += va("lens %g %g %g %g %g %g %g\n", l.fstop, l.focus, l.oval, l.bloom, l.halation, l.streak, l.fringe);
		s += va("rays %g %g\nmap %g %g %g\n", l.bounce, l.mirror, l.figures, l.shades, l.beams);
		s += va("grade %g %g %g %g %g %g %g %g %g %g %g %g %g\n", l.stops, l.autoExp, l.contrast, l.saturation, l.shadow[0], l.shadow[1], l.shadow[2], l.light[0], l.light[1], l.light[2], l.grain, l.vignette, l.bars);
		for (int i = 0; i < l.lamps; i++)
		{
			const lamp_t& p = l.lamp[i];
			s += va("light %s %g %g %g %g %g %g %g %g %g %g angle %g soft %g size %g haze %g flicker %g %s%s%s%s\n", p.name, p.at[0], p.at[1], p.at[2], p.to[0], p.to[1], p.to[2], p.color[0], p.color[1], p.color[2], p.power,
				p.angle, p.soft, p.size, p.haze, p.flicker, FILM_WAY(p), p.square ? "square" : "round", p.noShadow ? " noshadow" : "", p.off ? " off" : "");
		}
		s += "\n";
	}
	ri.FS_WriteFile(va("rendmd/%s/film.cfg", s_map), s.c_str(), static_cast<int>(s.size())); ri.Printf(PRINT_ALL, "film: wrote rendmd/%s/film.cfg\n", s_map);
}
struct mapLamp_t { vec3_t at, n, color; float size; bool sun, hidden; };	// color: the light it gives at a distance of 1
static std::vector<mapLamp_t> s_mapLamps; static char s_mapFor[64];
static void FilmRegister()
{
	s_film.on = RMD_Cvar("rmd_film", "0", CVAR_ARCHIVE);
	s_film.tune = RMD_Cvar("rmd_filmTune", "0", 0);				// for work on the look: glsl/aaa_film*.glsl instead of the built-in shaders, film_look reload reads them again
	s_film.pick = RMD_Cvar("rmd_filmLook", "", CVAR_ARCHIVE); s_film.pick->modified = s_film.pick->string[0] ? qtrue : qfalse;	// the look the menu picked, a map without it starts with its first
	s_film.rays = RMD_Cvar("rmd_filmRays", "1", CVAR_ARCHIVE);				// ray tracing on the graphics card (Vulkan): 0 never, 1 for film_still and film_render, 2 always
	s_film.quality = RMD_Cvar("rmd_filmQuality", "2", CVAR_ARCHIVE);		// 1 fast, 2 normal, 3 slow: steps through the haze, samples of soft shadows
	s_film.shadowSize = RMD_Cvar("rmd_filmShadowSize", "2048", CVAR_ARCHIVE);
	s_film.bars = RMD_Cvar("rmd_filmBars", "0", CVAR_ARCHIVE);				// black bars above and below: 0 none, 1 as wide as the look wants them, or 2.39
	s_film.blurNear = RMD_Cvar("rmd_filmBlurNear", "0", CVAR_ARCHIVE);		// depth of field in front of the figure
	s_film.blurFar = RMD_Cvar("rmd_filmBlurFar", "1", CVAR_ARCHIVE);			// and behind it: 0 sharp, 1 as the look wants it, 2 twice as much
	s_film.res = RMD_Cvar("rmd_filmShadows", "8", CVAR_ARCHIVE);			// how many lamps throw shadows
	s_times.on = RMD_Cvar("rmd_filmTimes", "0", 0);						// prints what each step costs the graphics card
	s_film.read = s_film.failed = false; s_mapLamps.clear(); s_mapFor[0] = 0; s_film.rec = 0; s_film.at = 0; s_film.grid = 1.0f;
#ifdef FILM_LAMPS_OWN
	FilmOwnRegister();
#endif
	static const struct { const char* n; void (*f)(); } c[] = { { "film", Film_f }, { "film_look", FilmLook_f }, { "film_save", FilmSave_f }, { "film_render", FilmRender_f }, { "film_still", FilmStill_f }, { "film_stop", FilmStop_f } };
	for (const auto& x : c)
	{
		ri.Cmd_RemoveCommand(x.n);
#ifdef SP_GAME
		ri.Cmd_AddCommand(x.n, x.f);
#else
		ri.Cmd_AddCommand(x.n, x.f, "film mode, see FILM.md");
#endif
	}
}

// ---- textures
static void RaysDrop(bool contextLost); static void RaysBegin(int now);
static void FilmDrop(const bool contextLost)
{
	RaysDrop(contextLost); TimesDrop(contextLost);
	GLuint* t[] = { &s_film.a, &s_film.b, &s_film.shadow, &s_film.noise, &s_film.haze, &s_film.haze2, &s_film.streak[0], &s_film.streak[1], &s_film.acc };
	for (GLuint* x : t) { if (*x && !contextLost) qglDeleteTextures(1, x); *x = 0; }
	memset(s_film.fbo, 0, sizeof(s_film.fbo)); s_film.attached = false; s_film.w = s_film.h = 0;
}
static bool FilmTextures()
{
	if (s_film.w == s_width && s_film.h == s_height && s_film.a) return true;
	const int size = Com_Clampi(256, 4096, s_film.shadowSize->integer);
	s_film.w = s_width; s_film.h = s_height; s_film.size = size;
	s_film.a = MakeTex(s_width, s_height, 1, GL_RGBA8, GL_NEAREST); s_film.b = MakeTex(s_width, s_height, 1, GL_RGBA16, GL_NEAREST);
	for (GLuint* t : { &s_film.haze, &s_film.haze2 }) *t = MakeTex((s_width + 1) / 2, (s_height + 1) / 2, 1, GL_RGBA16F, GL_LINEAR);
	for (GLuint& t : s_film.streak) t = MakeTex(s_width / 4, s_height / 4, 1, GL_RGBA16F, GL_LINEAR);
	s_film.acc = MakeTex(s_width, s_height, 1, GL_RGBA32F, GL_NEAREST);
	{	// clouds: smooth noise that repeats after 64 steps
		static byte px[64 * 64 * 64]; std::vector<float> v(64 * 64 * 64), g(64 * 64 * 64); uint32_t s = 12345; float lo = 9, hi = -9;
		for (int o = 0; o < 4; o++)
		{
			const int f = 4 << o; const float amp = powf(0.55f, o);
			for (int i = 0; i < f * f * f; i++) { s = s * 1664525u + 1013904223u; g[i] = (s >> 8 & 0xffff) / 65535.0f; }
			for (int z = 0; z < 64; z++) for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++)
			{
				const float q[3] = { x * f / 64.0f, y * f / 64.0f, z * f / 64.0f }; int i[3], j[3]; float t[3];
				for (int k = 0; k < 3; k++) { i[k] = static_cast<int>(q[k]); t[k] = q[k] - i[k]; t[k] = t[k] * t[k] * (3 - 2 * t[k]); j[k] = (i[k] + 1) % f; }
				const auto G = [&](const int a, const int b, const int c) { return g[(c * f + b) * f + a]; };
				const auto M = [](const float a, const float b, const float w) { return a + (b - a) * w; };
				v[(z * 64 + y) * 64 + x] += amp * M(M(M(G(i[0], i[1], i[2]), G(j[0], i[1], i[2]), t[0]), M(G(i[0], j[1], i[2]), G(j[0], j[1], i[2]), t[0]), t[1]), M(M(G(i[0], i[1], j[2]), G(j[0], i[1], j[2]), t[0]), M(G(i[0], j[1], j[2]), G(j[0], j[1], j[2]), t[0]), t[1]), t[2]);
			}
		}
		for (const float x : v) { lo = Q_min(lo, x); hi = Q_max(hi, x); }
		for (size_t i = 0; i < v.size(); i++) px[i] = static_cast<byte>((v[i] - lo) / (hi - lo) * 255.0f);
		qglGenTextures(1, &s_film.noise); GL_SelectTexture(8); qglBindTexture(GL_TEXTURE_3D, s_film.noise);
		qglTexImage3D(GL_TEXTURE_3D, 0, GL_R8, 64, 64, 64, 0, GL_RED, GL_UNSIGNED_BYTE, px);
		qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0); qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		for (const GLenum w : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R }) qglTexParameteri(GL_TEXTURE_3D, w, GL_REPEAT);
	}
	qglGenTextures(1, &s_film.shadow); GL_SelectTexture(9); qglBindTexture(GL_TEXTURE_2D_ARRAY, s_film.shadow);
	qglTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, size, size, FILM_LAMPS * 2, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
	qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0); qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST); qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); qglTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_NONE);
	bool ok = true;
	for (int i = 0; i < FILM_LAMPS * 2; i++)
	{
		if (!s_film.fbo[i]) s_film.fbo[i] = FBO_Create(va("_filmLamp%i", i), size, size);
		FBO_Bind(s_film.fbo[i]); qglFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, s_film.shadow, 0, i); qglDrawBuffer(GL_NONE); qglReadBuffer(GL_NONE);
		ok = ok && qglCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	}
	FBO_Bind(nullptr);
	if (!ok) { ri.Printf(PRINT_WARNING, "film: render targets refused, film mode off\n"); s_film.failed = true; }
	return ok;
}
// the lit pass writes colour, roughness, normal and kind of what it draws, only while the film mode is on
static void FilmAttach(const bool on)
{
	if (on == s_film.attached || !tr.renderFbo) return;
	FBO_Bind(tr.renderFbo);
	qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 4, GL_TEXTURE_2D, on ? s_film.a : 0, 0); qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 5, GL_TEXTURE_2D, on ? s_film.b : 0, 0);
	SceneTargets(on);
	if (on && qglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		ri.Printf(PRINT_WARNING, "film: material buffers refused, film mode off\n"); s_film.failed = true;
		for (int i = 4; i < 6; i++) qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, 0, 0);
		SceneTargets(false); FBO_Bind(nullptr); return;
	}
	s_film.attached = on; FBO_Bind(nullptr);
}
bool R_FILM_Buffers() { return s_film.attached; }

// recording: the shutter is closed for the rest of this picture, nothing needs to be lit
static bool FilmShut(const int now) { if (s_film.rec != 1 || s_film.t0 < 0.0 || s_film.weight <= 0.0) return false; const double a = (now - s_film.t0) * s_film.fps / 1000.0; return (a - floor(a)) * 360.0 >= s_film.shutter; }

// ---- front end
static bool R_FILM_Rays();
static float FilmNoise(const float x) { const float i = floorf(x), f = x - i, u = f * f * (3 - 2 * f); const auto h = [](const float n) { const float s = sinf(n * 12.9898f) * 43758.547f; return s - floorf(s); }; return h(i) + (h(i + 1) - h(i)) * u; }
// is this inside a wall
static bool FilmSolid(const vec3_t p)
{
	const mnode_t* n = tr.world->nodes; while (n->contents == -1) { const cplane_t* pl = n->plane; n = n->children[DotProduct(p, pl->normal) - pl->dist > 0.0f ? 0 : 1]; }
	return n->cluster == -1;
}
#include "tr_film_map.inl"
// a lamp that stands somewhere: its place in this frame's list, and the view that throws its shadows
static bool FilmStand(const trRefdef_t* rd, const lamp_t& p, const int i, const int n, const int layer)
{
	if (p.off || p.power <= 0.0f) return false;
	lit_t& q = s_film.lit[n]; vec3_t to; const float t = (rd->time % 3600000) * 0.001f; memset(&q, 0, sizeof(q)); q.own = q.hidden = true; q.dim = 1.0f; VectorCopy(p.at, q.at); VectorCopy(p.to, to);
#ifdef FILM_LAMPS_OWN
	FilmOwnPlace(p, q.at, to);
#endif
	VectorSubtract(to, q.at, q.ax[0]); const float len = VectorNormalize(q.ax[0]), dist = Q_max(1.0f, len);
	vec3_t up = { 0.0f, 0.0f, 1.0f }; if (fabsf(q.ax[0][2]) > 0.95f) VectorSet(up, 0.0f, 1.0f, 0.0f);
	CrossProduct(up, q.ax[0], q.ax[1]); VectorNormalize(q.ax[1]); CrossProduct(q.ax[0], q.ax[1], q.ax[2]);
	const float h = DEG2RAD(p.angle * 0.5f), fl = p.flicker > 0.0f ? 1.0f - p.flicker * (0.55f * FilmNoise(t * 7.0f + i * 17.3f) + 0.45f * FilmNoise(t * 19.0f + i * 5.1f)) : 1.0f;
	q.power = p.power * fl * dist * dist; VectorCopy(p.color, q.color); q.co = cosf(h); q.ci = cosf(h * (1.0f - p.soft)); q.tanh = tanf(h) * 1.02f; q.size = p.size; q.square = p.square; q.haze = p.haze;
	q.reach = Com_Clamp(400.0f, 9000.0f, dist * sqrtf(Q_max(p.power, 0.01f) * 400.0f)); q.layer = q.fig = -1;
	if (!p.noShadow && !FilmShut(rd->time) && n < s_film.res->integer && FilmView(rd, q.at, q.ax, q.tanh, q.reach, layer, 0)) q.layer = layer;
	return true;
}
#ifdef FILM_LAMPS_OWN
#include "tr_film_lamps.inl"
#endif
// the lamps of this frame
void R_FILM_Views(trRefdef_t* rd)
{
	const bool world = !(rd->rdflags & (RDF_NOWORLDMODEL | RDF_SKYBOXPORTAL)) && tr.world;
	if (!world) return;
	const bool on = FilmOn() && s_texDown && tr.bladeImage && tr.ssrMaskImage && FilmTextures();
	FilmAttach(on);
	if (!on || s_film.failed) { s_film.lits = 0; s_film.map = false; VectorSet4(s_filmHouse, 1.0f, 1.0f, 0.0f, 0.0f); return; }
	const timesCpu_t timed; const look_t* l = FilmLook(); RaysBegin(rd->time); VectorSet4(s_filmHouse, l->house, l->houseSky, R_FILM_Rays() ? 2.0f : 1.0f, 0.0f);
	{	// the figure the camera looks at: near the middle and near
		float best = 1e9f; vec3_t at; VectorMA(rd->vieworg, 160.0f, rd->viewaxis[0], at); at[2] -= 24.0f; bool found = false;
		for (int i = 0; i < rd->num_entities; i++)
		{
			const refEntity_t& e = rd->entities[i].e; if (e.reType != RT_MODEL || !e.ghoul2 || e.renderfx & (RF_FIRST_PERSON | RF_NOSHADOW) || e.radius < 30.0f) continue;
			vec3_t d; VectorSubtract(e.lightingOrigin[0] || e.lightingOrigin[1] || e.lightingOrigin[2] ? e.lightingOrigin : e.origin, rd->vieworg, d);
			const float z = DotProduct(d, rd->viewaxis[0]); if (z < 10.0f || z > 1600.0f) continue;
			const float x = DotProduct(d, rd->viewaxis[1]) / z; if (fabsf(x) > 1.1f) continue;
			const float s = z * (0.35f + fabsf(x)); if (s < best) { best = s; found = true; VectorCopy(e.origin, at); }
		}
		const float yaw = atan2f(rd->viewaxis[0][1], rd->viewaxis[0][0]), k = s_film.targetFrame == backEndData->realFrameNumber - 1 && Distance(at, s_film.target) < 200.0f ? (s_film.rec ? 0.01f : 0.12f) : 1.0f;
		if (found || k == 1.0f) for (int i = 0; i < 3; i++) s_film.target[i] += (at[i] - s_film.target[i]) * k;
		float dy = yaw - s_film.yaw; while (dy > M_PI) dy -= 2 * M_PI; while (dy < -M_PI) dy += 2 * M_PI; s_film.yaw += dy * k;
		s_film.targetFrame = backEndData->realFrameNumber;
	}
	int n = 0; s_film.map = l->lamps == 0; s_film.grid = 1.0f;
#ifdef FILM_LAMPS_OWN
	n = FilmOwnLamps(rd, n, s_film.map ? 6 : FILM_LAMPS);
#endif
	if (s_film.map) n = FilmMapLamps(rd, l, n);
	for (int i = 0; i < l->lamps && n < FILM_LAMPS; i++) if (FilmStand(rd, l->lamp[i], i, n, s_film.map ? FILM_LAMPS - 1 - n : n)) n++;
	s_film.lits = n;
	if (s_film.rec)
	{	// where on the lens and on the picture's grain this sample looks
		const float r = sqrtf(Halton(s_film.sample + 1, 5)), a = Halton(s_film.sample + 1, 7) * 2.0f * M_PI; s_film.lens[0] = r * cosf(a); s_film.lens[1] = r * sinf(a);
	}
}
static float FilmFocal(const float fovx) { return 18.0f / tanf(DEG2RAD(fovx * 0.5f)); }	// mm, on a 36 mm wide picture
static constexpr float MM_UNIT = 28.0f;		// a figure of 64 units is 1.80 m
// a recording looks through a real lens. With only one side blurred, or another strength, that is done on each sample's picture instead
static bool FilmTrueLens() { return FilmRec() && s_film.blurNear->value == 1.0f && s_film.blurFar->value == 1.0f; }
// recording: the eye moves over the glass of the lens, what is in focus stays where it is
static void FilmLensView(viewParms_t* vp)
{
	const look_t* l = FilmLook(); if (l->fstop <= 0.0f || !FilmTrueLens()) return;
	const float focus = l->focus > 0.0f ? l->focus : s_film.dist; if (focus < 8.0f) return;
	const float r = FilmFocal(vp->fovX) / (2.0f * l->fstop) / MM_UNIT, x = s_film.lens[0] * r / l->oval, y = s_film.lens[1] * r;
	VectorMA(vp->ori.origin, -x, vp->ori.axis[1], vp->ori.origin); VectorMA(vp->ori.origin, y, vp->ori.axis[2], vp->ori.origin);	// x to the right, y up
	R_RotateForViewer(&vp->world, vp);
	vp->projectionMatrix[8] -= vp->projectionMatrix[0] * x / focus; vp->projectionMatrix[9] -= vp->projectionMatrix[5] * y / focus;
}

#include "tr_film_glsl.inl"
