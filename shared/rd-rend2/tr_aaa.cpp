/*
RendMD9: the cinematic path of rend2 (rmd_enable), from LordKrit's RendMD (GPLv2), with work by Zinney. Maps with rendmd/<map>/scene.cfg have data of their own, all others run with the light
they came with (rmd_allMaps). Documentation: rendmd/README.md

  materials   rendmd/<map>/<texture>_n + _rmo override what the map's textures have (R_AAA_Material)
  lighting    linear light; baked light from light.rmd; reflections traced on screen in lightall.glsl against last frame's picture,
			  reflection probes fill in what the screen does not show; contact shadows
  view        jittered every frame, resolved with motion vectors (temporal AA)
  post        haze and light scattering, TAA, motion blur, depth of field, bloom, filmic tone map

Everything is a cvar (rmd_*), read live unless marked "map load".
*/
#include <algorithm>
#include <vector>
#include "tr_local.h"
#include "tr_aaa.h"
#include "q_jobs.h"
#include "tr_weather.h"

extern bool r_levelsSnap;
extern int r_numdlights;
extern void RB_UpdateLevels(FBO_t* hdrFbo, vec4i_t hdrBox, int autoExposure);

enum
{
	V_ON, V_SSR, V_SSRSTEPS, V_SSRDIST, V_CONTACT, V_EMISSIVE, V_SABER, V_SABERLIGHT, V_FILM, V_HERO, V_HEROFILL, V_BODY, V_TAA, V_BLOOM, V_MBLUR, V_DOF, V_DOFFOCUS,
	V_FOG, V_SCATTER, V_EXPOSURE, V_CONTRAST, V_SATURATION, V_VIGNETTE, V_GRAIN, V_DEBUG, V_MATERIALS, V_MSAA,
	V_ALLMAPS, V_SABER3D, V_SABERSTYLE, V_SABERWIDTH, V_SABERGLOW, V_SABERBLUR, V_SABERTRAIL, V_SABERSTROKE, V_SABERREACH, V_SABERSHADOWS, V_CLASH, V_FACES, V_HEAT, V_DUST, V_GLARE, V_PRESET, V_MAPFOG, V_MAPFOGCOLOR, V_FINE, V_BOLTS, V_BOLTSTYLE, V_BOLTSIZE, V_BOLTGLOW, V_BOLTLIGHT, V_BOLTSPARKS, V_BOLTMARKS, V_BOLTMARKSTIME, V_WRINKLES, V_COUNT
};
static struct { const char* name; const char* def; cvar_t* cv; } s_v[V_COUNT] = {
	{ "rmd_enable", "1", nullptr },					// map load: the whole path
		{ "rmd_reflections", "0.85", nullptr },		// strength of the traced reflections, 0 = probes only
	{ "rmd_reflectionSteps", "8", nullptr },	// 8 .. 48, 0 = off
	{ "rmd_reflectionDistance", "1800", nullptr },
	{ "rmd_contactShadows", "0", nullptr },
	{ "rmd_lights", "9", nullptr },			// brightness of the map's glowing textures
	{ "rmd_sabers", "5", nullptr },			// brightness of saber blades
	{ "rmd_saberLight", "1", nullptr },		// light sabers and shots throw on the room
	{ "rmd_filmLight", "1", nullptr },			// duel_dotf: rooms lit like the film (daylight in the hangar, plasma columns...)
	{ "rmd_characterLight", "1.5", nullptr },	// light on characters, over the room they stand in
	{ "rmd_characterFill", "1", nullptr },		// the least light on people: in a dark room they keep a soft key light, as on a film set. 0 = none, 2 = a lot
	{ "rmd_characterShadows", "0.8", nullptr },	// soft shadows characters leave on floors and walls
	{ "rmd_taa", "0", nullptr },
	{ "rmd_bloom", "0.05", nullptr },
	{ "rmd_motionBlur", "0", nullptr },		// 1 = shutter open the whole frame (at 60 fps)
	{ "rmd_lensBlur", "0", nullptr },				// lens blur for screenshots and filming, 1 = normal
	{ "rmd_lensFocus", "0", nullptr },			// focus distance in units, 0 = what the middle of the view shows
	{ "rmd_fog", "0.4", nullptr },
	{ "rmd_scatter", "0.5", nullptr },			// sabers and shots light the air
	{ "rmd_exposure", "0", nullptr },			// stops
	{ "rmd_contrast", "1.08", nullptr },
	{ "rmd_saturation", "1.04", nullptr },
	{ "rmd_vignette", "0.25", nullptr },
	{ "rmd_grain", "0", nullptr },
	{ "rmd_debug", "0", nullptr },				// 1 motion, 2 bloom only, 3 no haze, 4 what the reflection rays find, 5 direction of the baked light, 6 baked light
	{ "rmd_materials", "1", nullptr },			// map load
	{ "rmd_msaa", "0", nullptr },				// map load: keep MSAA next to the temporal AA
	{ "rmd_allMaps", "1", nullptr },			// map load: maps without data of their own as well, with the light they were made with
	{ "rmd_3dSabers", "0", nullptr },			// blades as solid rods, 0 = the game's pictures
	{ "rmd_saberStyle", "0", nullptr },		// 0 = the film chosen in the saber menu, 1 TPM .. 9 TROS, 10 BetterSabers, 11 TCW, 12 Shadow Lord, 13 TCW rough (Zinney), 14 Rebels
	{ "rmd_saberWidth", "1", nullptr },
	{ "rmd_saberGlow", "1", nullptr },
	{ "rmd_saberBlur", "1", nullptr },			// 1 = blurred along the swing like film
	{ "rmd_saberTrail", "0", nullptr },		// a coloured streak behind the white swing of a solid blade: strength, 0 = none as in the films, up to 2
	{ "rmd_saberStroke", "0", nullptr },		// 0 = as the blade was made (Zinney's blades have his strokes), 1 Zinney's Clone Wars stroke behind every blade, 2 his Shadow Lord stroke
	{ "rmd_saberReach", "260", nullptr },		// how far a blade lights the room
	{ "rmd_saberShadows", "0", nullptr },		// blades that throw real shadows, nearest first
	{ "rmd_clash", "1", nullptr },				// flash where blades meet
	{ "rmd_faces", "0", nullptr },				// map load: skin that light goes into, wet eyes, strands of hair
	{ "rmd_heat", "0.6", nullptr },				// shimmering air over lava, embers; over hot sand
	{ "rmd_dust", "1", nullptr },				// open worlds: wind and sun in the dust, whirlwinds, plumes behind what moves (0-2)
	{ "rmd_glare", "1", nullptr },				// the suns dazzle (0-2)
	{ "rmd_preset", "exec rmd_fast.cfg", nullptr },	// only for the menu row: what it runs (vstr) when another preset is picked
	{ "rmd_mapFog", "2.2", nullptr },			// how thin the map's own fog is over dark things (1 = as blended in linear light: hazier than the map was made for)
	{ "rmd_mapFogColor", "1.6", nullptr },		// power from its display colour to light: 2.2 = exact, lower = paler, as rend2 shows it
	{ "rmd_characterDetail", "1", nullptr },	// threads in cloth, pores in skin, grain in leather, uneven gloss: characters do not look like plastic. 0 = off
	{ "rmd_lightning", "1", nullptr },			// force lightning and sparks as real bolts with depth, forks and light (tr_aaa_bolt.inl). 0 = the game's flat lines
	{ "rmd_lightningStyle", "1", nullptr },		// 1 Revenge of the Sith: a few bolts, violet blue. 2 Return of the Jedi: fewer and thicker, cyan. 3 Battlefront II: a bundle of many, blue
	{ "rmd_lightningSize", "1", nullptr },		// how thick
	{ "rmd_lightningGlow", "1", nullptr },		// the coloured glow around them
	{ "rmd_lightningLight", "1", nullptr },		// light they throw on the room
	{ "rmd_lightningSparks", "1", nullptr },	// how many sparks fly where it hits
	{ "rmd_lightningMarks", "1", nullptr },		// what it burns into walls, floors and people (tr_aaa_burn.inl): how dark, up to 2. 0 = the small random marks of the game
	{ "rmd_lightningMarksTime", "45", nullptr },	// seconds they stay on walls and floors
	{ "rmd_wrinkles", "1", nullptr },			// wrinkles that come and go with the expression, and the shadow of the lid on the eye (tr_aaa_face.inl): how deep, up to 2. 0 = none
};
static float V(const int i) { return s_v[i].cv ? s_v[i].cv->value : 0.0f; }
float R_AAA_Wrinkles() { return Com_Clamp(0.0f, 2.0f, V(V_WRINKLES)); }

static bool FilmOn(); static bool FilmTaa(); static bool FilmRec(); static float FilmBladeShutter(); static float FilmPainted(); static void FilmLensView(viewParms_t* vp); static int FilmSample(); static void FilmRegister(); static void FilmDrop(bool contextLost); static vec4_t s_filmHouse = { 1.0f, 1.0f, 0.0f, 0.0f };	// tr_film.inl
FBO_t* FBO_Create(const char* name, int width, int height); void R_RotateForViewer(orientationr_t* ori, viewParms_t* viewParms); void R_SetupProjectionZ(viewParms_t* viewParms);
static char		s_levelMap[MAX_QPATH];		// named by the level load, before the renderer starts again
static char		s_map[MAX_QPATH];
static bool		s_active, s_own;
static int		s_cubemapPass;

static matrix_t	s_curVP, s_prevVP, s_curInvVP;	// without jitter
static int		s_vpFrame = -1;
static vec2_t	s_jitter, s_prevJitter;
static int		s_jitterFrame = -1;

static image_t* s_taa[2];
static image_t* s_work;
static image_t* s_lava;				// gfx/rendmd/lava.png
image_t* R_AAA_LavaImage() { return s_lava; }
static image_t* s_zinney[3];		// Zinney's saber outlines and swing strokes
static int		s_width, s_height;
static const int MIPS = 7;
static GLuint	s_texDown, s_texUp, s_texTile, s_texAir, s_texThick, s_texRoom;
static int		s_history;					// frames of usable history
static int		s_taaIndex;

static bool s_levelNew;	// named by a level load and not used yet
void R_AAA_LevelLoadBegin(const char* mapName)
{
	Q_strncpyz(s_levelMap, COM_SkipPath(mapName ? const_cast<char*>(mapName) : const_cast<char*>("")), sizeof(s_levelMap));
	COM_StripExtension(s_levelMap, s_levelMap, sizeof(s_levelMap));
	s_levelNew = true;
}

/*
========================================================================
rendmd/<map>/scene.cfg: what this map has. The file switches the path on for the map.
  zone minx miny minz maxx maxy maxz  lampr lampg lampb [dim]     colour of the lamps in a room, strength of its baked light
  column x y glassradius coreradius                          plasma columns
  plasma <name>   glass <name>   strip <shader> <min y>      shaders drawn or lit in a special way (part of the name)
  use <map>          the data of that map, for maps that are the same place; nothing else in the file counts
  lava <name>                                                lava shaders (part of the name; "lava" everywhere when left out)
  haze <density> r g b   embers <n> minx miny minz maxx maxy maxz   exposure <stops>
  sky <r g b>        colour the sky picture is multiplied with
  mist <z> <height> <density> r g b [wind x y]               mist that lies on the ground at z and thins out over that height, in drifting wisps
  dry minx miny minz maxx maxy maxz                          no mist in here (rooms), up to 8
  vapor minx miny minz maxx maxy maxz  floor height density r g b [light]
                     fog in a room, up to 6: lies on the floor and thins out over height; colour of its own and how much of the light around it it takes
  modellight <part of a model's file name> x y z radius r g b [flicker]
                     a live light that burns as long as such a model is in the picture (screens that change colour when they are used), up to 16
  wind <strength>    how hard it blows for plants with "deformVertexes wind", 1 if left out
  storm <sky> <stops> r g b                                  lightning: how much brighter the sky and, out of doors, the picture get, and its colour
  bolt <seconds> <seconds>                                   a flash every so many seconds, how far ahead; up to 6. A shader flashes with it by
															 rgbGen wave inversesawtooth -19 20 <ahead / seconds> <1 / seconds>
  shaft cx cy cz  ux uy uz  vx vy vz  dx dy dz  r g b [round]
                     a beam of light in the air, up to 24: middle of the opening it comes through, the two half sides of the opening, where the
                     light goes to (as long as the beam is), its colour, 2 = round opening, 4 = with corners (4 if left out)
  drop <image>                                               painted reflection stages to leave out (part of the image name)
  retex <shader> <new shader> [units]  [minx miny minz maxx maxy maxz]   other pictures on the map's surfaces, only in this look.
					 new shader "none" hides them. units: size of one repeat, laid straight over the world; 0 or missing keeps the map's own layout
  materials <folder>                                         rendmd/<folder> is looked through for _n and _rmo after rendmd/<map>
========================================================================
*/
struct scene_t { float wind; int vapors; vec4_t vapor[24]; bool own; int zones, columns, drops; vec4_t zmin[12], zmax[12], lamp[12], col[16]; char plasma[64], glass[64], strip[64], drop[8][64]; float stripY; char lava[64]; vec4_t haze; vec3_t emberMin, emberMax; int embers; float exposure; vec4_t sky; char materials[64]; float mist[8]; vec4_t dry[16]; int drys; float storm[5], bolt[6][2]; int bolts; };
static scene_t s_scene;
struct modlight_t { char part[56]; vec3_t at, c; float radius, flicker, on; };
static std::vector<modlight_t> s_modLights; static int s_modTime;
float R_AAA_Wind() { return s_scene.wind > 0.0f || s_scene.own ? s_scene.wind : 1.0f; }
struct retex_t { char from[64], to[64]; float units; vec3_t lo, hi; };
static std::vector<retex_t> s_retex;
struct shaft_t { vec4_t a, b, t, col; vec3_t dir, mid; float reach; };	// rows of the way from the world into the beam: across -1..1, across -1..1, along 0..1; col.w: roundness
static std::vector<shaft_t> s_shafts;
static struct { vec4_t box[8]; float z[8]; int n; } s_heat;	// lava seen from above: rectangle and height

// lights that belong to a model: they come and go with it, over a quarter of a second
int R_AAA_ModelLights(dlight_t* to, const int room, const trRefEntity_t* ents, const int count, const int time)
{
	if (s_modLights.empty()) return 0;
	const float step = Com_Clamp(0.0f, 0.1f, (time - s_modTime) * 0.001f) * 4.0f; s_modTime = time;
	int n = 0, k = 0;
	for (modlight_t& l : s_modLights)
	{
		bool here = false;
		for (int i = 0; i < count && !here; i++)
			if (ents[i].e.reType == RT_MODEL && ents[i].e.hModel) { const model_t* m = R_GetModelByHandle(ents[i].e.hModel); here = m && strstr(m->name, l.part); }
		l.on = Com_Clamp(0.0f, 1.0f, l.on + (here ? step : -step)); k++;
		if (l.on <= 0.0f || n >= room) continue;
		dlight_t* d = to + n++; memset(d, 0, sizeof(*d));
		const float t = time * 0.001f + k * 5.1f, w = l.on * (1.0f + l.flicker * (0.6f * sinf(t * 2.1f) * sinf(t * 0.7f + 1.0f) + 0.4f * sinf(t * 17.0f + sinf(t * 5.0f) * 3.0f)));
		VectorCopy(l.at, d->origin); VectorScale(l.c, w, d->color); d->radius = l.radius; d->additive = 1;
	}
	return n;
}

static cvar_t* s_roomLights;			// rmd_roomLights: lamps of a room, 1 on, 0 out (light_off.rmd)
static char s_dataMap[64];			// whose light.rmd: maps that are the same place share one
static bool LoadScene(const char* map)
{
	memset(&s_scene, 0, sizeof(s_scene)); s_scene.wind = 1.0f;
	s_retex.clear(); s_shafts.clear(); s_modLights.clear();
	Q_strncpyz(s_dataMap, map, sizeof(s_dataMap));
	void* buf = nullptr;
	if (ri.FS_ReadFile(va("rendmd/%s/scene.cfg", map), &buf) <= 0 || !buf)
		return false;
	const char* p = static_cast<const char*>(buf);
	RMD_BeginParse();
	for (;;)
	{
		const char* t = COM_ParseExt(&p, qtrue);
		if (!t[0]) break;
		char key[32]; Q_strncpyz(key, t, sizeof(key));
		char arg[16][64] = {}; int n = 0;
		while (n < 16 && (t = COM_ParseExt(&p, qfalse))[0]) Q_strncpyz(arg[n++], t, 64);
		auto f = [&](int i) { return static_cast<float>(atof(arg[i])); };
		if (!Q_stricmp(key, "use") && arg[0][0] && Q_stricmp(arg[0], map))
		{
			char other[64]; Q_strncpyz(other, arg[0], sizeof(other));
			RMD_EndParse();
			ri.FS_FreeFile(buf);
			return LoadScene(other);
		}
		if (!Q_stricmp(key, "zone") && s_scene.zones < 12)
		{
			const int z = s_scene.zones++;
			VectorSet4(s_scene.zmin[z], f(0), f(1), f(2), 0); VectorSet4(s_scene.zmax[z], f(3), f(4), f(5), 0); VectorSet4(s_scene.lamp[z], f(6), f(7), f(8), n > 9 ? f(9) : 1.0f);
		}
		else if (!Q_stricmp(key, "column") && s_scene.columns < 16) { const int c = s_scene.columns++; VectorSet4(s_scene.col[c], f(0), f(1), f(2), f(3)); }
		else if (!Q_stricmp(key, "plasma")) Q_strncpyz(s_scene.plasma, arg[0], 64);
		else if (!Q_stricmp(key, "lava")) Q_strncpyz(s_scene.lava, arg[0], 64);
		else if (!Q_stricmp(key, "haze")) VectorSet4(s_scene.haze, f(1), f(2), f(3), f(0));
		else if (!Q_stricmp(key, "sky")) VectorSet4(s_scene.sky, f(0), f(1), f(2), 1.0f);
		else if (!Q_stricmp(key, "exposure")) s_scene.exposure = f(0);
		else if (!Q_stricmp(key, "mist")) for (int i = 0; i < 8; i++) s_scene.mist[i] = f(i);
		else if (!Q_stricmp(key, "dry") && s_scene.drys < 8) { vec4_t* q = s_scene.dry + 2 * s_scene.drys++; VectorSet4(q[0], f(0), f(1), f(2), 0.0f); VectorSet4(q[1], f(3), f(4), f(5), 0.0f); }
		else if (!Q_stricmp(key, "modellight") && s_modLights.size() < 16 && n > 7)
		{
			modlight_t l{}; Q_strncpyz(l.part, arg[0], sizeof(l.part)); VectorSet(l.at, f(1), f(2), f(3)); l.radius = f(4); VectorSet(l.c, f(5), f(6), f(7)); l.flicker = n > 8 ? f(8) : 0.0f;
			s_modLights.push_back(l);
		}
		else if (!Q_stricmp(key, "wind")) s_scene.wind = Q_max(0.0f, f(0));
		else if (!Q_stricmp(key, "vapor") && s_scene.vapors < 6)
		{
			vec4_t* q = s_scene.vapor + 4 * s_scene.vapors++;
			VectorSet4(q[0], f(0), f(1), f(2), f(8)); VectorSet4(q[1], f(3), f(4), f(5), Q_max(1.0f, f(7))); VectorSet4(q[2], f(9), f(10), f(11), f(12)); VectorSet4(q[3], f(6), 0.0f, 0.0f, 0.0f);
		}
		else if (!Q_stricmp(key, "storm")) for (int i = 0; i < 5; i++) s_scene.storm[i] = f(i);
		else if (!Q_stricmp(key, "bolt") && s_scene.bolts < 6 && f(0) > 0.5f) { s_scene.bolt[s_scene.bolts][0] = f(0); s_scene.bolt[s_scene.bolts++][1] = f(1); }
		else if (!Q_stricmp(key, "embers")) { s_scene.embers = static_cast<int>(f(0)); VectorSet(s_scene.emberMin, f(1), f(2), f(3)); VectorSet(s_scene.emberMax, f(4), f(5), f(6)); }
		else if (!Q_stricmp(key, "glass")) Q_strncpyz(s_scene.glass, arg[0], 64);
		else if (!Q_stricmp(key, "strip")) { Q_strncpyz(s_scene.strip, arg[0], 64); s_scene.stripY = f(1); }
		else if (!Q_stricmp(key, "materials")) Q_strncpyz(s_scene.materials, arg[0], 64);
		else if (!Q_stricmp(key, "retex") && n >= 2)
		{
			retex_t r; Q_strncpyz(r.from, arg[0], 64); Q_strncpyz(r.to, arg[1], 64); r.units = f(2);
			for (int i = 0; i < 3; i++) { r.lo[i] = n > 8 ? f(3 + i) : -1e9f; r.hi[i] = n > 8 ? f(6 + i) : 1e9f; }
			s_retex.push_back(r);
		}
		else if (!Q_stricmp(key, "shaft") && n >= 15 && s_shafts.size() < 24)
		{
			vec3_t m[3] = {}, x = {}; shaft_t s = {}; const vec3_t c = { f(0), f(1), f(2) };
			for (int k = 0; k < 3; k++) VectorSet(m[k], f(3 + k * 3), f(4 + k * 3), f(5 + k * 3));
			CrossProduct(m[1], m[2], x); const float det = DotProduct(m[0], x);
			if (fabsf(det) > 1.0f)
			{
				float* row[3] = { s.a, s.b, s.t };
				for (int k = 0; k < 3; k++) { CrossProduct(m[(k + 1) % 3], m[(k + 2) % 3], x); VectorScale(x, 1.0f / det, row[k]); row[k][3] = -DotProduct(row[k], c); }
				VectorSet4(s.col, f(12), f(13), f(14), n > 15 ? Q_max(1.0f, f(15)) : 4.0f);
				s.reach = VectorLength(m[2]); VectorScale(m[2], 1.0f / s.reach, s.dir); VectorMA(c, 0.5f, m[2], s.mid);
				s.reach = 0.5f * s.reach + VectorLength(m[0]) + VectorLength(m[1]);
				s_shafts.push_back(s);
			}
		}
		else if (!Q_stricmp(key, "drop") && s_scene.drops < 8) Q_strncpyz(s_scene.drop[s_scene.drops++], arg[0], 64);
	}
	RMD_EndParse();
	ri.FS_FreeFile(buf);
	s_scene.own = true;
	return true;
}

// a surface of the map gets another shader (retex in scene.cfg): its name, or null. Works on the map as it lies in memory, before it is read
const char* R_AAA_Retex(const char* shader, drawVert_t* v, const int count)
{
	if (!s_active || s_retex.empty() || count <= 0) return nullptr;
	const retex_t* r = nullptr;
	vec3_t mid = { 0, 0, 0 }, n = { 0, 0, 0 };
	for (const retex_t& q : s_retex)
	{
		if (Q_stricmp(q.from, shader)) continue;
		if (!r) for (int i = 0; i < count; i++) for (int j = 0; j < 3; j++) { mid[j] += v[i].xyz[j] / count; n[j] += v[i].normal[j]; }
		r = &q;
		if (mid[0] >= q.lo[0] && mid[1] >= q.lo[1] && mid[2] >= q.lo[2] && mid[0] < q.hi[0] && mid[1] < q.hi[1] && mid[2] < q.hi[2]) break;
		r = nullptr; VectorClear(mid); VectorClear(n);
	}
	if (!r) return nullptr;
	if (!Q_stricmp(r->to, "none"))
	{	// shrunk to a point
		for (int i = 1; i < count; i++) VectorCopy(v[0].xyz, v[i].xyz);
		return nullptr;
	}
	if (r->units > 0.0f)
	{
		const float x = fabsf(n[0]), y = fabsf(n[1]), z = fabsf(n[2]);
		const int a = z >= x && z >= y ? 0 : x >= y ? 1 : 0, b = z >= x && z >= y ? 1 : 2;
		for (int i = 0; i < count; i++) { v[i].st[0] = v[i].xyz[a] / r->units; v[i].st[1] = -v[i].xyz[b] / r->units; }
	}
	return r->to;
}

static bool EyeOutside() { vec3_t e; VectorCopy(backEnd.viewParms.ori.origin, e); return R_IsOutside(e); }
bool R_AAA_Own() { return s_active && s_scene.own; }

// lightning: 0 to 1, a sharp start that dies within a twentieth of its round. The same wave as rgbGen wave inversesawtooth -19 20
static float Flash(const double seconds)
{
	float sum = 0.0f;
	for (int i = 0; i < s_scene.bolts; i++)
	{
		double u = (seconds + s_scene.bolt[i][1]) / s_scene.bolt[i][0]; u -= floor(u);
		sum = Q_max(sum, static_cast<float>(1.0 - 20.0 * u));
	}
	return sum;
}

int R_AAA_ShaderKind(const char* name)
{
	if (!s_active) return 0;
	if (Q_stristr(name, "saberDamageGlow")) return 4;
	if (const int k = R_OUT_ShaderKind(name)) return k;
	if (!Q_stricmpn(name, "textures/", 9) && Q_stristr(COM_SkipPath(const_cast<char*>(name)), s_scene.lava[0] ? s_scene.lava : "lava") && !Q_stristr(name, "system/") && !Q_stristr(name, "rock") && !Q_stristr(name, "lamp")) return 5;
	if (s_scene.plasma[0] && Q_stristr(name, s_scene.plasma)) return 1;
	if (s_scene.glass[0] && Q_stristr(name, s_scene.glass)) return 2;
	return s_scene.strip[0] && !Q_stricmp(name, s_scene.strip) ? 3 : 0;
}

// a stage this path leaves out: painted reflections, and the old fake gloss on characters
static int LeaveAlone(const char* path);
bool R_AAA_DropStage(const shaderStage_t* st, const char* shaderName)
{
	if (!s_active || !st->active || !st->bundle[0].image[0]) return false;
	const char* img = st->bundle[0].image[0]->imgName;
	for (int i = 0; i < s_scene.drops; i++)
		if (Q_stristr(img, s_scene.drop[i])) return true;
	if (Q_stricmpn(shaderName, "models/players/", 15) || LeaveAlone(shaderName) == 2)
		return false;
	const int tg = st->bundle[0].tcGen;
	return st->alphaGen == AGEN_LIGHTING_SPECULAR
		|| ((tg == TCGEN_ENVIRONMENT_MAPPED || tg == TCGEN_ENVIRONMENT_MAPPED_SP || tg == TCGEN_ENVIRONMENT_MAPPED_SP_FP) && !st->glow);
}

// saber shadows need the shadow maps of r_dlightMode 2. They are switched on here for this renderer alone: writing the
// setting would slow the normal rend2 down as well when the player goes back to it
cvar_t* R_AAA_DlightMode(cvar_t* mode)
{
	static cvar_t own;
	if (RMD_Cvar("rmd_saberShadows", "0", CVAR_ARCHIVE)->integer <= 0 || mode->integer >= 2)
		return mode;
	own = *mode;
	own.integer = 2;
	own.value = 2.0f;
	return &own;
}

static bool s_lookMine;

// reads "set name value" lines of a look file. false = no such file
struct lookValue_t { char name[40], value[32]; };
static bool ReadLook(const char* file, lookValue_t* out, const int max, int* count)
{
	void* buf = nullptr;
	*count = 0;
	if (ri.FS_ReadFile(file, &buf) <= 0 || !buf) { if (buf) ri.FS_FreeFile(buf); return false; }
	for (const char* p = static_cast<const char*>(buf); *p && *count < max;)
	{
		if (sscanf(p, " set %39s %31[^; \t\r\n]", out[*count].name, out[*count].value) == 2 && Q_stricmp(out[*count].name, "rmd_preset"))
			(*count)++;
		while (*p && *p != ';' && *p != '\n') p++;
		if (*p) p++;
	}
	ri.FS_FreeFile(buf);
	return true;
}

// The look Film is gone (dennis, 2026-12-24: all but the player out of focus hurts the eyes) and no menu row switches its lens blur
// off. Settings saved with it become High, once when the game starts. Whoever wants the blur for a screenshot sets rmd_lensBlur in
// the console: it lasts until the game is closed. The marker lives in the engine, a vid_restart loads this DLL anew.
static void LeaveFilm()
{
	const cvar_t* done = RMD_Cvar("rmd_filmGone", "0", 0);
	if (done->integer) return;
	ri.Cvar_Set("rmd_filmGone", "1");
	if (V(V_DOF) <= 0.0f && Q_stricmp(ri.Cvar_VariableString("rmd_preset"), "exec rmd_film.cfg")) return;
	static lookValue_t v[40]; int n;
	if (ReadLook("rmd_high.cfg", v, 40, &n))
	{
		for (int i = 0; i < n; i++) ri.Cvar_Set(v[i].name, v[i].value);
		ri.Cvar_Set("rmd_preset", "exec rmd_high.cfg");
	}
	ri.Cvar_Set("rmd_lensBlur", "0");
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": the look Film is gone, now High\n");
}

// (2026-12-31) a swing is one white shape with a tight rim, as in the films. The coloured streak behind it goes off once, by itself
static void FilmSwings()
{
	if (RMD_Cvar("rmd_saberFilmSwing", "0", CVAR_ARCHIVE)->integer) return;
	ri.Cvar_Set("rmd_saberFilmSwing", "1");
	ri.Cvar_Set("rmd_saberTrail", "0");
}

// A new version of a look: the file sets rmd_looks to a higher number than the saved settings have. Whoever plays with that look gets
// its new values, once when the game starts. Custom keeps everything. (Version 2, 2026-12-25: sabers light the room.)
static void NewLooks()
{
	const cvar_t* had = RMD_Cvar("rmd_looks", "0", CVAR_ARCHIVE);
	char file[MAX_QPATH];
	Q_strncpyz(file, ri.Cvar_VariableString("rmd_preset"), sizeof(file));
	static lookValue_t v[40]; int n;
	if (Q_stricmpn(file, "exec rmd_", 9) || !ReadLook(file + 5, v, 40, &n)) return;
	int version = 0;
	for (int i = 0; i < n; i++) if (!Q_stricmp(v[i].name, "rmd_looks")) version = atoi(v[i].value);
	if (version <= had->integer) return;
	for (int i = 0; i < n; i++) ri.Cvar_Set(v[i].name, v[i].value);
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": new values of the look taken over from %s\n", file + 5);
}

// The looks are the files rmd_fast.cfg and rmd_high.cfg, rmd_preset is "exec " and the file. The menu rows switch the
// name to Custom, but the console, an old settings file or a new version of a look can change values without it. Then the name is
// corrected here, the player's values stay. Never the other way round: Custom stays Custom. Looked at twice, some frames apart,
// because the menu sets the name first and runs the file after it.
void R_AAA_CheckLook()
{
	static char s_name[MAX_QPATH];
	static lookValue_t s_want[40];
	static int s_wants, s_wrong, s_tick;
	if (!s_lookMine || (++s_tick & 15)) return;
	const char* name = ri.Cvar_VariableString("rmd_preset");
	if (Q_stricmp(name, s_name))
	{
		Q_strncpyz(s_name, name, sizeof(s_name));
		s_wants = s_wrong = 0;
		if (!Q_stricmpn(name, "exec rmd_", 9) && !ReadLook(s_name + 5, s_want, ARRAY_LEN(s_want), &s_wants))
			ri.Cvar_Set("rmd_preset", "echo " REND_LOOK_NAME ": own settings");	// no such look
		return;
	}
	bool same = true;
	for (int i = 0; i < s_wants && same; i++)	// a look also switches the game's own solid core off, that is no row of its page
		same = Q_stricmpn(s_want[i].name, "rmd_", 4) || fabsf(static_cast<float>(atof(ri.Cvar_VariableString(s_want[i].name)) - atof(s_want[i].value))) < 0.001f;
	s_wrong = same ? 0 : s_wrong + 1;
	if (s_wrong < 2) return;
	s_wrong = 0;
	ri.Cvar_Set("rmd_preset", "echo " REND_LOOK_NAME ": own settings");	// the menu's own text for Custom
}

void R_AAA_Register()
{
	for (auto& v : s_v)
		v.cv = RMD_Cvar(v.name, v.def, CVAR_ARCHIVE);
	s_roomLights = RMD_Cvar("rmd_roomLights", "1", 0);	// not kept: a map always starts with its lamps on
	if (s_levelMap[0]) ri.Cvar_Set("rmd_roomLights", "1");

	// a level load names its map before the renderer restarts; a vid_restart in a running map does not
	// (the renderer can restart a second time in the load, when "mapname" is still "nomap" or the map before)
	if (s_levelMap[0] && (s_levelNew || ri.Cvar_VariableIntegerValue("sv_running")))
		Q_strncpyz(s_map, s_levelMap, sizeof(s_map));
	else if (ri.Cvar_VariableIntegerValue("sv_running"))
		Q_strncpyz(s_map, COM_SkipPath(ri.Cvar_VariableString("mapname")), sizeof(s_map));	// MP: "mp/duel6"
	else
	{
		s_map[0] = '\0';
#ifndef SP_GAME
		// a client of another server: the engine says which map it is on its way to (cl_main.cpp, CL_InitRenderer)
		Q_strncpyz(s_map, COM_SkipPath(ri.Cvar_VariableString("cl_levelMap")), sizeof(s_map));
#endif
	}
	s_levelNew = false;

	FilmRegister();
	const bool own = s_own = LoadScene(s_map);
	R_OUT_Load(s_dataMap);
	// one DLL, two renderers: as <mod>-RendMD9 it has the RendMD9 look, under any other name it is rend2 with larger maps
	const char* self = ri.Cvar_VariableString("cl_renderer");
	const bool plain = self && self[0] && !Q_stristr(self, REND_LOOK_NAME) && s_v[V_ON].cv->integer < 2;
	s_lookMine = !plain;
	if (s_lookMine) { LeaveFilm(); NewLooks(); FilmSwings(); }
	s_active = !plain && s_v[V_ON].cv->integer && s_map[0] && r_hdr->integer && r_depthPrepass->integer && (own || s_v[V_ALLMAPS].cv->integer);
	s_history = 0;
	s_vpFrame = s_jitterFrame = -1;
	s_taa[0] = s_taa[1] = s_work = nullptr;
	if (s_active)
	{
		tr.hdrLighting = qtrue;	// the models the server loads before the map must know as well
		ri.Printf(PRINT_ALL, REND_LOOK_NAME ": on for %s, %s\n", s_map, own ? "with its own light" : "with the light the map came with");
	}
}

bool R_AAA() { return s_active; }
bool R_AAA_Linear() { return s_active; }
bool R_AAA_FlatSabers() { return s_active && V(V_SABER3D) <= 0.0f; }
// Flat sabers look as they do in rend2: the pictures are added up as they were painted, go through rend2's tone curve and get its
// dynamic glow. None of that is possible inside the scene in linear light (a hard edge around the glow, a grey blade), so they are
// drawn to tr.bladeImage and tr.glowImage, hidden by what stands in front as usual, and fsFinal puts them on the finished picture.
static bool s_bladeDrawn = false;
bool R_AAA_BladeLayer() { return tr.bladeImage && tr.ssrMaskImage && s_texDown && R_AAA_FlatSabers() && !s_cubemapPass && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && !(backEnd.viewParms.flags & VPF_DEPTHSHADOW) && !backEnd.viewParms.targetFbo; }
void R_AAA_BladeDrawn() { s_bladeDrawn = true; }
extern float s_adaptNow;
float R_AAA_TrailScale() { return 1.8f * Com_Clamp(0.0f, 2.0f, V(V_SABERTRAIL)); }
float R_AAA_PaintedScale() { return 1.0f / Q_max(0.05f, s_adaptNow * powf(2.0f, V(V_EXPOSURE) + s_scene.exposure)); }
// the same for what is drawn into the picture of this frame. (2026-12-31) the film mode has an exposure of its own: with the one above
// the streak of a swing, shots and beams came out far too bright or too dark in it
float R_AAA_PaintedNow() { const float f = FilmPainted(); return f > 0.0f ? f : R_AAA_PaintedScale(); }
bool R_AAA_Film() { return s_active && s_scene.own && V(V_FILM) > 0.0f; }
float R_AAA_LightScale()
{
	return R_AAA() ? Com_Clamp(0.0f, 8.0f, V(V_SABERLIGHT)) : 1.0f;
}

// the map's fog: a display colour to linear light; [3] is the power the fog shaders put on its strength, because the same share
// of fog looks thicker over dark things in linear light than in display space
void R_AAA_FogColor(vec4_t color)
{
	if (!s_active)
	{
		color[3] = 1.0f;
		return;
	}
	for (int i = 0; i < 3; i++)
		color[i] = powf(Q_max(color[i], 0.0f), Com_Clamp(0.5f, 3.0f, V(V_MAPFOGCOLOR)));
	color[3] = Com_Clamp(1.0f, 3.0f, V(V_MAPFOG));
}
float R_AAA_ToLinear(const float v) { return s_active ? powf(Q_max(v, 0.0f), 2.2f) : v; }
void R_AAA_CubemapPass(const int begin) { s_cubemapPass = begin; }

/*
========================================================================
materials
========================================================================
*/
struct matRule_t { const char* key; float rough, metal; };
// textures without files in aaa/<map>/: the first key found in the name wins
static const matRule_t matRules[] = {
	{ "glass", 0.08f, 0.0f },{ "floor", 0.34f, 0.0f },{ "marble", 0.22f, 0.0f },{ "statue", 0.45f, 0.0f },
	{ "brick", 0.82f, 0.0f },{ "stone", 0.75f, 0.0f },{ "grass", 1.0f, 0.0f },{ "crate", 0.55f, 0.0f },
	{ "basemetal", 0.52f, 0.25f },{ "doomgiver/basic", 0.62f, 0.05f },{ "factory/basic", 0.58f, 0.2f },{ "chute", 0.45f, 0.6f },
	{ "pitwall", 0.42f, 0.3f },{ "t_wall", 0.40f, 0.2f },{ "elevat", 0.40f, 0.6f },{ "console", 0.35f, 0.3f },{ "barrel", 0.45f, 0.5f },
	{ "pipe", 0.38f, 0.8f },{ "light", 0.30f, 0.0f },{ "powertube", 0.25f, 0.3f },{ "door", 0.40f, 0.4f },
};

// characters that came without material maps. skin, cloth, leather and metal shared one shine: that is the plastic look
static image_t* FlatNormal()
{	// rend2 keeps x in alpha and y in green
	static const byte px[4] = { 128, 128, 255, 128 };
	static byte pic[8 * 8 * 4];
	for (int i = 0; i < 64; i++) memcpy(pic + i * 4, px, 4);
	return R_CreateImage("*rendmdFlatNormal", pic, 8, 8, IMGTYPE_NORMAL, IMGFLAG_NOLIGHTSCALE, 0);
}

// rendmd/leave_alone.cfg: 2 = this character is finished, 1 = no new skin for it, 3 = finished but for his cape and hood
static int LeaveAlone(const char* path)
{
	static char word[64][32]; static int level[64], n = -1;
	if (n < 0)
	{
		static const char* const always[] = { "bf2", "vader_kenobi" };
		n = 0;
		for (const char* w : always) { Q_strncpyz(word[n], w, 32); level[n++] = 2; }
		Q_strncpyz(word[n], "plagueis", 32); level[n++] = 3;	// face, mask and armour stay as they were
		void* buf = nullptr;
		if (ri.FS_ReadFile("rendmd/leave_alone.cfg", &buf) > 0 && buf)
		{
			const char* p = static_cast<const char*>(buf);
			RMD_BeginParse();
			while (n < 64)
			{
				const char* t = COM_ParseExt(&p, qtrue);
				if (!t[0]) break;
				const int l = !Q_stricmp(t, "all") ? 2 : !Q_stricmp(t, "face") ? 1 : !Q_stricmp(t, "cloth") ? 3 : 0;
				t = COM_ParseExt(&p, qfalse);
				if (l && t[0]) { Q_strncpyz(word[n], t, 32); level[n++] = l; }
			}
			RMD_EndParse();
			ri.FS_FreeFile(buf);
		}
	}
	char dir[MAX_QPATH];	// models/players/<this>/
	const char* d = Q_stristr(path, "players/"); Q_strncpyz(dir, d ? d + 8 : path, sizeof(dir));
	if (char* e = strchr(dir, '/')) *e = '\0';
	int most = 0;
	for (int i = 0; i < n; i++) if (Q_stristr(dir, word[i])) most = Q_max(most, level[i]);
	if (most == 3)
	{
		const char* file = strrchr(path, '/'); most = 2;
		for (const char* w : { "cape", "robe", "hood", "cloak", "cloth" }) if (Q_stristr(file ? file : path, w)) most = 1;
	}
	return most;
}

// "sidious3", "chance7", "ep1": the name of a picture does not always say that it is a face, the surface it is on does
static char s_surface[MAX_QPATH];
void R_AAA_Surface(const char* name) { Q_strncpyz(s_surface, name, sizeof(s_surface)); }
bool R_AAA_BareSurface(const char* name)
{
	if (!Q_stristr(name, "head") && !Q_stristr(name, "_hand") && Q_stricmpn(name, "face", 4)) return false;
	for (const char* w : { "hood", "hat", "helm", "mask", "hair", "cap", "cloth", "robe", "scarf", "collar", "veil", "wrap", "glove", "visor", "gear", "band", "eye", "teeth", "tongue", "mouth", "horn", "jewel" })
		if (Q_stristr(name, w)) return false;
	return true;
}

static void CharacterMaterial(shaderStage_t* stage, const char* base)
{
	const int leave = LeaveAlone(base);
	if (leave == 2)
		return;
	const image_t* pic = stage->bundle[TB_DIFFUSEMAP].image[0];
	const bool ownNormal = stage->bundle[TB_NORMALMAP].image[0] != nullptr, ownSpec = stage->bundle[TB_SPECULARMAP].image[0] != nullptr;
	(void)pic;
	const char* file = COM_SkipPath(const_cast<char*>(base));
	auto has = [&](const char* list) { char l[256]; Q_strncpyz(l, list, sizeof(l)); for (char* t = strtok(l, " "); t; t = strtok(nullptr, " ")) if (Q_stristr(file, t)) return true; return false; };
	auto dirHas = [&](const char* list) { char l[256]; Q_strncpyz(l, list, sizeof(l)); for (char* t = strtok(l, " "); t; t = strtok(nullptr, " ")) if (Q_stristr(base, t)) return true; return false; };
	const bool machine = dirHas("droid grievous b1 b2 r2d2 r5d2 protocol magna ig88 ig100 probe mark1 mark2 assassin interrogator remote seeker gonk mouse atst speeder");
	const bool armoured = dirHas("trooper clone fett mando boba jango phase arc_ commando guard vader sentinel beskar shadow");
	const bool plates = dirHas("trooper clone fett mando boba jango commando phase arc_ beskar");	// their whole body is armour. Vader's is quilted leather
	enum { CLOTH, SKIN, LEATHER, METAL, ARMOUR, HAIR, EYE } kind = CLOTH;
	if (has("eye iris")) kind = EYE;
	else if (has("hair beard brow lash fur braid bun scalp")) kind = HAIR;
	else if (has("helm mask visor armor armour plate metal saber hilt buckle gun")) kind = machine ? METAL : ARMOUR;
	else if (has("boot belt glove leather strap holster gauntlet bracer")) kind = LEATHER;
	else if (machine) kind = METAL;
	else if (has("face head skin hand neck ear mouth teeth tongue lekku tentacle basic_hand")) kind = armoured && has("head hand") ? ARMOUR : SKIN;
	else if (plates && has("torso body legs arm shoulder leg chest")) kind = ARMOUR;
	else if (armoured && has("torso body legs arm shoulder pauldron leg chest") && !has("robe cape cloak skirt")) kind = LEATHER;
	else if (s_surface[0] && !armoured && !has("robe cape cloak skirt cloth hood torso body legs")) kind = SKIN;

	if (V(V_FACES) > 0.0f && !leave && !machine && !ownNormal && stage->skinParams[3] <= 0.0f)
	{	// how light goes through it: lightall.glsl, AAAOrganic
		if (kind == SKIN && !has("teeth mouth")) VectorSet4(stage->skinParams, 0.0f, 0.0f, 0.0f, -1.0f);
		else if (kind == HAIR && !has("lash")) VectorSet4(stage->skinParams, 0.0f, 0.0f, 0.0f, -2.0f);
		else if (kind == EYE && !has("lash brow")) VectorSet4(stage->skinParams, 0.0f, 0.0f, 0.0f, -3.0f);
	}
	if (fabsf(stage->skinParams[3]) < 0.001f)
	{	// for the lamps of the film mode only: too small to count as one of the kinds above
		const float k = kind == SKIN && !has("teeth mouth") ? 0.1f : kind == HAIR ? 0.2f : kind == EYE && !leave && !has("lash brow") ? 0.3f : kind == CLOTH && !machine ? 0.4f : kind == ARMOUR && armoured && (plates || has("helm mask visor armor armour plate head shin")) ? 0.5f : kind == LEATHER ? 0.6f : 0.0f;
		stage->skinParams[3] = k > 0.0f ? -k - (ownNormal ? 0.02f : 0.0f) : 0.0f;
	}
	if (!ownNormal && r_normalMapping->integer && stage->bundle[0].image[0])
	{	// the bumps the engine makes up from the painted shading (r_genNormalMaps) emboss it: a flat normal instead
		stage->bundle[TB_NORMALMAP] = stage->bundle[0];
		stage->bundle[TB_NORMALMAP].numImageAnimations = 0;
		char n[MAX_QPATH]; Com_sprintf(n, sizeof(n), "%s_n", base);
		image_t* img = R_FindImageFile(n, IMGTYPE_NORMAL, (stage->bundle[0].image[0]->flags & ~(IMGFLAG_GENNORMALMAP | IMGFLAG_SRGB)) | IMGFLAG_NOLIGHTSCALE);
		const bool made = !img || !ri.FS_FileExists(va("%s_n.jpg", base)) && !ri.FS_FileExists(va("%s_n.png", base)) && !ri.FS_FileExists(va("%s_n.tga", base));
		stage->bundle[TB_NORMALMAP].image[0] = img ? img : FlatNormal();
		const float k = made ? (kind == SKIN || kind == EYE ? 0.0f : kind == CLOTH || kind == HAIR ? 0.22f : 0.12f) : 1.0f;
		VectorSet4(stage->normalScale, r_baseNormalX->value * k, r_baseNormalY->value * k, 1.0f, 0.0f);
	}
	if (ownSpec && kind == CLOTH && stage->specularType == SPEC_RMO)
		stage->specularScale[1] = Q_min(stage->specularScale[1], 0.28f);	// threads shine less than smooth stuff of the same roughness
	if (!ownSpec && r_specularMapping->integer)
	{
		char n[MAX_QPATH];
		for (const char* e : { "_specGloss", "_rmo", "_orm" })
		{	// maps next to the picture win
			Com_sprintf(n, sizeof(n), "%s%s", base, e);
			for (const char* x : { ".jpg", ".png", ".tga" })
				if (ri.FS_FileExists(va("%s%s", n, x))) return;
		}
		//                         cloth   skin   leather metal  armour hair   eye
		static const float rough[] = { 0.90f, 0.58f, 0.62f, 0.44f, 0.32f, 0.66f, 0.10f };	// the PBR catalogue's (rendmd/tools/pbr)
		static const float spec[] = { 0.20f, 0.36f, 0.45f, 1.00f, 0.55f, 0.34f, 0.60f };
		static const float metal[] = { 0.0f, 0.0f, 0.0f, 0.35f, 0.08f, 0.0f, 0.0f };
		stage->bundle[TB_SPECULARMAP] = stage->bundle[0];
		stage->bundle[TB_SPECULARMAP].numImageAnimations = 0;
		stage->bundle[TB_SPECULARMAP].image[0] = tr.whiteImage;
		stage->specularType = SPEC_RMO;
		stage->specularScale[0] = metal[kind];
		stage->specularScale[1] = spec[kind];
		stage->specularScale[2] = 1.0f;
		stage->specularScale[3] = rough[kind];
	}
}

// a floor by its name, but one of sand or rock: "geo_floor", "sandfloor2". nobody polishes it
static bool NaturalFloor(const char* base)
{
	static const char* const words[] = { "geo_floor", "sand", "dirt", "rock", "cave", "mud", "snow", "grass", "gravel", "ground", "desert" };
	if (!Q_stristr(base, "floor"))
		return false;
	const char* file = strrchr(base, '/');
	for (const char* w : words)
		if (Q_stristr(file ? file : base, w)) return true;
	return false;
}

bool R_AAA_Material(shaderStage_t* stage, const char* diffuseName, const int flags, int* defs)
{
	if (!s_active || !V(V_MATERIALS))
		return false;
	// the map's own textures only: characters and weapons bring their materials along
	const bool world = !Q_stricmpn(diffuseName, "textures/", 9) || !Q_stricmpn(diffuseName, "models/map_objects/", 19);
	if (!world)
	{
		if (!Q_stricmpn(diffuseName, "models/players/", 15))
		{
			char base[MAX_QPATH];
			COM_StripExtension(diffuseName, base, sizeof(base));
			CharacterMaterial(stage, base);
			if (stage->skinParams[3] <= 0.0f)
			{	// for the wrinkles (tr_aaa_face.inl), also where everything else is left alone: 1 may be skin of a face, 3 an eye. Where on the head that is knows the shader
				const char* file = COM_SkipPath(base); float face = 1.0f;
				for (const char* w : { "hair", "hood", "helm", "mask", "cape", "robe", "cloth", "torso", "body", "legs", "boot", "glove", "arm", "teeth", "mouth", "tongue", "lash", "horn" }) if (Q_stristr(file, w)) face = 0.0f;
				if (face > 0.0f && (Q_stristr(file, "eye") || Q_stristr(file, "iris")) && !Q_stristr(file, "brow")) face = 3.0f;
				stage->skinParams[2] = face;
			}
			return true;
		}
		return false;
	}

	char base[MAX_QPATH], name[MAX_QPATH];
	COM_StripExtension(diffuseName, base, sizeof(base));
	const int dataFlags = (flags & ~(IMGFLAG_GENNORMALMAP | IMGFLAG_SRGB)) | IMGFLAG_NOLIGHTSCALE;

	// (2026-12-29) a name that does not fit can have no picture: not looked for, and no "text too long" lines in the console
	const auto own = [&](const char* folder, const char* end) { const char* full = va("rendmd/%s/%s%s", folder, base, end); Q_strncpyz(name, full, sizeof(name)); return strlen(full) < sizeof(name); };

	if (s_own && r_normalMapping->integer && !stage->bundle[TB_NORMALMAP].image[0])	// only maps with data of their own have pictures there
	{
		image_t* img = own(s_map, "_n") ? R_FindImageFile(name, IMGTYPE_NORMAL, dataFlags) : nullptr;
		if (!img && s_scene.materials[0] && own(s_scene.materials, "_n"))
			img = R_FindImageFile(name, IMGTYPE_NORMAL, dataFlags);
		if (img)
		{
			stage->bundle[TB_NORMALMAP] = stage->bundle[0];
			stage->bundle[TB_NORMALMAP].numImageAnimations = 0;
			stage->bundle[TB_NORMALMAP].image[0] = img;
			// (2026-12-31) these pictures have green up, the shader takes green as down: joints and stones were lit from below
			VectorSet4(stage->normalScale, r_baseNormalX->value, -r_baseNormalY->value, 1.0f, r_baseParallax->value);
		}
	}
	if (r_specularMapping->integer && !stage->bundle[TB_SPECULARMAP].image[0])
	{
		stage->specularType = SPEC_RMO;
		if (s_own)
		{
			if (own(s_map, "_rmo"))
				R_LoadPackedMaterialImage(stage, name, dataFlags);
			if (!stage->bundle[TB_ORMSMAP].image[0] && s_scene.materials[0] && own(s_scene.materials, "_rmo"))
				R_LoadPackedMaterialImage(stage, name, dataFlags);
		}
		if (!stage->bundle[TB_ORMSMAP].image[0])
		{
			float rough = 0.6f, metal = 0.0f;
			char low[MAX_QPATH];
			Q_strncpyz(low, base, sizeof(low));
			Q_strlwr(low);
			for (const auto& r : matRules)
			{
				if (strstr(low, r.key)) { rough = r.rough; metal = r.metal; break; }
			}
			if (NaturalFloor(base)) { rough = 0.9f; metal = 0.0f; }
			// a plain white map: the scales are the values
			stage->bundle[TB_SPECULARMAP] = stage->bundle[0];
			stage->bundle[TB_SPECULARMAP].numImageAnimations = 0;
			stage->bundle[TB_SPECULARMAP].image[0] = tr.whiteImage;
			stage->specularScale[0] = metal;
			stage->specularScale[1] = 0.5f;
			stage->specularScale[2] = 1.0f;
			stage->specularScale[3] = rough;
		}
		// lacquered and polished floors mirror about twice as much as bare stone or plaster
		static const char* const polished[] = { "floor", "walkway", "genbase", "marble" };
		for (const char* k : polished)
		{
			if (Q_stristr(base, k) && !NaturalFloor(base)) { stage->specularScale[1] = Q_stristr(base, "naboo/t_floor") ? 1.3f : Q_stristr(base, "genwalkway") || Q_stristr(base, "genbase") || Q_stristr(base, "console") ? 0.8f : 0.45f; break; }	// lacquer in the corridor, polish elsewhere
		}
	}
	if (Q_stristr(base, "brick") || Q_stristr(base, "stone"))
		stage->normalScale[3] = -1.25f;	// see u_NormalScale.w in lightall.glsl
	return true;
}

/*
========================================================================
rendmd/<map>/light.rmd (made by rendmd/bake.cpp): light traced offline
========================================================================
*/
static std::vector<int> s_sorted;
static struct { bool on; int vol[3]; vec3_t org, step; uint32_t* cells; int verts; int* vertId; uint32_t* vertCol; } s_bake;
// more light volumes, for maps with several places far from each other (light_vol.rmd)
struct bakeVol_t { int n[3]{}; vec3_t org{}, step{}; std::vector<uint32_t> cells; };
static std::vector<bakeVol_t> s_bakeVols;
static void LoadBakeVolumes();
// does the map have a mirror or a portal? What is seen in one lies outside the camera's own view
bool R_AAA_Mirrors()
{
	static const world_t* of; static int count; static bool any;
	if (of != tr.world || count != (tr.world ? tr.world->numWorldSurfaces : 0))
	{
		of = tr.world; count = of ? of->numWorldSurfaces : 0; any = false;
		for (int i = 0; i < count && !any; i++) any = of->surfaces[i].shader && of->surfaces[i].shader->sort == SS_PORTAL;
	}
	return any;
}
bool R_AAA_BakeActive() { return s_active && s_bake.on; }

static void Unpack(const uint32_t v, float* o)
{
	const float d = ldexpf(1.0f, static_cast<int>(v >> 27) - 24);
	o[0] = (v & 511) * d; o[1] = (v >> 9 & 511) * d; o[2] = (v >> 18 & 511) * d;
}

/*
========================================================================
rendmd/<map>/light_off.rmd (made by rendmd/tools/room_lights.py): the same light with the lamps of a room out.
It holds only what differs: 32 x 32 blocks of the light pictures, corners, cells of the light volume, and a part of the
names of the shaders whose glow belongs to those lamps. rmd_roomLights goes from one to the other while the map runs.
========================================================================
*/
static struct dim_t
{
	bool on = false; int S = 0, D = 0, perX = 0; image_t* light = nullptr, * dir = nullptr;
	std::vector<int> tile, cellId;				// page, x, y in blocks; cell numbers
	std::vector<uint32_t> lit, dark, cellLit, cellDark;
	std::vector<byte> dirLit, dirDark;
	std::vector<std::pair<int, uint32_t>> vert;	// corner of the map, dark light; sorted
	struct surf_t { int first; srfBspSurface_t* cv; };
	std::vector<surf_t> surfs;
	struct corner_t { GLuint vbo; size_t at; float lit[3], dark[3]; };
	std::vector<corner_t> corners;
	std::vector<image_t*> probeLit, probeDark;
	char glow[64]{}; vec3_t lo{}, hi{};
	float now = 0.0f, from = 0.0f, to = 0.0f; int start = 0; bool cornersDone = false, probesDark = false;
} s_dim;
static std::vector<float> s_room;
static constexpr int DIM_TILE = 32;

bool R_AAA_HasRoomLights() { return s_active && s_dim.on; }
void R_AAA_BakeSurface(const int firstVert, const int numVerts, srfBspSurface_t* cv)
{
	if (!s_dim.on) return;
	const auto a = std::lower_bound(s_dim.vert.begin(), s_dim.vert.end(), std::make_pair(firstVert, 0u));
	if (a != s_dim.vert.end() && a->first < firstVert + numVerts) s_dim.surfs.push_back({ firstVert, cv });
}

static uint32_t Pack(const float* c)
{
	const float m = Q_max(c[0], Q_max(c[1], c[2]));
	if (m <= 1e-7f) return 0;
	int e = 0; (void)frexpf(m * 1.001f, &e);	// m < 2^e
	e = Q_max(e, -15);
	const float k = ldexpf(1.0f, 9 - e);
	const auto q = [k](const float x) { return static_cast<uint32_t>(Q_min(511.0f, Q_max(0.0f, x) * k + 0.5f)); };
	return q(c[0]) | q(c[1]) << 9 | q(c[2]) << 18 | static_cast<uint32_t>(e + 15) << 27;
}

static uint32_t Mix(const uint32_t dark, const uint32_t lit, const float f)
{
	if (dark == lit || f >= 1.0f) return lit;
	if (f <= 0.0f) return dark;
	float a[3], b[3]; Unpack(dark, a); Unpack(lit, b);
	for (int j = 0; j < 3; j++) a[j] += (b[j] - a[j]) * f;
	return Pack(a);
}

static void RoomTexture(const uint32_t* c, const int first, const int count)
{	// what the haze takes from the light volume
	for (int i = first; i < first + count; i++)
	{
		float sum[3] = {}, t[3];
		for (int k = 0; k < 7; k++) { Unpack(c[i * 8 + k], t); for (int j = 0; j < 3; j++) sum[j] += t[j] * (k < 6 ? 1.0f / 6.0f : 0.25f); }
		for (int j = 0; j < 3; j++) s_room[i * 3 + j] = c[i * 8 + 7] >> 24 ? Q_min(sum[j], 4.0f) : 0.0f;
	}
}

static void LoadDim(const byte* px, const byte* dp, const int pages, const int S, const int D, const int perX, const int cells)
{
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(va("rendmd/%s/light_off.rmd", s_dataMap), &buf);
	if (len < 128 || !buf) return;
	const byte* b = static_cast<const byte*>(buf);
	const int* h = reinterpret_cast<const int*>(b);	// magic, version, S, D, blocks, corners, cells, 0, lo[3], hi[3], name[64]
	const int T = DIM_TILE, U = S ? T * D / S : 0, nt = h[4], nv = h[5], nc = h[6];
	const size_t need = 120 + static_cast<size_t>(nt) * (12 + T * T * 4 + U * U * 3) + static_cast<size_t>(nv) * 8 + static_cast<size_t>(nc) * 36;
	bool ok = h[0] == 0x4F4C4D52 && h[1] == 1 && h[2] == S && h[3] == D && nt >= 0 && nv >= 0 && nc >= 0 && static_cast<size_t>(len) == need;
	const int* t = reinterpret_cast<const int*>(b + 120);
	for (int i = 0; ok && i < nt; i++) ok = t[i * 3] >= 0 && t[i * 3] < pages && t[i * 3 + 1] >= 0 && t[i * 3 + 1] < S / T && t[i * 3 + 2] >= 0 && t[i * 3 + 2] < S / T;
	const byte* q = b + 120 + static_cast<size_t>(nt) * 12;
	const byte* const qv = q + static_cast<size_t>(nt) * (T * T * 4 + U * U * 3), * const qc = qv + static_cast<size_t>(nv) * 8;
	for (int i = 0; ok && i < nc; i++) ok = reinterpret_cast<const int*>(qc)[i] >= 0 && reinterpret_cast<const int*>(qc)[i] < cells;
	if (!ok)
	{
		ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": light_off.rmd does not fit this map\n");
		ri.FS_FreeFile(buf);
		return;
	}
	s_dim.S = S; s_dim.D = D; s_dim.perX = perX;
	s_dim.tile.assign(t, t + nt * 3);
	s_dim.dark.resize(static_cast<size_t>(nt) * T * T); memcpy(s_dim.dark.data(), q, s_dim.dark.size() * 4);
	s_dim.dirDark.assign(q + s_dim.dark.size() * 4, qv);
	s_dim.lit.resize(s_dim.dark.size()); s_dim.dirLit.resize(s_dim.dirDark.size());
	for (int i = 0; i < nt; i++)
	{
		const byte* a = px + static_cast<size_t>(t[i * 3]) * S * S * 4, * d = dp + static_cast<size_t>(t[i * 3]) * D * D * 3;
		for (int y = 0; y < T; y++) memcpy(&s_dim.lit[(static_cast<size_t>(i) * T + y) * T], a + ((static_cast<size_t>(t[i * 3 + 2]) * T + y) * S + t[i * 3 + 1] * T) * 4, T * 4);
		for (int y = 0; y < U; y++) memcpy(&s_dim.dirLit[(static_cast<size_t>(i) * U + y) * U * 3], d + ((static_cast<size_t>(t[i * 3 + 2]) * U + y) * D + t[i * 3 + 1] * U) * 3, U * 3);
	}
	s_dim.vert.resize(nv);
	for (int i = 0; i < nv; i++) s_dim.vert[i] = { reinterpret_cast<const int*>(qv)[i], reinterpret_cast<const uint32_t*>(qv)[nv + i] };
	std::sort(s_dim.vert.begin(), s_dim.vert.end());
	s_dim.cellId.assign(reinterpret_cast<const int*>(qc), reinterpret_cast<const int*>(qc) + nc);
	s_dim.cellDark.resize(static_cast<size_t>(nc) * 8); memcpy(s_dim.cellDark.data(), qc + static_cast<size_t>(nc) * 4, static_cast<size_t>(nc) * 32);
	s_dim.cellLit.resize(s_dim.cellDark.size());
	for (int i = 0; i < nc; i++) memcpy(&s_dim.cellLit[static_cast<size_t>(i) * 8], s_bake.cells + static_cast<size_t>(s_dim.cellId[i]) * 8, 32);
	for (int i = 0; i < 3; i++) { s_dim.lo[i] = reinterpret_cast<const float*>(b)[8 + i]; s_dim.hi[i] = reinterpret_cast<const float*>(b)[11 + i]; }
	memcpy(s_dim.glow, b + 56, 64); s_dim.glow[63] = '\0';
	s_dim.now = s_dim.from = s_dim.to = 1.0f;
	s_dim.on = true;
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": rmd_roomLights works here, %d blocks, %d corners, %d cells\n", nt, nv, nc);
	ri.FS_FreeFile(buf);
}

// f: 1 lamps on, 0 out
static void SetRoomLights(const float f)
{
	const int T = DIM_TILE, U = s_dim.S ? T * s_dim.D / s_dim.S : 0;
	s_dim.now = f;
	R_IssuePendingRenderCommands();
	if (!s_dim.tile.empty())
	{
		uint32_t block[DIM_TILE * DIM_TILE]; byte dir[DIM_TILE * DIM_TILE * 3];
		qglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		GL_SelectTexture(TB_LIGHTMAP);
		const int nt = static_cast<int>(s_dim.tile.size()) / 3;
		qglBindTexture(GL_TEXTURE_2D, s_dim.light->texnum);
		for (int i = 0; i < nt; i++)
		{
			const uint32_t* a = &s_dim.dark[static_cast<size_t>(i) * T * T], * b = &s_dim.lit[static_cast<size_t>(i) * T * T];
			for (int k = 0; k < T * T; k++) block[k] = Mix(a[k], b[k], f);
			const int* t = &s_dim.tile[i * 3];
			qglTexSubImage2D(GL_TEXTURE_2D, 0, t[0] % s_dim.perX * s_dim.S + t[1] * T, t[0] / s_dim.perX * s_dim.S + t[2] * T, T, T, GL_RGB, 0x8C3E, block);
		}
		qglBindTexture(GL_TEXTURE_2D, s_dim.dir->texnum);
		for (int i = 0; i < nt; i++)
		{
			const byte* a = &s_dim.dirDark[static_cast<size_t>(i) * U * U * 3], * b = &s_dim.dirLit[static_cast<size_t>(i) * U * U * 3];
			for (int k = 0; k < U * U * 3; k++) dir[k] = static_cast<byte>(a[k] + (b[k] - a[k]) * f + 0.5f);
			const int* t = &s_dim.tile[i * 3];
			qglTexSubImage2D(GL_TEXTURE_2D, 0, t[0] % s_dim.perX * s_dim.D + t[1] * U, t[0] / s_dim.perX * s_dim.D + t[2] * U, U, U, GL_RGB, GL_UNSIGNED_BYTE, dir);
		}
		glState.currenttextures[TB_LIGHTMAP] = s_dim.dir->texnum;
		qglPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		GL_SelectTexture(0);
	}
	if (!s_dim.cornersDone)
	{	// the corners have their places in the buffers only once the world is there
		s_dim.cornersDone = true;
		for (const auto& u : s_dim.surfs)
		{
			if (!u.cv->vbo) continue;
			auto a = std::lower_bound(s_dim.vert.begin(), s_dim.vert.end(), std::make_pair(u.first, 0u));
			for (; a != s_dim.vert.end() && a->first < u.first + u.cv->numVerts; ++a)
			{
				const int i = a->first - u.first;
				dim_t::corner_t c;
				c.vbo = u.cv->vbo->vertexesVBO; c.at = u.cv->vbo->offsets[ATTR_INDEX_COLOR] + static_cast<size_t>(u.cv->vbo->strides[ATTR_INDEX_COLOR]) * (u.cv->firstVert + i);
				if (u.cv->verts) VectorCopy(u.cv->verts[i].vertexColors[0], c.lit); else { vec4_t lit = { 0, 0, 0, 0 }; R_AAA_BakeVertex(a->first, lit); VectorCopy(lit, c.lit); }
				Unpack(a->second, c.dark);
				s_dim.corners.push_back(c);
			}
		}
		std::sort(s_dim.corners.begin(), s_dim.corners.end(), [](const dim_t::corner_t& a, const dim_t::corner_t& b) { return a.vbo != b.vbo ? a.vbo < b.vbo : a.at < b.at; });
	}
	for (size_t i = 0; i < s_dim.corners.size(); )
	{
		size_t e = i; while (e < s_dim.corners.size() && s_dim.corners[e].vbo == s_dim.corners[i].vbo) e++;
		const size_t from = s_dim.corners[i].at, size = s_dim.corners[e - 1].at + 12 - from;
		qglBindBuffer(GL_ARRAY_BUFFER, s_dim.corners[i].vbo);
		byte* m = static_cast<byte*>(qglMapBufferRange(GL_ARRAY_BUFFER, from, size, GL_MAP_WRITE_BIT));
		if (m)
		{
			for (; i < e; i++)
			{
				const auto& c = s_dim.corners[i]; float o[3];
				for (int j = 0; j < 3; j++) o[j] = c.dark[j] + (c.lit[j] - c.dark[j]) * f;
				memcpy(m + (c.at - from), o, 12);
			}
			qglUnmapBuffer(GL_ARRAY_BUFFER);
		}
		i = e;
	}
	qglBindBuffer(GL_ARRAY_BUFFER, 0);
	glState.currentVBO = nullptr;

	for (size_t i = 0; i < s_dim.cellId.size(); i++)
	{
		uint32_t* o = s_bake.cells + static_cast<size_t>(s_dim.cellId[i]) * 8;
		const uint32_t* a = &s_dim.cellDark[i * 8], * b = &s_dim.cellLit[i * 8];
		for (int k = 0; k < 7; k++) o[k] = Mix(a[k], b[k], f);
		o[7] = f < 0.5f ? a[7] : b[7];
		RoomTexture(s_bake.cells, s_dim.cellId[i], 1);
	}
	if (!s_dim.cellId.empty() && s_texRoom)
	{
		GL_SelectTexture(5);
		qglBindTexture(GL_TEXTURE_3D, s_texRoom);
		qglTexImage3D(GL_TEXTURE_3D, 0, GL_R11F_G11F_B10F, s_bake.vol[0], s_bake.vol[1], s_bake.vol[2], 0, GL_RGB, GL_FLOAT, s_room.data());
		GL_SelectTexture(0);
	}
	if (s_dim.glow[0])
		for (int i = 0; i < tr.numShaders; i++)
		{
			shader_t* sh = tr.shaders[i];
			if (!sh || !Q_stristr(sh->name, s_dim.glow)) continue;
			for (int k = 0; k < MAX_SHADER_STAGES; k++)
			{
				shaderStage_t* st = sh->stages[k];
				if (!st || !st->active || !st->glow) continue;
				st->rgbGen = CGEN_CONST;
				VectorSet(st->constantColor, f * tr.identityLight, f * tr.identityLight, f * tr.identityLight);
			}
		}
	const bool dark = f < 0.5f;
	if (dark != s_dim.probesDark && !s_dim.probeDark.empty())
	{	// what floors and metal mirror
		s_dim.probesDark = dark;
		for (int i = 0; i < tr.numCubemaps && i < static_cast<int>(s_dim.probeDark.size()); i++)
			if (s_dim.probeDark[i]) tr.cubemaps[i].image = dark ? s_dim.probeDark[i] : s_dim.probeLit[i];
	}
}

// at the end of the load: the reflection pictures of the room are drawn a second time in the dark
void R_AAA_RoomProbes(void (*render)(int cubemap, bool bounce))
{
	if (!R_AAA_HasRoomLights()) return;
	const int n = Q_min(tr.numCubemaps, 128);
	s_dim.probeLit.assign(n, nullptr); s_dim.probeDark.assign(n, nullptr);
	std::vector<int> mine;
	for (int i = 0; i < n; i++)
	{
		const float* o = tr.cubemaps[i].origin; bool in = tr.cubemaps[i].image != nullptr;
		for (int j = 0; j < 3; j++) in = in && o[j] >= s_dim.lo[j] && o[j] <= s_dim.hi[j];
		if (in) mine.push_back(i);
	}
	SetRoomLights(0.0f);
	for (const int i : mine) { s_dim.probeLit[i] = tr.cubemaps[i].image; tr.cubemaps[i].image = nullptr; render(i, false); }
	for (const int i : mine) render(i, true);
	for (const int i : mine) { s_dim.probeDark[i] = tr.cubemaps[i].image; }
	s_dim.probesDark = true;
	SetRoomLights(1.0f);
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": %d reflection pictures of the dark room\n", static_cast<int>(mine.size()));
}

// once a frame
void R_AAA_RoomLights()
{
	if (!R_AAA_HasRoomLights() || !tr.world || !s_roomLights) return;
	const float want = Com_Clamp(0.0f, 1.0f, s_roomLights->value);
	const int ms = ri.Milliseconds();
	if (want != s_dim.to) { s_dim.from = s_dim.now; s_dim.to = want; s_dim.start = ms; }
	if (s_dim.now == s_dim.to) return;
	const float t = Com_Clamp(0.0f, 1.0f, (ms - s_dim.start) / 350.0f);	// a lamp takes a moment to die
	SetRoomLights(t >= 1.0f ? s_dim.to : s_dim.from + (s_dim.to - s_dim.from) * t);
}

static void FreeBake()
{
	s_dim = dim_t{};
	free(s_bake.cells); free(s_bake.vertId); free(s_bake.vertCol);
	memset(&s_bake, 0, sizeof(s_bake));
	s_bakeVols.clear();
}

/*
rendmd/<map>/moved.rmd: small repairs of a map without a new bsp. "RMOV", version 2, how many, then for each the number of a corner, its place, normal and
place on the picture, and its light (packed as in light.rmd, 0 = as it is). The map is changed as it lies in memory, before its surfaces are made.
*/
static std::vector<int> s_moved;	// numbers of the corners, in order
void R_AAA_MovedCorners(drawVert_t* verts, const int count)
{
	s_moved.clear();
	void* buf = nullptr; const int len = R_AAA_Own() ? ri.FS_ReadFile(va("rendmd/%s/moved.rmd", s_dataMap), &buf) : 0; if (len <= 0 || !buf) return;
	const int* h = static_cast<const int*>(buf), n = len < 12 ? 0 : h[2];
	if (n > 0 && !memcmp(h, "RMOV", 4) && h[1] == 2 && n <= (len - 12) / 40)
		for (int i = 0; i < n; i++)
		{
			const int* r = h + 3 + i * 10; const float* f = reinterpret_cast<const float*>(r); if (r[0] < 0 || r[0] >= count) continue;
			drawVert_t& v = verts[r[0]]; VectorCopy(f + 1, v.xyz); VectorCopy(f + 4, v.normal); VectorCopy2(f + 7, v.st); s_moved.push_back(r[0]);
			if (!r[9] || !s_bake.on) continue;
			const auto it = std::lower_bound(s_sorted.begin(), s_sorted.end(), r[0]); const size_t k = it - s_sorted.begin();
			if (it != s_sorted.end() && s_bake.vertId[k] == r[0]) memcpy(s_bake.vertCol + k, r + 9, 4);
		}
	else ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": moved.rmd is damaged\n");
	ri.FS_FreeFile(buf);
}
bool R_AAA_Moved(const int first, const int count) { const auto it = std::lower_bound(s_moved.begin(), s_moved.end(), first); return it != s_moved.end() && *it < first + count; }

void R_AAA_LoadOutdoor(const int surfaces) { if (s_active || R_OUT_Map()) R_OUT_LoadWorld(s_dataMap, surfaces); }
void R_AAA_LoadBake()
{
	FreeBake();
	if (!R_AAA_Film())
		return;
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(va("rendmd/%s/light.rmd", s_dataMap), &buf);
	if (len < 72 || !buf)
		return;
	const byte* b = static_cast<const byte*>(buf);
	const int* h = reinterpret_cast<const int*>(b);
	const int pages = h[2], S = h[3], D = h[4], verts = h[5], cells = h[6] * h[7] * h[8];
	const size_t need = 72 + static_cast<size_t>(pages) * S * S * 4 + static_cast<size_t>(pages) * D * D * 3 + static_cast<size_t>(verts) * 8 + static_cast<size_t>(cells) * 32;
	const int perX = tr.lightmapsPerAtlasSide[0], perY = tr.lightmapsPerAtlasSide[1];
	if (h[0] != 0x314C4D52 || h[1] != 1 || need != static_cast<size_t>(len) || (pages && (tr.lightmapAtlasSize[0] <= 0 || !tr.lightmaps || pages > perX * perY || perX * S > glConfig.maxTextureSize)))
	{
		ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": light.rmd does not fit this map\n");
		ri.FS_FreeFile(buf);
		return;
	}
	s_bake.vertId = static_cast<int*>(malloc(verts * 4 + 4));
	s_bake.vertCol = static_cast<uint32_t*>(malloc(verts * 4 + 4));
	s_bake.cells = static_cast<uint32_t*>(malloc(static_cast<size_t>(cells) * 32 + 4));
	if (!s_bake.vertId || !s_bake.vertCol || !s_bake.cells)
	{	// before anything of the map is replaced: it keeps its own light
		ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": no memory for light.rmd\n");
		FreeBake();
		ri.FS_FreeFile(buf);
		return;
	}
	const byte* px = b + 72, * dp = px + static_cast<size_t>(pages) * S * S * 4;
	if (pages)
	{	// maps lit by their vertices alone have none
		const int flags = IMGFLAG_NOLIGHTSCALE | IMGFLAG_NO_COMPRESSION | IMGFLAG_CLAMPTOEDGE;
		image_t* light = R_CreateImage("_rendmdLight", nullptr, 4, 4, IMGTYPE_COLORALPHA, flags, GL_RGBA8);
		image_t* dir = R_CreateImage("_rendmdLightDir", nullptr, 4, 4, IMGTYPE_COLORALPHA, flags, GL_RGBA8);
		qglPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		GL_SelectTexture(TB_LIGHTMAP);
		qglDeleteTextures(1, &light->texnum);	// the engine made it with fixed storage
		qglGenTextures(1, &light->texnum);
		qglBindTexture(GL_TEXTURE_2D, light->texnum);
		glState.currenttextures[TB_LIGHTMAP] = light->texnum;
		qglTexImage2D(GL_TEXTURE_2D, 0, 0x8C3D, perX * S, perY * S, 0, GL_RGB, 0x8C3E, nullptr);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		light->width = perX * S; light->height = perY * S;
		for (int i = 0; i < pages; i++)
			qglTexSubImage2D(GL_TEXTURE_2D, 0, i % perX * S, i / perX * S, S, S, GL_RGB, 0x8C3E, px + static_cast<size_t>(i) * S * S * 4);	// GL_UNSIGNED_INT_5_9_9_9_REV
		GL_SelectTexture(TB_LIGHTMAP);
		qglDeleteTextures(1, &dir->texnum);	// the engine made it with fixed storage
		qglGenTextures(1, &dir->texnum);
		qglBindTexture(GL_TEXTURE_2D, dir->texnum);
		glState.currenttextures[TB_LIGHTMAP] = dir->texnum;
		qglTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, perX * D, perY * D, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		dir->width = perX * D; dir->height = perY * D;
		for (int i = 0; i < pages; i++)
			qglTexSubImage2D(GL_TEXTURE_2D, 0, i % perX * D, i / perX * D, D, D, GL_RGB, GL_UNSIGNED_BYTE, dp + static_cast<size_t>(i) * D * D * 3);
		qglPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		ri.Printf(PRINT_ALL, REND_LOOK_NAME ": light upload, GL error %x, texture %d replaces %d\n", qglGetError(), light->texnum, tr.lightmaps[0]->texnum);
		GL_SelectTexture(0);
		tr.lightmaps[0] = light;
		if (!tr.deluxemaps)
			tr.deluxemaps = static_cast<image_t**>(Hunk_Alloc(tr.numLightmaps * sizeof(image_t*), h_low));
		tr.deluxemaps[0] = dir;
		tr.worldDeluxeMapping = qtrue;
		s_dim.light = light; s_dim.dir = dir;
	}

	const byte* v = dp + static_cast<size_t>(pages) * D * D * 3;
	{	// light of the rooms for the haze
		s_room.resize(static_cast<size_t>(cells) * 3);
		RoomTexture(reinterpret_cast<const uint32_t*>(v + verts * 8), 0, cells);
		if (!s_texRoom) qglGenTextures(1, &s_texRoom);
		GL_SelectTexture(5);
		qglBindTexture(GL_TEXTURE_3D, s_texRoom);
		qglTexImage3D(GL_TEXTURE_3D, 0, GL_R11F_G11F_B10F, h[6], h[7], h[8], 0, GL_RGB, GL_FLOAT, s_room.data());
		qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0);
		for (const GLenum e : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R }) qglTexParameteri(GL_TEXTURE_3D, e, GL_CLAMP_TO_EDGE);
		GL_SelectTexture(0);
	}
	s_bake.verts = verts;
	memcpy(s_bake.vertId, v, verts * 4);
	memcpy(s_bake.vertCol, v + verts * 4, verts * 4);
	memcpy(s_bake.cells, v + verts * 8, static_cast<size_t>(cells) * 32);
	for (int i = 0; i < 3; i++)
	{
		s_bake.vol[i] = h[6 + i];
		s_bake.org[i] = reinterpret_cast<const float*>(b)[12 + i];
		s_bake.step[i] = reinterpret_cast<const float*>(b)[15 + i];
	}
	s_sorted.assign(s_bake.vertId, s_bake.vertId + verts);
	std::sort(s_sorted.begin(), s_sorted.end());
	s_bake.on = true;
	LoadDim(px, dp, pages, S, D, perX, cells);
	LoadBakeVolumes();
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": baked light, %d pages of %d, volume %d x %d x %d\n", pages, S, h[6], h[7], h[8]);
	ri.FS_FreeFile(buf);
}

/*
rendmd/<map>/light_vol.rmd: further light volumes. int magic, int count, then for each: float org[3], step[3], int n[3], n[0]*n[1]*n[2] cells
of 8 uint32 as in light.rmd
*/
static void LoadBakeVolumes()
{
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(va("rendmd/%s/light_vol.rmd", s_dataMap), &buf);
	if (len < 8 || !buf)
		return;
	const byte* b = static_cast<const byte*>(buf), * end = b + len;
	int head[2]; memcpy(head, b, 8); b += 8;
	bool ok = head[0] == 0x564C4D52 && head[1] >= 0 && head[1] <= 256;
	for (int i = 0; ok && i < head[1]; i++)
	{
		bakeVol_t v;
		if (end - b < 36) { ok = false; break; }
		memcpy(v.org, b, 12); memcpy(v.step, b + 12, 12); memcpy(v.n, b + 24, 12); b += 36;
		for (int k = 0; k < 3; k++) ok = ok && v.n[k] > 0 && v.n[k] <= 4096 && v.step[k] > 0.0f;
		const size_t size = ok ? static_cast<size_t>(v.n[0]) * v.n[1] * v.n[2] * 32 : 0;
		if (!ok || static_cast<size_t>(end - b) < size) { ok = false; break; }
		v.cells.resize(size / 4); memcpy(v.cells.data(), b, size); b += size;
		s_bakeVols.push_back(std::move(v));
	}
	ri.FS_FreeFile(buf);
	if (!ok) { s_bakeVols.clear(); ri.Printf(PRINT_WARNING, REND_LOOK_NAME ": light_vol.rmd is damaged\n"); return; }
	ri.Printf(PRINT_ALL, REND_LOOK_NAME ": %d more light volumes\n", static_cast<int>(s_bakeVols.size()));
}

// light of a vertex lit surface; the ids are sorted by surface, so the next one asked for is usually the next one
bool R_AAA_BakeVertex(const int vertex, float* rgb)
{
	static int at = 0;
	if (!s_bake.on)
		return false;
	for (int n = 0; n < s_bake.verts; n++)
	{
		if (++at >= s_bake.verts) at = 0;
		if (s_bake.vertId[at] == vertex) { Unpack(s_bake.vertCol[at], rgb); return true; }
		if (n != 8) continue;	// another surface: not the next one in the file
		const auto it = std::lower_bound(s_sorted.begin(), s_sorted.end(), vertex);
		if (it == s_sorted.end() || *it != vertex) return false;
		const int there = static_cast<int>(it - s_sorted.begin());	// the file is in order as our bakers write it, then this is the place. It was looked for from here on, 20 seconds of loading for 5 million corners
		if (s_bake.vertId[there] == vertex) { at = there; Unpack(s_bake.vertCol[at], rgb); return true; }
	}
	return false;
}

// where lava lies, for the shimmer over it: up to 8 rectangles, near ones joined
void R_AAA_FindLava(const world_t* w)
{
	s_heat.n = 0;
	if (!s_active) return;
	struct r_t { vec4_t b; float z, area; }; std::vector<r_t> all;
	for (int i = 0; i < w->numsurfaces; i++)
	{
		const msurface_t& f = w->surfaces[i];
		if (!f.shader || f.shader->aaaKind != 5) continue;
		vec3_t lo, hi;
		if (f.cullinfo.type & CULLINFO_BOX) { VectorCopy(f.cullinfo.bounds[0], lo); VectorCopy(f.cullinfo.bounds[1], hi); }
		else continue;
		const float x = hi[0] - lo[0], y = hi[1] - lo[1], z = hi[2] - lo[2];
		if (x * y < 4096.0f || z > 0.35f * Q_min(x, y)) continue;	// lying, not falling
		all.push_back({ { lo[0], lo[1], hi[0], hi[1] }, 0.5f * (lo[2] + hi[2]), x * y });
	}
	for (float slack = 64.0f; all.size() > 1; slack *= 2.0f)
	{
		for (size_t i = 0; i < all.size(); i++)
			for (size_t j = i + 1; j < all.size(); )
			{
				r_t& a = all[i]; const r_t& b = all[j];
				if (fabsf(a.z - b.z) > 48.0f + slack * 0.1f || b.b[0] > a.b[2] + slack || b.b[2] < a.b[0] - slack || b.b[1] > a.b[3] + slack || b.b[3] < a.b[1] - slack) { j++; continue; }
				a.z = (a.z * a.area + b.z * b.area) / (a.area + b.area); a.area += b.area;
				a.b[0] = Q_min(a.b[0], b.b[0]); a.b[1] = Q_min(a.b[1], b.b[1]); a.b[2] = Q_max(a.b[2], b.b[2]); a.b[3] = Q_max(a.b[3], b.b[3]);
				all.erase(all.begin() + j);
			}
		if (all.size() <= 8 || slack > 4096.0f) break;
	}
	for (const r_t& a : all) if (s_heat.n < 8) { VectorCopy4(a.b, s_heat.box[s_heat.n]); s_heat.z[s_heat.n++] = a.z; }
	if (s_heat.n) ri.Printf(PRINT_ALL, REND_LOOK_NAME ": %d lava lakes, first at height %.0f\n", s_heat.n, s_heat.z[0]);
}

bool R_AAA_BakeEntity(const vec3_t point, trRefEntity_t* ent)
{
	if (R_OUT_Entity(point, ent)) return true;
	if (!s_bake.on)
		return false;
	// the volume round the point; between them the nearest, the finer one where two overlap
	const int* n = s_bake.vol; const float* org = s_bake.org, * step = s_bake.step; const uint32_t* cells = s_bake.cells;
	if (!s_bakeVols.empty())
	{
		auto away = [&point](const int* vn, const float* vo, const float* vs)
			{
				float d = 0.0f;
				for (int i = 0; i < 3; i++) { const float o = Q_max(0.0f, Q_max(vo[i] - point[i], point[i] - vo[i] - (vn[i] - 1) * vs[i])); d += o * o; }
				return d;
			};
		float best = away(n, org, step);
		for (const bakeVol_t& v : s_bakeVols)
		{
			const float d = away(v.n, v.org, v.step);
			if (d < best || (d == best && v.step[0] < step[0])) { best = d; n = v.n; org = v.org; step = v.step; cells = v.cells.data(); }
		}
	}
	int at[3]; float fr[3];
	for (int i = 0; i < 3; i++)
	{
		const float x = Com_Clamp(0.0f, n[i] - 1.001f, (point[i] - org[i]) / step[i]);
		at[i] = static_cast<int>(x); fr[i] = x - at[i];
	}
	float cube[6][3] = {}, dc[3] = {}, dir[3] = {}, total = 0.0f;
	for (int c = 0; c < 8; c++)
	{
		const int x = at[0] + (c & 1), y = at[1] + (c >> 1 & 1), z = at[2] + (c >> 2);
		if (x >= n[0] || y >= n[1] || z >= n[2]) continue;
		const uint32_t* q = cells + (static_cast<size_t>(z * n[1] + y) * n[0] + x) * 8;
		if ((q[7] >> 24) < 2) continue;	// 0 inside a wall; 1 only for the haze: on this map people keep the light the game itself gives them
		const float w = (c & 1 ? fr[0] : 1 - fr[0]) * (c & 2 ? fr[1] : 1 - fr[1]) * (c & 4 ? fr[2] : 1 - fr[2]) + 1e-5f;
		float t[3];
		for (int k = 0; k < 6; k++) { Unpack(q[k], t); VectorMA(cube[k], w, t, cube[k]); }
		Unpack(q[6], t); VectorMA(dc, w, t, dc);
		const float l = w * (t[0] + t[1] + t[2] + 1e-6f);
		for (int k = 0; k < 3; k++) dir[k] += l * (static_cast<int>(q[7] >> (8 * k) & 255) - 128) / 127.0f;
		total += w;
	}
	if (total < 1e-4f)
		return false;
	const float k = 255.0f / total * (ent->e.ghoul2 ? Com_Clamp(0.2f, 4.0f, V(V_HERO)) : 1.0f);
	VectorClear(ent->ambientLight);
	for (int f = 0; f < 6; f++)
	{
		for (int i = 0; i < 3; i++)
		{
			ent->ambientCube[f][i] = cube[f][i] * k;
			ent->ambientLight[i] += ent->ambientCube[f][i] / 6.0f;
		}
		ent->ambientCube[f][3] = 1.0f;
	}
	VectorScale(dc, k, ent->directedLight);
	if (VectorNormalize(dir) < 0.01f) VectorSet(dir, 0.0f, 0.0f, 1.0f);
	VectorCopy(dir, ent->lightDir);
	return true;
}

/*
========================================================================
bodies: characters as a few spheres, for their soft shadows and the lens
========================================================================
*/
static vec4_t s_body[6], s_sphere[48], s_nextBody[6], s_nextSphere[48];
static int s_bodies, s_nextBodies, s_bodyFrame = -1;
static vec3_t s_bodyEye;

void R_AAA_Body(const vec3_t bounds, const vec4_t* spheres, const int count)
{
	if (!s_active || s_cubemapPass || (tr.refdef.rdflags & RDF_NOWORLDMODEL))
		return;
	const int frame = backEndData->realFrameNumber;
	if (frame != s_bodyFrame)
	{	// what the last frame saw is what this one is shaded with
		memcpy(s_body, s_nextBody, sizeof(s_body));
		memcpy(s_sphere, s_nextSphere, sizeof(s_sphere));
		s_bodies = frame == s_bodyFrame + 1 ? s_nextBodies : 0;
		s_nextBodies = 0;
		s_bodyFrame = frame;
		VectorCopy(tr.refdef.vieworg, s_bodyEye);
	}
	int slot = s_nextBodies;
	for (int i = 0; i < s_nextBodies; i++)
		if (Distance(s_nextBody[i], bounds) < 0.01f) return;	// the same one again, for another view
	if (slot >= 6)
	{	// keep the nearest
		float farthest = Distance(bounds, s_bodyEye);
		slot = -1;
		for (int i = 0; i < 6; i++) { const float d = Distance(s_nextBody[i], s_bodyEye); if (d > farthest) { farthest = d; slot = i; } }
		if (slot < 0) return;
	}
	else
		s_nextBodies++;
	VectorCopy(bounds, s_nextBody[slot]);
	s_nextBody[slot][3] = 72.0f;
	for (int i = 0; i < 8; i++)
	{
		if (i < count) VectorCopy4(spheres[i], s_nextSphere[slot * 8 + i]);
		else VectorSet4(s_nextSphere[slot * 8 + i], 0, 0, -1e6f, 0.1f);
	}
}

// the character the lens looks at: the nearest one around the middle of the view. Aimed at the part of the body that is nearest
// to the middle, not at the hips: in a small cockpit (kejim_post) those are far outside the picture while the face fills it
static float LensTarget()
{
	float best = 1e9f, dist = 0.0f;
	for (int i = 0; i < s_bodies; i++)
	{
		float bodyOff = 1e9f, bodyZ = 0.0f;
		for (int k = -1; k < 8; k++)
		{
			const float* const part = k < 0 ? s_body[i] : s_sphere[i * 8 + k];
			if (k >= 0 && part[2] < -9e5f) continue;	// not used
			vec3_t d; VectorSubtract(part, backEnd.viewParms.ori.origin, d);
			const float z = DotProduct(d, backEnd.viewParms.ori.axis[0]);
			if (z < 4.0f || z > 1500.0f) continue;
			const float x = DotProduct(d, backEnd.viewParms.ori.axis[1]) / z, y = DotProduct(d, backEnd.viewParms.ori.axis[2]) / z;
			const float off = sqrtf(x * x + y * y * 0.4f);
			if (off < bodyOff) { bodyOff = off; bodyZ = z; }
		}
		if (bodyOff > 0.75f) continue;
		const float score = bodyZ * (0.35f + bodyOff);
		if (score < best) { best = score; dist = bodyZ; }
	}
	return dist;
}

#include "tr_aaa_saber.inl"
#include "tr_aaa_bolt.inl"
#include "tr_aaa_burn.inl"
#include "tr_aaa_holo.inl"

/*
========================================================================
view: jitter, matrices, shader constants
========================================================================
*/
static float Halton(int i, const int b)
{
	float f = 1.0f, r = 0.0f;
	while (i > 0) { f /= b; r += f * (i % b); i /= b; }
	return r;
}

static void StepJitter()
{
	const int frame = backEndData->realFrameNumber;
	if (frame == s_jitterFrame)
		return;
	s_jitterFrame = frame;
	VectorCopy2(s_jitter, s_prevJitter);
	if (FilmRec())
	{	// every sample of a film picture looks through another spot of the pixel
		const int i = FilmSample() + 1;
		s_jitter[0] = (Halton(i, 2) - 0.5f) * 1.25f;
		s_jitter[1] = (Halton(i, 3) - 0.5f) * 1.25f;
	}
	else if (FilmTaa())
	{
		const int i = frame % 8 + 1;
		s_jitter[0] = Halton(i, 2) - 0.5f;
		s_jitter[1] = Halton(i, 3) - 0.5f;
	}
	else
		s_jitter[0] = s_jitter[1] = 0.0f;
}

void R_AAA_JitterView(viewParms_t* vp)
{
	if (s_cubemapPass)
		return;
	StepJitter();
	FilmLensView(vp);
	// clip w is -z: the x and y of the third column move the picture by a constant
	vp->projectionMatrix[8] -= 2.0f * s_jitter[0] / glConfig.vidWidth;
	vp->projectionMatrix[9] -= 2.0f * s_jitter[1] / glConfig.vidHeight;
}

// velocity.glsl takes "current + previous" off the motion
void R_AAA_Jitter(vec2_t cur, vec2_t prev)
{
	cur[0] = s_jitter[0]; cur[1] = s_jitter[1];
	prev[0] = -s_prevJitter[0]; prev[1] = -s_prevJitter[1];
}

static bool Invert(const float* m, float* o)
{
	double a[4][8];
	for (int r = 0; r < 4; r++)
		for (int c = 0; c < 4; c++) { a[r][c] = m[c * 4 + r]; a[r][c + 4] = r == c; }
	for (int i = 0; i < 4; i++)
	{
		int p = i;
		for (int r = i + 1; r < 4; r++) if (fabs(a[r][i]) > fabs(a[p][i])) p = r;
		if (fabs(a[p][i]) < 1e-14) return false;
		if (p != i) for (int c = 0; c < 8; c++) { const double t = a[i][c]; a[i][c] = a[p][c]; a[p][c] = t; }
		const double d = 1.0 / a[i][i];
		for (int c = 0; c < 8; c++) a[i][c] *= d;
		for (int r = 0; r < 4; r++)
		{
			if (r == i) continue;
			const double f = a[r][i];
			for (int c = 0; c < 8; c++) a[r][c] -= f * a[i][c];
		}
	}
	for (int r = 0; r < 4; r++)
		for (int c = 0; c < 4; c++) o[c * 4 + r] = static_cast<float>(a[r][c + 4]);
	return true;
}

static bool DimmedRooms() { for (int i = 0; i < s_scene.zones; i++) if (s_scene.lamp[i][3] != 1.0f) return true; return false; }
void R_AAA_FillCamera(aaaConst_t* out, const viewParms_t* vp, const bool mainView)
{
	if (!s_active)
		return;
	if (tr.refdef.rdflags & RDF_NOWORLDMODEL)
	{	// menu and HUD models: rend2's lighting. But their pictures are linear in this look, and nothing after this turns them back for
		// the screen (2026-12-28: characters in the menus were nearly black). The shaders do it themselves then; y: how bright
		VectorSet4(out->params0, -1.0f, 1.5f, 0.0f, 0.0f);
		return;
	}
	// the screen space effects need the whole window
	const bool view = mainView && !s_cubemapPass && vp->viewportX == 0 && vp->viewportY == 0
		&& vp->viewportWidth == glConfig.vidWidth && vp->viewportHeight == glConfig.vidHeight;
	if (view)
	{
		const int frame = backEndData->realFrameNumber;
		if (frame != s_vpFrame)
		{
			if (s_vpFrame != frame - 1)
				s_history = 0;
			matrix_t proj;
			memcpy(proj, vp->projectionMatrix, sizeof(matrix_t));
			proj[8] += 2.0f * s_jitter[0] / glConfig.vidWidth;
			proj[9] += 2.0f * s_jitter[1] / glConfig.vidHeight;
			memcpy(s_prevVP, s_curVP, sizeof(matrix_t));
			Matrix16Multiply(proj, vp->world.modelViewMatrix, s_curVP);
			if (!Invert(s_curVP, s_curInvVP))
				s_history = 0;
			s_vpFrame = frame;
		}
	}
	memcpy(out->prevViewProjection, s_prevVP, sizeof(matrix_t));
	const bool ssr = view && s_history > 0 && V(V_SSR) > 0.0f && V(V_SSRSTEPS) > 0.0f;
	VectorSet4(out->params0, s_v[V_DEBUG].cv->integer >= 4 ? s_v[V_DEBUG].cv->integer == 4 ? 2.0f : s_v[V_DEBUG].cv->integer : 1.0f, ssr ? 1.0f : 0.0f, view ? Com_Clamp(0.0f, 1.0f, V(V_CONTACT)) : 0.0f, Q_max(0.0f, s_own ? V(V_EMISSIVE) : 1.0f + 0.35f * (V(V_EMISSIVE) - 1.0f)));	// where the map's own light stays, big glowing pictures are common: lower
	VectorSet4(out->params1, R_AAA_FlatSabers() ? -R_AAA_PaintedScale() : Q_max(0.0f, V(V_SABER)), FilmTaa() || FilmRec() ? static_cast<float>(backEndData->realFrameNumber % 64) : -1.0f,
		Com_Clamp(8.0f, 48.0f, V(V_SSRSTEPS)), Com_Clamp(64.0f, 8192.0f, V(V_SSRDIST)));
	// eye distance = params2.x / (ndc depth + params2.y)
	VectorSet4(out->params2, vp->projectionMatrix[14], vp->projectionMatrix[10], static_cast<float>(MIPS - 1), Com_Clamp(0.0f, 1.0f, V(V_SSR)));
	VectorSet4(out->params3, R_AAA_Film() ? Com_Clamp(0.0f, 3.0f, V(V_FILM)) : 0.0f, (tr.refdef.time % 600000) * 0.001f, static_cast<float>(view ? s_bodies : 0), Com_Clamp(0.0f, 1.0f, V(V_BODY)));
	VectorSet4(out->params4, static_cast<float>(s_scene.zones), static_cast<float>(s_scene.columns), s_scene.strip[0] ? s_scene.stripY : 1e9f, R_AAA_BakeActive() ? DimmedRooms() ? 2.0f : 1.0f : 0.0f);
	R_OUT_Fill(out->outdoor);
	VectorCopy4(s_filmHouse, out->film); out->film[3] = Com_Clamp(0.0f, 1.5f, V(V_FINE)); if (!view && !FilmOn()) out->film[0] = out->film[1] = 1.0f;
	memcpy(out->zoneMin, s_scene.zmin, sizeof(out->zoneMin));
	memcpy(out->zoneMax, s_scene.zmax, sizeof(out->zoneMax));
	memcpy(out->zoneLamp, s_scene.lamp, sizeof(out->zoneLamp));
	memcpy(out->columns, s_scene.col, sizeof(out->columns));
	memcpy(out->bodies, s_body, sizeof(out->bodies));
	memcpy(out->spheres, s_sphere, sizeof(out->spheres));
	for (int i = 0; i < 8; i++)
	{
		if (i >= s_blades && i < s_blades + s_rods)
		{	// lightning, in the places the blades leave free
			const rod_t& r = s_rod[i - s_blades];
			VectorCopy(r.a, out->bladeA[i]); out->bladeA[i][3] = r.power; VectorCopy(r.b, out->bladeB[i]); out->bladeB[i][3] = -r.reach;	// below 0: lightning (lightall)
			continue;
		}
		if (i >= s_blades) { VectorSet4(out->bladeA[i], 0, 0, 0, 0); VectorSet4(out->bladeB[i], 0, 0, 1, 1); continue; }
		const blade_t& b = s_blade[i];
		const float grown = Com_Clamp(0.0f, 1.0f, b.len / 30.0f);
		VectorCopy(b.base, out->bladeA[i]);
		out->bladeA[i][3] = (b.dark ? 0.40f : 1.0f) * b.st->light * b.power * grown * 2700.0f;
		VectorMA(b.base, b.len, b.dir, out->bladeB[i]);
		out->bladeB[i][3] = Com_Clamp(60.0f, 1200.0f, V(V_SABERREACH));
	}
}

/*
========================================================================
render targets
========================================================================
*/
void R_AAA_InitImages(const int width, const int height, const int hdrFormat)
{
	if (!s_active)
		return;
	s_width = width;
	s_height = height;
	const int f = IMGFLAG_NO_COMPRESSION | IMGFLAG_CLAMPTOEDGE;
	s_taa[0] = R_CreateImage("*aaaTaa0", nullptr, width, height, IMGTYPE_COLORALPHA, f, hdrFormat);
	s_taa[1] = R_CreateImage("*aaaTaa1", nullptr, width, height, IMGTYPE_COLORALPHA, f, hdrFormat);
	static const char* const zin[3] = { "gfx/rendmd/zinney_edge", "gfx/rendmd/zinney_smear", "gfx/rendmd/zinney_smearglow" };
	bool all = true;
	for (int i = 0; i < 3; i++) { s_zinney[i] = R_FindImageFile(zin[i], IMGTYPE_COLORALPHA, IMGFLAG_NO_COMPRESSION | IMGFLAG_CLAMPTOEDGE | IMGFLAG_NOLIGHTSCALE); all = all && s_zinney[i]; }
	if (!all) s_zinney[0] = nullptr;
	s_lava = R_FindImageFile("gfx/rendmd/lava", IMGTYPE_COLORALPHA, IMGFLAG_NO_COMPRESSION | IMGFLAG_MIPMAP | IMGFLAG_NOLIGHTSCALE);
	s_work = R_CreateImage("*aaaWork", nullptr, width, height, IMGTYPE_COLORALPHA, f, hdrFormat);
}

static GLuint MakeTex(const int w, const int h, const int mips, const GLenum fmt, const GLenum filter)
{
	GLuint t = 0;
	qglGenTextures(1, &t);
	GL_SelectTexture(0);
	qglBindTexture(GL_TEXTURE_2D, t);
	glState.currenttextures[0] = t;
	for (int i = 0; i < mips; i++)
		qglTexImage2D(GL_TEXTURE_2D, i, fmt, Q_max(1, w >> i), Q_max(1, h >> i), 0, GL_RGBA, GL_FLOAT, nullptr);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mips - 1);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips > 1 ? GL_LINEAR_MIPMAP_LINEAR : filter);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	return t;
}

// a framebuffer of its own for every target: drivers check one again whenever what hangs on it changes
struct target_t { GLuint tex, also, fbo; int level; };
static std::vector<target_t> s_targets;
static void DropTargets(const bool contextLost)
{
	if (!contextLost) for (const target_t& t : s_targets) qglDeleteFramebuffers(1, &t.fbo);
	s_targets.clear();
}
static GLuint s_texBolt, s_texBoltLight, s_texBoltSeg; static const int BOLT_MIPS = 6;	// lightning: itself, its light (smaller and smaller), the list of its pieces
static void Target(const GLuint tex, const int level, const int w, const int h, const GLuint also = 0)
{
	const target_t* at = nullptr;
	for (const target_t& t : s_targets) if (t.tex == tex && t.level == level && t.also == also) { at = &t; break; }
	if (!at)
	{
		target_t t = { tex, also, 0, level };
		qglGenFramebuffers(1, &t.fbo);
		qglBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
		qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, level);
		if (also)
		{
			qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 1, GL_TEXTURE_2D, also, 0);
			const GLenum both[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT0 + 1 };
			qglDrawBuffers(2, both);
		}
		s_targets.push_back(t);
		at = &s_targets.back();
	}
	const GLuint fbo = at->fbo;
	qglBindFramebuffer(GL_FRAMEBUFFER, fbo);
	// the state cache needs to see a target of its own, or the next FBO_Bind would think its target is still bound
	static FBO_t mine;
	mine.frameBuffer = fbo;
	mine.width = w;
	mine.height = h;
	glState.currentFBO = &mine;
	GL_SetViewportAndScissor(0, 0, w, h);
}

void R_AAA_InitFBOs()
{
	// the textures live outside tr.images: drop those of the last map
	s_holoOn = s_holoOk = false; s_holos = 0;
	GLuint* old[] = { &s_texDown, &s_texUp, &s_texTile, &s_texAir, &s_texThick, &s_texHolo, &s_texHoloSoft[0], &s_texHoloSoft[1], &s_texBolt, &s_texBoltLight, &s_texBoltSeg };
	for (GLuint* t : old)
	{
		if (*t) qglDeleteTextures(1, t);
		*t = 0;
	}
	DropTargets(false);
	FilmDrop(false);
	if (!s_active)
		return;

	s_texDown = MakeTex(s_width, s_height, MIPS, GL_RGBA16F, GL_LINEAR);
	s_texUp = MakeTex(s_width / 2, s_height / 2, MIPS - 1, GL_R11F_G11F_B10F, GL_LINEAR);
	s_texTile = MakeTex((s_width + 15) / 16, (s_height + 15) / 16, 1, GL_RGBA16F, GL_NEAREST);
	s_texAir = MakeTex(s_width / 2, s_height / 2, 1, GL_RGBA16F, GL_LINEAR);
	s_texThick = MakeTex(s_width / 2, s_height / 2, 1, GL_RGBA16F, GL_LINEAR);
	s_holoOk = tr.renderFbo && !tr.msaaResolveFbo && tr.ssrMaskImage && tr.bladeImage;
	if (s_holoOk)
	{
		s_texHolo = MakeTex(s_width, s_height, 1, GL_RGBA16F, GL_NEAREST);
		for (GLuint& t : s_texHoloSoft) t = MakeTex(s_width / 4, s_height / 4, 1, GL_RGBA16F, GL_LINEAR);
	}
	const float black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	for (int i = 0; i < MIPS; i++)
	{
		Target(s_texDown, i, s_width >> i, s_height >> i);
		if (!i && qglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			ri.Printf(PRINT_WARNING, "r_aaa: render target refused, path off\n");
			s_active = false;
		}
		qglClearBufferfv(GL_COLOR, 0, black);
	}
	FBO_Bind(nullptr);
}

/*
========================================================================
full screen programs
========================================================================
*/
static const char* const vsText = R"(
out vec2 uv;
void main() { vec2 p = vec2(2.0 * float(gl_VertexID & 2) - 1.0, 4.0 * float(gl_VertexID & 1) - 1.0); gl_Position = vec4(p, 0.0, 1.0); uv = p * 0.5 + 0.5; }
)";

static const char* const fsCommon = R"(
in vec2 uv;
layout(location = 0) out vec4 o;
uniform sampler2D t0, t1, t2, t3, t4;
uniform vec4 p0, p1, p2, p3, p4;
uniform mat4 m0;
float Luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float Noise(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
)";

// p0 = 1/size, blend, debug   m0 = last frame's clip position from this frame's   t0 now t1 history t2 motion t3 depth t4 no-reflect / saber mask
static const char* const fsTaa = R"(
layout(location = 1) out vec4 o1;	// the same once more: level 0 of the blurred copies
vec3 Enc(vec3 c) { c = max(c, vec3(0.0)); c /= 1.0 + max(c.r, max(c.g, c.b)); return vec3(0.25 * c.r + 0.5 * c.g + 0.25 * c.b, 0.5 * c.r - 0.5 * c.b, -0.25 * c.r + 0.5 * c.g - 0.25 * c.b); }
vec3 Dec(vec3 y) { vec3 c = max(vec3(y.x + y.y - y.z, y.x + y.z, y.x - y.y - y.z), vec3(0.0)); return c / max(1.0 - max(c.r, max(c.g, c.b)), 0.002); }
vec3 History(vec2 u)
{
	vec2 size = 1.0 / p0.xy, s = u * size, t = floor(s - 0.5) + 0.5, f = s - t;
	vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f)), w1 = 1.0 + f * f * (-2.5 + 1.5 * f), w2 = f * (0.5 + f * (2.0 - 1.5 * f)), w3 = f * f * (-0.5 + 0.5 * f);
	vec2 w12 = w1 + w2, a = (t - 1.0) * p0.xy, b = (t + 2.0) * p0.xy, c = (t + w2 / w12) * p0.xy;
	vec4 r = vec4(texture(t1, vec2(c.x, a.y)).rgb, 1.0) * (w12.x * w0.y) + vec4(texture(t1, vec2(a.x, c.y)).rgb, 1.0) * (w0.x * w12.y)
		+ vec4(texture(t1, c).rgb, 1.0) * (w12.x * w12.y) + vec4(texture(t1, vec2(b.x, c.y)).rgb, 1.0) * (w3.x * w12.y) + vec4(texture(t1, vec2(c.x, b.y)).rgb, 1.0) * (w12.x * w3.y);
	return max(r.rgb / r.a, vec3(0.0));
}
void Smooth()
{
	ivec2 ip = ivec2(gl_FragCoord.xy), hi = textureSize(t0, 0) - 1;
	vec3 cur = texelFetch(t0, ip, 0).rgb;
	if (any(isnan(cur)) || any(isinf(cur))) cur = vec3(0.0);
	if (p0.z >= 1.0) { o = vec4(cur, 1.0); return; }	// smoothing off: the picture as it is, without the 18 samples around it
	vec3 m1 = vec3(0.0), m2 = vec3(0.0), lo = vec3(9.0), up = vec3(-9.0);
	float best = 2.0; ivec2 bp = ip;
	for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
	{
		ivec2 q = clamp(ip + ivec2(x, y), ivec2(0), hi);
		vec3 c = texelFetch(t0, q, 0).rgb;
		if (any(isnan(c)) || any(isinf(c))) c = vec3(0.0);
		c = Enc(c); m1 += c; m2 += c * c; lo = min(lo, c); up = max(up, c);
		float d = texelFetch(t3, q, 0).r;
		if (d < best) { best = d; bp = q; }
	}
	vec2 vel;
	if (best >= 0.999999)
	{	// the sky is not in the depth pass
		vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
		vel = uv - (q.xy / q.w * 0.5 + 0.5);
	}
	else
		vel = texelFetch(t2, bp, 0).rg;
	vec2 pu = uv - vel;
	if (p0.z >= 1.0 || any(lessThan(pu, vec2(0.0))) || any(greaterThan(pu, vec2(1.0)))) { o = vec4(cur, 1.0); return; }
	m1 /= 9.0; vec3 sd = sqrt(max(m2 / 9.0 - m1 * m1, vec3(0.0)));
	vec3 h = Enc(History(pu));
	float speed = length(vel / p0.xy);
	float gamma = mix(1.6, 1.0, clamp(speed * 0.25, 0.0, 1.0));
	vec3 bmin = max(lo, m1 - sd * gamma), bmax = min(up, m1 + sd * gamma);
	vec3 ce = 0.5 * (bmin + bmax), ex = 0.5 * (bmax - bmin) + 1e-5, dv = h - ce, av = abs(dv / ex);
	float mx = max(av.x, max(av.y, av.z));
	if (mx > 1.0) h = ce + dv / mx;
	vec2 marks = texelFetch(t4, ip, 0).rg;
	float mask = clamp(marks.r, 0.0, 1.0);	// a saber blade moves without motion vectors
	float drop = clamp(marks.g - marks.r, 0.0, 1.0);	// so do rain and snow, and a drop is in a pixel for one frame only
	float a = clamp(max(max(p0.z + min(speed * 0.004, 0.08), mask * 0.35), drop * 0.9), 0.0, 1.0);
	o = vec4(Dec(mix(h, Enc(cur), a)), 1.0);
}
void main() { Smooth(); o1 = o; }
)";

// open worlds. t0 depth, m0 inverse view projection, p0 eye, seconds; lp see R_OUT_Air
static const char* const fsOpen = R"(
uniform vec4 lp[8];
float H1(float n) { return fract(sin(n) * 43758.5453); }
float N1(float x) { float i = floor(x), f = x - i; f = f * f * (3.0 - 2.0 * f); return mix(H1(i), H1(i + 1.0), f); }
float Ridge(float x, float s) { float r = 0.0, a = 0.5; for (int i = 0; i < 6; i++) { r += a * (1.0 - abs(N1(x + s) * 2.0 - 1.0)); x = x * 2.13 + 7.7; a *= 0.48; } return r; }
float N2(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); float n = i.x + i.y * 157.0; return mix(mix(H1(n), H1(n + 1.0), f.x), mix(H1(n + 157.0), H1(n + 158.0), f.x), f.y); }
float F2(vec2 p) { float r = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { r += a * N2(p); p = p * 2.1 + 3.3; a *= 0.5; } return r; }
vec3 Glow(float mu) { return lp[1].rgb * (0.020 * pow(max(mu, 0.0), 6.0) + 0.030 * pow(max(mu, 0.0), 60.0) + 0.05 * pow(max(mu, 0.0), 700.0)); }
vec2 Pano(vec3 rd) { return vec2(0.5 - atan(rd.y, rd.x) * 0.15915494, clamp(1.0 - asin(clamp(rd.z, 0.0, 1.0)) * 0.63661977, 0.001, 0.998)); }
vec3 Sky(vec3 rd, out float lum)
{
	float h = max(rd.z, 0.0), mu = dot(rd, lp[0].xyz);
	vec3 c = mix(lp[3].rgb, lp[2].rgb, pow(clamp(h * 1.15, 0.0, 1.0), 0.52));
	c = mix(c, lp[4].rgb, exp(-h * 13.0) * 0.75);
	if (lp[5].w > 0.0) c = textureLod(t3, Pano(rd), 0.0).rgb * lp[5].w;
	if (lp[5].w > 0.0 && lp[5].z > 0.5) c += lp[3].rgb * 0.22 * exp(-h * 3.5);
	c += Glow(mu) * (lp[5].w > 0.0 ? 0.12 : 1.0) * (lp[5].z > 0.5 ? 0.35 : 2.2);
	// thin high clouds, more of them when the suns set
	float low = 1.0 - smoothstep(0.18, 0.45, lp[0].z);
	if (h > 0.01 && lp[5].w <= 0.0) { vec2 u = rd.xy / (h + 0.09); float k = smoothstep(0.52, 0.86, F2(u * vec2(0.55, 1.5) + p0.w * 0.0015)); c = mix(c, mix(lp[4].rgb * 1.12, lp[4].rgb * vec3(0.66, 0.60, 0.68), low), k * mix(0.14, 0.42, low) * smoothstep(0.01, 0.10, h)); }
	lum = 0.0;
	vec3 s1 = lp[0].xyz, side = normalize(cross(s1, vec3(0.0, 0.0, 1.0))), up = cross(side, s1); float r = lp[0].w;
	if (lp[5].x > 0.0 && rd.z > 0.0)
	{	// the star field, and a few bright ones that twinkle
		vec2 q = rd.xy / sqrt(1.0 + rd.z) * 0.5 + 0.5, w = fwidth(q); float clear = smoothstep(0.015, 0.26, h);
		vec3 st = textureGrad(t1, q, vec2(min(w.x, 0.0008), 0.0), vec2(0.0, min(w.y, 0.0008))).rgb;
		vec2 g = q * 74.0, c0 = floor(g); float n = c0.x * 1.7 + c0.y * 113.3, e = H1(n), px = max(max(w.x, w.y) * 74.0, 0.004);
		if (e > 0.955) { float b = 0.25 + 0.9 * pow(H1(n + 0.93), 4.0), r2 = length(g - c0 - 0.2 - 0.6 * vec2(H1(n + 0.31), H1(n + 0.67))); st += mix(vec3(1.0, 0.80, 0.62), vec3(0.70, 0.84, 1.0), H1(n + 0.11)) * b * exp(-r2 * r2 / (px * px * (0.35 + 0.6 * b))) * (0.78 + 0.22 * sin(p0.w * (1.5 + 4.0 * H1(n + 0.5)) + n)); }
		c += st * lp[5].x * 3.2 * clear;
	}
	if (lp[5].z > 0.5)
	{
		// the last strip of dusk, thin dark clouds in it
		vec2 aw = vec2(cos(2.45), sin(2.45)); float az = max(dot(normalize(rd.xy + 1e-5), aw), 0.0), el = max(rd.z, 0.0), dusk = pow(az, 3.0) * lp[5].x;
		vec3 band = mix(vec3(0.62, 0.27, 0.11), vec3(0.16, 0.30, 0.42), smoothstep(0.015, 0.13, el)) * exp(-el * 7.5);
		vec2 cu = rd.xy / (el + 0.055) * 0.85; float cl = smoothstep(0.52, 0.74, F2(vec2(dot(cu, vec2(0.8, 0.6)) * 0.55, dot(cu, vec2(-0.6, 0.8)) * 1.7) + p0.w * 0.0015)) * smoothstep(0.01, 0.05, el) * (1.0 - smoothstep(0.16, 0.34, el));
		c += band * dusk * (lp[5].w > 0.0 ? 0.35 : 1.5) * (1.0 - 0.75 * cl); c *= 1.0 - 0.45 * cl * (0.35 + az);
		// one great moon and two small ones, lit from the side; their glow in the air
		vec3 ml = normalize(vec3(-0.93, 0.18, 0.18));
		for (int k = 0; k < 3; k++)
		{
			float mr = k == 0 ? r : k == 1 ? r * 0.25 : r * 0.16;
			vec3 m = k == 0 ? s1 : normalize(s1 + side * r * (k == 1 ? 2.7 : 3.25) - up * r * (k == 1 ? 2.05 : 2.4)), x = normalize(cross(m, vec3(0.0, 0.0, 1.0))), y = cross(x, m);
			vec2 e = vec2(dot(rd, x), dot(rd, y)) / mr; float q = length(e), fr = dot(rd, m);
			if (fr <= 0.0) continue;
			c += vec3(0.16, 0.34, 0.85) * lp[5].x * (k == 0 ? 1.0 : 0.35) * (lp[5].w > 0.0 ? 0.35 : 1.0) * (0.42 * exp(-max(q - 0.9, 0.0) * 2.4) + 0.13 * exp(-max(q - 0.9, 0.0) * 0.55)) * smoothstep(0.0, 1.0, 1.35 - 0.25 * e.x);
			if (q < 1.02)
			{
				vec2 t = e * (k == 0 ? 1.0 : 0.96); if (k == 1) t = vec2(-t.y, t.x); if (k == 2) t = -t;
				vec3 a = texture(t2, t * vec2(0.4902, -0.4902) + 0.5).rgb; vec2 sl = (a.gb - 0.5) * 2.0 * vec2(1.0, -1.0); if (k == 1) sl = vec2(sl.y, -sl.x); if (k == 2) sl = -sl;
				vec3 nn = normalize(vec3(e + sl * 1.25, sqrt(max(1.0 - min(q * q, 1.0), 0.0)) + 0.02)); float l = dot(nn, ml), l0 = dot(vec3(e, sqrt(max(1.0 - min(q * q, 1.0), 0.0))), ml);
				float lit = smoothstep(0.0, 0.55, l) * smoothstep(-0.20, 0.05, l0);
				vec3 face = mix(vec3(0.52, 0.72, 0.92), vec3(0.88, 0.98, 1.0), smoothstep(0.35, 0.85, a.r)) * pow(a.r, 1.5) * lit;
				float edge = 1.0 - smoothstep(0.975, 1.005, q);
				c = mix(c, c * (1.0 - 0.75 * edge * lit) + face * lp[5].x * (k == 0 ? 4.6 : 3.8) + vec3(0.02, 0.05, 0.12) * lp[5].x * a.r, edge);
			}
		}
		return c;
	}
	// the two suns
	vec3 s2 = normalize(s1 + (side + up) * (1.65 * r)); s1 = normalize(s1 - (side + up) * (1.65 * r));
	float a1 = acos(clamp(dot(rd, s1), -1.0, 1.0)), a2 = acos(clamp(dot(rd, s2), -1.0, 1.0)), e = r * 0.05;
	float bright = mix(1.7, 26.0, 1.0 - low);
	c += (vec3(1.0, 0.12, 0.05) * exp(-max(a1 - r, 0.0) / (r * 1.1)) * 0.55 + vec3(1.0, 0.36, 0.13) * (exp(-max(a2 - r, 0.0) / (r * 1.3)) * 0.55 + exp(-max(a2 - r, 0.0) / (r * 6.0)) * 0.12)) * low;
	c = mix(c, mix(vec3(1.0, 0.80, 0.50), vec3(1.0, 0.13, 0.055), low) * bright, 1.0 - smoothstep(r - e, r + e, a1));
	c = mix(c, mix(vec3(1.0, 0.93, 0.74), vec3(1.0, 0.86, 0.88), low) * bright * 1.35, 1.0 - smoothstep(r - e, r + e, a2));
	return c;
}
void main()
{
	float d = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	if (d < 0.3) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, min(d, 0.9999) * 2.0 - 1.0, 1.0);
	vec3 rd = normalize(q.xyz / q.w - p0.xyz); float mu = dot(rd, lp[0].xyz), lum;
	vec3 haze = lp[4].rgb * mix(vec3(0.90, 0.97, 1.06), vec3(1.05, 1.0, 0.95), 0.5 + 0.5 * mu) + Glow(mu) * (lp[5].z > 0.5 ? 0.4 : 1.6);
	if (lp[5].w > 0.0) haze = mix(haze, textureLod(t3, vec2(Pano(rd).x, 0.985), 5.0).rgb * lp[5].w, 0.65);
	bool open = d >= 0.999999;
	if (open)
	{
		vec3 c = Sky(rd, lum);
		float az = atan(rd.y, rd.x) * 3.0, el = rd.z / max(length(rd.xy), 1e-4);
		for (int i = 0; i < 3 && lp[4].w > 0.0; i++)
		{	// ranges beyond the edge of the map, the far ones first
			float s = float(i), t = (0.092 - 0.026 * s) * (0.30 + 0.95 * Ridge(az * (0.9 + 0.5 * s) + 13.0 * s, 31.0 * s)) * smoothstep(0.10, 0.75, N1(az * 0.33 + 5.0 * s) + 0.30) * lp[4].w;
			if (el < t)
			{
				float g = Ridge(az * 9.0 + el * 60.0 * (0.4 + s * 0.2), 3.0 + s) - 0.45, f = clamp(el / max(t, 1e-4), 0.0, 1.0);
				vec3 rock = mix(vec3(0.34, 0.245, 0.17), vec3(0.20, 0.145, 0.115), clamp(0.5 + 1.4 * (N2(vec2(az * 6.0, el * 90.0)) - 0.5), 0.0, 1.0)) * (lp[1].rgb * (0.26 + 0.9 * g) + lp[2].rgb * 0.55);
				c = mix(rock, haze, clamp(mix(0.86, 0.66, s * 0.5) + (1.0 - f) * 0.16, 0.0, 0.97));
			}
		}
		if (el < 0.0) c = mix(c, haze, smoothstep(0.0, -0.012, el));
		o = vec4(c, 0.0);
		return;
	}
	q = m0 * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
	float len = min(length(q.xyz / q.w - p0.xyz), 900000.0);
	// two layers: the air of the whole land, and dust low over the town
	float od = 0.0;
	for (int i = 0; i < 2; i++)
	{
		float k = i == 0 ? lp[2].w : 1.0 / 1500.0, a = k * rd.z * len, den = i == 0 ? lp[1].w : lp[3].w * 1.35e-5;
		od += den * exp(-clamp(k * p0.z, -1.0, 30.0)) * (i == 0 ? len : min(len, 60000.0)) * (abs(a) > 1e-3 ? (1.0 - exp(-clamp(a, -10.0, 60.0))) / a : 1.0);
	}
	vec3 T = exp(-od * vec3(0.92, 1.0, 1.12)); float Tm = dot(T, vec3(0.3333));
	o = vec4(haze * (1.0 - T), Tm);
}
)";

// light shafts, steam and smoke of a room. t0 depth, m0 inverse view projection, p0 eye, seconds; p1.x how many; lb 4 each: place kind, way length, colour speed, radii
static const char* const fsRoom = R"(
uniform vec4 lb[48];
float H(vec3 p) { p = fract(p * 0.3183099 + vec3(0.11, 0.17, 0.13)); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float N(vec3 x) { vec3 i = floor(x), f = x - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(mix(H(i), H(i + vec3(1, 0, 0)), f.x), mix(H(i + vec3(0, 1, 0)), H(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(H(i + vec3(0, 0, 1)), H(i + vec3(1, 0, 1)), f.x), mix(H(i + vec3(0, 1, 1)), H(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
void main()
{
	float d = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, min(d, 0.9999) * 2.0 - 1.0, 1.0);
	vec3 way = q.xyz / q.w - p0.xyz; float far = min(length(way), 6000.0); vec3 rd = normalize(way), sum = vec3(0.0); float dark = 0.0;
	float j = fract(52.9829189 * fract(dot(gl_FragCoord.xy + 5.588238 * p1.y, vec2(0.06711056, 0.00583715))));
	for (int k = 0; k < int(p1.x); k++)
	{
		vec3 P = lb[k * 4].xyz, D = lb[k * 4 + 1].xyz; float kind = lb[k * 4].w, L = lb[k * 4 + 1].w, r0 = lb[k * 4 + 3].x, r1 = lb[k * 4 + 3].y, sp = lb[k * 4 + 2].w;
		vec3 C = P + D * L * 0.5; float R = length(vec2(L * 0.5, max(r0, r1)));
		vec3 oc = p0.xyz - C; float b = dot(oc, rd), h = b * b - dot(oc, oc) + R * R; if (h <= 0.0) continue; h = sqrt(h);
		float a = max(-b - h, 0.0), e = min(-b + h, far); if (e <= a) continue;
		const int STEPS = 14; float st = (e - a) / float(STEPS), s = 0.0;
		for (int i = 0; i < STEPS; i++)
		{
			vec3 p = p0.xyz + rd * (a + st * (float(i) + j)), v = p - P; float t = dot(v, D) / L; if (t <= 0.0 || t >= 1.0) continue;
			float r = mix(r0, r1, t), g = length(v - D * t * L) / r;
			if (kind < 1.5) { float m = clamp(1.0 - g * g, 0.0, 1.0); s += m * m * (1.0 - t * 0.55) * smoothstep(1.0, 0.86, t) * smoothstep(0.0, 0.04, t) * (0.55 + 0.9 * N(p * 0.022 + vec3(0.0, p0.w * 0.10, -p0.w * 0.16))) * (r0 / r); }
			else if (kind < 2.5) { float w = r0 * (0.35 + 0.9 * t); vec3 f = vec3(p.xy, p.z - p0.w * 34.0 * sp) * 0.045; g = length(v.xy + (vec2(N(f * 0.6), N(f * 0.6 + 9.0)) - 0.5) * w * 1.1 * t) / w; s += clamp(1.0 - g, 0.0, 1.0) * smoothstep(0.30, 0.80, N(f) * 0.65 + N(f * 2.3) * 0.35) * 2.2 * (1.0 - t) * smoothstep(0.0, 0.05, t); }
			else { float m = clamp(1.0 - g, 0.0, 1.0); vec3 f = p * 0.011 + vec3(p0.w * 0.05 * sp, p0.w * 0.03 * sp, 0.0); s += m * (0.25 + 1.3 * smoothstep(0.35, 0.80, N(f) * 0.7 + N(f * 2.7) * 0.3)) * smoothstep(0.0, 0.10, t) * smoothstep(1.0, 0.70, t); }
		}
		s *= st * 0.01; sum += lb[k * 4 + 2].rgb * s; dark += kind > 1.5 ? s * 0.25 : 0.0;
	}
	o = vec4(sum, exp(-dark));
}
)";

// dust of an open world: sand that the wind drives over the ground with the light and the shadows of the sun in it,
// whirlwinds far out, plumes behind feet and engines. t0 depth, s0 shadow maps of the sun
static const char* const fsDust = R"(
uniform sampler2DArrayShadow s0;
uniform mat4 ms[2];
uniform vec4 lp[8]; uniform vec4 lb[128];
float H1(float n) { return fract(sin(n) * 43758.5453); }
float N2(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); i = mod(i, 289.0); float n = i.x + i.y * 157.0; return mix(mix(H1(n), H1(n + 1.0), f.x), mix(H1(n + 157.0), H1(n + 158.0), f.x), f.y); }
float Shadow(vec3 p)
{
	for (int c = 0; c < 2; c++)
	{
		vec4 q = ms[c] * vec4(p, 1.0); q.xyz = q.xyz / q.w * 0.5 + 0.5; vec2 e = abs(q.xy - 0.5);
		if (max(e.x, e.y) < 0.48 && abs(q.z - 0.5) < 0.5) return texture(s0, vec4(q.xy, float(c), q.z - 0.0006));
	}
	return 1.0;
}
void main()
{
	float d = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	if (d < 0.3) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }	// what is held in the hand
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, min(d, 0.99999) * 2.0 - 1.0, 1.0);
	vec3 way = q.xyz / q.w - p0.xyz, rd = normalize(way); bool sky = d >= 0.999999; float len = sky ? 60000.0 : length(way);
	float mu = dot(rd, p1.xyz), g2 = 0.42, ph = 0.30 + 0.62 * (1.0 - g2) / pow(1.0 + g2 - 2.0 * sqrt(g2) * mu, 1.5) * 0.5;	// dust glows towards the sun
	vec3 sun = p2.rgb * ph, air = p3.rgb; vec3 sum = vec3(0.0); float left = 1.0;
	float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy + 5.588238 * p4.z, vec2(0.06711056, 0.00583715))));
	const vec2 W = vec2(0.8, 0.6), X = vec2(-0.6, 0.8);
	float open = p1.w * p4.w;

	// whirlwinds, behind everything near
	for (int k = 0; k < int(p4.y); k++)
	{
		vec3 b = lp[k * 2].xyz; float r0 = lp[k * 2].w, H = lp[k * 2 + 1].x, seed = lp[k * 2 + 1].y, flat_ = max(dot(rd.xy, rd.xy), 1e-4), a = 0.0;
		vec2 c = b.xy - p0.xy; float t = dot(c, rd.xy) / flat_; if (t < 200.0 || t > len) continue;
		float h = (p0.z + rd.z * t - b.z) / H; if (h < -0.02 || h > 1.0) continue;
		h = max(h, 0.0); float tm = p0.w * 0.5 + seed;
		vec2 lean = vec2(sin(h * 3.1 + tm * 0.6), cos(h * 2.3 + tm * 0.43)) * r0 * 2.6 * h; c += lean;
		float side = (c.x * rd.y - c.y * rd.x) / sqrt(flat_), r = r0 * (0.42 + 2.5 * h * h + 1.5 * exp(-h * 26.0)), g = abs(side) / r; if (g > 1.6) continue;
		float ang = asin(clamp(side / r, -1.0, 1.0)), n = 0.55 * N2(vec2(ang * 2.2 + tm * 5.0 + h * 9.0, h * 34.0 - tm * 3.0)) + 0.45 * N2(vec2(ang * 5.0 + tm * 9.0, h * 90.0 - tm * 6.0));
		a = exp(-g * g * 2.6) * (0.35 + 1.1 * n) * (1.0 - smoothstep(0.55, 1.0, h)) * (0.45 + 0.9 * exp(-h * 5.0));
		a = (1.0 - exp(-a * 1.7)) * lp[k * 2 + 1].z * p4.w * exp(-t * 0.000045) * smoothstep(200.0, 1200.0, t) * smoothstep(0.0, 160.0, len - t);
		vec3 lit = vec3(0.74, 0.57, 0.38) * (sun * (0.55 + 0.45 * clamp(0.5 - side / r * 0.5, 0.0, 1.0)) + air * 0.8);
		sum = mix(sum, lit, a); left *= 1.0 - a;
	}

	// the air near the ground
	if (open > 0.004 && (!sky || rd.z < 0.22))
	{
		float far = min(len, 5200.0), up = len > 1.0 ? clamp(way.z + p0.z - p2.w, -len * 0.5, len * 0.22) : 0.0; if (sky) up = 0.0;
		if (rd.z > 0.0) far = min(far, max(0.0, (560.0 + p2.w - p0.z) / max(rd.z, 1e-3)) + 60.0);
		float gust = 0.35 + 0.9 * N2(p0.xy * 0.0004 - W * p0.w * 0.10), from = 0.0;
		const int S = 9; float rim = sky ? 1.0 - smoothstep(0.02, 0.22, rd.z) : 1.0;
		for (int i = 0; i < S && far > 1.0; i++)
		{
			float u = (float(i) + jit) / float(S), t = far * u * u, st = far * 2.0 * u / float(S); vec3 p = p0.xyz + rd * t;
			float h = max(p.z - (p2.w + up * min(1.0, t / max(len, 1.0))), 0.0); vec2 w = vec2(dot(p.xy, W), dot(p.xy, X));
			float blow = 0.35 + 1.1 * N2(w * vec2(0.0007, 0.0013) - vec2(p0.w * 0.22, 0.0));	// gusts that run over the land
			float veil = smoothstep(0.46, 0.92, 0.6 * N2(vec2(w.x * 0.0032 - p0.w * 1.05, w.y * 0.013 + 0.6 * sin(w.x * 0.002))) + 0.4 * N2(vec2(w.x * 0.0095 - p0.w * 2.7, w.y * 0.034))) * exp(-h * h / 1500.0 - h / 38.0);
			float roll = smoothstep(0.30, 0.85, 0.6 * N2(vec2(w.x * 0.0021 - p0.w * 0.42, w.y * 0.0034 + h * 0.006)) + 0.4 * N2(vec2(w.x * 0.0063 - p0.w * 0.85, w.y * 0.009 - h * 0.013))) * exp(-h / 190.0);
			float den = (veil * blow * 0.00150 + roll * gust * 0.000145 + exp(-h / 480.0) * 0.000022) * open * rim, a = 1.0 - exp(-den * st);
			vec3 lit = vec3(0.80, 0.625, 0.43) * (sun * Shadow(p) + air);
			sum += left * a * lit * (1.0 - from); left *= 1.0 - a;
		}
	}

	// plumes
	float w1 = 0.0; vec3 s1 = vec3(0.0);
	for (int i = 0; i < int(p4.x); i++)
	{
		vec4 b = lb[i]; vec3 c = b.xyz - p0.xyz; float t = dot(c, rd); if (t < -b.w) continue;
		vec3 v = rd * t - c; float x = dot(v, v) / (b.w * b.w); if (x >= 1.0) continue;
		float cut = smoothstep(-0.9 * b.w, 0.9 * b.w, len - t) * smoothstep(-0.6 * b.w, 0.9 * b.w, t), seed = float(i & 0); vec3 p = p0.xyz + rd * t;
		vec2 f = vec2(dot(p.xy, X) + p.x * 0.3, p.z * 1.3 + dot(p.xy, W) * 0.35) * (1.6 / (b.w + 24.0)); float n = 0.62 * N2(f * 1.7 + b.w * 0.013) + 0.38 * N2(f * 4.3 - b.w * 0.021);
		float a = (1.0 - x) * (1.0 - x) * smoothstep(0.18, 0.86, n + 0.34 * (1.0 - x)) * lb[96 + (i >> 2)][i & 3] * cut * p4.w * smoothstep(0.0, 22.0, p.z - b.z + b.w * 0.8);
		float top = clamp(0.5 + dot(v, p1.xyz) / b.w * 0.6, 0.0, 1.0);
		s1 += a * vec3(0.80, 0.615, 0.41) * (sun * (0.35 + 0.75 * top) * (i < 16 ? Shadow(c + p0.xyz + p1.xyz * b.w * 0.7) : 1.0) + air); w1 += a;
	}
	if (w1 > 0.0) { float a = 1.0 - exp(-w1 * 1.5); sum = mix(sum, s1 / w1, a); left *= 1.0 - a; }
	o = vec4(sum, left);
}
)";

// 13 tap downsample (Jimenez 2014); p0.xy = 1/source size, z = source level, w = first level: weigh fireflies down
static const char* const fsDown = R"(
vec3 S(float x, float y) { return textureLod(t0, uv + vec2(x, y) * p0.xy, p0.z).rgb; }
vec3 Box(vec3 a, vec3 b, vec3 c, vec3 d)
{
	if (p0.w < 0.5) return (a + b + c + d) * 0.25;
	vec4 w = 1.0 / (1.0 + vec4(Luma(a), Luma(b), Luma(c), Luma(d)));
	return (a * w.x + b * w.y + c * w.z + d * w.w) / dot(w, vec4(1.0));
}
void main()
{
	vec3 a = S(-2, 2), b = S(0, 2), c = S(2, 2), d = S(-2, 0), e = S(0, 0), f = S(2, 0), g = S(-2, -2), h = S(0, -2), i = S(2, -2);
	vec3 j = S(-1, 1), k = S(1, 1), l = S(-1, -1), m = S(1, -1);
	o = vec4(Box(j, k, l, m) * 0.5 + (Box(a, b, d, e) + Box(b, c, e, f) + Box(d, e, g, h) + Box(e, f, h, i)) * 0.125, 1.0);
}
)";

// tent upsample; t0 smaller level of the up chain (or the last down level), t1 down chain; p0.xy 1/small size, z level in t0, w level in t1; p1.x share of the wide blur
static const char* const fsUp = R"(
vec3 S(float x, float y) { return textureLod(t0, uv + vec2(x, y) * p0.xy, p0.z).rgb; }
void main()
{
	vec3 w = (S(-1, 1) + S(1, 1) + S(-1, -1) + S(1, -1) + 2.0 * (S(0, 1) + S(-1, 0) + S(1, 0) + S(0, -1)) + 4.0 * S(0, 0)) / 16.0;
	o = vec4(mix(textureLod(t1, uv, p0.w).rgb, w, p1.x), 1.0);
}
)";

// mist on the ground and fog in rooms: rgb what they add to the picture, a = what they let through. Shared by the half size pass and by the few dots that
// have no neighbour at their depth there
#define THICK_GLSL R"(
uniform vec4 mist, mistc, mistw, dry[16];
uniform sampler3D v0; uniform vec4 vb[24], vv, vr0, vr1;	// fog in rooms: 4 rows each; how many, seconds; the light volume of this place
uniform sampler3D v1;	// chance values at whole numbers, 128 each way (NoiseGrid): one lookup in place of eight sums
float V3(vec3 p) { vec3 i = floor(p), f = p - i; return texture(v1, (i + f * f * (3.0 - 2.0 * f) + 0.5) / 128.0).r; }
vec4 Thick(vec3 rd, float far_, vec2 at)
{
	vec3 C = vec3(0.0); float M = 1.0;
	// mist on the ground
	if (mist.z > 0.0)
	{
		float top = mist.x + mist.y * 5.0, t0_ = 0.0, t1_ = min(far_, 14000.0);
		if (p0.z > top) t0_ = rd.z < -1e-4 ? (top - p0.z) / rd.z : 1e9; else if (rd.z > 1e-4) t1_ = min(t1_, (top - p0.z) / rd.z);
		if (t1_ > t0_)
		{
			float j = fract(52.9829189 * fract(dot(at + mistw.w * vec2(5.588, 3.21), vec2(0.06711056, 0.00583715)))), sum = 0.0, was = 0.0;
			for (int i = 0; i < 14; i++)
			{
				float a = (float(i) + j) / 14.0, b = (float(i) + 1.0) / 14.0; a = a * a; b = b * b;
				vec3 p = p0.xyz + rd * (t0_ + (t1_ - t0_) * a); float w = (t1_ - t0_) * (b - was); was = b;
				if (p.z < mist.x - 130.0) continue;	// under it
				bool in_ = false; for (int k = 0; k < int(mistw.z); k++) in_ = in_ || all(greaterThan(p, dry[k * 2].xyz)) && all(lessThan(p, dry[k * 2 + 1].xyz));
				if (in_) continue;
				vec3 s = vec3(p.xy + mistw.xy, p.z * 1.7 - mistw.x * 0.15);
				float n = V3(s / 420.0) * 0.6 + V3(s / 150.0 + 7.0) * 0.28 + V3(s / 60.0 + 3.0) * 0.12;
				sum += w * exp(-max(p.z - mist.x, 0.0) / mist.y) * smoothstep(-130.0, -40.0, p.z - mist.x) * smoothstep(0.26, 0.72, n) * 1.8;
			}
			float m = exp(-sum * mist.z); C = mistc.rgb * (1.0 - m); M = m;
		}
	}
	// fog in rooms: lit by the lamps around it
	for (int i = 0; i < int(vv.x); i++)
	{
		vec4 lo = vb[i * 4], hi = vb[i * 4 + 1], c = vb[i * 4 + 2]; float fl = vb[i * 4 + 3].x;
		vec3 iv = 1.0 / (rd + vec3(lessThan(abs(rd), vec3(1e-6))) * 1e-6), a = (lo.xyz - p0.xyz) * iv, b = (hi.xyz - p0.xyz) * iv, n = min(a, b), f = max(a, b);
		float s0_ = max(max(n.x, n.y), max(n.z, 0.0)), s1_ = min(min(f.x, f.y), min(f.z, min(far_, 9000.0)));
		if (s1_ <= s0_) continue;
		float j = fract(52.9829189 * fract(dot(at + mistw.w * vec2(5.588, 3.21), vec2(0.06711056, 0.00583715)))), was = 0.0, Tr = 1.0; vec3 sum = vec3(0.0);
		for (int k = 0; k < 18; k++)
		{
			float u = (float(k) + j) / 18.0, e = (float(k) + 1.0) / 18.0; u *= u; e *= e;
			vec3 p = p0.xyz + rd * (s0_ + (s1_ - s0_) * u); float w = (s1_ - s0_) * (e - was); was = e;
			vec3 z = vec3(p.xy + vec2(vv.y * 9.0, vv.y * -5.0), p.z * 1.6 - vv.y * 4.0); vec2 ed = min(p.xy - lo.xy, hi.xy - p.xy);
			float N = V3(z / 260.0) * 0.55 + V3(z / 96.0 + 5.0) * 0.30 + V3(z / 41.0 + 3.0) * 0.15;
			float D = lo.w * exp(-max(p.z - fl, 0.0) / hi.w) * (0.22 + 1.75 * smoothstep(0.28, 0.74, N)) * smoothstep(0.0, 90.0, min(ed.x, ed.y));
			vec3 q3 = (p - vr0.xyz) * vr1.xyz, l = all(greaterThan(q3, vec3(-0.02))) && all(lessThan(q3, vec3(1.02))) && vr0.w > 0.5 ? texture(v0, q3).rgb : vec3(0.0);
			float m = exp(-D * w); sum += (c.rgb + l * c.w) * (Tr * (1.0 - m)); Tr *= m;
			if (Tr < 0.02) break;
		}
		C = C * Tr + sum; M *= Tr;
	}
	return vec4(C, M);
}
)"

// half size: t0 depth, t1 half size light in the air with the depth it is for (p4.z > 0), p4.xy 1 / screen size
static const char* const fsThick = THICK_GLSL R"(
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy); float d = texelFetch(t0, ip * 2, 0).r; o = vec4(0.0, 0.0, 0.0, 1.0);
	if (d < 0.3) return;
	vec4 q = m0 * vec4((vec2(ip * 2) + 0.5) * p4.xy * 2.0 - 1.0, min(d, 0.999999) * 2.0 - 1.0, 1.0); vec3 v = q.xyz / q.w - p0.xyz; float l = length(v);
	o = Thick(v / max(l, 1e-3), l, gl_FragCoord.xy);
}
)";

// haze: t0 depth, m0 inverse view projection, p0 camera + density, p1 haze colour + height falloff, p2 floor height, number of lights, scatter; lights below
static GLuint s_texNoise;
static void NoiseGrid()
{	// what the shader worked out at every corner of the noise, eight times a sample and up to 180 samples a dot. Repeats after 128 corners: 7 km of map and more
	if (s_texNoise) { GL_SelectTexture(7); qglBindTexture(GL_TEXTURE_3D, s_texNoise); return; }
	std::vector<uint16_t> v(128 * 128 * 128);
	const auto fract = [](const float a) { return a - floorf(a); };
	for (int z = 0; z < 128; z++) for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++)
	{
		vec3_t p = { static_cast<float>((x ^ 64) - 64), static_cast<float>((y ^ 64) - 64), static_cast<float>((z ^ 64) - 64) };
		for (float& a : p) a = fract(a * 0.1031f);
		const float d = p[0] * (p[2] + 31.32f) + p[1] * (p[1] + 31.32f) + p[2] * (p[0] + 31.32f); for (float& a : p) a += d;
		v[(z * 128 + y) * 128 + x] = static_cast<uint16_t>(fract((p[0] + p[1]) * p[2]) * 65535.0f + 0.5f);
	}
	qglGenTextures(1, &s_texNoise); GL_SelectTexture(7); qglBindTexture(GL_TEXTURE_3D, s_texNoise);
	qglTexImage3D(GL_TEXTURE_3D, 0, GL_R16, 128, 128, 128, 0, GL_RED, GL_UNSIGNED_SHORT, v.data());
	qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); qglTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0);
	for (const GLenum e : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R }) qglTexParameteri(GL_TEXTURE_3D, e, GL_REPEAT);
}
static const char* const fsFog = THICK_GLSL R"(
uniform vec4 lp[16];
uniform vec4 lc[16];
uniform vec4 lq[16];
void main()
{
	float d = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	if (d < 0.3) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, min(d, 0.999999) * 2.0 - 1.0, 1.0);
	vec3 v = q.xyz / q.w - p0.xyz;
	float len = min(length(v), 20000.0); vec3 rd = v / max(length(v), 1e-3);
	// exponential height fog, integrated along the ray
	float k = p1.w, h0 = p0.z - p2.x, a = k * rd.z * len;
	float od = p0.w * exp(-clamp(k * h0, -4.0, 30.0)) * len * (abs(a) > 1e-3 ? (1.0 - exp(-clamp(a, -20.0, 60.0))) / a : 1.0);
	float T = d >= 0.999999 ? 1.0 : exp(-min(od, 6.0));
	vec3 L = p1.rgb * (1.0 - T);
	if (p2.w > 0.5)
	{	// the half size light in the air, only from neighbours at this depth
		ivec2 hp = ivec2(gl_FragCoord.xy) / 2, hh = textureSize(t1, 0) - 1; vec3 sum = vec3(0.0); float ws = 1e-4, zd = 1.0 / (1.0001 - min(d, 0.999999));
		for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++)
		{
			ivec2 h = clamp(hp + ivec2(x, y), ivec2(0), hh); vec4 a = texelFetch(t1, h, 0);
			float k = exp(-abs(a.w - zd) / (zd * 0.08) - float(x * x + y * y) * 0.22); sum += a.rgb * k; ws += k;
		}
		L += sum / ws;
	}
	// light scattered towards the eye by the air around each light: closed form of the inverse square law on the ray
	for (int i = 0; i < int(p2.y); i++)
	{
		vec3 e = p0.xyz - lp[i].xyz; float b = dot(rd, e), c = dot(e, e), r = lp[i].w;
		float s = 1.0 / sqrt(max(c - b * b, 9.0));
		float g = s * (atan((min(len, 6000.0) + b) * s) - atan(b * s));
		float near = sqrt(max(c - b * b, 0.0)) / r;
		L += lc[i].rgb * (p2.z * g * max(0.0, 1.0 - near * near));
	}
	// the glow of the plasma columns in the air
	if (p3.x > 0.0)
	{
		float h = max(dot(rd.xy, rd.xy), 1e-4), g = 0.0;
		for (int i = 0; i < int(p3.y); i++)
		{
			vec2 e = lq[i].xy - p0.xy; float t = clamp(dot(e, rd.xy) / h, 0.0, len);
			float q = max(length(p0.xy + rd.xy * t - lq[i].xy) - lq[i].z * 0.9, 0.0);
			g += exp(-q / 60.0) * 0.8 + exp(-q / 260.0) * 0.07;
		}
		L += vec3(0.075, 0.062, 0.135) * (g * p3.x);
	}
	// the two that are marched, from the half size
	if (vv.z > 0.5)
	{
		ivec2 hp = ivec2(gl_FragCoord.xy) / 2, hh = textureSize(t2, 0) - 1; vec4 sum = vec4(0.0); float ws = 0.0, zd = 1.0 / (1.0001 - min(d, 0.999999));
		for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
		{
			ivec2 h = clamp(hp + ivec2(x, y), ivec2(0), hh); float z = 1.0 / (1.0001 - min(texelFetch(t0, h * 2, 0).r, 0.999999));
			float k = exp(-abs(z - zd) / (zd * 0.04) - float(x * x + y * y) * 0.35); sum += texelFetch(t2, h, 0) * k; ws += k;
		}
		sum = ws > 0.3 ? sum / ws : Thick(rd, max(length(v), 1e-3), gl_FragCoord.xy);
		L = L * sum.a + sum.rgb; T *= sum.a;
	}
	o = vec4(L, T);
}
)";

// light in the air, half size: what the blades and the rooms give the haze, with what stands in between taken out
// t0 depth, v0 light of the rooms, s0 shadow maps of the blades, s1 of the sun, m0 inverse view projection
// p0 eye, density  p1 corner of the light volume, falloff  p2 1 / its size, on  p3 blades, scatter, noise, floor  p4 1 / screen size
// lp base, strength  lc tip, reach  lq colour, shadow map (-1 none)
static const char* const fsAir = R"(
uniform sampler3D v0;
uniform sampler2DArrayShadow s0;
uniform vec4 lp[8]; uniform vec4 lc[8]; uniform vec4 lq[8];
uniform vec4 sh[48]; uniform vec4 sq;	// beams: 4 rows each; how many, strength, seconds
float Dust(vec3 p) { vec3 i = floor(p), f = fract(p); f *= f * (3.0 - 2.0 * f); vec2 u = i.xy + i.z * vec2(37.0, 17.0);
	#define H(a) fract(sin(dot(u + a, vec2(12.9898, 78.233))) * 43758.5453)
	return mix(mix(mix(H(vec2(0, 0)), H(vec2(1, 0)), f.x), mix(H(vec2(0, 1)), H(vec2(1, 1)), f.x), f.y), mix(mix(H(vec2(37, 17)), H(vec2(38, 17)), f.x), mix(H(vec2(37, 18)), H(vec2(38, 18)), f.x), f.y), f.z); }
vec3 Face(vec3 v)
{
	vec3 a = abs(v);
	if (a.z >= a.x && a.z >= a.y) return vec3(vec2(v.z < 0.0 ? -v.x : v.x, -v.y) * 0.5 / a.z + 0.5, v.z < 0.0 ? 5.0 : 4.0);
	if (a.y >= a.x) return vec3(vec2(v.x, v.y < 0.0 ? -v.z : v.z) * 0.5 / a.y + 0.5, v.y < 0.0 ? 3.0 : 2.0);
	return vec3(vec2(v.x < 0.0 ? v.z : -v.z, -v.y) * 0.5 / a.x + 0.5, v.x < 0.0 ? 1.0 : 0.0);
}
float Lit(vec3 X, vec3 mid, float reach, float id)
{
	vec3 L = mid - X, a = abs(L); float z = max(a.x, max(a.y, a.z)), f = reach;
	if (z < 2.0 || z > f) return 1.0;
	return texture(s0, vec4(Face(L) + vec3(0.0, 0.0, id * 6.0), ((f + 1.0) / (f - 1.0) - 2.0 * f / (z * (f - 1.0))) * 0.5 + 0.5));
}
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy); float d = texelFetch(t0, ip * 2, 0).r; o = vec4(0.0, 0.0, 0.0, 1.0 / (1.0001 - min(d, 0.999999)));	// a: how far, for the way up to full size
	if (d < 0.3) return;
	vec2 w = (vec2(ip * 2) + 0.5) * p4.xy;
	vec4 q = m0 * vec4(w * 2.0 - 1.0, min(d, 0.999999) * 2.0 - 1.0, 1.0); vec3 v = q.xyz / q.w - p0.xyz; float len = min(length(v), 6000.0); vec3 rd = normalize(v), E = p0.xyz;
	float n = Noise(gl_FragCoord.xy + p3.z * 5.588238); vec3 L = vec3(0.0);
	for (int i = 0; i < int(p3.x); i++)
	{
		vec3 A = lp[i].xyz, B = lc[i].xyz; float reach = lc[i].w, sum = 0.0;
		for (int k = 0; k < 3; k++)
		{	// closed form of the inverse square law along the ray, from three points of the blade
			vec3 e = E - mix(A, B, 0.17 + 0.33 * float(k)); float b = dot(rd, e), s = 1.0 / sqrt(max(dot(e, e) - b * b, 30.0)), h = 1.0 / (s * reach);
			sum += s * (atan((len + b) * s) - atan(b * s)) * max(0.0, 1.0 - h * h);
		}
		if (sum <= 0.0) continue;
		float vis = 1.0;
		if (lq[i].w >= 0.0)
		{	// where along the ray the light of the blade is blocked
			vec3 mid = 0.5 * (A + B), e = mid - E; float t0_ = dot(e, rd), D = max(sqrt(max(dot(e, e) - t0_ * t0_, 0.0)), 6.0), ta = atan(-t0_ / D), tb = atan((len - t0_) / D);
			vis = 0.0; const int K = 8;
			for (int k = 0; k < K; k++) vis += Lit(E + rd * (t0_ + D * tan(mix(ta, tb, (float(k) + n) / float(K)))), mid, reach, lq[i].w);
			vis /= float(K);
		}
		L += lq[i].rgb * (sum * vis * lp[i].w * p3.y);
	}
	if (p2.w > 0.5)
	{	// beams: the haze is as bright as the light around it, bright doorways reach into dark rooms
		const int K = 16; float reach = min(len, 3200.0), was = 0.0, T = 1.0;
		for (int k = 0; k < K; k++)
		{
			float f = (float(k) + n) / float(K), t = reach * f * mix(f, 1.0, 0.45); vec3 X = E + rd * t; float dt = t - was; was = t;
			float dens = p0.w * exp(-clamp(p1.w * (X.z - p3.w), -4.0, 30.0));
			vec3 c = texture(v0, (X - p1.xyz) * p2.xyz).rgb; c *= smoothstep(0.34, 0.95, Luma(c));	// only where it is bright: rooms stay clear
			L += c * (dens * dt * T); T *= exp(-dens * dt * 0.6);
		}
	}
	for (int i = 0; i < int(sq.x); i++)
	{	// beams of light through windows and openings: how much of the ray lies in the beam, brighter towards its middle
		vec4 a = sh[i * 4], b = sh[i * 4 + 1], c = sh[i * 4 + 2], q = sh[i * 4 + 3];
		vec3 s0_ = vec3(dot(a.xyz, E) + a.w, dot(b.xyz, E) + b.w, dot(c.xyz, E) + c.w), dv = vec3(dot(a.xyz, rd), dot(b.xyz, rd), dot(c.xyz, rd));
		dv += vec3(lessThan(abs(dv), vec3(1e-7))) * 1e-7;
		vec3 x = (vec3(-1.0, -1.0, 0.0) - s0_) / dv, y = (vec3(1.0) - s0_) / dv, lo = min(x, y), hi = max(x, y);
		float t0b = max(max(lo.x, lo.y), max(lo.z, 0.0)), t1b = min(min(hi.x, hi.y), min(hi.z, len));
		if (t1b <= t0b) continue;
		const int K = 8; float sum = 0.0;
		for (int k = 0; k < K; k++)
		{
			float t = mix(t0b, t1b, (float(k) + n) / float(K)); vec3 z = s0_ + dv * t, X = E + rd * t; vec2 e = pow(abs(z.xy), vec2(q.w));
			float r = pow(e.x + e.y, 1.0 / q.w);
			float dust = 0.62 + 0.5 * Dust(X * 0.011 + vec3(sq.z * 0.05, sq.z * 0.03, sq.z * 0.02)) + 0.26 * Dust(X * 0.034 - vec3(sq.z * 0.06, 0.0, sq.z * 0.05));
			sum += (1.0 - smoothstep(0.62, 1.0, r)) * (1.0 - 0.72 * z.z) * smoothstep(1.0, 0.90, z.z) * dust;
		}
		vec3 dir = normalize(cross(a.xyz, b.xyz)); if (dot(dir, c.xyz) < 0.0) dir = -dir;	// along the beam
		float mu = max(dot(rd, -dir), 0.0);
		L += q.rgb * (sum / float(K) * (1.0 - exp(-(t1b - t0b) / 420.0)) * (0.75 + 1.6 * mu * mu * mu) * sq.y);
	}
	o.rgb = L;
}
)";

// strongest motion of each 16 pixel tile and its neighbours; t0 motion
static const char* const fsTile = R"(
void main()
{
	ivec2 base = ivec2(gl_FragCoord.xy) * 16, hi = textureSize(t0, 0) - 1; vec2 m = vec2(0.0);
	for (int y = -8; y < 24; y += 4) for (int x = -8; x < 24; x += 4)
	{
		ivec2 q = clamp(base + ivec2(x, y), ivec2(0), hi);
		if (texelFetch(t1, q, 0).r >= 0.999999) continue;
		vec2 v = texelFetch(t0, q, 0).rg; if (dot(v, v) > dot(m, m)) m = v;
	}
	o = vec4(m, 0.0, 1.0);
}
)";

// motion blur; t0 colour t1 motion t2 tiles t3 depth; p0 size, scale, max pixels
static const char* const fsBlur = R"(
void main()
{
	vec4 c = textureLod(t0, uv, 0.0); o = c;
	vec2 v = texture(t2, uv + (Noise(gl_FragCoord.xy) - 0.5) * 8.0 * p0.xy).rg * p0.z;
	float px = length(v / p0.xy);
	float d0 = textureLod(t3, uv, 0.0).r;
	if (px < 1.0 || d0 < 0.3) return;
	v *= min(1.0, p0.w / px); px = min(px, p0.w);
	const int N = 9; float n = Noise(gl_FragCoord.yx + 17.0) - 0.5;
	vec2 own = texture(t1, uv).rg * p0.z; float ownPx = length(own / p0.xy);
	vec3 sum = c.rgb; float w = 1.0;
	for (int i = 0; i < N; i++)
	{
		vec2 u = uv + v * ((float(i) + 0.5 + n) / float(N) - 0.5);
		float d = textureLod(t3, u, 0.0).r;
		if (d < 0.3) continue;
		float sp = d >= 0.999999 ? ownPx : length(texture(t1, u).rg * p0.z / p0.xy);
		float dist = length((u - uv) / p0.xy);
		float front = d <= d0 + 1e-6 ? clamp(1.0 + sp - dist, 0.0, 1.0) : clamp(1.0 + ownPx - dist, 0.0, 1.0);
		vec3 s = textureLod(t0, u, 0.0).rgb; float ws = front / (1.0 + Luma(s) * 0.1);
		sum += s * ws; w += ws;
	}
	o = vec4(sum / w, 1.0);
}
)";

// depth of field; t0 colour t1 depth; p0 1/size, depth scale, bias; p1 focus distance (0 auto), max radius in pixels, strength
static const char* const fsDof = R"(
float Z(vec2 u) { float d = textureLod(t1, u, 0.0).r; return d < 0.3 ? 40.0 : p0.z / (d * 2.0 - 1.0 + p0.w); }
// the depth of a body, 10 units to both sides, stays sharp: matters only close to the camera
float Coc(float z, float f) { return clamp(sign(z - f) * max(abs(z - f) - 10.0, 0.0) / z * p1.z, -1.0, 1.0) * p1.y; }
void main()
{
	float focus = p1.x;
	if (focus <= 0.0)
	{
		focus = 1e9;
		for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) focus = min(focus, max(Z(vec2(0.5) + vec2(x, y) * 0.02), 60.0));
	}
	float z = Z(uv), coc = Coc(z, focus);
	vec3 sum = textureLod(t0, uv, 0.0).rgb; float w = 1.0; float ang = Noise(gl_FragCoord.xy) * 6.2831853;
	for (int i = 1; i <= 56; i++)
	{
		float r = sqrt(float(i) / 56.0) * p1.y; ang += 2.3999632;
		vec2 u = uv + vec2(cos(ang), sin(ang)) * r * p0.xy;
		float zs = Z(u), cs = Coc(zs, focus);
		float reach = zs > z ? min(abs(cs), abs(coc) * 2.0) : abs(cs);
		float k = smoothstep(r - 1.0, r + 1.0, reach);
		vec3 s = textureLod(t2, u, clamp(log2(max(p1.y * 0.36, 1.0)), 0.0, 3.0)).rgb;
		k *= 1.0 + min(Luma(s), 4.0) * 0.25;	// bright points keep their disc
		sum += s * k; w += k;
	}
	o = vec4(sum / w, 1.0);
}
)";

// final: t0 colour t1 bloom t2 levels; p0 exposure, bloom, contrast, saturation; p1 vignette, grain, time, aspect; p2 adaptation: middle, least, most, on; p3 debug
static const char* const fsFinal = R"(
uniform vec4 lp[8]; uniform vec4 lc[8]; uniform vec4 p5, p6, p7, p8, p9, p10; uniform sampler2D t5;
// rend2's tone curve (tonemap.glsl) and the way back
float Rend2Curve(float x) { return (0.22 * x * x + 0.03 * x + 0.002) / (0.22 * x * x + 0.30 * x + 0.06) - 0.01 / 0.30; }
vec3 Rend2Curve(vec3 x) { return vec3(Rend2Curve(x.r), Rend2Curve(x.g), Rend2Curve(x.b)); }
vec3 Rend2Before(vec3 y)
{
	y += 0.01 / 0.30;
	vec3 a = 0.22 * (1.0 - y), b = 0.03 - 0.30 * y, c = 0.002 - 0.06 * y;
	return (-b + sqrt(max(b * b - 4.0 * a * c, vec3(0.0)))) / (2.0 * a);
}
// flat sabers   t4 blade t5 glow   p8 exposure, tone min avg max   p9 automatic brightness min max, glow blend, glow strength   p10 jitter of this frame, a solid Darksaber
vec3 Blades(vec3 c, vec2 u)
{
	vec4 layer = textureLod(t4, u, 0.0); vec3 blade = layer.rgb;
	c *= 1.0 - clamp(layer.a, 0.0, 1.0);	// the Darksaber: haze, bloom and the film curve leave no grey on its black
	if (max(blade.r, max(blade.g, blade.b)) > 0.0)
	{	// where rend2 would have the room behind it, plus the blade, through the curve
		float level = texelFetch(t2, ivec2(0), 0).g * 20.0 - 10.0;
		if (p2.w > 0.5) level /= 2.2;	// measured in linear light here
		float white = Rend2Curve(p8.w - p8.y);
		vec3 x = Rend2Before(clamp(c, 0.0, 1.0) * white) + blade * p8.x * p8.z / exp2(clamp(level, -p9.y, -p9.x));
		c = clamp(Rend2Curve(x) / white, 0.0, 1.0);
	}
	if (p9.z > 0.0)
	{
		vec3 glow = clamp(textureLod(t5, u, 0.0).rgb * p9.w, 0.0, 1.0);
		c = p9.z > 1.5 ? glow + c * (1.0 - glow) : c + glow;
	}
	return c;
}
const mat3 AIn = mat3(0.59719, 0.35458, 0.04823, 0.07600, 0.90834, 0.01566, 0.02840, 0.13383, 0.83777);
const mat3 AOut = mat3(1.60475, -0.53108, -0.07367, -0.10208, 1.10813, -0.00605, -0.00327, -0.07276, 1.07602);
vec3 Aces(vec3 c)
{
	c = c * AIn;
	c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081);
	return clamp(c * AOut, 0.0, 1.0);
}
void main()
{
	vec2 w = gl_FragCoord.xy * p4.xy;
	if (p4.w > 0.0)
	{	// hot air over lava bends the light: how much of it is between here and there
		float d = min(textureLod(t3, w, 0.0).r, 0.999999);
		if (d >= 0.3)
		{
			vec4 q = m0 * vec4(w * 2.0 - 1.0, d * 2.0 - 1.0, 1.0); vec3 v = q.xyz / q.w - p5.xyz; float len = min(length(v), 5000.0); vec3 rd = normalize(v); float hot = 0.0;
			for (int i = 0; i < int(p4.z); i++)
			{	// the slab of air 340 units high over each lake
				vec3 lo = vec3(lp[i].xy, lc[i].x - 10.0), hi = vec3(lp[i].zw, lc[i].x + 340.0), inv = 1.0 / (rd + vec3(1e-6)), a = (lo - p5.xyz) * inv, b = (hi - p5.xyz) * inv;
				vec3 mn = min(a, b), mx = max(a, b); float t0_ = max(max(mn.x, max(mn.y, mn.z)), 0.0), t1_ = min(min(mx.x, min(mx.y, mx.z)), len);
				if (t1_ <= t0_) continue;
				float h = clamp((p5.z + rd.z * 0.5 * (t0_ + t1_) - lc[i].x) / 340.0, 0.0, 1.0);
				hot += (t1_ - t0_) * (1.0 - h) * smoothstep(20.0, 400.0, t0_ + 0.5 * (t1_ - t0_));
			}
			hot = (1.0 - exp(-hot / 700.0)) * p4.w;
			float s = p1.z; vec2 g = w * vec2(p1.w, 1.0) * 26.0;
			vec2 bend = vec2(sin(g.y * 1.7 - s * 7.0 + sin(g.x * 1.3 + s * 2.1) * 1.7) + 0.6 * sin(g.y * 4.1 - s * 11.0 + g.x * 2.3), 0.7 * sin(g.x * 1.9 + s * 3.0 + sin(g.y * 2.2 - s * 6.0) * 1.5));
			vec2 to = clamp(w + bend * hot * vec2(0.0011, 0.0016), vec2(0.001), vec2(0.999));
			if (textureLod(t3, to, 0.0).r > d - 0.0006) w = to;	// what stands in front stays still
		}
	}
	if (p3.z > 0.0)
	{	// hot sand: the far ground and the foot of the mountains swim
		float d = min(textureLod(t3, w, 0.0).r, 0.999999);
		if (d >= 0.3)
		{
			vec4 q = m0 * vec4(w * 2.0 - 1.0, d * 2.0 - 1.0, 1.0); vec3 v = q.xyz / q.w - p5.xyz; float len = length(v), el = v.z / max(len, 1.0);
			float hot = p3.z * (1.0 - exp(-max(len - 1500.0, 0.0) / 14000.0)) * exp(-abs(el + 0.004) * 34.0), s = p1.z; vec2 g = vec2(w.x * p1.w * 34.0, w.y * 120.0);
			vec2 bend = vec2(sin(g.y * 1.7 - s * 5.0 + sin(g.x * 1.3 + s * 1.7) * 1.7) + 0.6 * sin(g.y * 3.1 - s * 9.0 + g.x * 2.3), 0.8 * sin(g.x * 1.9 + s * 2.6 + sin(g.y * 1.2 - s * 4.0) * 1.5));
			vec2 to = clamp(w + bend * hot * vec2(0.0010, 0.0015), vec2(0.001), vec2(0.999));
			vec4 q2 = m0 * vec4(to * 2.0 - 1.0, min(textureLod(t3, to, 0.0).r, 0.999999) * 2.0 - 1.0, 1.0);
			if (length(q2.xyz / q2.w - p5.xyz) > min(len, 1500.0)) w = to;
		}
	}
	vec3 c = textureLod(t0, w, 0.0).rgb, b = textureLod(t1, w, 0.0).rgb;
	if (p6.w > 0.0)
	{	// the suns in the lens, as much of them as is not hidden
		float seen = 0.0;
		for (int i = 0; i < 9; i++) { vec2 s = p6.xy + vec2(float(i % 3) - 1.0, float(i / 3) - 1.0) * p6.z * vec2(1.0 / p1.w, 1.0); seen += (max(abs(s.x - 0.5), abs(s.y - 0.5)) > 0.5 ? 0.5 : step(0.999999, textureLod(t3, s, 0.0).r)) / 9.0; }
		if (seen > 0.0)
		{
			vec2 v = (uv - p6.xy) * vec2(p1.w, 1.0); float r = length(v), an = atan(v.y, v.x);
			float g = 0.050 / (1.0 + r * r * 34.0) + 0.030 * exp(-r * 9.0) * (0.75 + 0.25 * sin(an * 7.0 + 0.8) * sin(an * 11.0)) + 0.014 * exp(-abs(v.y) * 90.0) * exp(-abs(v.x) * 2.6);
			vec3 e = vec3(0.0); vec2 ax = vec2(0.5) - p6.xy;
			for (int i = 0; i < 4; i++) { float k = i == 0 ? 0.62 : i == 1 ? 1.34 : i == 2 ? 1.72 : 2.25, s = i == 0 ? 0.030 : i == 1 ? 0.055 : i == 2 ? 0.024 : 0.110; float x = length((uv - p6.xy - ax * k) * vec2(p1.w, 1.0)) / s; e += (1.0 - smoothstep(0.80, 1.0, x)) * (0.35 + 0.65 * x * x) * (i == 0 ? vec3(0.9, 0.7, 0.4) : i == 1 ? vec3(0.35, 0.6, 0.5) : i == 2 ? vec3(1.0, 0.45, 0.3) : vec3(0.3, 0.35, 0.6)) * 0.0045; }
			c += p7.rgb * p6.w * seen * (g + e); b += p7.rgb * p6.w * seen * g;
		}
	}
	if (p5.w > 0.5 && textureLod(t3, w, 0.0).r >= 0.999999) c *= lc[0].yzw;
	if (p3.x > 1.5 && p3.x < 2.5) { o = vec4(b, 1.0); return; }
	c = mix(c, b, p0.y);
	// eye adaptation: dark rooms open up, but stay darker than bright ones
	float avg = exp2(texelFetch(t2, ivec2(0), 0).g * 20.0 - 10.0);
	c *= p0.x * (p2.w > 0.5 ? clamp(pow(p2.x / max(avg, 1e-5), 0.58), p2.y, p2.z) : 2.0);
	// contrast around middle grey, saturation
	c = 0.18 * pow(max(c, vec3(1e-6)) / 0.18, vec3(p0.z));
	c = max(vec3(0.0), mix(vec3(Luma(c)), c, p0.w));
	// cool shadows, warm highlights
	c *= mix(mix(vec3(0.95, 0.99, 1.08), vec3(1.0, 0.965, 1.12), p3.y), vec3(1.03, 1.0, 0.96), smoothstep(-6.0, 2.0, log2(max(Luma(c), 1e-6) / 0.18)));
	vec2 v = (uv - 0.5) * vec2(p1.w, 1.0); c *= mix(1.0, 1.0 / pow(1.0 + dot(v, v), 2.0), p1.x);
	// strong colours (sabers, their light) keep their hue: the film curve alone turns blue to lilac and red to pink
	float top = max(c.r, max(c.g, c.b)), sat = 1.0 - min(c.r, min(c.g, c.b)) / max(top, 1e-6);
	vec3 film = Aces(c), pure = mix(c / max(top, 1e-6), vec3(1.0), smoothstep(2.2, 12.0, top) * 0.9) * Aces(vec3(top)).g;
	c = mix(film, pure, smoothstep(0.74, 0.97, sat) * 0.85);
	c = mix(12.92 * c, 1.055 * pow(c, vec3(0.4166666)) - 0.055, greaterThanEqual(c, vec3(0.0031308)));
	float n = fract(sin(dot(gl_FragCoord.xy + fract(p1.z) * 97.0, vec2(12.9898, 78.233))) * 43758.5453) - 0.5;
	float l = Luma(c);
	c += n * (p1.y * 0.05 * sqrt(max(l, 0.0)) * (1.0 - l) + 1.0 / 255.0);
	if (p8.w > 0.0) c = Blades(c, w + p10.xy);
	else if (p10.z > 0.0) c *= 1.0 - clamp(textureLod(t4, w, 0.0).a, 0.0, 1.0) * (1.0 - smoothstep(0.12, 0.60, max(c.r, max(c.g, c.b))));	// the black of the solid Darksaber, not its edge or a clash in front of it
	if (p10.w > 0.0) c = 1.0 - (1.0 - clamp(c, 0.0, 1.0)) * exp(-textureLod(t4, w, 0.0).rgb);	// the blades of the animated series
	o = vec4(c, 1.0);
}
)";

static const char* const fsCopy = "void main() { o = textureLod(t0, uv, 0.0) * p0.x; }\n";
static const char* const fsBlade = "void main() { vec3 b = min(textureLod(t0, uv, 0.0).rgb, vec3(1.0)); o = vec4(pow(b, vec3(2.2)) * (1.0 + 1.6 * smoothstep(0.55, 1.0, max(b.r, max(b.g, b.b)))) * p0.x, 0.0); }\n";
static const char* const fsShowMotion = "void main() { o = vec4(abs(texture(t0, uv).rg) * 40.0, 0.0, 1.0); }\n";

#include "tr_film.inl"
static int FilmSample() { return s_film.sample; }

struct prog_t { const char* name; const char* const* text; GLuint id; GLint p[11], m0, lp, lc, lb, ms; };
enum { P_TAA, P_DOWN, P_UP, P_FOG, P_TILE, P_BLUR, P_DOF, P_FINAL, P_COPY, P_MOTION, P_SABER, P_CLASH, P_SPARK, P_AIR, P_DARK, P_OPEN, P_ROOM, P_DUST, P_BLADE, P_THICK, P_SWING, P_HOLO, P_BOLT, P_BOLTOVER, P_FILM, P_FLIGHT = P_FILM, P_FHAZE, P_FAIR, P_FDOF, P_FSTREAK, P_FGRADE, P_FRESOLVE, P_FCLAMP, P_FPACK, P_FRAYBLUR, P_FRAYADD, P_FRAYPAST, P_COUNT };
static prog_t s_prog[P_COUNT] = {
	{ "taa", &fsTaa },{ "down", &fsDown },{ "up", &fsUp },{ "fog", &fsFog },{ "tile", &fsTile },
	{ "blur", &fsBlur },{ "dof", &fsDof },{ "final", &fsFinal },{ "copy", &fsCopy },{ "motion", &fsShowMotion },
	{ "saber", &fsSaber },{ "clash", &fsClash },{ "spark", &fsSpark },{ "air", &fsAir },{ "dark", &fsDark },{ "open", &fsOpen },{ "room", &fsRoom },{ "dust", &fsDust },{ "blade", &fsBlade },{ "thick", &fsThick },{ "swing", &fsSwing },{ "holo", &fsHolo },{ "bolt", &fsBolt },{ "boltover", &fsBoltOver },
	{ "filmlight", &fsFilmLight },{ "filmhaze", &fsFilmHaze },{ "filmair", &fsFilmAir },{ "filmdof", &fsFilmDof },{ "filmstreak", &fsFilmStreak },{ "filmgrade", &fsFilmGrade },{ "filmresolve", &fsFilmResolve },{ "filmclamp", &fsFilmClamp },{ "filmpack", &fsFilmPack },{ "filmrayblur", &fsFilmRayBlur },{ "filmrayadd", &fsFilmRayAdd },{ "filmraypast", &fsFilmRayPast }
};

// the GL context goes away: its names mean nothing in the next one
static GLuint s_levelPbo[3];
static int s_levelFrame;
float s_adaptNow = 1.0f;	// what the automatic brightness multiplies the picture with, two frames old
static float s_levelNow;		// the average brightness it comes from, as a power of two
void R_AAA_Rend2Tone(float* exposure, float* white)
{
	const float* tone = tr.refdef.toneMinAvgMaxLinear;
	const float w = tone[2] - tone[0];
	*white = Q_max(0.05f, (0.22f * w * w + 0.03f * w + 0.002f) / (0.22f * w * w + 0.30f * w + 0.06f) - 0.01f / 0.30f);
	// measured in linear light here, in display colours there
	*exposure = powf(2.0f, r_cameraExposure->value + tr.overbright) * tone[1]
		/ powf(2.0f, Com_Clamp(-tr.refdef.autoExposureMinMax[1], -tr.refdef.autoExposureMinMax[0], s_levelNow / 2.2f));
}

// People in dark places. On a film set the room may be black, the actor never is: a soft light from the side of the camera shows face and
// clothes. Added is what is missing to a small part of what shows as white right now, so nobody glows in the dark and a well lit room
// stays as it is. Most of it comes from one side, or faces would look flat.
void R_AAA_FillBody(trRefEntity_t* ent, vec3_t lightDir)
{
	const float want = Com_Clamp(0.0f, 2.0f, V(V_HEROFILL));
	if (!s_active || want <= 0.0f || !ent->e.ghoul2 || (tr.refdef.rdflags & RDF_NOWORLDMODEL)) return;
	const float* a = ent->ambientLight, * d = ent->directedLight;
	const auto lum = [](const float* c) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; };
	float have = lum(a) + 0.6f * lum(d); const float all = have;
	const bool cube = R_FILM_MapLight() && ent->ambientCube[0][3] > 0.0f; const float* const see = tr.refdef.viewaxis[0];
	if (cube)
	{	// lit by the map: what counts is the side that is seen. In front of a bright stair that one can be black
		have = 0.0f; for (int i = 0; i < 3; i++) have += see[i] * see[i] * lum(ent->ambientCube[i * 2 + (see[i] > 0.0f ? 1 : 0)]);
		have += R_FILM_Front() + 0.6f * lum(d) * Q_max(0.0f, -DotProduct(lightDir, see));
	}
	const float least = 255.0f * 0.42f * want * Q_min(R_AAA_PaintedScale(), 1.2f);
	const float add = least * expf(-1.4f * have / Q_max(0.01f, least));
	if (add < 0.05f) return;
	vec3_t tint = {};	// colour of the light that is there, half of it
	for (int i = 0; i < 3; i++) tint[i] = all > 0.5f ? 0.5f + 0.5f * Com_Clamp(0.3f, 2.0f, (a[i] + 0.6f * d[i]) / all) : 1.0f;
	vec3_t key = {}, dir = {};
	VectorScale(tr.refdef.viewaxis[0], -0.55f, key);
	VectorMA(key, 0.62f, tr.refdef.viewaxis[1], key);
	key[2] += 0.60f;
	VectorNormalize(key);
	const float dl = lum(d), side = R_FILM_MapLight() ? 0.0f : add * 0.95f;	// the film mode with the light of the map has no lamp of its own, only a little more light all round
	for (int i = 0; i < 3; i++) dir[i] = lightDir[i] * dl + key[i] * side;
	if (VectorNormalize(dir) > 0.001f) VectorCopy(dir, ent->lightDir);
	for (int i = 0; i < 3; i++)
	{
		ent->directedLight[i] += side * tint[i];
		ent->ambientLight[i] += 0.42f * add * tint[i];
		for (int f = 0; f < 6; f++) ent->ambientCube[f][i] += (f == 5 ? 0.25f : 0.45f) * add * tint[i] * (cube ? 0.5f + 1.1f * Q_max(0.0f, (f & 1 ? 1.0f : -1.0f) * see[f / 2]) : 1.0f);
	}
	VectorCopy(ent->lightDir, lightDir);
}

// A dark set around brightly lit faces (the cockpit at the start of kejim_post: black windows, two people in full light) must not be
// opened up like a dark room, or the faces glow. The brightest character near the camera sets how far the brightness may go up.
static float s_litNow, s_lit, s_litMax = 4.5f;
static int s_litFrame = -1;
void R_AAA_LitBody(const trRefEntity_t* ent)
{
	if (!s_active || !ent->e.ghoul2 || (ent->e.renderfx & (RF_THIRD_PERSON | RF_DEPTHHACK)) || (tr.refdef.rdflags & RDF_NOWORLDMODEL)) return;
	if (tr.frameCount != s_litFrame) { s_lit = tr.frameCount == s_litFrame + 1 ? s_litNow : 0.0f; s_litNow = 0.0f; s_litFrame = tr.frameCount; }
	vec3_t to; VectorSubtract(ent->e.origin, tr.refdef.vieworg, to); to[2] += 24.0f;
	const float len = VectorNormalize(to);
	if (len > 260.0f || (len > 40.0f && DotProduct(to, tr.refdef.viewaxis[0]) < 0.5f)) return;
	const float l = (0.2126f * (ent->ambientLight[0] + ent->directedLight[0]) + 0.7152f * (ent->ambientLight[1] + ent->directedLight[1]) + 0.0722f * (ent->ambientLight[2] + ent->directedLight[2])) / 255.0f;
	s_litNow = Q_max(s_litNow, l * (1.0f - Com_Clamp(0.0f, 1.0f, (len - 180.0f) / 80.0f)));
}

static float AdaptMax()
{
	return s_litMax;
}

static void FollowLitBody(const bool snap)
{
	const float want = Com_Clamp(2.0f, 4.5f, 2.5f / Q_max(0.1f, tr.frameCount - s_litFrame > 2 ? 0.0f : Q_max(s_lit, s_litNow)));
	s_litMax = snap ? want : s_litMax + (want - s_litMax) * Com_Clamp(0.0f, 1.0f, 0.004f * backEnd.refdef.frameTime);
}

static float AdaptMin() { return 0.7f; }

static float HalfToFloat(const uint16_t h)
{
	const int e = h >> 10 & 31, m = h & 1023;
	const float v = e == 0 ? ldexpf(static_cast<float>(m), -24) : e == 31 ? (m ? 0.0f : 65504.0f) : ldexpf(static_cast<float>(m + 1024), e - 25);
	return h & 0x8000 ? -v : v;
}

static void ReadAdaptation(const bool autoExp)
{
	if (!autoExp) { s_adaptNow = 2.0f; return; }
	if (!s_levelPbo[0])
	{
		qglGenBuffers(3, s_levelPbo);
		for (const GLuint b : s_levelPbo) { qglBindBuffer(GL_PIXEL_PACK_BUFFER, b); qglBufferData(GL_PIXEL_PACK_BUFFER, 4 * sizeof(float), nullptr, GL_STREAM_READ); }
		s_levelFrame = 0;
	}
	FBO_Bind(tr.calcLevelsFbo);
	qglBindBuffer(GL_PIXEL_PACK_BUFFER, s_levelPbo[s_levelFrame % 3]);
	// in the image's own format: a read as GL_FLOAT is converted by the driver on the CPU, which then waits here until the GPU
	// has drawn the whole frame, buffer object or not (measured: 4.1 ms, 0.05 ms without the conversion)
	const bool half = tr.calcLevelsImage->internalFormat == GL_RGBA16F;
	qglReadPixels(0, 0, 1, 1, GL_RGBA, half ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE, nullptr);
	if (++s_levelFrame >= 3)
	{
		qglBindBuffer(GL_PIXEL_PACK_BUFFER, s_levelPbo[s_levelFrame % 3]);
		uint16_t raw[4] = {};
		qglGetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, half ? sizeof(raw) : 4, raw);
		s_levelNow = (half ? HalfToFloat(raw[1]) : reinterpret_cast<const byte*>(raw)[1] / 255.0f) * 20.0f - 10.0f;
		const float avg = powf(2.0f, s_levelNow);
		s_adaptNow = Com_Clamp(AdaptMin(), AdaptMax(), powf(0.105f / Q_max(avg, 1e-5f), 0.58f));
	}
	qglBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

void R_AAA_Shutdown(const bool contextLost)
{
	R_OUT_Shutdown(contextLost);
	if (!contextLost)
		return;
	for (auto& p : s_prog)
		p.id = 0;
	s_texDown = s_texUp = s_texTile = s_texAir = s_texThick = s_texRoom = s_texNoise = 0;
	DropTargets(true);
	FilmDrop(true);
	s_levelPbo[0] = s_levelPbo[1] = s_levelPbo[2] = 0;
	FreeBake();	// this DLL may be about to go: another renderer was chosen
}

static GLuint CompileOne(const GLenum type, const char* a, const char* b, const char* name)
{
	const GLuint s = qglCreateShader(type);
	const char* src[3] = { !strncmp(b, "#version", 8) ? "" : "#version 330 core\n", a, b };
	qglShaderSource(s, 3, src, nullptr);
	qglCompileShader(s);
	GLint ok = 0;
	qglGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok)
	{
		char log[2048] = {};
		qglGetShaderInfoLog(s, sizeof(log), nullptr, log);
		ri.Printf(PRINT_WARNING, "r_aaa: shader %s:\n%s\n", name, log);
		qglDeleteShader(s);
		return 0;
	}
	return s;
}

struct loc_t { GLuint id; const char* name; GLint at; };
static std::vector<loc_t> s_locs;
static bool LoadPrograms(const bool film = false)
{
	if (film && s_film.shaders) { s_film.shaders = false; if (s_film.tune->integer) for (int k = P_FILM; k < P_COUNT; k++) if (s_prog[k].id) { qglDeleteProgram(s_prog[k].id); s_prog[k].id = 0; } }
	for (int k = film ? P_FILM : 0; k < (film ? P_COUNT : P_FILM); k++)
	{
		prog_t& p = s_prog[k];
		if (p.id)
			continue;
		s_locs.clear();	// a new program may get the number of an old one
		char path[MAX_QPATH];
		char* file = nullptr;
		Com_sprintf(path, sizeof(path), "glsl/aaa_%s.glsl", p.name);	// a file replaces the built-in text (tuning)
		if (film ? s_film.tune->integer : r_externalGLSL->integer) ri.FS_ReadFile(path, reinterpret_cast<void**>(&file));
		const GLuint vs = CompileOne(GL_VERTEX_SHADER, "", k == P_BOLT ? vsBolt : vsText, p.name);
		const GLuint fs = CompileOne(GL_FRAGMENT_SHADER, k == P_FPACK ? "" : film ? va("%s%s", fsCommon, fsFilmCommon) : fsCommon, file ? file : *p.text, p.name);
		if (file) ri.FS_FreeFile(file);
		if (!vs || !fs)
			return false;
		p.id = qglCreateProgram();
		qglAttachShader(p.id, vs);
		qglAttachShader(p.id, fs);
		qglLinkProgram(p.id);
		qglDeleteShader(vs);
		qglDeleteShader(fs);
		GLint ok = 0;
		qglGetProgramiv(p.id, GL_LINK_STATUS, &ok);
		if (!ok)
		{
			ri.Printf(PRINT_WARNING, "r_aaa: program %s did not link\n", p.name);
			p.id = 0;
			return false;
		}
		qglUseProgram(p.id);
		for (int i = 0; i < 11; i++)
		{
			p.p[i] = qglGetUniformLocation(p.id, va("p%d", i));
			const GLint t = qglGetUniformLocation(p.id, va("t%d", i));
			if (t >= 0) qglUniform1i(t, i);
		}
		{ const GLint t = qglGetUniformLocation(p.id, "v1"); if (t >= 0) qglUniform1i(t, 7); }
		const char* const extra[2] = { "v0", "s0" };
		for (int i = 0; i < 2; i++) { const GLint t = qglGetUniformLocation(p.id, extra[i]); if (t >= 0) qglUniform1i(t, 5 + i); }
		p.m0 = qglGetUniformLocation(p.id, "m0");
		p.lp = qglGetUniformLocation(p.id, "lp");
		p.lb = qglGetUniformLocation(p.id, "lb");
		p.lc = qglGetUniformLocation(p.id, "lc");
		p.ms = qglGetUniformLocation(p.id, "ms");
	}
	glState.currentProgram = nullptr;
	qglUseProgram(0);
	return true;
}

// where a uniform is, asked once: the question makes a driver that works on its own thread stop and wait
static GLint Loc(const prog_t* p, const char* name)
{
	auto& known = s_locs;
	for (const loc_t& l : known) if (l.id == p->id && l.name == name) return l.at;
	if (known.size() > 200) known.clear();
	known.push_back({ p->id, name, qglGetUniformLocation(p->id, name) });
	return known.back().at;
}
static prog_t* Use(const int i)
{
	glState.currentProgram = nullptr;
	qglUseProgram(s_prog[i].id);
	return &s_prog[i];
}
static void U(const GLint loc, const float x, const float y = 0.0f, const float z = 0.0f, const float w = 0.0f)
{
	const vec4_t v = { x, y, z, w };
	if (loc >= 0) qglUniform4fv(loc, 1, v);
}
static void Tex(const int unit, const GLuint tex)
{
	GL_SelectTexture(unit);
	qglBindTexture(GL_TEXTURE_2D, tex);
	glState.currenttextures[unit] = tex;
}
static void Draw() { qglDrawArrays(GL_TRIANGLES, 0, 3); }

// before the lit pass: last frame's picture and this frame's depth, on units nothing else touches
void RB_AAA_BindInputs()
{
	if (!s_active)
		return;
	Tex(TB_AAAHISTORYMAP, s_texDown);
	GL_BindToTMU(tr.hdrDepthImage, TB_AAADEPTHMAP);
	RB_OUT_Bind();
}

/*
========================================================================
the frame
========================================================================
*/
// the haze is made for rooms and stock-size maps: over the reach of a large map the same air would be a white wall
static float WideAir() { return Q_min(1.0f, 20800.0f / Q_max(1.0f, tr.distanceCull * 1.732f)); }

static void DrawHaze(FBO_t* srcFbo)
{
	const float fog = R_OUT() ? 0.0f : Q_max(0.0f, V(V_FOG)), scatter = Q_max(0.0f, V(V_SCATTER));	// open worlds have their own air
	if (fog <= 0.0f && scatter <= 0.0f)
		return;

	// the haze takes the light of the place the camera is in, slowly
	static vec3_t haze;
	vec3_t amb = {}, dir = {}, ld, eye;
	VectorCopy(backEnd.viewParms.ori.origin, eye);
	if (tr.world && tr.world->lightGridData)
		R_LightForPoint(eye, amb, dir, ld);
	const float k = s_history > 1 ? 0.04f : 1.0f;
	const float grey = (amb[0] + amb[1] + amb[2] + 0.35f * (dir[0] + dir[1] + dir[2])) / 3.0f;
	for (int i = 0; i < 3; i++)
	{
		const float l = R_AAA_ToLinear((0.35f * (amb[i] + dir[i] * 0.35f) + 0.65f * grey) / 255.0f);
		haze[i] += (Com_Clamp(0.0f, 0.10f, l * 0.5f) - haze[i]) * k;
	}
	const float cool[3] = { 0.80f, 0.95f, 1.25f }, base[3] = { 0.0035f, 0.0050f, 0.0085f };

	const bool room = R_AAA_BakeActive() && s_texRoom, air = ((s_blades || s_rods) && scatter > 0.0f) || (room && fog > 0.0f) || !s_shafts.empty();
	if (air)
	{
		Target(s_texAir, 0, s_width / 2, s_height / 2);
		const prog_t* a = Use(P_AIR);
		qglUniformMatrix4fv(a->m0, 1, GL_FALSE, s_curInvVP);
		const float floorZ = eye[2] - 64.0f;
		U(a->p[0], eye[0], eye[1], eye[2], fog * (s_scene.haze[3] > 0.0f ? s_scene.haze[3] : 0.00009f * WideAir()));
		U(a->p[1], s_bake.org[0] - 0.5f * s_bake.step[0], s_bake.org[1] - 0.5f * s_bake.step[1], s_bake.org[2] - 0.5f * s_bake.step[2], 0.0006f * WideAir());
		U(a->p[2], room ? 1.0f / (s_bake.vol[0] * s_bake.step[0]) : 0.0f, room ? 1.0f / (s_bake.vol[1] * s_bake.step[1]) : 0.0f, room ? 1.0f / (s_bake.vol[2] * s_bake.step[2]) : 0.0f, room && fog > 0.0f ? 1.0f : 0.0f);
		vec4_t ba[8], bb[8], bc[8]; int nb = 0;
		for (int i = 0; i < backEnd.refdef.num_dlights && scatter > 0.0f; i++)
		{
			const dlight_t* d = backEnd.refdef.dlights + i;
			if (!d->blade || nb >= 8) continue;
			if (d->blade > s_blades)
			{	// lightning
				if (d->blade > s_blades + s_rods) continue;
				const rod_t& r = s_rod[d->blade - s_blades - 1];
				VectorSet4(ba[nb], r.a[0], r.a[1], r.a[2], r.power / 5000.0f);
				VectorSet4(bb[nb], r.b[0], r.b[1], r.b[2], d->radius);
				VectorSet4(bc[nb], d->color[0], d->color[1], d->color[2], r_dlightMode->integer >= 2 && !d->noShadow && tr.pointShadowArrayImage ? static_cast<float>(i) : -1.0f);
				nb++; continue;
			}
			const blade_t& b = s_blade[d->blade - 1];
			if (b.st->cel && !b.dark) continue;	// its halo is all there is
			vec3_t tip; VectorMA(b.base, b.len, b.dir, tip);
			VectorSet4(ba[nb], b.base[0], b.base[1], b.base[2], (b.dark ? 0.2f : 1.0f) * b.st->light * b.power * Com_Clamp(0.0f, 1.0f, b.len / 30.0f));
			VectorSet4(bb[nb], tip[0], tip[1], tip[2], d->radius);
			VectorSet4(bc[nb], d->color[0], d->color[1], d->color[2], r_dlightMode->integer >= 2 && !d->noShadow && tr.pointShadowArrayImage ? static_cast<float>(i) : -1.0f);
			nb++;
		}
		U(a->p[3], static_cast<float>(nb), scatter * R_AAA_LightScale() * 0.065f, V(V_TAA) ? static_cast<float>(backEndData->realFrameNumber % 64) : 0.0f, floorZ);
		U(a->p[4], 1.0f / s_width, 1.0f / s_height);
		if (nb) { qglUniform4fv(a->lp, nb, ba[0]); qglUniform4fv(a->lc, nb, bb[0]); qglUniform4fv(Loc(a, "lq"), nb, bc[0]); }
		{	// the twelve nearest beams that can be seen
			std::vector<std::pair<float, const shaft_t*>> beams;
			for (const shaft_t& s : s_shafts)
			{
				vec3_t to = {}; VectorSubtract(s.mid, eye, to);
				const float d = VectorLength(to);
				if (d > s.reach && DotProduct(to, backEnd.viewParms.ori.axis[0]) < -s.reach) continue;
				beams.push_back({ d - s.reach, &s });
			}
			std::sort(beams.begin(), beams.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
			if (beams.size() > 12) beams.resize(12);
			vec4_t rows[48] = {};
			for (size_t i = 0; i < beams.size(); i++) { memcpy(rows[i * 4], beams[i].second->a, sizeof(vec4_t)); memcpy(rows[i * 4 + 1], beams[i].second->b, sizeof(vec4_t)); memcpy(rows[i * 4 + 2], beams[i].second->t, sizeof(vec4_t)); memcpy(rows[i * 4 + 3], beams[i].second->col, sizeof(vec4_t)); }
			if (!beams.empty()) qglUniform4fv(Loc(a, "sh"), static_cast<int>(beams.size()) * 4, rows[0]);
			U(Loc(a, "sq"), static_cast<float>(beams.size()), Q_min(1.0f, 0.5f + 0.5f * fog), (tr.refdef.time % 600000) * 0.001f);
		}
		GL_BindToTMU(tr.hdrDepthImage, 0);
		if (room) { GL_SelectTexture(5); qglBindTexture(GL_TEXTURE_3D, s_texRoom); }
		if (tr.pointShadowArrayImage) GL_BindToTMU(tr.pointShadowArrayImage, 6);
		Draw();
	}

	// mist and room fog: many looks at the noise along the way, so at half the size
	const bool thick = R_AAA_Own() && fog > 0.0f && (s_scene.vapors || s_scene.mist[2] > 0.0f);
	const auto thickRows = [&](const prog_t* p, const bool read)
	{
		const auto M = [&](const char* name, const float a, const float b, const float c, const float d) { qglUniform4f(Loc(p, name), a, b, c, d); };
		const float* m = s_scene.mist; const double t = backEnd.refdef.time * 0.001; const float f = 1.0f + s_scene.storm[0] * 0.5f * Flash(t);
		M("mist", m[0], Q_max(1.0f, m[1]), R_AAA_Own() ? m[2] * fog * 2.5f : 0.0f, 0.0f);
		M("mistc", m[3] * f, m[4] * f, m[5] * f, 0.0f);
		M("mistw", static_cast<float>(fmod(-m[6] * t, 1e6)), static_cast<float>(fmod(-m[7] * t, 1e6)), static_cast<float>(s_scene.drys), V(V_TAA) ? static_cast<float>(backEndData->realFrameNumber % 64) : 0.0f);
		if (s_scene.drys) qglUniform4fv(Loc(p, "dry"), s_scene.drys * 2, s_scene.dry[0]);
		M("vv", R_AAA_Own() && fog > 0.0f ? static_cast<float>(s_scene.vapors) : 0.0f, static_cast<float>(fmod(t, 36000.0)), read && thick ? 1.0f : 0.0f, 0.0f);
		if (s_scene.vapors) qglUniform4fv(Loc(p, "vb"), s_scene.vapors * 4, s_scene.vapor[0]);
		M("vr0", s_bake.org[0] - 0.5f * s_bake.step[0], s_bake.org[1] - 0.5f * s_bake.step[1], s_bake.org[2] - 0.5f * s_bake.step[2], room ? 1.0f : 0.0f);
		M("vr1", room ? 1.0f / (s_bake.vol[0] * s_bake.step[0]) : 0.0f, room ? 1.0f / (s_bake.vol[1] * s_bake.step[1]) : 0.0f, room ? 1.0f / (s_bake.vol[2] * s_bake.step[2]) : 0.0f, 0.0f);
		if (thick) NoiseGrid();
		if (room) { GL_SelectTexture(5); qglBindTexture(GL_TEXTURE_3D, s_texRoom); }
	};
	if (thick)
	{
		Target(s_texThick, 0, s_width / 2, s_height / 2);
		const prog_t* a = Use(P_THICK);
		qglUniformMatrix4fv(a->m0, 1, GL_FALSE, s_curInvVP);
		U(a->p[0], eye[0], eye[1], eye[2], 0.0f);
		U(a->p[4], 1.0f / s_width, 1.0f / s_height);
		thickRows(a, false);
		GL_BindToTMU(tr.hdrDepthImage, 0);
		Draw();
	}

	FBO_Bind(srcFbo);
	GL_SetViewportAndScissor(0, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA);
	qglColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	const prog_t* p = Use(P_FOG);
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	U(p->p[0], eye[0], eye[1], eye[2], fog * (s_scene.haze[3] > 0.0f ? s_scene.haze[3] : 0.00006f * WideAir()));
	if (s_scene.haze[3] > 0.0f) VectorCopy(s_scene.haze, haze);
	const float even = s_scene.haze[3] > 0.0f ? 1.0f : room && fog > 0.0f ? 0.92f : 1.0f;	// the beams bring most of it
	U(p->p[1], (haze[0] * cool[0] + base[0]) * even, (haze[1] * cool[1] + base[1]) * even, (haze[2] * cool[2] + base[2]) * even, 0.0006f * WideAir());

	vec4_t lp[16], lc[16];
	int n = 0;
	for (int i = 0; i < backEnd.refdef.num_dlights && n < 16 && scatter > 0.0f; i++)
	{
		const dlight_t* d = backEnd.refdef.dlights + i;
		if (d->blade) continue;
		VectorSet4(lp[n], d->origin[0], d->origin[1], d->origin[2], Q_max(d->radius, 1.0f));
		VectorSet4(lc[n], d->color[0], d->color[1], d->color[2], 0.0f);
		n++;
	}
	U(p->p[2], eye[2] - 64.0f, static_cast<float>(n), scatter * 0.20f, air ? 1.0f : 0.0f);
	if (air) Tex(1, s_texAir);
	U(p->p[3], R_AAA_Film() ? Com_Clamp(0.0f, 1.5f, V(V_FILM)) * scatter : 0.0f, static_cast<float>(s_scene.columns));
	if (s_scene.columns)
		qglUniform4fv(Loc(p, "lq"), s_scene.columns, s_scene.col[0]);
	if (n)
	{
		qglUniform4fv(p->lp, n, lp[0]);
		qglUniform4fv(p->lc, n, lc[0]);
	}
	thickRows(p, true);
	if (thick) Tex(2, s_texThick);
	GL_BindToTMU(tr.hdrDepthImage, 0);
	Draw();
	qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	qglColorMaski(2, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	GL_State(GLS_DEPTHTEST_DISABLE);
}

// the part of the screen a rod between these points can touch. false = nothing of it
static bool ScreenBox(const vec3_t* pts, const int n, const float reach, int* box)
{
	float lo[2] = { 2.0f, 2.0f }, hi[2] = { -2.0f, -2.0f };
	const float sx = fabsf(backEnd.viewParms.projectionMatrix[0]), sy = fabsf(backEnd.viewParms.projectionMatrix[5]);
	bool front = false, all = false;
	for (int i = 0; i < n; i++)
	{
		const float* p = pts[i]; float c[4];
		for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * p[0] + s_curVP[4 + r] * p[1] + s_curVP[8 + r] * p[2] + s_curVP[12 + r];
		if (c[3] > -reach) front = true;
		if (c[3] < reach + 4.0f) { all = true; continue; }
		const float w = c[3] - reach * 0.5f;
		lo[0] = Q_min(lo[0], c[0] / c[3] - reach * sx / w); hi[0] = Q_max(hi[0], c[0] / c[3] + reach * sx / w);
		lo[1] = Q_min(lo[1], c[1] / c[3] - reach * sy / w); hi[1] = Q_max(hi[1], c[1] / c[3] + reach * sy / w);
	}
	if (!front) return false;
	if (all) { lo[0] = lo[1] = -1.0f; hi[0] = hi[1] = 1.0f; }
	const int x0 = static_cast<int>(Com_Clamp(0.0f, s_width, (lo[0] * 0.5f + 0.5f) * s_width)), x1 = static_cast<int>(Com_Clamp(0.0f, s_width, (hi[0] * 0.5f + 0.5f) * s_width + 1.0f));
	const int y0 = static_cast<int>(Com_Clamp(0.0f, s_height, (lo[1] * 0.5f + 0.5f) * s_height)), y1 = static_cast<int>(Com_Clamp(0.0f, s_height, (hi[1] * 0.5f + 0.5f) * s_height + 1.0f));
	box[0] = x0; box[1] = y0; box[2] = x1 - x0; box[3] = y1 - y0;
	return box[2] > 0 && box[3] > 0;
}

static bool s_darkDrawn;	// a solid Darksaber is in the picture, its black is in the alpha of tr.bladeImage
// the blades over a finished picture. focus > 0: seen through the lens as well
// the solid blades. cel 0: those that are light in the scene, 1: those of the animated series, into the layer for the last picture step,
// 2: the same as light for what mirrors them
static bool DrawSolid(const float focus, const int cel)
{
	const float* eye = backEnd.viewParms.ori.origin;
	const int now = backEnd.refdef.time;
	const float px = 2.0f / (fabsf(backEnd.viewParms.projectionMatrix[5]) * s_height), dof = focus > 0.0f ? Com_Clamp(0.1f, 3.0f, V(V_DOF)) : 0.0f;
	bool any = false;
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);
	const prog_t* p = Use(P_SABER);
	GL_BindToTMU(tr.hdrDepthImage, 0);
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	if (s_zinney[0])
		for (int i = 0; i < 3; i++) GL_BindToTMU(s_zinney[i], i + 1);
	const float bright = Q_max(0.0f, V(V_SABER)), halo = Q_max(0.0f, V(V_SABERGLOW));
	for (int i = 0; i < s_blades; i++)
	{
		const blade_t& b = s_blade[i];
		const bladeStyle_t& st = *b.st;
		vec3_t pts[4]; int bx[4];
		VectorCopy(b.base, pts[0]); VectorMA(b.base, b.len, b.dir, pts[1]);
		VectorCopy(b.wasBase, pts[2]); VectorMA(b.wasBase, b.len, b.wasDir, pts[3]);
		if (b.dark || st.cel != (cel != 0) || !ScreenBox(pts, 4, b.radius + 6.0f * st.g2 * b.glow, bx)) continue;
		GL_SetViewportAndScissor(0, 0, s_width, s_height);
		qglScissor(bx[0], bx[1], bx[2], bx[3]);
		U(p->p[0], eye[0], eye[1], eye[2], px);
		U(p->p[1], b.base[0], b.base[1], b.base[2], b.radius);
		U(p->p[2], b.dir[0], b.dir[1], b.dir[2], b.len);
		U(p->p[3], b.wasBase[0], b.wasBase[1], b.wasBase[2], b.swept ? 1.0f : 0.0f);
		U(p->p[4], b.wasDir[0], b.wasDir[1], b.wasDir[2]);
		U(p->p[5], b.color[0], b.color[1], b.color[2], bright * b.dim * (0.75f + 0.25f * b.power));
		U(p->p[6], st.taper, st.cel ? st.tip * b.len : Q_min(st.tip * b.radius, b.len * 0.5f), st.soft, st.fringe);
		U(p->p[7], st.g1 * b.glow, st.i1, st.g2 * b.glow, st.i2);
		U(p->p[8], st.noise, (now % 100000) * 0.001f + b.track * 11.3f, b.nearHack ? 1.0f : 0.0f, halo * b.power * bright * 0.2f);
		U(p->p[9], focus, s_height * 0.014f * dof, dof > 0.0f ? 1.6f : 0.0f, 0.0f);
		U(p->p[10], 0.0f, static_cast<float>(b.stroke), static_cast<float>(cel), R_AAA_PaintedNow() * (FilmPainted() > 0.0f ? 3.0f : 1.0f));
		any = true;
		Draw();
	}
	return any;
}
// the swings of flat Darksabers. mask: only where they are black, for the last picture step of the film mode
static void DrawFlatDarks(const GLuint target, const bool mask)
{
	if (!s_flatDarks) return;
	const prog_t* p = Use(P_DARK); if (!p) return;
	const float* eye = backEnd.viewParms.ori.origin; const float px = 2.0f / (fabsf(backEnd.viewParms.projectionMatrix[5]) * s_height);
	Target(target, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);
	GL_BindToTMU(tr.hdrDepthImage, 0); qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); U(p->p[0], eye[0], eye[1], eye[2], px);
	for (int i = 0; i < s_flatDarks; i++)
	{
		const blade_t& b = s_flatDark[i]; vec3_t pts[4]; int bx[4];
		VectorCopy(b.base, pts[0]); VectorMA(b.base, b.len, b.dir, pts[1]); VectorCopy(b.wasBase, pts[2]); VectorMA(b.wasBase, b.len, b.wasDir, pts[3]);
		if (!ScreenBox(pts, 4, 16.0f, bx)) continue;
		GL_SetViewportAndScissor(0, 0, s_width, s_height); qglScissor(bx[0], bx[1], bx[2], bx[3]);
		U(p->p[1], b.base[0], b.base[1], b.base[2], b.radius * 0.70f); U(p->p[2], b.dir[0], b.dir[1], b.dir[2], b.len);
		U(p->p[3], b.wasBase[0], b.wasBase[1], b.wasBase[2], 1.0f); U(p->p[4], b.wasDir[0], b.wasDir[1], b.wasDir[2]);
		U(p->p[5], b.edge[0], b.edge[1], b.edge[2], Q_max(0.0f, V(V_SABER))); U(p->p[6], (backEnd.refdef.time % 100000) * 0.001f, b.nearHack ? 1.0f : 0.0f, Q_max(0.0f, V(V_SABERGLOW)), mask ? 3.0f : 2.0f);
		Draw();
	}
	qglScissor(0, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE);
}
// the swings of the drawn styles. 1: over the finished picture, box = where that is in the target, 2: as light in the picture of the scene
static void DrawSwings(const int mode, const int* box = nullptr)
{
	if (!s_swings) return;
	const int whole[4] = { 0, 0, s_width, s_height }; if (!box) box = whole;
	const prog_t* p = Use(P_SWING);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | (mode == 1 ? GLS_DSTBLEND_ONE_MINUS_SRC_COLOR : GLS_DSTBLEND_ONE));
	GL_BindToTMU(tr.hdrDepthImage, 0); qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	const float* eye = backEnd.viewParms.ori.origin; const float* fwd = backEnd.viewParms.ori.axis[0];
	const float px = 2.0f / (fabsf(backEnd.viewParms.projectionMatrix[5]) * s_height), halo = Q_max(0.0f, V(V_SABERGLOW)) * (V(V_SABER3D) > 0.0f ? Q_max(0.0f, V(V_SABER)) * 0.2f : 1.0f);
	const auto place = [&](const vec3_t v, vec4_t to)
		{
			float c[4]; for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * v[0] + s_curVP[4 + r] * v[1] + s_curVP[8 + r] * v[2] + s_curVP[12 + r];
			if (c[3] < 3.0f) return false;
			to[0] = (c[0] / c[3] * 0.5f + 0.5f) * s_width; to[1] = (c[1] / c[3] * 0.5f + 0.5f) * s_height; to[2] = 1.0f / c[3];
			return true;
		};
	for (int i = 0; i < s_swings; i++)
	{
		const swing_t& w = s_swing[i]; const blade_t& b = *w.b; const bladeStyle_t& st = *b.st;
		vec4_t out[SWING] = {}, in[SWING] = {}, foot = {}, tip = {}; vec3_t end; int n = 0;
		VectorMA(b.base, b.len * 0.97f, b.dir, end);
		if (!place(b.base, foot) || !place(end, tip)) continue;
		float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }, close = 0.0f;
		for (; n < SWING && place(w.out[n], out[n]) && place(w.in[n], in[n]); n++)	// what is behind the eye is left out
		{
			out[n][3] = in[n][3] = w.age[n]; close = Q_max(close, Q_max(out[n][2], in[n][2]));
			for (int a = 0; a < 2; a++) { lo[a] = Q_min(lo[a], Q_min(out[n][a], in[n][a])); hi[a] = Q_max(hi[a], Q_max(out[n][a], in[n][a])); }
		}
		if (n < 2) continue;
		const float room = (6.0f * st.g2 * b.glow + 6.0f * b.radius) * close / px + 2.0f, sx = static_cast<float>(box[2]) / s_width, sy = static_cast<float>(box[3]) / s_height;
		const int x0 = static_cast<int>(Com_Clamp(0.0f, box[2], (lo[0] - room) * sx)), x1 = static_cast<int>(Com_Clamp(0.0f, box[2], (hi[0] + room) * sx + 1.0f));
		const int y0 = static_cast<int>(Com_Clamp(0.0f, box[3], (lo[1] - room) * sy)), y1 = static_cast<int>(Com_Clamp(0.0f, box[3], (hi[1] + room) * sy + 1.0f));
		if (x1 <= x0 || y1 <= y0) continue;
		GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]); qglScissor(box[0] + x0, box[1] + y0, x1 - x0, y1 - y0);
		qglUniform4fv(p->lp, SWING, out[0]); qglUniform4fv(p->lc, SWING, in[0]);
		U(p->p[0], static_cast<float>(n), static_cast<float>(s_width), static_cast<float>(s_height), px);
		U(p->p[1], foot[0], foot[1], foot[2], b.radius); U(p->p[2], tip[0], tip[1], tip[2], st.taper * 0.6f);
		U(p->p[3], b.color[0], b.color[1], b.color[2], halo * b.power);
		U(p->p[4], st.g1 * b.glow, st.i1, st.g2 * b.glow, st.i2);
		U(p->p[5], static_cast<float>(mode), R_AAA_PaintedNow() * (FilmPainted() > 0.0f ? 3.0f : 1.0f), b.nearHack ? 1.0f : 0.0f, (backEnd.refdef.time % 100000) * 0.001f + b.track * 11.3f);
		U(p->p[6], fwd[0], fwd[1], fwd[2], st.zinney == 3 ? 1.0f : st.zinney == 2 ? 0.7f : 0.0f);
		U(p->p[7], eye[0], eye[1], eye[2]);
		Draw();
	}
	GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]); qglScissor(box[0], box[1], box[2], box[3]);
	GL_State(GLS_DEPTHTEST_DISABLE);
}
// the holograms, over the finished picture: first how much of the room comes through them, then their light
static void DrawHolos(const int* box)
{
	if (!s_holos || !s_holoOn) return;
	const prog_t* p = Use(P_HOLO); if (!p) return;
	GLint window = 0; qglGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &window); FBO_t* const was = glState.currentFBO;
	const float* eye = backEnd.viewParms.ori.origin; const float* fwd = backEnd.viewParms.ori.axis[0];
	const float sy = fabsf(backEnd.viewParms.projectionMatrix[5]) * 0.5f * s_height, bx = static_cast<float>(box[2]) / s_width, by = static_cast<float>(box[3]) / s_height;
	for (int i = 0; i < s_holos; i++)
	{
		const holo_t& h = s_holo[i]; vec3_t to; VectorSubtract(h.org, eye, to); const float far_ = DotProduct(to, fwd), unit = sy / Q_max(far_, 16.0f);
		float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }, at = 0.0f; bool all = far_ < 70.0f * h.size;
		for (int k = 0; k < 8 && !all; k++)
		{
			const float v[3] = { h.org[0] + (k & 1 ? 50.0f : -50.0f) * h.size, h.org[1] + (k & 2 ? 50.0f : -50.0f) * h.size, h.org[2] + (k & 4 ? 56.0f : -34.0f) * h.size };
			float c[4]; for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * v[0] + s_curVP[4 + r] * v[1] + s_curVP[8 + r] * v[2] + s_curVP[12 + r];
			if (c[3] < 4.0f) { all = true; break; }
			for (int a = 0; a < 2; a++) { const float q = (c[a] / c[3] * 0.5f + 0.5f) * (a ? s_height : s_width); lo[a] = Q_min(lo[a], q); hi[a] = Q_max(hi[a], q); }
		}
		{	float c[4]; for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * h.org[0] + s_curVP[4 + r] * h.org[1] + s_curVP[8 + r] * h.org[2] + s_curVP[12 + r]; at = (c[1] / Q_max(c[3], 1.0f) * 0.5f + 0.5f) * s_height; }
		if (all) { lo[0] = lo[1] = 0.0f; hi[0] = static_cast<float>(s_width); hi[1] = static_cast<float>(s_height); }
		const float room = (h.look == 2 ? 7.0f : 4.5f) * unit + 12.0f;
		const int x0 = static_cast<int>(Com_Clamp(0.0f, box[2], (lo[0] - room) * bx)), x1 = static_cast<int>(Com_Clamp(0.0f, box[2], (hi[0] + room) * bx + 1.0f));
		const int y0 = static_cast<int>(Com_Clamp(0.0f, box[3], (lo[1] - room) * by)), y1 = static_cast<int>(Com_Clamp(0.0f, box[3], (hi[1] + room) * by + 1.0f));
		if (x1 <= x0 || y1 <= y0) continue;
		// small and soft, for the edge and the glow
		const int w4 = s_width / 4, h4 = s_height / 4; const float look = static_cast<float>(h.look), near_ = h.look == 2 ? 0.45f : 0.30f, wide = h.look == 2 ? 2.4f : 1.5f;
		GL_State(GLS_DEPTHTEST_DISABLE);
		for (int pass = 0; pass < 3; pass++)
		{
			Target(s_texHoloSoft[pass & 1], 0, w4, h4); Tex(0, pass ? s_texHoloSoft[(pass & 1) ^ 1] : s_texHolo); Tex(1, 0);
			U(p->p[0], static_cast<float>(s_width), static_cast<float>(s_height), static_cast<float>(i), pass ? 3.0f : 2.0f);
			const float a = Q_max(near_ * unit, 1.3f), b = Q_min(Q_max(wide * unit, 4.0f), s_height * 0.12f);
			if (pass == 0) U(p->p[1], 0.0f, 0.0f, 0.0f, look);
			else if (pass == 1) U(p->p[1], a / s_width, 0.0f, b / s_width, 0.0f);
			else U(p->p[1], 0.0f, a / s_height, 0.0f, b / s_height);
			Draw();
		}
		qglBindFramebuffer(GL_FRAMEBUFFER, window); glState.currentFBO = was;
		Tex(0, s_texHolo); Tex(1, s_texHoloSoft[0]);
		// the nearest solid blades that may cross him
		for (int k = 0; k < 6; k++) U(p->p[5 + k], 0.0f, 0.0f, 0.0f, 0.0f);
		for (int k = 0, n = 0; k < s_blades && n < 3; k++)
		{
			const blade_t& b = s_blade[k]; vec3_t mid, tip, to_; VectorMA(b.base, b.len * 0.5f, b.dir, mid); VectorMA(b.base, b.len, b.dir, tip); VectorSubtract(mid, eye, to_);
			if (b.len < 1.0f || DotProduct(to_, fwd) > far_ + 50.0f) continue;
			float q[2][4]; bool ok = true;
			for (int e = 0; e < 2 && ok; e++)
			{
				const float* v = e ? tip : b.base; float c[4]; for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * v[0] + s_curVP[4 + r] * v[1] + s_curVP[8 + r] * v[2] + s_curVP[12 + r];
				if (c[3] < 2.0f) { ok = false; break; }
				q[e][0] = (c[0] / c[3] * 0.5f + 0.5f) * s_width; q[e][1] = (c[1] / c[3] * 0.5f + 0.5f) * s_height; q[e][2] = Q_max(b.radius * sy / c[3], 1.0f); q[e][3] = Distance(v, eye);
			}
			if (!ok) continue;
			U(p->p[5 + n * 2], q[0][0], q[0][1], q[1][0], q[1][1]); U(p->p[6 + n * 2], q[0][2], q[1][2], q[0][3], q[1][3]); n++;
		}
		const bool flatBlades = R_AAA_FlatSabers() && tr.bladeImage; U(p->p[4], flatBlades ? 1.0f : 0.0f); if (flatBlades) GL_BindToTMU(tr.bladeImage, 2);
		GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]); qglScissor(box[0] + x0, box[1] + y0, x1 - x0, y1 - y0);
		U(p->p[1], h.tint[0], h.tint[1], h.tint[2], static_cast<float>(h.look)); U(p->p[2], unit, h.fade, at, h.solid ? 1.0f : 0.0f);
		U(p->p[3], (backEnd.refdef.time % 100000) * 0.001f, h.own ? 1.0f : 0.0f, s_jitter[0], s_jitter[1]);
		for (int pass = 0; pass < 2; pass++)
		{
			GL_State(GLS_DEPTHTEST_DISABLE | (pass ? GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE : GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR));
			U(p->p[0], static_cast<float>(s_width), static_cast<float>(s_height), static_cast<float>(i), static_cast<float>(pass));
			Draw();
		}
	}
	GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]); qglScissor(box[0], box[1], box[2], box[3]);
	GL_State(GLS_DEPTHTEST_DISABLE); Tex(0, 0); Tex(1, 0);
}
/*
Lightning. Its pieces go into a list the vertex shader reads (s_texBoltSeg), one card for each. Drawn once a frame into a picture of
their own with "the brightest wins", and that is laid over what the camera and what floors mirror see.
*/
static bool DrawBolts()
{
	const int count = static_cast<int>(s_boltSeg.size());
	if (!count) return false;
	if (!s_texBolt)
	{
		s_texBolt = MakeTex(s_width, s_height, 1, GL_RGBA16F, GL_LINEAR);
		s_texBoltLight = MakeTex(s_width, s_height, BOLT_MIPS, GL_RGBA16F, GL_LINEAR);
		s_texBoltSeg = MakeTex(BOLT_ROW * 4, BOLT_ROWS, 1, GL_RGBA32F, GL_NEAREST);
	}
	static std::vector<float> flat;
	const int lines = (count + BOLT_ROW - 1) / BOLT_ROW;
	flat.assign(static_cast<size_t>(lines) * BOLT_ROW * 16, 0.0f);
	memcpy(flat.data(), s_boltSeg.data(), sizeof(boltSeg_t) * count);
	Tex(1, s_texBoltSeg);
	qglPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, BOLT_ROW * 4, lines, GL_RGBA, GL_FLOAT, flat.data());

	const vec4_t none = { 0.0f, 0.0f, 0.0f, 0.0f };
	Target(s_texBolt, 0, s_width, s_height, s_texBoltLight);
	qglClearBufferfv(GL_COLOR, 0, none); qglClearBufferfv(GL_COLOR, 1, none);
	GL_Cull(CT_TWO_SIDED);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
	qglBlendEquation(GL_MAX);
	const prog_t* p = Use(P_BOLT);
	const float* eye = backEnd.viewParms.ori.origin; const float* pm = backEnd.viewParms.projectionMatrix;
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	qglUniformMatrix4fv(Loc(p, "vp"), 1, GL_FALSE, s_curVP);
	U(p->p[0], eye[0], eye[1], eye[2], 2.0f / (fabsf(pm[5]) * s_height));
	U(p->p[1], static_cast<float>(s_height) / s_width, fabsf(pm[5]), 4.0f / s_height);
	GL_BindToTMU(tr.hdrDepthImage, 0);
	qglDrawArrays(GL_TRIANGLES, 0, count * 6);
	qglBlendEquation(GL_FUNC_ADD);
	GL_State(GLS_DEPTHTEST_DISABLE);

	p = Use(P_DOWN);
	Tex(0, s_texBoltLight);
	for (int i = 1; i < BOLT_MIPS; i++)
	{
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, i - 1);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, i - 1);
		Target(s_texBoltLight, i, s_width >> i, s_height >> i);
		U(p->p[0], 1.0f / Q_max(1, s_width >> (i - 1)), 1.0f / Q_max(1, s_height >> (i - 1)));
		Draw();
	}
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, BOLT_MIPS - 1);
	return true;
}
static void BoltsOver(const GLuint target)
{
	Target(target, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
	const prog_t* p = Use(P_BOLTOVER);
	U(p->p[0], 1.0f / s_width, 1.0f / s_height, Q_max(0.0f, V(V_SABER)) * (FilmOn() ? 0.45f : 1.0f), Com_Clamp(0.0f, 4.0f, V(V_BOLTGLOW)));	// (the GI mode's picture is brighter by itself)
	Tex(0, s_texBolt); Tex(1, s_texBoltLight);
	Draw();
	GL_State(GLS_DEPTHTEST_DISABLE);
}
static void DrawBlades(const GLuint target, const float focus)
{
	const int embers = V(V_HEAT) > 0.0f ? Q_min(s_scene.embers, 96) : 0;
	if (!s_blades && !embers)
		return;
	Target(target, 0, s_width, s_height);
	const float* eye = backEnd.viewParms.ori.origin;
	const int now = backEnd.refdef.time;
	const float px = 2.0f / (fabsf(backEnd.viewParms.projectionMatrix[5]) * s_height), dof = focus > 0.0f ? Com_Clamp(0.1f, 3.0f, V(V_DOF)) : 0.0f;
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);
	DrawSolid(focus, 0);
	const float bright = Q_max(0.0f, V(V_SABER)), halo = Q_max(0.0f, V(V_SABERGLOW));
	const prog_t* p = nullptr;
	int darks = 0;
	for (int i = 0; i < s_blades; i++) darks += s_blade[i].dark;
	for (int i = 0; i < s_blades * (darks && tr.bladeImage ? 2 : 1); i++)
	{	// the Darksaber: a flat black blade with a white edge. drawn a second time for the last picture step, only where it is black
		const blade_t& b = s_blade[i % s_blades];
		const bool mask = i >= s_blades;
		if (i == s_blades)
		{
			const vec4_t none = { 0.0f, 0.0f, 0.0f, 0.0f };
			Target(tr.bladeImage->texnum, 0, s_width, s_height);
			qglScissor(0, 0, s_width, s_height);
			qglClearBufferfv(GL_COLOR, 0, none);
			p = nullptr;
			s_darkDrawn = true;
		}
		if (!b.dark) continue;
		vec3_t pts[4]; int bx[4];
		VectorCopy(b.base, pts[0]); VectorMA(b.base, b.len, b.dir, pts[1]);
		VectorCopy(b.wasBase, pts[2]); VectorMA(b.wasBase, b.len, b.wasDir, pts[3]);
		if (!ScreenBox(pts, 4, 16.0f, bx)) continue;
		if (!p) { p = Use(P_DARK); if (!p) break; qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); U(p->p[0], eye[0], eye[1], eye[2], px); }
		GL_SetViewportAndScissor(0, 0, s_width, s_height);
		qglScissor(bx[0], bx[1], bx[2], bx[3]);
		U(p->p[1], b.base[0], b.base[1], b.base[2], b.radius * 0.70f);	// the blade in the picture, with its white edge
		U(p->p[2], b.dir[0], b.dir[1], b.dir[2], b.len);
		U(p->p[3], b.wasBase[0], b.wasBase[1], b.wasBase[2], b.swept ? 1.0f : 0.0f);
		U(p->p[4], b.wasDir[0], b.wasDir[1], b.wasDir[2]);
		U(p->p[5], b.edge[0], b.edge[1], b.edge[2], bright);
		U(p->p[6], (now % 100000) * 0.001f, b.nearHack ? 1.0f : 0.0f, halo * b.glow, mask ? 1.0f : 0.0f);
		Draw();
	}
	if (darks && tr.bladeImage) Target(target, 0, s_width, s_height);
	p = nullptr;
	for (const auto& k : s_clash)
	{
		const float f = k.power > 0.0f ? R_AAA_ClashPower(k, now) : 0.0f;
		int bx[4];
		if (f <= 0.01f || !ScreenBox(&k.at, 1, 70.0f, bx)) continue;
		if (!p) { p = Use(P_CLASH); if (!p) break; qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); }
		float c[4];
		for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * k.at[0] + s_curVP[4 + r] * k.at[1] + s_curVP[8 + r] * k.at[2] + s_curVP[12 + r];
		GL_SetViewportAndScissor(0, 0, s_width, s_height);
		qglScissor(bx[0], bx[1], bx[2], bx[3]);
		U(p->p[0], eye[0], eye[1], eye[2]);
		// once the blades part the ball shrinks and is gone in a few frames, it must not hang in the air
		const float left = expf(-Q_max(0, now - k.seen - 17) * 0.040f);
		U(p->p[1], k.at[0], k.at[1], k.at[2], (2.6f + 3.4f * Q_min(f, 1.4f)) * (0.35f + 0.65f * left));
		U(p->p[2], k.color[0], k.color[1], k.color[2], (0.45f + 0.75f * f) * left);
		U(p->p[3], c[0] / Q_max(c[3], 0.1f) * 0.5f + 0.5f, c[1] / Q_max(c[3], 0.1f) * 0.5f + 0.5f, static_cast<float>(s_width) / s_height, Q_min(f, 1.0f));
		Draw();
	}
	p = nullptr;
	for (int i = 0; i < embers; i++)
	{	// glowing ash on the hot wind: a box of it goes with the eye
		auto rnd = [&](const int k) { const float f = sinf(i * 12.9898f + k * 78.233f) * 43758.547f; return f - floorf(f); };
		const float t = now * 0.001f, S = 1100.0f, rise = 34.0f + 60.0f * rnd(3);
		vec3_t vel, at, pts[2]; int bx[4];
		VectorSet(vel, 26.0f + 34.0f * sinf(t * 0.7f + i), 22.0f * cosf(t * 0.9f + i * 1.7f), rise);
		const float drift[3] = { 26.0f * t + 34.0f / 0.7f * -cosf(t * 0.7f + i), 22.0f / 0.9f * sinf(t * 0.9f + i * 1.7f), rise * t };
		float edge = 1.0f;
		for (int a = 0; a < 3; a++)
		{
			float x = rnd(a) * S + drift[a] - eye[a];
			x -= floorf(x / S) * S; x -= 0.5f * S;
			at[a] = eye[a] + x; edge *= Com_Clamp(0.0f, 1.0f, (0.5f * S - fabsf(x)) / 120.0f);
		}
		if (at[0] < s_scene.emberMin[0] || at[1] < s_scene.emberMin[1] || at[2] < s_scene.emberMin[2] || at[0] > s_scene.emberMax[0] || at[1] > s_scene.emberMax[1] || at[2] > s_scene.emberMax[2]) continue;
		const float heat = edge * (0.10f + 0.26f * rnd(4)) * (0.65f + 0.35f * sinf(t * (3.0f + 5.0f * rnd(5)) + i));
		if (heat < 0.02f || Distance(at, eye) < 40.0f) continue;
		VectorCopy(at, pts[0]); VectorMA(at, -0.021f, vel, pts[1]);
		if (!ScreenBox(pts, 2, 2.0f, bx)) continue;
		if (!p) { p = Use(P_SPARK); if (!p) break; qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); U(p->p[0], eye[0], eye[1], eye[2], px); }
		GL_SetViewportAndScissor(0, 0, s_width, s_height);
		qglScissor(bx[0], bx[1], bx[2], bx[3]);
		U(p->p[1], pts[0][0], pts[0][1], pts[0][2], 0.16f + 0.22f * rnd(6));
		U(p->p[2], pts[1][0], pts[1][1], pts[1][2], heat);
		Draw();
	}
	GL_SetViewportAndScissor(0, 0, s_width, s_height);
	qglScissor(0, 0, s_width, s_height);	// the call above skips an unchanged viewport: the last blade's box would stay and cut the finished picture
	GL_State(GLS_DEPTHTEST_DISABLE);
}

// sky, far mountains and the air of an open world
static void DrawOpenAir(FBO_t* srcFbo, const bool clear)
{
	FBO_Bind(srcFbo);
	GL_SetViewportAndScissor(0, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA);
	qglColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	const prog_t* p = Use(P_OPEN);
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	const float* eye = backEnd.viewParms.ori.origin;
	vec4_t a[8] = {};
	R_OUT_Air(a, eye);
	if (clear) a[1][3] = 0.0f;
	qglUniform4fv(p->lp, 8, a[0]);
	U(p->p[0], eye[0], eye[1], eye[2], (backEnd.refdef.time % 3600000) * 0.001f);
	Tex(1, R_OUT_SkyPicture(0)); Tex(2, R_OUT_SkyPicture(1)); Tex(3, R_OUT_SkyPicture(2));
	GL_BindToTMU(tr.hdrDepthImage, 0);
	Draw();
	qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	qglColorMaski(2, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	GL_State(GLS_DEPTHTEST_DISABLE);
}

static void DrawDust(FBO_t* srcFbo)
{
	const float amount = Com_Clamp(0.0f, 2.0f, V(V_DUST)); if (amount <= 0.0f) return;
	static vec4_t b[128]; vec4_t head[2] = {}, whirl[8] = {}, air[8] = {};
	const float* eye = backEnd.viewParms.ori.origin;
	const int n = R_OUT_DustLook(head, whirl, b, b[96], 96, eye);
	if (!n && head[1][3] <= 0.0f && head[0][0] < 0.004f) return;
	R_OUT_Air(air, eye);
	FBO_Bind(srcFbo);
	GL_SetViewportAndScissor(0, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA);
	qglColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	const prog_t* p = Use(P_DUST);
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	if (p->ms >= 0) qglUniformMatrix4fv(p->ms, 2, GL_FALSE, backEnd.refdef.sunShadowMvp[0]);
	U(p->p[0], eye[0], eye[1], eye[2], (backEnd.refdef.time % 3600000) * 0.001f);
	U(p->p[1], air[0][0], air[0][1], air[0][2], head[0][0] * head[0][2]);
	U(p->p[2], air[1][0], air[1][1], air[1][2], head[0][1]);
	U(p->p[3], air[4][0] * 0.62f, air[4][1] * 0.62f, air[4][2] * 0.62f);
	U(p->p[4], static_cast<float>(n), head[1][3], static_cast<float>(backEndData->realFrameNumber % 64), amount);
	qglUniform4fv(p->lp, 8, whirl[0]);
	qglUniform4fv(p->lb, 128, b[0]);
	GL_BindToTMU(tr.hdrDepthImage, 0);
	GL_BindToTMU(tr.sunShadowArrayImage, 6);
	Draw();
	qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	qglColorMaski(2, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	GL_State(GLS_DEPTHTEST_DISABLE);
}

static void DrawRoomAir(FBO_t* srcFbo)
{
	static vec4_t b[48];
	const float* eye = backEnd.viewParms.ori.origin;
	const int n = R_OUT_Beams(b, 12, eye);
	if (!n) return;
	FBO_Bind(srcFbo);
	GL_SetViewportAndScissor(0, 0, s_width, s_height);
	GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA);
	qglColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	const prog_t* p = Use(P_ROOM);
	qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	U(p->p[0], eye[0], eye[1], eye[2], (backEnd.refdef.time % 3600000) * 0.001f);
	U(p->p[1], static_cast<float>(n), static_cast<float>(backEndData->realFrameNumber % 64), 0.0f, 0.0f);
	qglUniform4fv(p->lb, n * 4, b[0]);
	GL_BindToTMU(tr.hdrDepthImage, 0);
	Draw();
	qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	qglColorMaski(2, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	GL_State(GLS_DEPTHTEST_DISABLE);
}

#include "tr_film_scene.inl"
static bool R_FILM_Rays() { return s_rays.now; }
// how much brighter the map wants to be shown
static float MapStops() { return static_cast<float>((tr.world && tr.world->globalFog ? 0.4f : 0.0f) + s_scene.exposure + (s_scene.bolts && EyeOutside() ? s_scene.storm[1] * Flash(backEnd.refdef.time * 0.001) : 0.0f) + R_OUT_Exposure()); }
#include "tr_film_draw.inl"

bool RB_AAA_PostProcess(FBO_t* srcFbo, vec4i_t box)
{
	if (!s_active || !srcFbo || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL) || s_cubemapPass
		|| (backEnd.viewParms.flags & VPF_DEPTHSHADOW) || !s_texDown)
		return false;
	if (!LoadPrograms())
	{
		s_active = false;
		return false;
	}
	GL_Cull(CT_TWO_SIDED);
	GL_State(GLS_DEPTHTEST_DISABLE);
	const bool full = box[0] == 0 && box[1] == 0 && box[2] == s_width && box[3] == s_height;
	if (!full)
		s_history = 0;

	const float ix = 1.0f / s_width, iy = 1.0f / s_height;
	const int debug = static_cast<int>(V(V_DEBUG));
	bool film = full && FilmOn() && s_film.attached;
	if (film && !LoadPrograms(true)) { s_film.failed = true; film = false; }

	if (R_OUT() && full)
	{
		DrawOpenAir(srcFbo, debug == 3);
		if (debug != 3) { DrawDust(srcFbo); DrawRoomAir(srcFbo); }
	}
	R_FILM_Mark("air of the map");
	if (debug != 3 && full && !(film && !s_film.map && FilmLook()->haze[0] > 0.0f))
		DrawHaze(srcFbo);
	if (film) { if (!FilmShut(backEnd.refdef.time)) FilmScene(srcFbo); s_bladeDrawn = false; }

	R_FILM_Mark("smoothing and glow");
	// temporal anti-aliasing
	image_t* cur = s_taa[s_taaIndex], * hist = s_taa[s_taaIndex ^ 1];
	{
		Target(cur->texnum, 0, s_width, s_height, s_texDown);
		const prog_t* p = Use(P_TAA);
		matrix_t reproject;
		Matrix16Multiply(s_prevVP, s_curInvVP, reproject);
		qglUniformMatrix4fv(p->m0, 1, GL_FALSE, reproject);
		U(p->p[0], ix, iy, s_history > 0 && FilmTaa() ? 0.07f : 1.0f);
		GL_BindToTMU(srcFbo->colorImage[0], 0);
		GL_BindToTMU(hist, 1);
		GL_BindToTMU(tr.velocityImage, 2);
		GL_BindToTMU(tr.hdrDepthImage, 3);
		GL_BindToTMU(tr.ssrMaskImage, 4);
		Draw();
	}

	if (film && s_film.rec) FilmGather(cur);

	// blurred copies: the reflections of the next frame and this frame's bloom
	const prog_t* p;
	DrawBlades(s_texDown, 0.0f);
	const bool bolts = full && DrawBolts();
	if (bolts) BoltsOver(s_texDown);
	bool cel = false;
	for (int i = 0; i < s_blades; i++) cel |= s_blade[i].st->cel && !s_blade[i].dark;
	cel = cel && full && tr.bladeImage;
	if (cel && film)
	{	// (2026-12-31) the film camera takes no layer on top of its picture: there the blades of the animated series are light like the others
		Target(s_texDown, 0, s_width, s_height);
		DrawSolid(0.0f, 2);
		qglScissor(0, 0, s_width, s_height);
		GL_State(GLS_DEPTHTEST_DISABLE);
	}
	const bool swings = s_swings && full;
	if (swings && film) { Target(s_texDown, 0, s_width, s_height); DrawSwings(2); }
	const auto smaller = [&]()
		{
			p = Use(P_DOWN);
			Tex(0, s_texDown);
			for (int i = 1; i < MIPS; i++)
			{
				qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, i - 1);
				qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, i - 1);
				Target(s_texDown, i, s_width >> i, s_height >> i);
				U(p->p[0], 1.0f / Q_max(1, s_width >> (i - 1)), 1.0f / Q_max(1, s_height >> (i - 1)), 0.0f, i == 1 ? 1.0f : 0.0f);
				Draw();
			}
			qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
			qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, MIPS - 1);
		};
	smaller();

	p = Use(P_UP);
	Tex(1, s_texDown);
	for (int i = MIPS - 2; i >= 1; i--)	// level i of the picture = level i-1 of s_texUp
	{
		const bool first = i == MIPS - 2;
		Tex(0, first ? s_texDown : s_texUp);
		if (!first)
		{
			qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, i);
			qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, i);
		}
		Target(s_texUp, i - 1, (s_width / 2) >> (i - 1), (s_height / 2) >> (i - 1));
		U(p->p[0], 1.0f / Q_max(1, s_width >> (i + 1)), 1.0f / Q_max(1, s_height >> (i + 1)), first ? static_cast<float>(MIPS - 1) : 0.0f, static_cast<float>(i));
		U(p->p[1], 0.62f);
		Draw();
	}
	Tex(0, s_texUp);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
	qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, MIPS - 2);

	const bool flat = s_bladeDrawn && full && R_AAA_BladeLayer();
	s_bladeDrawn = false;
	if (flat && V(V_SSR) > 0.0f && V(V_SSRSTEPS) > 0.0f)
	{	// floors mirror the flat blades as well, the bloom above is made without them
		Target(s_texDown, 0, s_width, s_height);
		p = Use(P_BLADE);
		U(p->p[0], R_AAA_PaintedScale());
		GL_BindToTMU(tr.bladeImage, 0);
		GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
		Draw();
		GL_State(GLS_DEPTHTEST_DISABLE);
		smaller();
	}

	if ((cel || swings) && !film && V(V_SSR) > 0.0f && V(V_SSRSTEPS) > 0.0f)
	{	// the same for the blades of the animated series
		Target(s_texDown, 0, s_width, s_height);
		if (cel) DrawSolid(0.0f, 2);
		qglScissor(0, 0, s_width, s_height);
		GL_State(GLS_DEPTHTEST_DISABLE);
		DrawSwings(2);
		smaller();
	}

	R_FILM_Mark("motion blur");
	// motion blur and lens blur write between s_work and the source, the history stays clean
	image_t* shown = cur;
	const float ms = Com_Clamp(4.0f, 50.0f, static_cast<float>(backEnd.refdef.frameTime));
	const float shutter = film ? s_film.rec ? 0.0f : 0.35f : Com_Clamp(0.0f, 1.0f, V(V_MBLUR)) * 16.67f / ms;
	if (shutter > 0.0f && s_history > 0)
	{
		Target(s_texTile, 0, (s_width + 15) / 16, (s_height + 15) / 16);
		Use(P_TILE);
		GL_BindToTMU(tr.velocityImage, 0);
		GL_BindToTMU(tr.hdrDepthImage, 1);
		Draw();
		Target(s_work->texnum, 0, s_width, s_height);
		p = Use(P_BLUR);
		U(p->p[0], ix, iy, shutter, s_height * 0.035f);
		GL_BindToTMU(shown, 0);
		GL_BindToTMU(tr.velocityImage, 1);
		Tex(2, s_texTile);
		GL_BindToTMU(tr.hdrDepthImage, 3);
		Draw();
		shown = s_work;
	}
	static float focus = 0.0f; R_FILM_Mark("lens blur");
	if (film && !FilmTrueLens() && FilmLook()->fstop > 0.0f && (s_film.blurNear->value > 0.0f || s_film.blurFar->value > 0.0f))
	{
		const look_t* l = FilmLook(); const GLuint dst = shown == s_work ? srcFbo->colorImage[0]->texnum : s_work->texnum;
		const float mm = FilmFocal(backEnd.viewParms.fovX), k = mm * mm / l->fstop / MM_UNIT / 36.0f * s_width * 0.5f;	// radius in pixels for distances in units
		Target(dst, 0, s_width, s_height); p = Use(P_FDOF); U(p->p[0], ix, iy, backEnd.viewParms.projectionMatrix[14], backEnd.viewParms.projectionMatrix[10]); U(p->p[1], s_film.dist, k, s_height * 0.024f, l->oval); U(p->p[2], ix, iy, FilmSampleIndex()); U(p->p[3], Com_Clamp(0.0f, 4.0f, s_film.blurNear->value), Com_Clamp(0.0f, 4.0f, s_film.blurFar->value));
		GL_BindToTMU(shown, 0); GL_BindToTMU(tr.hdrDepthImage, 1); Tex(2, s_texDown); Draw();
		shown = shown == s_work ? srcFbo->colorImage[0] : s_work;
	}
	else if (V(V_DOF) > 0.0f && !film)
	{
		FBO_t* tmp = srcFbo;	// free from here on
		const GLuint dst = shown == s_work ? tmp->colorImage[0]->texnum : s_work->texnum;
		Target(dst, 0, s_width, s_height);
		p = Use(P_DOF);
		U(p->p[0], ix, iy, backEnd.viewParms.projectionMatrix[14], backEnd.viewParms.projectionMatrix[10]);
		const float want = V(V_DOFFOCUS) > 0.0f ? V(V_DOFFOCUS) : LensTarget();
		focus = want <= 0.0f || focus <= 0.0f || s_history < 2 ? want : focus + (want - focus) * 0.18f;	// pulls focus like a hand would
		U(p->p[1], focus, s_height * 0.014f * Com_Clamp(0.1f, 3.0f, V(V_DOF)), 1.6f);
		GL_BindToTMU(shown, 0);
		GL_BindToTMU(tr.hdrDepthImage, 1);
		Tex(2, s_texDown);
		Draw();
		shown = shown == s_work ? tmp->colorImage[0] : s_work;
	}

	s_darkDrawn = false;
	if (s_blades || bolts || (s_scene.embers && V(V_HEAT) > 0.0f))
	{	// after the lens and the blur of the scene: a blade has its own. the history stays clean
		if (shown == cur)
		{
			Target(s_work->texnum, 0, s_width, s_height);
			p = Use(P_COPY);
			U(p->p[0], 1.0f);
			GL_BindToTMU(cur, 0);
			Draw();
			shown = s_work;
		}
		DrawBlades(shown->texnum, V(V_DOF) > 0.0f ? focus : 0.0f);
		if (bolts) BoltsOver(shown->texnum);
		if (cel && film)
		{
			Target(shown->texnum, 0, s_width, s_height);
			DrawSolid(V(V_DOF) > 0.0f ? focus : 0.0f, 2);
			qglScissor(0, 0, s_width, s_height);
			GL_State(GLS_DEPTHTEST_DISABLE);
			cel = false;
		}
		else if (cel)
		{
			const vec4_t none = { 0.0f, 0.0f, 0.0f, 0.0f };
			Target(tr.bladeImage->texnum, 0, s_width, s_height);
			qglScissor(0, 0, s_width, s_height);
			if (!s_darkDrawn) qglClearBufferfv(GL_COLOR, 0, none);
			else
			{	// only its alpha counts, it holds the black of the Darksaber
				qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE); qglClearBufferfv(GL_COLOR, 0, none); qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			}
			cel = DrawSolid(V(V_DOF) > 0.0f ? focus : 0.0f, 1);
			qglScissor(0, 0, s_width, s_height);
			GL_State(GLS_DEPTHTEST_DISABLE);
		}
	}

	if (flat && !film) DrawFlatDarks(tr.bladeImage->texnum, false);
	if (film && s_flatDarks)
	{
		if (shown == cur) { Target(s_work->texnum, 0, s_width, s_height); p = Use(P_COPY); U(p->p[0], 1.0f); GL_BindToTMU(cur, 0); Draw(); shown = s_work; }
		DrawFlatDarks(shown->texnum, false);
		if (tr.bladeImage)
		{
			const vec4_t none = { 0.0f, 0.0f, 0.0f, 0.0f };
			Target(tr.bladeImage->texnum, 0, s_width, s_height); qglClearBufferfv(GL_COLOR, 0, none);
			DrawFlatDarks(tr.bladeImage->texnum, true); s_darkDrawn = true;
		}
	}

	if (swings && film)
	{
		if (shown == cur) { Target(s_work->texnum, 0, s_width, s_height); p = Use(P_COPY); U(p->p[0], 1.0f); GL_BindToTMU(cur, 0); Draw(); shown = s_work; }
		Target(shown->texnum, 0, s_width, s_height); DrawSwings(2);
	}

	if (flat && r_dynamicGlow->integer)
		RB_GlowChain(tr.bladeImage);

	// exposure from the finished picture, then the window
	vec4i_t whole = { 0, 0, s_width, s_height };
	const bool autoExp = r_autoExposure->integer || r_forceAutoExposure->integer;
	r_levelsSnap = s_history < 4;
	RB_UpdateLevels(srcFbo, whole, autoExp);
	FollowLitBody(r_levelsSnap);
	r_levelsSnap = false;
	ReadAdaptation(autoExp);

	GL_Cull(CT_TWO_SIDED);
	GL_State(GLS_DEPTHTEST_DISABLE);
	// no temporal smoothing: the finished picture goes through SMAA on its way to the window, as in rend2
	if (film)
	{
		FilmGrade(shown->texnum, box, autoExp);
		DrawHolos(box);
		Tex(0, 0); Tex(1, 0); GLSL_BindProgram(&tr.textureColorShader[0]); s_taaIndex ^= 1; s_history++;
		return true;
	}
	image_t* const smaa = full && !V(V_TAA) && r_smaa->integer && debug != 1 && tr.smaaEdgeFbo && tr.smaaBlendFbo ? (shown == srcFbo->colorImage[0] ? s_work : srcFbo->colorImage[0]) : nullptr;
	if (smaa)
		Target(smaa->texnum, 0, s_width, s_height);
	else
	{
		FBO_Bind(nullptr);
		GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]);
	}
	p = Use(debug == 1 ? P_MOTION : P_FINAL);
	U(p->p[0], powf(2.0f, V(V_EXPOSURE) + MapStops()), Com_Clamp(0.0f, 1.0f, V(V_BLOOM)), Com_Clamp(0.5f, 2.0f, V(V_CONTRAST)), Com_Clamp(0.0f, 2.0f, V(V_SATURATION)));	// maps with fog everywhere: as bright as rend2 shows them (measured on vjun1)
	U(p->p[1], Com_Clamp(0.0f, 1.0f, V(V_VIGNETTE)), Q_max(0.0f, V(V_GRAIN)), (backEnd.refdef.time % 100000) * 0.001f, static_cast<float>(s_width) / s_height);
	U(p->p[2], 0.105f, AdaptMin(), AdaptMax(), autoExp ? 1.0f : 0.0f);
	const float sand = R_OUT_Day() && full && debug != 1 ? Com_Clamp(0.0f, 4.0f, V(V_HEAT)) : 0.0f;
	U(p->p[3], static_cast<float>(debug), R_AAA_Film() && !R_OUT() ? 1.0f : 0.0f, sand);
	U(p->p[6], 0.0f);
	if (R_OUT() && full && debug != 1)
	{
		vec4_t air[8] = {}; const float* eye = backEnd.viewParms.ori.origin; R_OUT_Air(air, eye);
		float c[4]; for (int r = 0; r < 4; r++) c[r] = s_curVP[r] * (eye[0] + air[0][0] * 50000.0f) + s_curVP[4 + r] * (eye[1] + air[0][1] * 50000.0f) + s_curVP[8 + r] * (eye[2] + air[0][2] * 50000.0f) + s_curVP[12 + r];
		if (c[3] > 0.0f)
		{
			const float x = c[0] / c[3] * 0.5f + 0.5f, y = c[1] / c[3] * 0.5f + 0.5f, off = Q_max(fabsf(x - 0.5f), fabsf(y - 0.5f));
			U(p->p[6], x, y, 0.012f, Com_Clamp(0.0f, 2.0f, V(V_GLARE)) * Com_Clamp(0.0f, 1.0f, (0.75f - off) / 0.25f) * (air[5][2] > 0.5f ? 0.0f : 1.0f));
			U(p->p[7], air[1][0], air[1][1], air[1][2]);
		}
		if (sand > 0.0f) qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
		U(p->p[5], eye[0], eye[1], eye[2], 0.0f);
		GL_BindToTMU(tr.hdrDepthImage, 3);
	}
	const float heat = s_heat.n && full ? Com_Clamp(0.0f, 4.0f, V(V_HEAT)) : 0.0f;
	U(p->p[4], ix, iy, static_cast<float>(s_heat.n), heat);
	const bool sky = s_scene.sky[3] > 0.0f && full;
	if ((heat > 0.0f || sky) && debug != 1)
	{
		vec4_t hz[8] = {};
		const float fl = s_scene.bolts ? s_scene.storm[0] * Flash(backEnd.refdef.time * 0.001) : 0.0f;
		for (int i = 0; i < 3; i++) hz[0][1 + i] = s_scene.sky[i] * (1.0f + fl * s_scene.storm[2 + i]);
		for (int i = 0; i < 8; i++) hz[i][0] = s_heat.z[i];
		qglUniform4fv(p->lp, 8, s_heat.box[0]);
		qglUniform4fv(p->lc, 8, hz[0]);
		qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
		const float* eye = backEnd.viewParms.ori.origin;
		U(p->p[5], eye[0], eye[1], eye[2], sky);
		GL_BindToTMU(tr.hdrDepthImage, 3);
	}
	if (flat && debug != 1)
	{
		const float* tone = tr.refdef.toneMinAvgMaxLinear;
		U(p->p[8], powf(2.0f, r_cameraExposure->value + tr.overbright), tone[0], tone[1], tone[2]);
		U(p->p[9], tr.refdef.autoExposureMinMax[0], tr.refdef.autoExposureMinMax[1], !r_dynamicGlow->integer ? 0.0f : r_dynamicGlowSoft->integer ? 2.0f : 1.0f, r_dynamicGlowIntensity->value);
		U(p->p[10], s_jitter[0] * ix, s_jitter[1] * iy, 0.0f);
		GL_BindToTMU(tr.bladeImage, 4);
		GL_BindToTMU(tr.glowImageScaled[0], 5);
	}
	else
	{
		U(p->p[8], 0.0f);
		U(p->p[10], 0.0f, 0.0f, s_darkDrawn && debug != 1 ? 1.0f : 0.0f, cel && debug != 1 ? 1.0f : 0.0f);
		if ((s_darkDrawn || cel) && debug != 1) GL_BindToTMU(tr.bladeImage, 4);
	}
	GL_BindToTMU(debug == 1 ? tr.velocityImage : shown, 0);
	Tex(1, s_texUp);
	GL_BindToTMU(autoExp ? tr.calcLevelsImage : tr.fixedLevelsImage, 2);
	Draw();
	if (s_holos && full && debug != 1)
	{
		const int all[4] = { 0, 0, s_width, s_height };
		DrawHolos(smaa ? all : box);
	}
	if (swings && debug != 1)
	{
		const int all[4] = { 0, 0, s_width, s_height };
		DrawSwings(1, smaa ? all : box);
	}

	if (smaa)
	{
		const vec4_t none = { 0.0f, 0.0f, 0.0f, 0.0f };
		glState.currentProgram = 0;
		FBO_Bind(tr.smaaEdgeFbo);
		GL_SetViewportAndScissor(0, 0, tr.smaaEdgeFbo->width, tr.smaaEdgeFbo->height);
		qglClearBufferfv(GL_COLOR, 0, none);
		GLSL_BindProgram(&tr.smaaEdgeShader);
		GL_BindToTMU(smaa, 0);
		qglDrawArrays(GL_TRIANGLES, 0, 3);
		FBO_Bind(tr.smaaBlendFbo);
		GL_SetViewportAndScissor(0, 0, tr.smaaBlendFbo->width, tr.smaaBlendFbo->height);
		qglClearBufferfv(GL_COLOR, 0, none);
		GLSL_BindProgram(&tr.smaaBlendShader);
		GLSL_SetUniformVec4(&tr.smaaBlendShader, UNIFORM_VIEWINFO, none);
		GL_BindToTMU(tr.smaaEdgeImage, 0);
		GL_BindToTMU(tr.smaaAreaImage, 1);
		GL_BindToTMU(tr.smaaSearchImage, 2);
		qglDrawArrays(GL_TRIANGLES, 0, 3);
		FBO_Bind(nullptr);
		GL_SetViewportAndScissor(box[0], box[1], box[2], box[3]);
		GLSL_BindProgram(&tr.smaaResolveShader);
		GL_BindToTMU(smaa, 0);
		GL_BindToTMU(tr.smaaBlendImage, 1);
		GL_BindToTMU(tr.velocityImage, 2);
		GLSL_SetUniformVec4(&tr.smaaResolveShader, UNIFORM_COLOR, colorWhite);
		qglDrawArrays(GL_TRIANGLES, 0, 3);
	}

	Tex(0, 0);
	Tex(1, 0);
	GLSL_BindProgram(&tr.textureColorShader[0]);	// leave a program the state cache knows
	s_taaIndex ^= 1;
	s_history = full ? s_history + 1 : 0;
	return true;
}