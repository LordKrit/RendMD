/*
===========================================================================
tr_bigworld.cpp: maps of many square kilometres in the classic renderer.

The classic renderer hands every triangle to the driver anew each frame. That is fine for a duel map, not for a world of
twenty million corners. Here the triangle soups of a large map (SF_STATIC) are kept on the graphics card in buffers of
some 40 MB and drawn from there, all surfaces of one shader in one call. What the card cannot do alone (a surface with
a blaster's or saber's light on it, a shader with waves, moving textures, lightmaps or fog, debug views) still takes the
old way through tess, from the copy kept in memory.

A map may say how far a surface is seen, and which finer or simpler shape takes its turn (the mark 52301 in lightmapOrigin,
see rendmd/docs/OPEN_WORLDS.md). Maps without the mark are simply drawn whole.
===========================================================================
*/
#include "../server/exe_headers.h"
#include "tr_local.h"
#include "tr_bigworld.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstddef>

extern bool g_bRenderGlowingObjects;
extern const int lightmapsVertex[MAXLIGHTMAPS]; extern const byte stylesDefault[MAXLIGHTMAPS];
void R_BindAnimatedImage(const textureBundle_t* bundle);

struct corner_t { float xyz[3], st[2]; signed char normal[4]; };	// 24 bytes and a colour of 4, 80 in the file
using color_t = uint32_t;
struct chunk_t
{
	std::vector<corner_t> verts; std::vector<color_t> color[3];	// day, sunset, night
	std::vector<uint16_t> narrow; std::vector<uint32_t> wide;	// one of the two, by the largest surface
	GLuint vbo, ibo, cbo; bool isWide;
};
static std::vector<chunk_t> s_chunks;
static std::vector<srfStatic_t> s_surfs;
static bool s_big, s_onCard; static int s_times, s_time, s_timeOnCard;	// 3 when the map tells sun, sky and lamps apart
static std::vector<msurface_t*> s_sky;
static size_t s_corners;
static shader_t* s_skyShader[3];
static cvar_t* r_bigWorld, * r_bigWorldRange, * rmd_time;
constexpr size_t CHUNK_VERTS = 1500000;

// ---------------------------------------------------------------- the driver
using mdebv_t = void (APIENTRY*)(GLenum, const GLsizei*, GLenum, const GLvoid* const*, GLsizei, const GLint*);
static struct
{
	PFNGLGENBUFFERSARBPROC Gen; PFNGLDELETEBUFFERSARBPROC Delete; PFNGLBINDBUFFERARBPROC Bind; PFNGLBUFFERDATAARBPROC Data; mdebv_t Draw;
} s_gl;
static bool FindDriver()
{
	s_gl.Gen = reinterpret_cast<PFNGLGENBUFFERSARBPROC>(ri.GL_GetProcAddress("glGenBuffersARB"));
	s_gl.Delete = reinterpret_cast<PFNGLDELETEBUFFERSARBPROC>(ri.GL_GetProcAddress("glDeleteBuffersARB"));
	s_gl.Bind = reinterpret_cast<PFNGLBINDBUFFERARBPROC>(ri.GL_GetProcAddress("glBindBufferARB"));
	s_gl.Data = reinterpret_cast<PFNGLBUFFERDATAARBPROC>(ri.GL_GetProcAddress("glBufferDataARB"));
	s_gl.Draw = reinterpret_cast<mdebv_t>(ri.GL_GetProcAddress("glMultiDrawElementsBaseVertex"));
	return s_gl.Gen && s_gl.Delete && s_gl.Bind && s_gl.Data && s_gl.Draw;
}

// ---------------------------------------------------------------- rooms: in which building is the camera
struct room_t { float mid[3], ax[3][3], light[3], sky; };
struct inside_t { uint32_t n[3], off; };
static std::vector<room_t> s_rooms; static std::vector<int> s_roomHouse; static std::vector<inside_t> s_inside; static std::vector<byte> s_insideBits;
static int s_eyeHouse, s_eyeFrame = -1;

static void LoadRooms(const char* map)
{
	void* buf = nullptr;
	const int len = ri.FS_ReadFile(va("rendmd/%s/rooms.bin", map), &buf);
	if (!buf) return;
	const auto b = static_cast<const byte*>(buf);
	int n = 0; if (len > 8) memcpy(&n, b + 4, 4);
	const size_t head = 12 + static_cast<size_t>(Q_max(n, 0)) * 84; uint32_t bits = 0;
	if (n > 0 && n < 100000 && static_cast<size_t>(len) >= head) memcpy(&bits, b + head - 4, 4);
	if (bits && static_cast<size_t>(len) >= head + bits)
	{
		static_assert(sizeof(room_t) == 64, "sixteen floats in the file");
		s_rooms.resize(n); s_roomHouse.resize(n); s_inside.resize(n);
		for (int i = 0; i < n; i++) memcpy(&s_rooms[i], b + 8 + i * 64, sizeof(room_t));
		memcpy(s_roomHouse.data(), b + 8 + n * 64, n * 4); memcpy(s_inside.data(), b + 8 + n * 68, n * 16);
		s_insideBits.assign(b + head, b + head + bits);
	}
	ri.FS_FreeFile(buf);
}

static int RoomOf(const vec3_t p)
{
	for (size_t i = 0; i < s_rooms.size(); i++)
	{
		const room_t& r = s_rooms[i]; const inside_t& b = s_inside[i]; if (!b.n[0]) continue;
		vec3_t d; VectorSubtract(p, r.mid, d); size_t c[3]; bool in = true;
		for (int j = 0; j < 3 && in; j++)
		{
			const float u = DotProduct(d, r.ax[j]) * 0.5f + 0.5f;
			if (u < 0.0f || u >= 1.0f) in = false; else c[j] = std::min<size_t>(static_cast<size_t>(u * b.n[j]), b.n[j] - 1);
		}
		if (!in) continue;
		const size_t k = c[0] + b.n[0] * (c[1] + static_cast<size_t>(b.n[1]) * c[2]);
		if (b.off + k / 8 < s_insideBits.size() && s_insideBits[b.off + k / 8] >> (k & 7) & 1) return static_cast<int>(i);
	}
	return -1;
}
static int HouseOf(const vec3_t p) { const int i = RoomOf(p); return i < 0 ? 0 : s_roomHouse[i]; }

// ---------------------------------------------------------------- loading
void R_BigWorld_Free()
{
	for (chunk_t& c : s_chunks) if (s_gl.Delete) { if (c.vbo) s_gl.Delete(1, &c.vbo); if (c.ibo) s_gl.Delete(1, &c.ibo); if (c.cbo) s_gl.Delete(1, &c.cbo); }
	std::vector<chunk_t>().swap(s_chunks); std::vector<srfStatic_t>().swap(s_surfs);
	s_sky.clear(); s_rooms.clear(); s_roomHouse.clear(); s_inside.clear(); s_insideBits.clear();
	s_big = s_onCard = false; s_corners = 0; s_eyeFrame = -1; s_eyeHouse = 0;
	s_times = 1; s_time = s_timeOnCard = 0; memset(s_skyShader, 0, sizeof(s_skyShader));
}

static bool Marked(const dsurface_t* ds) { return ds->lightmapOrigin[2] == 52301.0f; }

void R_BigWorld_Begin(const char* map, const void* surfaces, const int count, const size_t corners)
{
	const auto ds = static_cast<const dsurface_t*>(surfaces);
	R_BigWorld_Free();
	r_bigWorld = ri.Cvar_Get("r_bigWorld", "1", CVAR_ARCHIVE);
	r_bigWorldRange = ri.Cvar_Get("r_bigWorldRange", "1", CVAR_ARCHIVE);
	rmd_time = ri.Cvar_Get("rmd_time", "0", CVAR_ARCHIVE);	// 0 day, 1 sunset, 2 night, the same as in RendMD
	int soups = 0, marked = 0;
	for (int i = 0; i < count; i++) if (ds[i].surfaceType == MST_TRIANGLE_SOUP) { soups++; marked += Marked(ds + i); }
	s_big = marked || (r_bigWorld->integer && corners > 1000000);
	s_surfs.reserve(soups);	// the map's surfaces point into it
	if (marked) { LoadRooms(map); s_times = 3; }
}

bool R_BigWorld_On() { return s_big; }

// a shader that the card can draw alone from corner colours and one texture
static bool Simple(const shader_t* sh)
{
	if (sh->numDeforms || sh->multitextureEnv || sh->sky || sh->grassCutPlant || !sh->numUnfoggedPasses || !sh->stages) return false;
	for (int i = 0; i < sh->numUnfoggedPasses; i++)
	{
		const shaderStage_t& s = sh->stages[i]; if (!s.active) break;
		if (s.bundle[1].image || s.bundle[0].isLightmap || s.bundle[0].numTexMods || s.bundle[0].tcGen != TCGEN_TEXTURE || (s.ss && s.ss->surfaceSpriteType)) return false;
		if (s.rgbGen != CGEN_VERTEX && s.rgbGen != CGEN_EXACT_VERTEX && s.rgbGen != CGEN_IDENTITY && s.rgbGen != CGEN_IDENTITY_LIGHTING) return false;
		if (s.alphaGen != AGEN_IDENTITY && s.alphaGen != AGEN_SKIP && s.alphaGen != AGEN_VERTEX) return false;
	}
	return true;
}

// The finished colour in slot 0 is the day. The parts it was made of are there as well (see OPEN_WORLDS.md), so evening and
// night are put together here: the low sun or the moon, what is left of the sky, and the lamps.
struct light_t { float sun[3], sky[3], lamp[3], dir[3]; };
static const light_t s_light[3] = {
	{ { 0.80f, 0.72f, 0.60f }, { 0.26f, 0.31f, 0.38f }, { 0.35f, 0.35f, 0.35f }, { -0.684f, -0.319f, 0.656f } },
	{ { 0.98f, 0.47f, 0.25f }, { 0.30f, 0.215f, 0.27f }, { 0.75f, 0.52f, 0.31f }, { -0.895f, -0.417f, 0.156f } },
	{ { 0.055f, 0.095f, 0.19f }, { 0.024f, 0.042f, 0.095f }, { 1.0f, 0.68f, 0.38f }, { -0.415f, -0.718f, 0.559f } } };

static float Linear(const byte b) { static float t[256]; if (!t[255]) for (int i = 0; i < 256; i++) t[i] = powf(i / 255.0f, 2.2f); return t[b]; }
static byte Shown(const float l) { static byte t[4097]; if (!t[4096]) for (int i = 0; i <= 4096; i++) t[i] = static_cast<byte>(255.0f * powf(i / 4096.0f, 1.0f / 2.2f)); return t[static_cast<int>(Com_Clamp(0.0f, 1.0f, l) * 4096.0f)]; }
static void TimeLight(const mapVert_t& v, const int time, const bool room, byte* out)
{
	if (room) { memcpy(out, v.color[0], 3); return; }	// lamps burn there at any time
	const light_t& d = s_light[0], & l = s_light[time];
	uint32_t e; memcpy(&e, v.color[1], 4); const float k = ldexpf(1.0f, static_cast<int>(e >> 27) - 24), sky = v.color[2][0] / 255.0f;
	const float sun = Q_max(0.0f, (Linear(v.color[0][0]) / 0.62f - sky * d.sky[0] - (e & 511) * k * d.lamp[0]) / d.sun[0]);	// that of the day: how much of it gets here
	const float was = DotProduct(v.normal, d.dir), is = Q_max(0.0f, DotProduct(v.normal, l.dir));
	const float seen = was > 0.12f ? Q_min(1.0f, sun / was) : sky;
	const int hf = v.color[2][2] | v.color[2][3] << 8;	// lamps of the streets at night
	const float street = hf ? ldexpf(1.0f + (hf & 1023) / 1024.0f, (hf >> 10) - 15) : 0.0f;
	for (int j = 0; j < 3; j++)
		out[j] = Shown((l.sun[j] * is * seen + l.sky[j] * sky + ((e >> (9 * j)) & 511) * k * 0.35f + street * l.lamp[j] * 0.16f) * 0.62f);
}

bool R_BigWorld_Surface(const void* surface, const void* corners, const int* indexes, msurface_t* out)
{
	const auto ds = static_cast<const dsurface_t*>(surface); const auto verts = static_cast<const mapVert_t*>(corners);
	const bool marked = Marked(ds), large = ds->numVerts >= SHADER_MAX_VERTEXES || ds->numIndexes >= SHADER_MAX_INDEXES;
	if (!large && !marked && (!s_big || !Simple(out->shader))) return false;
	if (s_surfs.size() == s_surfs.capacity()) return false;
	const bool wide = ds->numVerts > 65535;
	if (s_chunks.empty() || s_chunks.back().isWide != wide || s_chunks.back().verts.size() + ds->numVerts > CHUNK_VERTS)
	{
		if (!s_chunks.empty()) { chunk_t& c = s_chunks.back(); c.verts.shrink_to_fit(); for (auto& q : c.color) q.shrink_to_fit(); c.narrow.shrink_to_fit(); c.wide.shrink_to_fit(); }
		s_chunks.emplace_back(); s_chunks.back().isWide = wide; s_chunks.back().vbo = s_chunks.back().ibo = s_chunks.back().cbo = 0;
		if (s_big) { s_chunks.back().verts.reserve(CHUNK_VERTS); for (int i = 0; i < s_times; i++) s_chunks.back().color[i].reserve(CHUNK_VERTS); }
	}
	chunk_t& c = s_chunks.back();
	srfStatic_t s{};
	s.surfaceType = SF_STATIC; s.chunk = static_cast<int>(s_chunks.size()) - 1;
	s.firstVert = static_cast<int>(c.verts.size()); s.numVerts = ds->numVerts;
	s.firstIndex = static_cast<int>(wide ? c.wide.size() : c.narrow.size()); s.numIndexes = ds->numIndexes;
	if (marked) { s.range = ds->lightmapOrigin[0]; s.cls = static_cast<int>(ds->lightmapOrigin[1]); memcpy(s.box, ds->lightmapVecs, sizeof(s.box)); s.hide = static_cast<int>(ds->lightmapVecs[2][2]); }

	// the same steps as R_ColorShiftLightingBytes and rgbGen vertex
	// marked maps are lit in linear light, which this renderer multiplies as it is: shade and rooms would be too dark, so they are lifted
	byte lift[256]; const float power = !marked ? 1.0f : s.cls == 1 || s.cls == 3 ? 0.5f : 0.68f, times = !marked ? 1.0f : s.cls == 1 || s.cls == 3 ? 1.08f : 1.22f;
	for (int i = 0; i < 256; i++) lift[i] = static_cast<byte>(Q_min(255.0f, 255.0f * times * powf(i / 255.0f, power)));
	const float shift = powf(2.0f, Q_max(0.0f, r_mapOverBrightBits->value - tr.overbright));
	const float full = Com_Clamp(0.0f, 1.0f, r_fullbright->value);
	ClearBounds(s.bounds[0], s.bounds[1]);
	for (int i = 0; i < ds->numVerts; i++)
	{
		const mapVert_t& v = verts[ds->firstVert + i]; corner_t k;
		VectorCopy(v.xyz, k.xyz); k.st[0] = v.st[0]; k.st[1] = v.st[1]; AddPointToBounds(k.xyz, s.bounds[0], s.bounds[1]);
		for (int j = 0; j < 3; j++) k.normal[j] = static_cast<signed char>(Com_Clamp(-127.0f, 127.0f, v.normal[j] * 127.0f));
		k.normal[3] = 0;
		c.verts.push_back(k);
		for (int t = 0; t < s_times; t++)
		{
			float rgb[3], most = 255.0f; byte lit[3], out[4] = { 0, 0, 0, v.color[0][3] };
			if (marked && t) TimeLight(v, t, s.cls == 1 || s.cls == 3, lit); else memcpy(lit, v.color[0], 3);
			for (int j = 0; j < 3; j++) { rgb[j] = lift[lit[j]] * shift; most = Q_max(most, rgb[j]); }
			for (int j = 0; j < 3; j++) { const float l = rgb[j] * 255.0f / most; out[j] = static_cast<byte>(l + (255.0f - l) * full); }
			color_t q; memcpy(&q, out, 4); c.color[t].push_back(q);
		}
	}
	const int* in = indexes + ds->firstIndex;
	for (int i = 0; i < ds->numIndexes; i++)
	{
		if (in[i] < 0 || in[i] >= ds->numVerts) Com_Error(ERR_DROP, "Bad index in triangle surface");
		if (wide) c.wide.push_back(in[i]); else c.narrow.push_back(static_cast<uint16_t>(in[i]));
	}
	s_corners += ds->numVerts; s_surfs.push_back(s);
	out->data = reinterpret_cast<surfaceType_t*>(&s_surfs.back());
	return true;
}

void R_BigWorld_Upload(const world_t& w, const bool cullGiven)
{
	const float* lo = w.bmodels[0].bounds[0], * hi = w.bmodels[0].bounds[1];
	if (s_big) for (int i = 0; i < w.bmodels[0].numSurfaces; i++) if (w.bmodels[0].firstSurface[i].shader->sky) s_sky.push_back(w.bmodels[0].firstSurface + i);
	if (s_times == 3 && !s_sky.empty())
	{	// <name of the sky>_sunset and _night, if the map has them
		static const char* const name[3] = { "", "_sunset", "_night" };
		for (int i = 1; i < 3; i++)
		{
			shader_t* q = R_FindShader(va("%s%s", s_sky[0]->shader->name, name[i]), lightmapsVertex, stylesDefault, qtrue);
			if (q && !q->defaultShader && q->sky) s_skyShader[i] = q;
		}
	}
	if (s_surfs.empty()) return;
	size_t bytes = 0; s_onCard = r_bigWorld->integer && FindDriver();
	if (s_onCard)
	{
		while (qglGetError() != GL_NO_ERROR) {}
		for (chunk_t& c : s_chunks)
		{
			const size_t v = c.verts.size() * sizeof(corner_t), n = c.isWide ? c.wide.size() * 4 : c.narrow.size() * 2;
			s_gl.Gen(1, &c.vbo); s_gl.Bind(GL_ARRAY_BUFFER_ARB, c.vbo); s_gl.Data(GL_ARRAY_BUFFER_ARB, v, c.verts.data(), GL_STATIC_DRAW_ARB);
			s_gl.Gen(1, &c.ibo); s_gl.Bind(GL_ELEMENT_ARRAY_BUFFER_ARB, c.ibo);
			s_gl.Data(GL_ELEMENT_ARRAY_BUFFER_ARB, n, c.isWide ? static_cast<const void*>(c.wide.data()) : c.narrow.data(), GL_STATIC_DRAW_ARB);
			const size_t q = c.verts.size() * sizeof(color_t);
			s_gl.Gen(1, &c.cbo); s_gl.Bind(GL_ARRAY_BUFFER_ARB, c.cbo); s_gl.Data(GL_ARRAY_BUFFER_ARB, q, c.color[0].data(), GL_STATIC_DRAW_ARB);
			bytes += v + n + q;
		}
		s_gl.Bind(GL_ARRAY_BUFFER_ARB, 0); s_gl.Bind(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
		if (qglGetError() != GL_NO_ERROR) { s_onCard = false; ri.Printf(PRINT_WARNING, "WARNING: no room on the graphics card for this map, it is drawn the slow way\n"); }
	}
	if (s_big && !cullGiven) tr.distanceCull = tr.distanceCullMap = Distance(lo, hi);	// seen from one end to the other, unless the map says otherwise
	ri.Printf(PRINT_ALL, "Large map: %d surfaces, %.1f million corners, %d MB on the graphics card\n", static_cast<int>(s_surfs.size()), s_corners * 1e-6, static_cast<int>(bytes >> 20));
}

// ---------------------------------------------------------------- what is seen
int R_BigWorld_Time() { return s_time = s_times == 3 ? Com_Clampi(0, 2, rmd_time->integer) : 0; }

void R_BigWorld_EntityLight(const vec3_t at, trRefEntity_t* ent)
{	// one light for all of a map of this size will not do: rooms have their own, and nights are dark
	if (s_times != 3) return;
	const int room = RoomOf(at);
	if (room >= 0)
	{
		const room_t& r = s_rooms[room];
		for (int j = 0; j < 3; j++)
		{
			const float l = 255.0f * Com_Clamp(0.14f, 0.85f, 1.1f * powf(Q_max(0.0f, r.light[j]) * 0.5f, 0.45f)) * tr.identityLight;
			ent->ambientLight[j] = l * 0.62f; ent->directedLight[j] = l * 0.55f;
		}
		VectorSet(ent->lightDir, 0.25f, 0.2f, 0.95f);
		return;
	}
	static const float a[3][3] = { { 105, 108, 112 }, { 84, 66, 70 }, { 26, 32, 48 } }, d[3][3] = { { 165, 152, 130 }, { 165, 100, 66 }, { 26, 36, 56 } };
	for (int j = 0; j < 3; j++) { ent->ambientLight[j] = a[s_time][j] * tr.identityLight; ent->directedLight[j] = d[s_time][j] * tr.identityLight; }
	VectorCopy(s_light[s_time].dir, ent->lightDir);
}

void R_BigWorld_Sky()
{	// the sky stands for something endlessly far away: its faces are not dropped with the squares of the map they lie in
	for (msurface_t* s : s_sky) if (s->viewCount != tr.viewCount && *s->data != SF_SKIP)
	{
		s->viewCount = tr.viewCount;
		R_AddDrawSurf(s->data, s_skyShader[s_time] ? s_skyShader[s_time] : s->shader, s->fogIndex, 0);
	}
}

static float BoxWay(const float* b)
{
	const float x = Q_max(0.0f, fabsf(tr.refdef.vieworg[0] - b[0]) - b[2]), y = Q_max(0.0f, fabsf(tr.refdef.vieworg[1] - b[1]) - b[2]);
	return x * x + y * y;
}

bool R_BigWorld_Far(const srfStatic_t* s)
{
	const float k = Com_Clamp(0.25f, 4.0f, r_bigWorldRange->value);
	if (s->hide > 0)
	{	// the outer walls of the building we are in
		if (s_eyeFrame != tr.frameCount) { s_eyeFrame = tr.frameCount; s_eyeHouse = HouseOf(tr.refdef.vieworg); }
		if (s_eyeHouse == s->hide) return true;
	}
	if (s->box[0][3] > 0.0f && BoxWay(s->box[0]) < s->box[0][3] * s->box[0][3] * k * k) return true;	// the finer shape is shown
	if (s->box[1][3] > 0.0f && BoxWay(s->box[1]) >= s->box[1][3] * s->box[1][3] * k * k) return true;	// the simpler one is
	if (s->range <= 0.0f) return false;
	float d = 0.0f;
	for (int i = 0; i < 3; i++)
	{
		const float e = Q_max(0.0f, Q_max(s->bounds[0][i] - tr.refdef.vieworg[i], tr.refdef.vieworg[i] - s->bounds[1][i]));
		d += e * e;
	}
	return d > s->range * k * s->range * k;
}

int R_BigWorld_Dlights(srfStatic_t* s, int bits)
{
	for (int i = 0; i < tr.refdef.num_dlights; i++) if (bits & 1 << i)
	{
		const dlight_t& l = tr.refdef.dlights[i];
		const float* o = tr.currentEntityNum == REFENTITYNUM_WORLD ? l.origin : l.transformed;
		for (int j = 0; j < 3; j++) if (o[j] - l.radius > s->bounds[1][j] || o[j] + l.radius < s->bounds[0][j]) { bits &= ~(1 << i); break; }
	}
	s->dlightBits = bits;
	return bits;
}

void R_BigWorld_Triangle(const srfStatic_t* s, const int first, const float* v[3])
{
	const chunk_t& c = s_chunks[s->chunk];
	for (int j = 0; j < 3; j++) v[j] = c.verts[s->firstVert + (c.isWide ? c.wide[s->firstIndex + first + j] : c.narrow[s->firstIndex + first + j])].xyz;
}

// ---------------------------------------------------------------- drawing
static std::vector<const srfStatic_t*> s_queue;	// of the shader being drawn, belongs to the back end

static void ToTess(const corner_t& c, const color_t& color, const int at)
{
	VectorCopy(c.xyz, tess.xyz[at]);
	for (int j = 0; j < 3; j++) { tess.normal[at][j] = c.normal[j] / 127.0f; }
	memcpy(tess.vertexColors[at], &color, 4);
	tess.texCoords[at][0][0] = c.st[0]; tess.texCoords[at][0][1] = c.st[1];
}

void RB_SurfaceStatic(const srfStatic_t* s)
{
	constexpr int notAlone = RF_DISINTEGRATE1 | RF_DISINTEGRATE2 | RF_ALPHA_FADE | RF_RGB_TINT | RF_FORCE_ENT_ALPHA | RF_DISTORTION;
	if (s_onCard && !s->dlightBits && !(tess.fogNum && tess.shader->fogPass && r_drawfog->integer) && !(backEnd.currentEntity && backEnd.currentEntity->e.renderfx & notAlone)
		&& !tess.fading && !r_showtris->integer && !r_shownormals->integer && !r_lightmap->integer && tess.shader != tr.shadowShader && Simple(tess.shader))
	{
		s_queue.push_back(s);
		return;
	}
	const chunk_t& c = s_chunks[s->chunk];
	const corner_t* v = &c.verts[s->firstVert]; const color_t* q = &c.color[RB_SMP(bigTime, s_time)][s->firstVert];
	const auto index = [&](const int i) { return static_cast<int>(c.isWide ? c.wide[s->firstIndex + i] : c.narrow[s->firstIndex + i]); };
	if (s->numVerts < SHADER_MAX_VERTEXES && s->numIndexes < SHADER_MAX_INDEXES)
	{
		RB_CHECKOVERFLOW(s->numVerts, s->numIndexes);
		tess.dlightBits |= s->dlightBits;
		for (int i = 0; i < s->numIndexes; i++) tess.indexes[tess.numIndexes + i] = tess.numVertexes + index(i);
		for (int i = 0; i < s->numVerts; i++) { ToTess(v[i], q[i], tess.numVertexes + i); tess.vertexDlightBits[tess.numVertexes + i] = s->dlightBits; }
		tess.numIndexes += s->numIndexes; tess.numVertexes += s->numVerts;
		return;
	}
	for (int i = 0; i + 2 < s->numIndexes; i += 3)
	{	// larger than one batch: triangle by triangle
		RB_CHECKOVERFLOW(3, 3);
		tess.dlightBits |= s->dlightBits;
		for (int j = 0; j < 3; j++) { const int e = index(i + j); ToTess(v[e], q[e], tess.numVertexes + j); tess.vertexDlightBits[tess.numVertexes + j] = s->dlightBits; tess.indexes[tess.numIndexes + j] = tess.numVertexes + j; }
		tess.numIndexes += 3; tess.numVertexes += 3;
	}
}

void RB_BigWorld_Flush()
{	// called where a batch of one shader ends
	if (s_queue.empty()) return;
	const shader_t* sh = tess.shader;
	if (RB_SMP(skyboxportal, skyboxportal) && backEnd.refdef.rdflags & RDF_SKYBOXPORTAL && !RB_SMP(drawskyboxportal, drawskyboxportal)) { s_queue.clear(); return; }

	std::stable_sort(s_queue.begin(), s_queue.end(), [](const srfStatic_t* a, const srfStatic_t* b) { return a->chunk < b->chunk; });
	static std::vector<GLsizei> count; static std::vector<const GLvoid*> start; static std::vector<GLint> base;
	count.clear(); start.clear(); base.clear();
	for (const srfStatic_t* s : s_queue)
	{
		count.push_back(s->numIndexes); base.push_back(s->firstVert);
		start.push_back(reinterpret_cast<const GLvoid*>(static_cast<size_t>(s->firstIndex) * (s_chunks[s->chunk].isWide ? 4 : 2)));
		backEnd.pc.c_vertexes += s->numVerts; backEnd.pc.c_indexes += s->numIndexes; backEnd.pc.c_totalIndexes += s->numIndexes * sh->numUnfoggedPasses;
	}
	backEnd.pc.c_shaders++;
	const int time = RB_SMP(bigTime, s_time);
	if (time != s_timeOnCard)
	{	// evening falls: other colours on the same corners
		for (const chunk_t& c : s_chunks) { s_gl.Bind(GL_ARRAY_BUFFER_ARB, c.cbo); s_gl.Data(GL_ARRAY_BUFFER_ARB, c.color[time].size() * sizeof(color_t), c.color[time].data(), GL_STATIC_DRAW_ARB); }
		s_timeOnCard = time;
	}

	GL_Cull(sh->cullType);
	if (sh->polygonOffset) { qglEnable(GL_POLYGON_OFFSET_FILL); qglPolygonOffset(r_offsetFactor->value, r_offsetUnits->value); }
	GL_SelectTexture(0);
	qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
	for (int i = 0; i < sh->numUnfoggedPasses; i++)
	{
		const shaderStage_t& st = sh->stages[i]; if (!st.active) break;
		if (g_bRenderGlowingObjects && !st.glow) continue;
		const bool lit = st.rgbGen == CGEN_VERTEX || st.rgbGen == CGEN_EXACT_VERTEX;
		if (lit) qglEnableClientState(GL_COLOR_ARRAY);
		else { qglDisableClientState(GL_COLOR_ARRAY); const float l = st.rgbGen == CGEN_IDENTITY_LIGHTING ? tr.identityLight : 1.0f; qglColor4f(l, l, l, 1.0f); }
		R_BindAnimatedImage(&st.bundle[0]);
		GL_State(st.stateBits);
		for (size_t a = 0; a < s_queue.size();)
		{
			const int k = s_queue[a]->chunk; size_t b = a; while (b < s_queue.size() && s_queue[b]->chunk == k) b++;
			const chunk_t& c = s_chunks[k];
			s_gl.Bind(GL_ARRAY_BUFFER_ARB, c.vbo); s_gl.Bind(GL_ELEMENT_ARRAY_BUFFER_ARB, c.ibo);
			qglVertexPointer(3, GL_FLOAT, sizeof(corner_t), reinterpret_cast<const GLvoid*>(offsetof(corner_t, xyz)));
			qglTexCoordPointer(2, GL_FLOAT, sizeof(corner_t), reinterpret_cast<const GLvoid*>(offsetof(corner_t, st)));
			if (lit) { s_gl.Bind(GL_ARRAY_BUFFER_ARB, c.cbo); qglColorPointer(4, GL_UNSIGNED_BYTE, 0, nullptr); }
			s_gl.Draw(GL_TRIANGLES, &count[a], c.isWide ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, &start[a], static_cast<GLsizei>(b - a), &base[a]);
			a = b;
		}
	}
	// as the rest of the renderer expects it: no buffers, and pointers that do not reach into them
	s_gl.Bind(GL_ARRAY_BUFFER_ARB, 0); s_gl.Bind(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
	qglVertexPointer(3, GL_FLOAT, 16, tess.xyz);
	qglTexCoordPointer(2, GL_FLOAT, 0, tess.svars.texcoords[0]);
	qglEnableClientState(GL_COLOR_ARRAY); qglColorPointer(4, GL_UNSIGNED_BYTE, 0, tess.svars.colors);
	if (sh->polygonOffset) qglDisable(GL_POLYGON_OFFSET_FILL);
	s_queue.clear();
}
