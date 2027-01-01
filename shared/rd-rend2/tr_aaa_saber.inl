/*
========================================================================
RendMD9 sabers. The game adds a lit blade as flat pictures (a halo sprite, a line for the core, the same again for its trail).
This path reads where the blades are from those, leaves the pictures out, and draws every blade as a solid, tapered rod
worked out per pixel: it keeps its shape from every side and end on, blurs along the arc it was swung through, and lights
the room along its whole length. Included by tr_aaa.cpp.
========================================================================
*/
struct bladeStyle_t
{
	const char* path;		// part of the game's core shader name for this film
	const char* sizes;		// the menu's sliders: cg_SFXSabers{Core,Glow}Size<this>
	float gameCore;			// what the game multiplies its core with for this film
	float radius, taper, tip;	// thickness, thickness left at the tip, length of the point (in radii)
	float soft, fringe;		// width of the edge (part of the radius), where the colour starts (part of the radius)
	float g1, i1, g2, i2;	// halo: tight reach and strength, wide reach and strength
	float flicker, noise, light;
	int zinney;				// swing strokes from Zinney's saber pack: 1 TCW, 2 TCW with rough edges, 3 Shadow Lord
	bool cel;				// (2026-12-31) an animated series: a needle point and a tight halo laid over the finished picture, as the game's flat
							// blades look. tip = part of the length, g1 i1 g2 i2 = how dense the halo is at the edge of the blade, in units
};
static const bladeStyle_t s_styles[] = {
	//  path                    sizes     game   radius taper tip   soft  fringe  g1    i1    g2    i2    flick  noise light
	{ "/sabers/",               "",       1.0f,  1.00f, 1.00f, 4.0f, 0.10f, 0.80f, 1.10f, 1.50f, 5.0f, 0.34f, 0.015f, 0.0f, 1.00f },	// 0 BetterSabers: also JKA
	{ "sabers_ep1",             "EP1",    1.4f,  1.00f, 0.94f, 2.0f, 0.16f, 0.74f, 1.15f, 1.35f, 4.4f, 0.30f, 0.020f, 0.0f, 1.00f },	// 1 The Phantom Menace: even, crisp, tight halo
	{ "sabers_ep2",             "EP2",    1.3f,  0.92f, 0.92f, 2.2f, 0.30f, 0.62f, 1.60f, 1.25f, 5.6f, 0.36f, 0.025f, 0.0f, 1.05f },	// 2 Attack of the Clones: softer, wider halo
	{ "sabers_ep3",             "EP3",    0.85f, 1.06f, 0.88f, 6.5f, 0.12f, 0.78f, 1.20f, 1.70f, 5.0f, 0.42f, 0.015f, 0.0f, 1.10f },	// 3 Revenge of the Sith: thick, long point, strong colour
	{ "SFX_Sabers/saber_blade", "SFX",    1.15f, 0.72f, 0.55f, 1.6f, 0.40f, 0.52f, 1.70f, 0.85f, 6.5f, 0.24f, 0.110f, 0.0f, 0.70f },	// 4 A New Hope: thin towards the tip, pale, shimmering
	{ "sabers_ot",              "OT",     0.5f,  0.84f, 0.72f, 1.8f, 0.30f, 0.60f, 1.50f, 1.15f, 5.6f, 0.30f, 0.060f, 0.0f, 0.85f },	// 5 The Empire Strikes Back
	{ "sabers_rotj",            "ROTJ",   0.7f,  0.80f, 0.70f, 2.2f, 0.18f, 0.70f, 1.15f, 1.35f, 4.4f, 0.28f, 0.030f, 0.0f, 0.90f },	// 6 Return of the Jedi: slim and clean
	{ "sabers_tfa",             "TFA",    1.0f,  1.12f, 1.00f, 1.3f, 0.24f, 0.70f, 1.90f, 1.30f, 9.0f, 0.46f, 0.020f, 0.0f, 1.45f },	// 7 The Force Awakens: thick round rod that really lights the set
	{ "-",                      "TFA",    1.0f,  0.90f, 1.00f, 1.3f, 0.34f, 0.60f, 2.20f, 1.05f, 8.0f, 0.36f, 0.015f, 0.0f, 1.25f },	// 8 The Last Jedi: slimmer, softer
	{ "-",                      "TFA",    1.0f,  1.00f, 0.97f, 3.2f, 0.16f, 0.76f, 1.50f, 1.50f, 7.5f, 0.42f, 0.015f, 0.0f, 1.35f },	// 9 The Rise of Skywalker: crisp again, a short point
	{ "-",                      "",       1.0f,  1.00f, 1.00f, 4.0f, 0.10f, 0.80f, 1.10f, 1.50f, 5.0f, 0.34f, 0.015f, 0.0f, 1.00f },	// 10 BetterSabers
	{ "sabers_tcw",             "CW",     0.85f, 0.66f, 0.95f, .085f, 0.10f, 0.95f, 0.42f, 4.10f, 1.00f, 1.55f, 0.000f, 0.0f, 2.40f, 1, true },	// 11 The Clone Wars
	{ "sabers_maul",            "Maul",   0.85f, 0.64f, 0.90f, .070f, 0.10f, 0.95f, 0.42f, 4.20f, 1.05f, 1.75f, 0.040f, 0.34f, 2.40f, 3, true },	// 12 Maul: Shadow Lord, its edge trembles
	{ "-",                      "CW",     0.85f, 0.66f, 0.95f, .085f, 0.10f, 0.95f, 0.42f, 4.10f, 1.00f, 1.55f, 0.020f, 0.55f, 2.40f, 2, true },	// 13 The Clone Wars with rough edges
	{ "sabers_rebels",          "Rebels", 0.85f, 0.51f, 0.58f, .055f, 0.10f, 0.95f, 0.43f, 2.40f, 1.13f, 4.60f, 0.010f, 0.0f, 2.40f, 0, true },	// 14 Rebels: slim, running to a point
};
static const int NUM_STYLES = static_cast<int>(sizeof(s_styles) / sizeof(s_styles[0]));
static const bladeStyle_t s_kylo = { "unstable", "USB", 1.0f, 1.02f, 0.92f, 2.6f, 0.34f, 0.55f, 1.90f, 1.45f, 8.0f, 0.46f, 0.10f, 1.0f, 1.35f };

struct blade_t
{
	vec3_t base, dir; float len;
	vec3_t wasBase, wasDir; bool swept;	// where it was when the shutter opened
	int stroke;				// one of Zinney's strokes behind it (1 lord 2 tcw 3 rough), 0 = none
	vec3_t color; bool dark, nearHack;
	vec3_t edge;			// the way a flat blade's edge points
	const bladeStyle_t* st; float radius, glow, power;
	float dim;				// less than 1: in the hand of a hologram
	int track; const shader_t* sh;
};
static const int BLADE_PAST = 80;	// places a blade remembers: 70 ms of trail even at 1000 fps
struct bladeTrack_t
{
	int seen; const shader_t* sh; vec3_t color; float radius; vec3_t edge;
	bool trail; int trailTime, trailShown; float trailOn; byte trailRgb[3];	// the game last asked for a trail then, in this colour
	int n; struct { int time; vec3_t base, dir; float len; } h[BLADE_PAST];
	bool lit;				// was one of LIT_BLADES in the last picture
	int order;				// its place in the game's list
};
struct clash_t { vec3_t at, color; float power; int start, seen; };

// (2027-01-01) was 8 for everything: with more blades lit in a mission the last ones the game sends got neither a solid blade nor a swing
// (Grievous and two of his guards are eight, the player's own is the first: his enemy went without until he switched it off)
static const int MAX_BLADES_RMD = 32, MAX_TRACKS = 64;
static const int LIT_BLADES = 8;		// so many light the room along their whole length (cameraBlock bladeA, bladeB), the nearest ones. The others have a round light
static blade_t		s_blade[MAX_BLADES_RMD];
static int			s_blades;
static bladeTrack_t	s_track[MAX_TRACKS];
static clash_t		s_clash[4];
extern int			r_numpolys;

// SerenityJediEngine names its blade pictures differently from Movie Duels (gfx/effects/Ep3Sabers/saber_core, not
// .../sabers_ep3/..._line), so no blade was found with cg_SFXSabers 2 and up. The row in s_styles, 0 = not one of these.
static int SjeStyle(const char* n)
{
	static const struct { const char* path; int style; } names[] = {
		{ "effects/Ep1Sabers/", 1 },{ "effects/Ep2Sabers/", 2 },{ "effects/Ep3Sabers/", 3 },{ "effects/sabers/saber_blade", 4 },
		{ "effects/sabers/saber_end", 4 },{ "effects/OTsabers/", 5 },{ "effects/TFASabers/", 7 } };
	for (const auto& k : names) if (Q_stristr(n, k.path)) return k.style;
	return 0;
}
static bool CoreShader(const shader_t* sh)
{
	const char* n = sh->name;
	if (Q_stristr(n, "solidcore") || Q_stristr(n, "saber_end") || Q_stristr(n, "Trail") || Q_stristr(n, "Blur")) return false;
	if (Q_stristr(n, "saber_blade_rgb")) return false;	// SJE MP: a second layer over the same blade
	if (Q_stristr(n, "effects/sabers/black_blade") || (SjeStyle(n) && (Q_stristr(n, "saber_core") || Q_stristr(n, "saberCore") || Q_stristr(n, "saber_blade") || Q_stristr(n, "/blade")))) return true;
	return (Q_stristr(n, "effects/sabers") && (Q_stristr(n, "_line") || Q_stristr(n, "Core"))) || Q_stristr(n, "SFX_Sabers/saber_blade") || Q_stristr(n, "TFASabers/blade");
}
static bool SaberPicture(const shader_t* sh)
{
	const char* n = sh->name;
	return CoreShader(sh) || SjeStyle(n) || Q_stristr(n, "solidcore") || Q_stristr(n, "SFX_Sabers/") || Q_stristr(n, "effects/sabers_ot/ot_") || (Q_stristr(n, "effects/sabers") && (Q_stristr(n, "_glow") || Q_stristr(n, "Blur") || Q_stristr(n, "Trail")));
}

// the styles of the animated series. flat: with the game's pictures the JKA style counts as well (packs turn it into The Clone Wars). Row of s_styles, 0 = none
static int DrawnStyle(const char* n, const bool flat)
{
	if (Q_stristr(n, "unstable")) return 0;
	return Q_stristr(n, "sabers_tcw") || (flat && Q_stristr(n, "effects/sabers/")) ? 11 : Q_stristr(n, "sabers_maul") ? 12 : Q_stristr(n, "sabers_rebels") ? 14 : 0;
}

bool R_AAA_SaberPicture(const shader_t* sh) { return SaberPicture(sh) || Q_stristr(sh->name, "saber"); }

// the streaks the game paints behind a blade. They stay, but for those of the film styles, see FilmTrails (their corners are gone then)
bool R_AAA_HidePoly(const srfPoly_t* poly, const shader_t* sh)
{
	if (poly->numVerts < 3 || R_AAA_HideGore(sh)) return true;
	// the black fan of a Darksaber is drawn here for every kind of blade, the game's own picture of it lags behind
	if (s_active && !(tr.refdef.rdflags & RDF_NOWORLDMODEL) && Q_stristr(sh->name, "saber") && Q_stristr(COM_SkipPath(const_cast<char*>(sh->name)), "black") && (Q_stristr(sh->name, "Blur") || Q_stristr(sh->name, "trail"))) return true;
	// (2026-12-31) the drawn styles: a few quads, one for each frame of the game, with kinks and steps where they meet. The swing is ours, see Swing
	if (s_active && !(tr.refdef.rdflags & RDF_NOWORLDMODEL) && V(V_SABERBLUR) > 0.0f && !Q_stricmp(COM_SkipPath(const_cast<char*>(sh->name)), "saberBlur") && DrawnStyle(sh->name, V(V_SABER3D) <= 0.0f)) return true;
	return V(V_SABERTRAIL) <= 0.0f && s_active && V(V_SABER3D) > 0.0f && !(tr.refdef.rdflags & RDF_NOWORLDMODEL) && (Q_stristr(sh->name, "SFX_Sabers/saber_trail") || Q_stristr(sh->name, "effects/sabers/saber_trail") || Q_stristr(sh->name, "TFASabers/trail") || (Q_stristr(sh->name, "effects/sabers") && Q_stristr(sh->name, "Blur")));
}

static void Hue(const char* name, const byte* rgba, vec3_t out, bool* dark)
{
	static const struct { const char* key; vec3_t c; } hue[] = {
		{ "red",{ 1.0f, 0.012f, 0.010f } },{ "orange",{ 1.0f, 0.20f, 0.010f } },{ "yellow",{ 1.0f, 0.60f, 0.04f } },{ "green",{ 0.030f, 1.0f, 0.045f } },
		{ "blue",{ 0.020f, 0.22f, 1.0f } },{ "purple",{ 0.42f, 0.030f, 1.0f } } };
	*dark = false;
	const char* file = COM_SkipPath(const_cast<char*>(name));
	if (Q_stristr(file, "black")) { *dark = true; VectorSet(out, 0.75f, 0.85f, 1.0f); return; }
	for (const auto& h : hue) if (Q_stristr(file, h.key)) { VectorCopy(h.c, out); return; }
	const float top = Q_max(1.0f, static_cast<float>(Q_max(rgba[0], Q_max(rgba[1], rgba[2]))));
	for (int i = 0; i < 3; i++) out[i] = powf(rgba[i] / top, 2.4f);
}

// the colours of the series' halo, from the game's own pictures of it (gfx/effects/sabers/*_glow2) and screenshots of the flat blades
static void CelHue(vec3_t c)
{
	if (c[2] > 0.9f && c[0] > 0.3f && c[0] < 0.6f && c[1] < 0.1f) VectorSet(c, 0.55f, 0.10f, 1.0f);	// purple is pink there
	else if (c[0] > 0.9f && c[1] < 0.05f && c[2] < 0.05f) VectorSet(c, 1.0f, 0.010f, 0.05f);
	else if (c[2] > 0.9f && c[0] < 0.05f && c[1] < 0.3f) VectorSet(c, 0.020f, 0.21f, 1.0f);
	else if (c[0] > 0.9f && c[1] > 0.5f && c[1] < 0.7f && c[2] < 0.1f) VectorSet(c, 1.0f, 0.76f, 0.02f);
}

static void SegmentGap(const blade_t& a, const blade_t& b, float* gap, vec3_t at)
{
	vec3_t r; VectorSubtract(a.base, b.base, r);
	const float ab = DotProduct(a.dir, b.dir), c = DotProduct(a.dir, r), f = DotProduct(b.dir, r), den = 1.0f - ab * ab;
	float s = den > 1e-4f ? Com_Clamp(0.0f, a.len, (ab * f - c) / den) : 0.0f, t = Com_Clamp(0.0f, b.len, ab * s + f);
	s = Com_Clamp(0.0f, a.len, ab * t - c);
	vec3_t p, q; VectorMA(a.base, s, a.dir, p); VectorMA(b.base, t, b.dir, q);
	*gap = Distance(p, q);
	VectorAdd(p, q, at); VectorScale(at, 0.5f, at);
}

// The film styles of the game have no real trail: they put a flat white fan (SFX_Sabers/saber_trail, gfx/effects/sabers/saber_trail)
// between this frame's blade and the last one, 5 ms at 180 fps, to go with the second blade drawn there. Behind a solid blade that
// is a white splinter or nothing. So where the game asks for one, the way the blade really took is painted: in the colour the game
// gave its fan, gone after 70 ms, however fast the game runs. Only the turning of the blade counts: running, falling and riding move the hilt as well.
static const float TRAIL_MS = 70.0f, TRAIL_SLOW = 150.0f, TRAIL_FAST = 310.0f;	// a tip that turns around the hilt slower than this many units a second leaves none, a faster one all of it

static bool FilmTrail(const shader_t* sh) { return Q_stristr(sh->name, "saber_trail") != nullptr; }

static void PaintTrail(const blade_t& b, const bladeTrack_t& k, const int now, const float strength)
{
	// how far back the way can be followed
	vec3_t tip[BLADE_PAST];
	for (int j = 0; j < k.n; j++) VectorMA(k.h[j].base, k.h[j].len, k.h[j].dir, tip[j]);
	int last = 0;
	while (last + 1 < k.n && now - k.h[last].time < TRAIL_MS)
	{
		const int dt = k.h[last].time - k.h[last + 1].time;
		// a pause, a jump to another place
		if (dt <= 0 || dt > 120 || Distance(tip[last], tip[last + 1]) > 8.0f * dt + 8.0f || DotProduct(k.h[last].dir, k.h[last + 1].dir) < -0.2f) break;
		last++;
	}
	if (last < 1) return;

	float fast[BLADE_PAST] = {};
	for (int j = 0; j <= last; j++)
	{	// over 12 ms: the times are whole milliseconds, the steps between frames are not
		int m = j;
		while (m < last && k.h[j].time - k.h[m].time < 12) m++;
		if (m == j) { fast[j] = j > 0 ? fast[j - 1] : 0.0f; continue; }
		vec3_t way, hilt;
		VectorSubtract(tip[j], tip[m], way);
		VectorSubtract(k.h[j].base, k.h[m].base, hilt);
		const float speed = 1000.0f * Distance(way, hilt) / (k.h[j].time - k.h[m].time);
		const float f = Com_Clamp(0.0f, 1.0f, (speed - TRAIL_SLOW) / (TRAIL_FAST - TRAIL_SLOW));
		fast[j] = f * f * (3.0f - 2.0f * f);
	}

	// the lines the streak is made of, newest first. The way between two frames is an arc
	struct { vec3_t base, dir; float len, keep, age; } line[BLADE_PAST] = {};
	int lines = 0; bool end = false;
	for (int j = 0; j < last && !end; j++)
	{
		const auto& p = k.h[j]; const auto& q = k.h[j + 1];
		const int steps = static_cast<int>(Com_Clamp(1.0f, 8.0f, ceilf(acosf(Com_Clamp(-1.0f, 1.0f, DotProduct(p.dir, q.dir))) / 0.12f)));
		for (int s = j ? 1 : 0; s <= steps && !end; s++)
		{
			float f = static_cast<float>(s) / steps, age = now - p.time + (p.time - q.time) * f;
			if (age >= TRAIL_MS) { f = Com_Clamp(0.0f, 1.0f, (TRAIL_MS - (now - p.time)) / (p.time - q.time)); age = TRAIL_MS; end = true; }
			auto& to = line[lines++];
			for (int a = 0; a < 3; a++) { to.base[a] = p.base[a] + (q.base[a] - p.base[a]) * f; to.dir[a] = p.dir[a] + (q.dir[a] - p.dir[a]) * f; }
			VectorNormalize(to.dir);
			to.len = Q_max(0.0f, p.len + (q.len - p.len) * f - 1.5f);
			to.age = age;
			to.keep = (fast[j] + (fast[j + 1] - fast[j]) * f) * strength;
			if (lines == BLADE_PAST) end = true;
		}
	}
	if (lines < 2) return;
	// a strike starts within a few milliseconds: the streak fades out towards the place where it began, no hard edge there
	int oldest = lines - 1;
	while (oldest > 0 && line[oldest - 1].keep < 0.02f) oldest--;
	const float life = Q_max(1.0f, line[oldest].age);
	for (int i = 0; i < lines; i++) line[i].keep *= Q_max(0.0f, 1.0f - line[i].age / life);

	// painted colours to linear light, the fading as well
	vec3_t col;
	const bool none = Q_max(k.trailRgb[0], Q_max(k.trailRgb[1], k.trailRgb[2])) < 8;	// a colour the game gives as 0..1
	for (int a = 0; a < 3; a++) col[a] = none ? b.color[a] : powf(k.trailRgb[a] / 255.0f, 2.2f);

	static const float at[4] = { 0.0f, 0.12f, 0.88f, 1.0f }, full[4] = { 0.0f, 0.75f, 1.0f, 0.0f };	// soft at the hilt and the tip
	const auto corner = [&](const int i, const int r, polyVert_t* v)
		{
			VectorMA(line[i].base, line[i].len * at[r], line[i].dir, v->xyz);
			const float power = 0.55f * powf(Com_Clamp(0.0f, 1.0f, line[i].keep * full[r]), 1.2f);	// brighter than this it turns white next to the blade
			for (int a = 0; a < 3; a++) v->modulate[a] = static_cast<byte>(Com_Clamp(0.0f, 255.0f, col[a] * power * 255.0f + 0.5f));
			v->modulate[3] = 255;
		};
	for (int i = 0; i + 1 < lines; i++)
	{
		if (line[i].keep < 0.02f && line[i + 1].keep < 0.02f) continue;
		for (int r = 0; r < 3; r++)
		{
			polyVert_t v[4] = {};
			corner(i, r, &v[0]); corner(i, r + 1, &v[1]); corner(i + 1, r + 1, &v[2]); corner(i + 1, r, &v[3]);
			RE_AddPolyToScene(tr.saberTrailShader->index, 4, v);
		}
	}
}

static void FilmTrails(trRefdef_t* rd)
{
	if (V(V_SABERTRAIL) <= 0.0f || !tr.saberTrailShader) return;
	const int now = rd->time, polys = rd->numPolys, before = r_numpolys;
	for (int i = 0; i < polys; i++)
	{	// two triangles each: hilt, tip, old hilt - old hilt, old tip, tip (CTrail::Draw)
		srfPoly_t& p = rd->polys[i];
		if (p.numVerts != 3 || !FilmTrail(R_GetShaderByHandle(p.hShader))) continue;
		vec3_t along; VectorSubtract(p.verts[1].xyz, p.verts[0].xyz, along);
		if (VectorNormalize(along) < 0.5f) continue;
		int mine = -1; float bestD = 6.0f;
		for (int a = 0; a < s_blades; a++)
		{
			const float d = Distance(p.verts[0].xyz, s_blade[a].base);
			if (d < bestD && DotProduct(along, s_blade[a].dir) > 0.9f) { bestD = d; mine = a; }
		}
		if (mine < 0) continue;	// not one of ours: as the game has it
		bladeTrack_t& k = s_track[s_blade[mine].track];
		k.trail = true; k.trailTime = now;
		for (int a = 0; a < 3; a++) k.trailRgb[a] = p.verts[0].modulate[a];
		if (i + 1 < polys)
		{
			srfPoly_t& q = rd->polys[i + 1];
			if (q.numVerts == 3 && q.hShader == p.hShader && Distance(q.verts[2].xyz, p.verts[1].xyz) < 0.1f) q.numVerts = 0;
		}
		p.numVerts = 0;
	}
	for (int a = 0; a < s_blades; a++)
	{	// the game asks frame by frame, in MP only when the tip moved more than 2 units since the last one: what is painted fades out, it does not blink
		const blade_t& b = s_blade[a];
		bladeTrack_t& k = s_track[b.track];
		if (!k.trail) continue;
		const int since = now - k.trailTime, dt = now - k.trailShown;
		const bool wanted = since >= 0 && since <= static_cast<int>(TRAIL_MS);
		k.trailOn = dt < 0 || dt > 200 ? (wanted ? 1.0f : 0.0f) : Com_Clamp(0.0f, 1.0f, k.trailOn + (wanted ? dt : -dt) / 20.0f);
		k.trailShown = now;
		if (k.trailOn <= 0.0f) { k.trail = false; continue; }
		// the black blade leaves light, as it does in its own shader
		PaintTrail(b, k, now, k.trailOn * (b.dark ? 0.5f : 1.0f));
	}
	rd->numPolys += r_numpolys - before;
}

static float R_AAA_ClashPower(const clash_t& k, int now);
static dlight_t* NewLight(trRefdef_t* rd)
{
	if (rd->num_dlights >= MAX_DLIGHTS || r_numdlights >= MAX_DLIGHTS) return nullptr;
	r_numdlights++;
	dlight_t* d = &rd->dlights[rd->num_dlights++];
	memset(d, 0, sizeof(*d));
	return d;
}

// where the camera was: a blade that is carried along with the view (running, riding, turning around) stands still in the picture
static struct { int time; vec3_t org; vec3_t axis[3]; } s_eye[BLADE_PAST];
static int s_eyes;
static void RememberEye(const trRefdef_t* rd)
{
	if (s_eyes && rd->time < s_eye[0].time) s_eyes = 0;
	if (s_eyes && rd->time == s_eye[0].time) s_eyes--;
	else for (int j = BLADE_PAST - 1; j > 0; j--) s_eye[j] = s_eye[j - 1];
	s_eye[0].time = rd->time; VectorCopy(rd->vieworg, s_eye[0].org);
	for (int a = 0; a < 3; a++) VectorCopy(rd->viewaxis[a], s_eye[0].axis[a]);
	if (s_eyes < BLADE_PAST) s_eyes++;
}
// the older place of a blade as today's camera would have seen it then. false: not known
static bool WithEye(const float when, const vec3_t base, const vec3_t dir, vec3_t outBase, vec3_t outDir)
{
	for (int j = 1; j < s_eyes; j++)
	{
		const auto& p = s_eye[j - 1]; const auto& q = s_eye[j];
		if (p.time - q.time > 120 || Distance(p.org, q.org) > 60.0f || DotProduct(p.axis[0], q.axis[0]) < 0.7f) return false;	// a pause, a cut
		if (q.time > when && j + 1 < s_eyes) continue;
		const float f = Com_Clamp(0.0f, 1.0f, (p.time - when) / Q_max(1, p.time - q.time));
		vec3_t org, ax[3], d;
		for (int a = 0; a < 3; a++)
		{
			org[a] = p.org[a] + (q.org[a] - p.org[a]) * f;
			for (int c = 0; c < 3; c++) ax[a][c] = p.axis[a][c] + (q.axis[a][c] - p.axis[a][c]) * f;
			VectorNormalize(ax[a]);
		}
		VectorSubtract(base, org, d);
		VectorCopy(s_eye[0].org, outBase); VectorClear(outDir);
		for (int a = 0; a < 3; a++)
		{
			VectorMA(outBase, DotProduct(d, ax[a]), s_eye[0].axis[a], outBase);
			VectorMA(outDir, DotProduct(dir, ax[a]), s_eye[0].axis[a], outDir);
		}
		VectorNormalize(outDir);
		return true;
	}
	return false;
}

// How a hilt is turned. The game gives a blade a place and a direction, nothing says which way a flat one faces. But it asks the
// renderer where the tag of the blade is just before it adds it, and that has the whole matrix.
// A Darksaber's emitter is cut at a slant. The straight edge and the point of its blade are on the side where the emitter is shorter, with
// the lights and the bent end of the guard (The Mandalorian). That side is found on the hilt itself, Movie Duels' three hilts do not have
// it on the same side of their tags.
struct hilt_t { vec3_t at, dir, side; };
static hilt_t s_hilt[32]; static int s_hilts;
static float EdgeSide(const mdxmHeader_t* mdxm, const int tag)
{
	static struct { const mdxmHeader_t* m; int tag, ofsEnd; float side; } known[24]; static int next;
	for (const auto& k : known) if (k.m == mdxm && k.tag == tag && k.ofsEnd == mdxm->ofsEnd) return k.side;
	const mdxmHierarchyOffsets_t* names = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
	const mdxmLOD_t* lod = reinterpret_cast<const mdxmLOD_t*>(reinterpret_cast<const byte*>(mdxm) + mdxm->ofsLODs);
	const mdxmLODSurfOffset_t* ofs = reinterpret_cast<const mdxmLODSurfOffset_t*>(reinterpret_cast<const byte*>(lod) + sizeof(mdxmLOD_t));
	const auto surf = [&](const int i) { return reinterpret_cast<const mdxmSurface_t*>(reinterpret_cast<const byte*>(ofs) + ofs->offsets[i]); };
	const auto verts = [](const mdxmSurface_t* q) { return reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(q) + q->ofsVerts); };
	float side = 1.0f;
	for (int t = 0; t < mdxm->numSurfaces; t++)
	{
		if (surf(t)->thisSurfaceIndex != tag || surf(t)->numVerts < 3) continue;
		const mdxmVertex_t* v = verts(surf(t)); vec3_t a, c;	// as G2_ProcessSurfaceBolt makes its matrix
		VectorSubtract(v[1].vertCoords, v[0].vertCoords, a); VectorSubtract(v[0].vertCoords, v[2].vertCoords, c); VectorNormalize(a); VectorNormalize(c);
		VectorMA(a, -DotProduct(a, c), c, a); VectorNormalize(a);
		const float* o = v[2].vertCoords; float far_ = -1e9f, sum = 0.0f;
		for (int pass = 0; pass < 2; pass++)
			for (int i = 0; i < mdxm->numSurfaces; i++)
			{
				const mdxmSurfHierarchy_t* h = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(names) + names->offsets[surf(i)->thisSurfaceIndex]);
				if (h->name[0] == '*') continue;
				const mdxmVertex_t* w = verts(surf(i));
				for (int k = 0; k < surf(i)->numVerts; k++)
				{
					vec3_t d; VectorSubtract(w[k].vertCoords, o, d); const float along = -DotProduct(d, c);
					if (!pass) far_ = Q_max(far_, along); else if (along > far_ - 0.25f) sum += DotProduct(d, a);
				}
			}
		side = sum < 0.0f ? 1.0f : -1.0f;
		break;
	}
	auto& k = known[next++ % 24]; k.m = mdxm; k.tag = tag; k.ofsEnd = mdxm->ofsEnd; k.side = side;
	return side;
}
void R_AAA_HiltBolt(const CGhoul2Info& g, const int bolt, const mdxaBone_t& m)
{
	if (!s_active || qjobs::OnWorkerThread()) return;
	const int tag = g.mBltlist[bolt].surfaceNumber;
	if (tag < 0 || g.mBltlist[bolt].boneNumber >= 0 || !g.currentModel || g.currentModel->type != MOD_MDXM) return;
	const mdxmHeader_t* mdxm = g.currentModel->data.glm->header;
	if (!mdxm || tag >= mdxm->numSurfaces) return;
	const mdxmHierarchyOffsets_t* names = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
	const char* n = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(names) + names->offsets[tag])->name;
	if (Q_stricmpn(n, "*blade", 6) && Q_stricmpn(n, "*flash", 6)) return;
	hilt_t& h = s_hilt[s_hilts++ % 32];
	const float side = EdgeSide(mdxm, tag);
	for (int a = 0; a < 3; a++) { h.at[a] = m.matrix[a][3]; h.dir[a] = -m.matrix[a][0]; h.side[a] = side * m.matrix[a][1]; }
}
static bool FromHilt(const blade_t& b, vec3_t edge)
{
	for (int i = 1; i <= Q_min(32, s_hilts); i++)
	{	// the newest first
		const hilt_t& h = s_hilt[(s_hilts - i) % 32];
		if (Distance(h.at, b.base) > 1.6f || DotProduct(h.dir, b.dir) < 0.97f * VectorLength(h.dir)) continue;
		VectorMA(h.side, -DotProduct(h.side, b.dir), b.dir, edge);
		return VectorNormalize(edge) > 0.05f;
	}
	return false;
}

// Which blade of the last picture is which blade of this one (2027-01-01). Each one took the nearest before: two blades of one colour in the
// hands of one man cross all the time, the first then took the past of the second, and its swing was a white sheet from one hand to the
// other. The game sends its blades in the same order in every picture, so the two lists are laid side by side, in their order, where that
// costs least. What is left over (one goes on, one goes out) takes the nearest as before
static void Match(blade_t* list, const int n)
{
	static const float FAR_ = 110.0f;
	const int frame = backEndData->realFrameNumber; int old[MAX_TRACKS], m = 0;
	for (int t = 0; t < MAX_TRACKS; t++) if (s_track[t].n && s_track[t].seen < frame && s_track[t].seen >= frame - 3) old[m++] = t;
	std::stable_sort(old, old + m, [](const int a, const int b) { return s_track[a].order < s_track[b].order; });
	const auto cost = [&](const blade_t& b, const int t)
	{
		const bladeTrack_t& k = s_track[t];
		return k.sh != b.sh ? 1e6f : Distance(k.h[0].base, b.base) + 0.35f * b.len * Distance(k.h[0].dir, b.dir) + 40.0f * Distance(k.color, b.color);
	};
	static float sum[MAX_BLADES_RMD + 1][MAX_TRACKS + 1];
	for (int i = 0; i <= n; i++)
		for (int j = 0; j <= m; j++)
		{
			if (!i || !j) { sum[i][j] = i * FAR_; continue; }
			const float c = cost(list[i - 1], old[j - 1]);
			sum[i][j] = Q_min(Q_min(sum[i - 1][j] + FAR_, sum[i][j - 1]), c < FAR_ ? sum[i - 1][j - 1] + c : 1e9f);
		}
	bool taken[MAX_TRACKS] = {};
	for (int i = 0; i < n; i++) list[i].track = -1;
	for (int i = n, j = m; i > 0 && j > 0;)
	{
		if (sum[i][j] == sum[i][j - 1]) j--;
		else if (sum[i][j] == sum[i - 1][j] + FAR_) i--;
		else { list[i - 1].track = old[j - 1]; taken[old[j - 1]] = true; i--; j--; }
	}
	for (int i = 0; i < n; i++)
	{
		if (list[i].track >= 0) continue;
		int best = -1; float bestD = FAR_;
		for (int j = 0; j < m; j++)
		{
			if (taken[old[j]]) continue;
			const float d = cost(list[i], old[j]);
			if (d < bestD) { bestD = d; best = old[j]; }
		}
		if (best >= 0) taken[best] = true;
		list[i].track = best;
	}
	for (int i = 0; i < n; i++)
	{	// a new one
		if (list[i].track < 0)
		{
			int t = -1;
			for (int c = 0; c < MAX_TRACKS; c++) if (!taken[c] && (t < 0 || s_track[c].seen < s_track[t].seen)) t = c;
			memset(&s_track[t], 0, sizeof(bladeTrack_t));
			s_track[t].radius = list[i].radius; taken[t] = true; list[i].track = t;
		}
		s_track[list[i].track].order = i;
	}
}

// the way it took: where it was when the shutter opened, how it is turned (after Match)
static int Follow(blade_t& b, const trRefdef_t* rd)
{
	const int now = rd->time, frame = backEndData->realFrameNumber, best = b.track;
	bladeTrack_t& k = s_track[best];
	k.seen = frame; k.sh = b.sh; VectorCopy(b.color, k.color);
	if (k.n && now < k.h[0].time) k.n = 0;	// a new game
	if (!k.n || now > k.h[0].time)
	{
		for (int j = BLADE_PAST - 1; j > 0; j--) k.h[j] = k.h[j - 1];
		k.h[0].time = now; VectorCopy(b.base, k.h[0].base); VectorCopy(b.dir, k.h[0].dir); k.h[0].len = b.len;
		if (k.n < BLADE_PAST) k.n++;
		k.radius += (b.radius - k.radius) * 0.15f;	// the game jitters the thickness every frame
	}
	b.radius = k.radius;

	// where it was when the shutter opened (film: 1/48 s)
	const int pick = static_cast<int>(V(V_SABERSTROKE));	// rmd_saberStroke (2026-12-29, RendMD): his strokes behind any blade
	b.stroke = !s_zinney[0] || b.dark ? 0 : pick == 1 ? 2 : pick == 2 ? 1 : b.st->zinney == 3 ? 1 : b.st->zinney == 1 ? 2 : b.st->zinney ? 3 : 0;
	const float shutter = (b.stroke ? 62.0f : FilmBladeShutter()) * Com_Clamp(0.0f, 4.0f, V(V_SABERBLUR)), when = now - shutter;
	b.swept = false;
	VectorCopy(b.base, b.wasBase); VectorCopy(b.dir, b.wasDir);
	for (int j = 1; j < k.n && shutter > 0.0f; j++)
	{
		if (k.h[j - 1].time - k.h[j].time > 120 || Distance(k.h[j - 1].base, k.h[j].base) > 12.0f + 1.5f * (k.h[j - 1].time - k.h[j].time)) break;	// a pause, a jump
		const float f = Com_Clamp(0.0f, 1.0f, (k.h[j - 1].time - when) / Q_max(1, k.h[j - 1].time - k.h[j].time));
		for (int a = 0; a < 3; a++)
		{
			b.wasBase[a] = k.h[j - 1].base[a] + (k.h[j].base[a] - k.h[j - 1].base[a]) * f;
			b.wasDir[a] = k.h[j - 1].dir[a] + (k.h[j].dir[a] - k.h[j - 1].dir[a]) * f;
		}
		VectorNormalize(b.wasDir);
		b.swept = true;
		if (k.h[j].time <= when) break;
	}
	vec3_t eyeBase, eyeDir;
	if (b.swept && WithEye(when, b.wasBase, b.wasDir, eyeBase, eyeDir)
		&& Distance(eyeBase, b.base) + b.len * Distance(eyeDir, b.dir) < Distance(b.wasBase, b.base) + b.len * Distance(b.wasDir, b.dir))
	{
		VectorCopy(eyeBase, b.wasBase); VectorCopy(eyeDir, b.wasDir);
	}
	if (Distance(b.wasBase, b.base) + b.len * Distance(b.wasDir, b.dir) < 0.15f || DotProduct(b.wasDir, b.dir) < (b.stroke ? -0.8f : -0.2f))
		b.swept = false;

	if (b.dark && FromHilt(b, b.edge)) VectorCopy(b.edge, k.edge);
	else
	{	// not known how it is turned: its edge leads the swing, and stays that way when it rests
		vec3_t want, tip, old; VectorMA(b.base, b.len * 0.7f, b.dir, tip); VectorMA(b.wasBase, b.len * 0.7f, b.wasDir, old); VectorSubtract(tip, old, want);
		VectorMA(want, -DotProduct(want, b.dir), b.dir, want);
		const float sp = VectorNormalize(want);
		if (VectorLength(k.edge) < 0.5f) { vec3_t eye; VectorSubtract(rd->vieworg, b.base, eye); CrossProduct(b.dir, eye, k.edge); VectorNormalize(k.edge); if (k.edge[2] > 0.0f) VectorScale(k.edge, -1.0f, k.edge); }
		if (sp > 2.0f) for (int a = 0; a < 3; a++) k.edge[a] += ((DotProduct(want, k.edge) < 0.0f ? -want[a] : want[a]) - k.edge[a]) * Q_min(0.35f, sp * 0.03f);
		VectorMA(k.edge, -DotProduct(k.edge, b.dir), b.dir, k.edge);
		if (VectorNormalize(k.edge) < 0.05f) { VectorSet(k.edge, b.dir[1], -b.dir[0], 0.01f); VectorNormalize(k.edge); }
		VectorCopy(k.edge, b.edge);
	}
	return best;
}

// The swing of an animated series: a white crescent along the way the blade really took, widest at the blade and running to a point
// behind it, with the halo of the blade around it (2026-12-31). The same for solid blades and for the game's pictures.
static const int SWING = 16; static const float SWING_MS = 84.0f;
struct swing_t { const blade_t* b; vec3_t out[SWING], in[SWING]; float age[SWING]; };
static swing_t s_swing[MAX_BLADES_RMD]; static int s_swings;

// where a blade was, on a curve through the places that are known
static void PoseAt(const bladeTrack_t& k, const float when, vec3_t base, vec3_t dir)
{
	int j = 1;
	while (j + 1 < k.n && k.h[j].time > when) j++;
	const auto& p1 = k.h[j - 1]; const auto& p2 = k.h[j];
	const bool a0 = j >= 2, a3 = j + 1 < k.n && p2.time - k.h[j + 1].time < 120;
	const auto& p0 = a0 ? k.h[j - 2] : p1; const auto& p3 = a3 ? k.h[j + 1] : p2;
	const float span = static_cast<float>(Q_max(1, p1.time - p2.time)), f = Com_Clamp(0.0f, 1.0f, (p1.time - when) / span), f2 = f * f, f3 = f2 * f;
	const float s1 = span / Q_max(1, p0.time - p2.time), s2 = span / Q_max(1, p1.time - p3.time);	// the frames are not equally long
	const auto curve = [&](const float v0, const float v1, const float v2, const float v3)
		{ return v1 * (2.0f * f3 - 3.0f * f2 + 1.0f) + v2 * (3.0f * f2 - 2.0f * f3) + (v2 - v0) * s1 * (f3 - 2.0f * f2 + f) + (v3 - v1) * s2 * (f3 - f2); };
	for (int a = 0; a < 3; a++) { base[a] = curve(p0.base[a], p1.base[a], p2.base[a], p3.base[a]); dir[a] = curve(p0.dir[a], p1.dir[a], p2.dir[a], p3.dir[a]); }
	VectorNormalize(dir);
}

static void Swing(const blade_t& b, const int now)
{
	const bladeTrack_t& k = s_track[b.track];
	const float most = SWING_MS * (b.st->zinney == 3 ? 1.15f : b.st->zinney ? 1.0f : 0.85f) * Com_Clamp(0.0f, 2.0f, V(V_SABERBLUR));
	if (s_swings >= MAX_BLADES_RMD || b.dark || b.len < 6.0f || k.n < 2 || most <= 0.0f) return;
	// how far back the way can be followed: no pause, no jump to another place, not once around
	float back = 0.0f, turned = 0.0f;
	for (int j = 0; j + 1 < k.n && back < most; j++)
	{
		const int dt = k.h[j].time - k.h[j + 1].time; const float c = DotProduct(k.h[j].dir, k.h[j + 1].dir);
		if (dt <= 0 || dt > 120 || c < -0.2f || Distance(k.h[j].base, k.h[j + 1].base) > 8.0f * dt + 8.0f) break;
		const float turn = acosf(Com_Clamp(-1.0f, 1.0f, c));
		if (turned + turn > 2.7f) { back += dt * (2.7f - turned) / turn; break; }
		turned += turn; back += dt;
	}
	back = Q_min(back, most);
	if (back < 4.0f) return;
	// a slow blade leaves nothing. as with the film blur: carried along with the view it stands still
	const float look = Q_min(back, 24.0f);
	vec3_t base, dir, eb, ed, tip, was; PoseAt(k, now - look, base, dir);
	VectorMA(b.base, b.len, b.dir, tip); VectorMA(base, b.len, dir, was);
	const bool eye = WithEye(now - look, base, dir, eb, ed) && Distance(eb, b.base) + b.len * Distance(ed, b.dir) < Distance(base, b.base) + b.len * Distance(dir, b.dir);
	if (eye) VectorMA(eb, b.len, ed, was);
	const float f = Com_Clamp(0.0f, 1.0f, (1000.0f * Distance(tip, was) / look - 130.0f) / 230.0f);
	back *= f * f * (3.0f - 2.0f * f);
	if (back < 4.0f) return;
	swing_t& w = s_swing[s_swings++]; w.b = &b;
	for (int i = 0; i < SWING; i++)
	{
		const float a = static_cast<float>(i) / (SWING - 1), when = now - a * back, r = 1.0f - powf(1.0f - a, 1.9f);
		PoseAt(k, when, base, dir);
		if (eye && WithEye(when, base, dir, eb, ed)) { VectorCopy(eb, base); VectorCopy(ed, dir); }
		if (!i) { VectorCopy(b.base, base); VectorCopy(b.dir, dir); }
		VectorMA(base, b.len * 0.80f * r, dir, w.in[i]);	// the inner edge: from the hilt out to the point of the crescent
		VectorMA(base, b.len * (0.965f - 0.165f * r), dir, w.out[i]);
		w.age[i] = a;
	}
}

// the blades as the game paints them (rmd_3dSabers 0): only the swing of the drawn styles is ours
static blade_t s_flatDrawn[MAX_BLADES_RMD]; static int s_flatDrawns;
static float GlowSize(const char* sizes)
{
	char cv[64]; Com_sprintf(cv, sizeof(cv), "cg_SFXSabersGlowSize%s", sizes);
	const float g = ri.Cvar_VariableValue(cv);
	return g <= 0.0f ? 1.0f : Com_Clamp(0.1f, 3.0f, g);
}
static void FlatDrawn(const trRefdef_t* rd)
{
	const refEntity_t* glow = nullptr;
	for (int i = 0; i < rd->num_entities && s_flatDrawns < MAX_BLADES_RMD; i++)
	{
		const refEntity_t& e = rd->entities[i].e;
		if ((e.reType != RT_LINE && e.reType != RT_SABER_GLOW) || (e.renderfx & RF_THIRD_PERSON)) continue;
		const shader_t* sh = R_GetShaderByHandle(e.customShader);
		if (e.reType == RT_SABER_GLOW) { glow = SaberPicture(sh) ? &e : nullptr; continue; }
		const int style = CoreShader(sh) ? DrawnStyle(sh->name, true) : 0;
		if (!style) continue;
		blade_t& b = s_flatDrawn[s_flatDrawns]; memset(&b, 0, sizeof(b));
		VectorSubtract(e.origin, e.oldorigin, b.dir); b.len = VectorNormalize(b.dir); VectorCopy(e.oldorigin, b.base);
		const refEntity_t* from = glow && Distance(glow->origin, b.base) < 4.0f ? glow : &e; glow = nullptr;
		Hue(R_GetShaderByHandle(from->customShader)->name, from->shaderRGBA, b.color, &b.dark);
		if (b.len < 0.5f || b.dark) continue;
		b.st = &s_styles[style]; b.nearHack = (e.renderfx & RF_DEPTHHACK) != 0; b.power = 1.0f;
		const bool jka = Q_stristr(sh->name, "effects/sabers/") != nullptr;
		b.glow = GlowSize(jka ? "" : b.st->sizes);
		b.radius = Com_Clamp(0.12f, 3.0f, e.radius / (jka ? 1.0f : b.st->gameCore) * 0.60f) * b.st->radius;
		CelHue(b.color);
		b.sh = sh; s_flatDrawns++;
	}
	Match(s_flatDrawn, s_flatDrawns);
	for (int i = 0; i < s_flatDrawns; i++) { Follow(s_flatDrawn[i], rd); Swing(s_flatDrawn[i], rd->time); }
}

// the Darksaber as the game paints it (rmd_3dSabers 0): only its swing is ours
static blade_t s_flatDark[8]; static int s_flatDarks;
static void FlatDarks(const trRefdef_t* rd)
{
	const shader_t* lastCore = nullptr; float lastRadius = -1.0f;
	for (int i = 0; i < rd->num_entities && s_flatDarks < 8; i++)
	{
		const refEntity_t& e = rd->entities[i].e;
		if (e.reType != RT_LINE || (e.renderfx & RF_THIRD_PERSON)) continue;
		const shader_t* sh = R_GetShaderByHandle(e.customShader);
		if (!CoreShader(sh) || !Q_stristr(COM_SkipPath(const_cast<char*>(sh->name)), "black")) continue;
		if (sh == lastCore && e.radius == lastRadius) continue;	// the second blade of the film styles
		lastCore = sh; lastRadius = e.radius;
		blade_t& b = s_flatDark[s_flatDarks]; memset(&b, 0, sizeof(b));
		VectorSubtract(e.origin, e.oldorigin, b.dir); b.len = VectorNormalize(b.dir); VectorCopy(e.oldorigin, b.base);
		if (b.len < 4.0f) continue;
		b.st = &s_styles[0]; b.dark = true; b.nearHack = (e.renderfx & RF_DEPTHHACK) != 0; b.glow = b.power = 1.0f; b.radius = Com_Clamp(0.12f, 3.0f, e.radius); VectorSet(b.color, 0.75f, 0.85f, 1.0f);
		b.sh = sh; s_flatDarks++;
	}
	Match(s_flatDark, s_flatDarks);
	int keep = 0;
	for (int i = 0; i < s_flatDarks; i++) { Follow(s_flatDark[i], rd); if (s_flatDark[i].swept) { if (keep != i) s_flatDark[keep] = s_flatDark[i]; keep++; } }
	s_flatDarks = keep;
}

// The blade in the hand of a hologram is a part of the picture that is sent: the colour of its lamp, see-through, no black core, a quick
// shimmer and now and then a drop with the transmission. In a table of its own, the game knows how large a trRefEntity_t is
static vec4_t s_holoBlade[MAX_REFENTITIES + 1]; static int s_holoBlades; static const trRefEntity_t* s_holoFirst;
static bool HoloTint(const trRefdef_t* rd, const vec3_t base, vec4_t tint)
{
	const trRefEntity_t* best = nullptr; float near_ = 72.0f;
	for (int i = 0; i < rd->num_entities; i++)
	{
		const trRefEntity_t* e = &rd->entities[i];
		if (e->e.reType != RT_MODEL) continue;
		const bool holo = R_IsHologram(e);
		if (holo ? e->e.shaderRGBA[3] == 255 : !e->e.ghoul2) continue;
		const float d = Distance(e->e.origin, base);
		if (d < near_) { near_ = d; best = holo ? e : nullptr; }	// somebody of flesh is nearer: it is his
	}
	if (!best) return false;
	const byte* c = best->e.shaderRGBA; const float top = Q_max(c[0], Q_max(c[1], c[2])) / 255.0f, t = rd->time * 0.001f;
	static const vec3_t pale = { 0.45f, 0.70f, 1.0f };
	for (int a = 0; a < 3; a++) tint[a] = 0.2f + 0.8f * (top > 0.05f ? c[a] / 255.0f / top : pale[a]);
	const float drop = sinf(floorf(t * 11.0f) * 12.9898f) * 43758.547f;
	tint[3] = (0.35f + 0.40f * c[3] / 255.0f) * (0.94f + 0.06f * sinf(t * 83.0f)) * (drop - floorf(drop) > 0.93f ? 0.55f : 1.0f);
	return true;
}
static void FindHolos(const trRefdef_t* rd);
static void HoloBlades(const trRefdef_t* rd)
{
	FindHolos(rd);
	s_holoBlades = 0; s_holoFirst = rd->entities;
	bool any = false;
	for (int i = 0; i < rd->num_entities && !any; i++) any = rd->entities[i].e.reType == RT_MODEL && rd->entities[i].e.shaderRGBA[3] < 255 && R_IsHologram(&rd->entities[i]);
	if (!any) return;
	for (int i = 0; i < Q_min(rd->num_entities, MAX_REFENTITIES); i++)
	{
		const refEntity_t& e = rd->entities[i].e; s_holoBlade[i][3] = 0.0f;
		if (e.reType != RT_LINE && e.reType != RT_SABER_GLOW && e.reType != RT_SPRITE) continue;
		if (!R_AAA_SaberPicture(R_GetShaderByHandle(e.customShader))) continue;
		HoloTint(rd, e.reType == RT_LINE ? e.oldorigin : e.origin, s_holoBlade[i]);
	}
	s_holoBlades = Q_min(rd->num_entities, MAX_REFENTITIES);
	for (int i = 0; i < s_blades; i++)
	{
		vec4_t t; if (!HoloTint(rd, s_blade[i].base, t)) continue;
		blade_t& b = s_blade[i]; VectorCopy(t, b.color); if (b.dark) b.radius *= 0.62f; b.dark = false; b.power *= t[3]; b.dim = t[3]; b.glow *= 0.8f;
	}
	for (int i = 0; i < s_flatDrawns; i++)
	{
		vec4_t t; if (!HoloTint(rd, s_flatDrawn[i].base, t)) continue;
		VectorCopy(t, s_flatDrawn[i].color); s_flatDrawn[i].power *= t[3];
	}
}
const float* R_AAA_HoloBlade(const trRefEntity_t* ent)
{
	if (!s_holoBlades || !ent || ent < s_holoFirst || ent >= s_holoFirst + s_holoBlades) return nullptr;
	const float* t = s_holoBlade[ent - s_holoFirst];
	return t[3] > 0.0f ? t : nullptr;
}

// More blades than can light the room along their length: the nearest to the eye come first in the list. One that did so in the picture
// before keeps its place until another is clearly nearer, or the light would jump to and fro between two of them
static void NearestFirst(const trRefdef_t* rd)
{
	float far_[MAX_BLADES_RMD]; int order[MAX_BLADES_RMD], to[MAX_BLADES_RMD];
	for (int i = 0; i < s_blades; i++)
	{
		const blade_t& b = s_blade[i]; vec3_t mid; VectorMA(b.base, 0.5f * b.len, b.dir, mid);
		order[i] = i; far_[i] = Distance(rd->vieworg, mid) * (s_track[b.track].lit ? 0.8f : 1.0f);
	}
	if (s_blades > LIT_BLADES)
	{
		std::stable_sort(order, order + s_blades, [&](const int a, const int b) { return far_[a] < far_[b]; });
		static blade_t was[MAX_BLADES_RMD];
		memcpy(was, s_blade, sizeof(was));
		for (int i = 0; i < s_blades; i++) { s_blade[i] = was[order[i]]; to[order[i]] = i; }
		for (int i = 0; i < s_swings; i++) s_swing[i].b = &s_blade[to[s_swing[i].b - s_blade]];
	}
	for (int i = 0; i < s_blades; i++) s_track[s_blade[i].track].lit = i < LIT_BLADES;
}

// front end, once the scene's things are known: find the blades
void R_AAA_Sabers(trRefdef_t* rd)
{
	for (int i = 0; i < rd->num_entities; i++) rd->entities[i].rmdHidden = 0;
	if (rd->rdflags & RDF_NOWORLDMODEL) return;
	if (s_cubemapPass) { s_blades = s_swings = 0; return; }
	if (rd->rdflags & RDF_SKYBOXPORTAL) return;
	s_blades = s_flatDarks = s_flatDrawns = s_swings = s_holoBlades = 0;
	if (!s_active) return;
	RememberEye(rd);
	if (V(V_SABER3D) <= 0.0f) { FlatDarks(rd); FlatDrawn(rd); HoloBlades(rd); return; }

	const int now = rd->time;
	const int force = static_cast<int>(V(V_SABERSTYLE));
	const trRefEntity_t* glow = nullptr;
	vec3_t lastEnds[2] = {}; float lastRadius = -1.0f; const shader_t* lastCore = nullptr;
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* ent = &rd->entities[i];
		const refEntity_t& e = ent->e;
		if (e.reType != RT_LINE && e.reType != RT_SABER_GLOW && e.reType != RT_SPRITE) continue;
		if ((e.renderfx & RF_THIRD_PERSON)) continue;	// seen in mirrors only
		const shader_t* sh = R_GetShaderByHandle(e.customShader);
		if (e.reType == RT_SPRITE)
		{	// SJE's original trilogy blade: its glow is a row of round sprites from the hilt to the tip, the first one is at the hilt
			if (!Q_stristr(sh->name, "effects/OTsabers/")) continue;
			ent->rmdHidden = 1;
			if (!glow) glow = ent;
			continue;
		}
		if (!SaberPicture(sh)) continue;
		if (e.reType == RT_SABER_GLOW)
		{
			if (e.saberLength > 0.0f) { glow = ent; ent->rmdHidden = 2; }	// drawn after all when no core follows
			continue;
		}
		ent->rmdHidden = 1;
		if (glow) const_cast<trRefEntity_t*>(glow)->rmdHidden = 1;
		if (!CoreShader(sh)) continue;
		// the trail and the fan between come from the same call: same shader and the very same random thickness
		// (SJE MP adds a wider white line over an RGB blade: same shader, same two ends)
		if (sh == lastCore && (e.radius == lastRadius || (Distance(e.origin, lastEnds[0]) < 0.01f && Distance(e.oldorigin, lastEnds[1]) < 0.01f))) { glow = nullptr; continue; }
		lastCore = sh; lastRadius = e.radius; VectorCopy(e.origin, lastEnds[0]); VectorCopy(e.oldorigin, lastEnds[1]);
		if (s_blades >= MAX_BLADES_RMD)
		{	// no room for it: this one keeps the pictures of the game instead of disappearing
			ent->rmdHidden = 0;
			if (glow) const_cast<trRefEntity_t*>(glow)->rmdHidden = 0;
			glow = nullptr;
			continue;
		}

		blade_t& b = s_blade[s_blades];
		VectorSubtract(e.origin, e.oldorigin, b.dir);
		b.len = VectorNormalize(b.dir);
		// The core starts one unit behind the emitter. (2026-12-31) The place of the glow is no measure for that: The Clone Wars, Shadow
		// Lord and Rebels move it by a part of its random thickness, and where that came to 1.5 units (while a blade is drawn in, at some
		// distances as well) the foot of the blade jumped back and forth from frame to frame. SJE's own pictures start where their glow does
		const float gap = SjeStyle(sh->name) ? (glow && Distance(glow->e.origin, e.oldorigin) < 1.5f ? Distance(glow->e.origin, e.oldorigin) : 0.0f) : DrawnStyle(sh->name, false) ? 0.0f : 1.0f;	// (the drawn styles: from there, like the game's picture)
		b.len -= gap;
		VectorMA(e.oldorigin, gap, b.dir, b.base);
		if (b.len < 0.5f) { glow = nullptr; continue; }
		b.nearHack = (e.renderfx & RF_DEPTHHACK) != 0;

		// which film
		b.st = &s_styles[0];
		if (Q_stristr(sh->name, "unstable")) b.st = &s_kylo;
		else for (int k = 1; k < NUM_STYLES; k++) if (Q_stristr(sh->name, s_styles[k].path)) { b.st = &s_styles[k]; break; }
		const int sje = SjeStyle(sh->name);
		if (sje && b.st != &s_kylo) b.st = &s_styles[sje];
		const float gameCore = !sje ? b.st->gameCore : sje == 4 || sje == 5 ? 1.0f : 1.6f;	// SJE: matched by eye to its own blades (cg_SFXSabers 2 to 8)
		const char* sizes = b.st->sizes;
		if (force > 0 && b.st != &s_kylo) b.st = &s_styles[Q_min(force, NUM_STYLES - 1)];
		b.glow = GlowSize(sizes);
		b.radius = Com_Clamp(0.12f, 3.0f, e.radius / gameCore * 0.60f) * b.st->radius * Com_Clamp(0.1f, 4.0f, V(V_SABERWIDTH));
		const trRefEntity_t* hueFrom = glow ? glow : ent;
		Hue(R_GetShaderByHandle(hueFrom->e.customShader)->name, hueFrom->e.shaderRGBA, b.color, &b.dark);
		if (b.st->cel && !b.dark) CelHue(b.color);
		if (b.dark) b.radius = Com_Clamp(0.12f, 3.0f, e.radius) * Com_Clamp(0.1f, 4.0f, V(V_SABERWIDTH));	// a flat blade: as wide as the game's picture of it

		b.sh = sh; s_blades++;
		glow = nullptr;
	}
	Match(s_blade, s_blades);
	for (int i = 0; i < s_blades; i++)
	{
		blade_t& b = s_blade[i];
		const int best = Follow(b, rd);
		const float t = now * 0.001f + best * 3.7f;
		const float wave = 0.5f * sinf(t * 71.0f) + 0.3f * sinf(t * 113.0f + 1.0f) + 0.2f * sinf(t * 173.0f + 2.0f);
		b.power = 1.0f + b.st->flicker * wave; b.dim = 1.0f;
		if (b.st->cel && !b.dark) { Swing(b, now); b.swept = false; b.stroke = 0; }	// the blade itself stays sharp
	}
	for (int i = 0; i < rd->num_entities; i++) if (rd->entities[i].rmdHidden == 2) rd->entities[i].rmdHidden = 0;
	FilmTrails(rd);
	HoloBlades(rd);

	// the game's own light for these blades (one round light in the middle): out
	int keep = 0;
	for (int i = 0; i < rd->num_dlights; i++)
	{
		const dlight_t d = rd->dlights[i];
		bool mine = false;
		for (int a = 0; a < s_blades && !mine; a++)
		{
			vec3_t p; VectorMA(s_blade[a].base, 0.5f * s_blade[a].len, s_blade[a].dir, p);
			mine = Distance(p, d.origin) < 4.0f;
			vec3_t sum = {};
			for (int c = a; c < s_blades && !mine; c++)
			{
				VectorMA(s_blade[c].base, s_blade[c].len, s_blade[c].dir, p); VectorAdd(sum, p, sum);
				VectorScale(sum, 1.0f / (c - a + 1), p);
				mine = c > a && Distance(p, d.origin) < 4.0f;
			}
		}
		if (!mine) rd->dlights[keep++] = d;
	}
	rd->num_dlights = keep;
	NearestFirst(rd);

	const float reach = Com_Clamp(60.0f, 1200.0f, V(V_SABERREACH));
	if (r_dynamiclight->integer)
		for (int i = 0; i < s_blades; i++)
		{
			blade_t& b = s_blade[i];
			dlight_t* d = NewLight(rd);
			if (!d) break;
			VectorMA(b.base, 0.5f * b.len, b.dir, d->origin);
			vec3_t hue; VectorCopy(b.color, hue);
			if (b.st->cel && b.color[2] > 0.9f && b.color[0] > 0.3f && b.color[1] < 0.15f) VectorSet(hue, 0.75f, 0.03f, 1.0f);	// a purple blade of a series: pink, as the game lights with it
			else if (b.st->cel && b.color[0] > 0.9f) hue[2] = Q_min(hue[2], 0.02f);
			for (int j = 0; j < 3; j++) d->color[j] = hue[j] * 0.92f + 0.08f;	// the white core lights as well
			d->radius = reach;
			d->blade = i + 1;
			if (i >= LIT_BLADES)
			{	// far off behind others: a round light, as the game has it
				d->blade = 0; d->radius = 2.0f * b.len + 5.0f;
				for (int j = 0; j < 3; j++) d->color[j] = hue[j] * 0.60f + 0.06f;
				if (rd->num_dlights >= 24) break;	// leave some for shots and explosions
			}
		}

	// fresh cuts in the walls glow: the two brightest light what is around them
	vec3_t hotAt[2] = {}; float hot[2] = {};
	for (int i = 0; i < rd->numPolys; i++)
	{
		const srfPoly_t& p = rd->polys[i];
		if (p.numVerts < 3 || R_GetShaderByHandle(p.hShader)->aaaKind != 4) continue;
		vec3_t c = {}; float h = 0.0f;
		for (int v = 0; v < p.numVerts; v++) { VectorAdd(c, p.verts[v].xyz, c); h = Q_max(h, p.verts[v].modulate[0] / 255.0f); }
		VectorScale(c, 1.0f / p.numVerts, c);
		int slot = -1;
		for (int k = 0; k < 2; k++) if (hot[k] > 0.0f && Distance(hotAt[k], c) < 36.0f) slot = k;
		if (slot < 0) slot = hot[0] <= hot[1] ? 0 : 1;
		if (h > hot[slot]) { hot[slot] = h; VectorCopy(c, hotAt[slot]); }
	}
	for (int k = 0; k < 2; k++)
		if (hot[k] > 0.08f && r_dynamiclight->integer)
			if (dlight_t* d = NewLight(rd))
			{
				vec3_t eye; VectorSubtract(rd->vieworg, hotAt[k], eye); VectorNormalize(eye);
				VectorMA(hotAt[k], 7.0f, eye, d->origin);
				VectorSet(d->color, 0.9f * hot[k] * hot[k], 0.30f * hot[k] * hot[k], 0.06f * hot[k] * hot[k]);
				d->radius = 120.0f;
			}

	// blades that meet: a glowing ball of light (2026-12-30: no more sparks; its sound is the cgame's, cg_sabercontact.c)
	const float clash = Q_max(0.0f, V(V_CLASH));
	for (int a = 0; a < s_blades && clash > 0.0f; a++)
		for (int c = a + 1; c < s_blades; c++)
		{
			float gap; vec3_t at;
			if (s_blade[a].len < 8.0f || s_blade[c].len < 8.0f) continue;
			SegmentGap(s_blade[a], s_blade[c], &gap, at);
			if (gap > 2.6f + s_blade[a].radius + s_blade[c].radius) continue;
			if (Distance(at, s_blade[a].base) < 2.5f || Distance(at, s_blade[c].base) < 2.5f) continue;
			int slot = -1;
			for (int j = 0; j < 4; j++) if (s_clash[j].power > 0.0f && now >= s_clash[j].seen && now - s_clash[j].seen < 150 && Distance(s_clash[j].at, at) < 24.0f) slot = j;
			if (slot < 0)
			{
				for (int j = 0; j < 4; j++) if (slot < 0 || s_clash[j].seen < s_clash[slot].seen) slot = j;
				s_clash[slot].start = now;
			}
			clash_t& k = s_clash[slot];
			VectorCopy(at, k.at);
			k.seen = now; k.power = clash;
			// the halo: warm in the films, the two blades mixed where they really light the air
			const bool warm = s_blade[a].st >= &s_styles[1] && s_blade[a].st <= &s_styles[6];
			vec3_t mixed; VectorAdd(s_blade[a].color, s_blade[c].color, mixed);
			const float top = Q_max(mixed[0], Q_max(mixed[1], mixed[2])), share = warm ? 0.25f : 0.75f;
			static const vec3_t fire = { 1.0f, 0.50f, 0.20f };
			for (int j = 0; j < 3; j++) k.color[j] = fire[j] * (1.0f - share) + mixed[j] / Q_max(top, 0.1f) * share;
		}
	for (auto& k : s_clash)
	{
		const float f = k.power > 0.0f ? R_AAA_ClashPower(k, now) : 0.0f;
		if (f <= 0.01f) { if (now < k.seen || now - k.seen > 1000) k.power = 0.0f; continue; }
		if (dlight_t* d = NewLight(rd))
		{
			VectorCopy(k.at, d->origin);
			for (int j = 0; j < 3; j++) d->color[j] = (0.55f + 0.45f * k.color[j]) * f * 1.1f;
			d->radius = 340.0f;
		}
	}
}

// the first hit is a flash of a tenth of a second, blades pressed together keep spitting
static float R_AAA_ClashPower(const clash_t& k, const int now)
{
	if (now < k.start) return 0.0f;
	const float since = (now - k.start) * 0.001f, gone = Q_max(0, now - k.seen - 17) * 0.001f;
	const float flash = expf(-since * 13.0f), hiss = 0.30f + 0.24f * sinf(now * 0.083f) * sinf(now * 0.129f + 1.3f);
	return k.power * (flash + hiss * (1.0f - flash)) * expf(-gone * 16.0f);
}

// which lights get a shadow map: the blades nearest the camera. true = decided here
bool R_AAA_PickShadows(trRefdef_t* rd)
{
	if (!s_active) return false;
	const int maxN = static_cast<int>(Com_Clamp(0.0f, 8.0f, V(V_SABERSHADOWS)));
	if (V(V_SABER3D) <= 0.0f)
	{	// the game's pictures: their lights are not marked as blades. The shadow maps stay as they are until the next
		// restart, so a switch to 0 has to stop them here, or six views for each of four lights go on being drawn
		if (ri.Cvar_VariableIntegerValue("r_dlightMode") >= 2) return false;	// his own choice for every light
		for (int i = 0; i < rd->num_dlights; i++)
		{
			const float a = Distance(rd->vieworg, rd->dlights[i].origin) - rd->dlights[i].radius;
			int nearer = 0;
			for (int j = 0; j < rd->num_dlights; j++)
			{
				const float o = Distance(rd->vieworg, rd->dlights[j].origin) - rd->dlights[j].radius;
				nearer += o < a || (o == a && j < i);
			}
			rd->dlights[i].noShadow = nearer >= maxN;
		}
		return true;
	}
	for (int i = 0; i < rd->num_dlights; i++)
	{
		const dlight_t& d = rd->dlights[i];
		int nearer = 0;
		if (d.blade)
			for (int j = 0; j < rd->num_dlights; j++)
				if (rd->dlights[j].blade && j != i) { const float a = Distance(rd->vieworg, rd->dlights[j].origin), b = Distance(rd->vieworg, d.origin); nearer += a < b || (a == b && j < i); }
		rd->dlights[i].noShadow = !d.blade || nearer >= maxN;
	}
	return true;
}

// one blade, a scissored full screen draw. t0 depth, m0 inverse view projection
// p0 eye, units per pixel at distance 1   p1 base, radius   p2 direction, length   p3 p4 the same when the shutter opened, p3.w swept
// p5 colour, brightness   p6 taper, tip length, soft edge, where the colour starts   p7 halo   p8 noise, time, over everything, halo strength   p9 lens: focus, max radius px, strength, dark
static const char* const fsSaber = R"(
uniform vec4 p5, p6, p7, p8, p9, p10;	// p10: free, swing stroke (1 lord 2 tcw 3 rough), a blade of an animated series: 1 for the last picture step 2 for mirrors, what white is worth there
float N1(float x) { float i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f); return mix(fract(sin(i * 127.1) * 43758.5453), fract(sin((i + 1.0) * 127.1) * 43758.5453), f); }
float gSide = 0.0;
float Rad(float s)
{
	float L = p2.w, x = L - s;
	if (x <= 0.0 || s < 0.0) return 0.0;
	float r = p1.w * mix(1.0, p6.x, s / L), t = min(x / p6.y, 1.0);
	r *= mix(sqrt(max(1.0 - (1.0 - t) * (1.0 - t), 0.0)), t * (2.0 - t), p10.z > 0.5 ? 1.0 : clamp((p6.y / p1.w - 1.5) * 0.3, 0.0, 0.65));	// round, or drawn out to a point
	if (p8.x > 0.0 && p10.z > 0.5)
	{	// drawn anew 18 times a second, each side for itself
		float f = floor(p8.y * 18.0) * 7.31 + gSide * 31.7;
		r *= 1.0 + p8.x * 0.6 * (N1(s * 0.55 + f) * 0.5 + N1(s * 1.9 - f) * 0.5 - 0.5);
	}
	else if (p8.x > 0.0) r *= 1.0 + p8.x * 0.55 * (N1(s * 0.75 - p8.y * 46.0) * 0.6 + N1(s * 2.3 + p8.y * 71.0) * 0.4 - 0.42);
	return r;
}
// ray against the axis: s along the blade (not cut at its ends), t along the ray, x signed distance
void Line(vec3 b, vec3 d, vec3 rd, out float s, out float t, out float x)
{
	vec3 w = b - p0.xyz, c = cross(rd, d); float a = dot(rd, d), den = max(dot(c, c), 1e-7);
	s = (a * dot(w, rd) - dot(w, d)) / den;
	t = dot(w, rd) + s * a;
	x = dot(w, c) / sqrt(den);
}
vec2 Halo(float h) { h = max(h, 0.0); float w = h / p7.z; return vec2(p7.y * exp(-h / p7.x), p7.w / (1.0 + w * w * w + w) * (1.0 - smoothstep(3.0, 6.0, w))); }
// distance of the ray from the part of the axis that is there
float Near(vec3 b, vec3 d, vec3 rd, out float t)
{
	float s, x; Line(b, d, rd, s, t, x);
	s = clamp(s, 0.0, p2.w - p1.w * 0.5); vec3 q = b + d * s - p0.xyz; t = max(dot(q, rd), 0.0);
	return length(q - rd * t);
}
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz);
	vec3 b = p1.xyz, d = p2.xyz; float R = p1.w, L = p2.w;
	float s1, t1, x1; Line(b, d, rd, s1, t1, x1);
	float s0 = s1, t0_ = t1, x0 = x1, u = 1.0; vec3 bu = b, du = d; bool crossed = true;
	if (p3.w > 0.5)
	{
		Line(p3.xyz, p4.xyz, rd, s0, t0_, x0);
		u = clamp(x0 / (abs(x0 - x1) < 1e-4 ? 1e-4 : x0 - x1), 0.0, 1.0);
		// the blade turns while it moves: close in on the moment it passes this ray
		float ua = 0.0, ub = 1.0, xa = x0, xb = x1;
		for (int i = 0; i < 5 && xa * xb < 0.0; i++)
		{
			u = clamp(ua + (ub - ua) * xa / (xa - xb), 0.0, 1.0); float si, ti, xi; Line(mix(p3.xyz, b, u), normalize(mix(p4.xyz, d, u)), rd, si, ti, xi);
			if (xi * xa > 0.0) { ua = u; xa = xi; } else { ub = u; xb = xi; }
		}
		bu = mix(p3.xyz, b, u); du = normalize(mix(p4.xyz, d, u));
		// a ray along the blade: there the sign of x turns around without the blade passing. It drew a dashed white line over the floor in
		// front of the swing, where the blades of all those moments would meet on the horizon
		float sn, tn_, xn; Line(bu, du, rd, sn, tn_, xn);
		if (x0 * x1 < 0.0 && abs(xn) > R + 0.3 * min(abs(x0), abs(x1))) { crossed = false; u = abs(x1) < abs(x0) ? 1.0 : 0.0; bu = mix(p3.xyz, b, u); du = normalize(mix(p4.xyz, d, u)); }
	}
	// a drawn style keeps its blade sharp and paints a stroke behind it
	float stroke = 0.0, strokeGlow = 0.0; bool drawn = p10.y > 0.5;
	if (drawn)
	{
		if (p3.w > 0.5)
		{
			float sg, tg, xg; Line(bu, du, rd, sg, tg, xg);
			if (crossed && x0 * x1 < 0.0 && tg > 0.0 && sg > 0.0 && sg < L)
			{
				vec2 a = vec2(1.0 - u, sg / L); vec3 m = texture(t2, a).rgb, gm = texture(t3, a).rgb; int c = int(p10.y) - 1;
				stroke = smoothstep(0.42, 0.58, m[c]); strokeGlow = gm[c];
			}
		}
	}
	// film (2026-12-31, measured on Revenge of the Sith): all the blade passed while the shutter was open is one shape, white from edge
	// to edge, with round corners at the tip and the same tight coloured rim all around. x0 and x1 have two signs where it passed, so
	// bu du is the blade as it was when it came nearest to this ray. fan: 0 a blade at rest with the point of its style, 1 a swing
	bool blur = !drawn && p3.w > 0.5; float fan = blur ? smoothstep(R, 5.0 * R, length(b + d * L - p3.xyz - p4.xyz * L)) : 0.0;
	float xa0 = x0, xa1 = x1;
	if (drawn) { s0 = s1; t0_ = t1; x0 = x1; bu = b; du = d; }
	float s, t, x; Line(bu, du, rd, s, t, x); gSide = x < 0.0 ? 1.0 : 0.0;
	float tn, hn = Near(bu, du, rd, tn);
	if (tn < 1.0) discard;
	float px = p0.w * max(tn, 1.0), lens = p9.z > 0.0 ? min(max(abs(tn - p9.x) - 10.0, 0.0) / tn * p9.z, 1.0) * p9.y * px : 0.0;
	float soft = max(px * 0.75, p6.z * R) + lens;

	// core: the share of the open shutter the rod covers this ray
	float r = Rad(s), cov = 0.0, hot = 0.0;
	if (t > 0.0)
	{
		float e = max(r, 0.0), end = clamp(s / max(px, 0.15) + 0.5, 0.0, 1.0);
		float lo = min(x0, x1) - soft, hi = max(x0, x1) + soft;
		if (r > 0.0) cov = clamp((min(hi, e) - max(lo, -e)) / (hi - lo), 0.0, 1.0) * end;
		if (e < px * 0.5) cov *= 1.0;
	}
	// seen along its axis: the thickest slice
	if (!blur)
	{
		float sb = L - min(p6.y, L * 0.5); vec3 v = b + d * sb - p0.xyz; float tb = dot(v, rd);
		if (tb > 0.0) { float rb = Rad(sb), hb = length(v - rd * tb); float c = clamp((rb - hb) / soft * 0.5 + 0.5, 0.0, 1.0); if (c > cov) cov = c; }
	}
	hot = 1.0 - smoothstep(p6.w, 1.05, hn / max(r, 0.05));

	vec2 g; float k = p8.x > 0.0 ? 0.75 + 0.5 * N1(s * 0.4 - p8.y * 33.0) : 1.0;
	if (blur)
	{
		// distance to the edge of the shape, > 0 outside: inside both long sides and the tip, with round corners, rounder where the swing came from
		float Rf = R * mix(1.0, p6.x, clamp(s / L, 0.0, 1.0)), way = length(b + d * L - p3.xyz - p4.xyz * L), end = clamp(s / max(px, 0.15) + 0.5, 0.0, 1.0);
		bool in_ = crossed && xa0 * xa1 < 0.0, now = abs(xa1) < abs(xa0);
		vec2 side = vec2(Rf) + abs(vec2(xa0, xa1)) * (in_ ? vec2(1.0) : now ? vec2(1.0, -1.0) : vec2(-1.0, 1.0)), C = vec2(Rf) + min(vec2(2.0, 0.6) * R, vec2(0.5, 0.3) * way);
		vec2 q0 = C.x - vec2(side.x, L - s), q1 = C.y - vec2(side.y, L - s);
		float sd = max(min(max(q0.x, q0.y), 0.0) + length(max(q0, 0.0)) - C.x, min(max(q1.x, q1.y), 0.0) + length(max(q1, 0.0)) - C.y);
		if (s < 0.0) sd = max(sd, hn - Rf);
		float still = t > 0.0 && r > 0.0 ? clamp((r - abs(x)) / soft * 0.5 + 0.5, 0.0, 1.0) * end : 0.0;
		cov = mix(still, t > 0.0 ? clamp(0.5 - sd / soft * 0.5, 0.0, 1.0) * end : 0.0, fan);
		hot = mix(hot, 1.0 - smoothstep(p6.w, 1.05, 1.0 + sd / Rf), fan);
		float h = max(sd, 0.0);
		g = mix(Halo(hn - R), vec2(max(p7.y, 1.5) * exp(-h / (0.95 * R)), 0.0) + Halo(h) * vec2(0.12, 0.45), fan);
	}
	else
		g = Halo(hn - R);
	if (drawn) { g.x = max(g.x, strokeGlow * p7.y * 0.9); g.y = max(g.y, strokeGlow * p7.w); }
	g *= k * p8.w;

	// what stands in front
	ivec2 ip = ivec2(gl_FragCoord.xy), hi2 = textureSize(t0, 0) - 1; float vc = 0.0, vg = 0.0;
	if (p8.z > 0.5) vc = vg = 1.0;
	else for (int i = 0; i < 5; i++)
	{
		float z = texelFetch(t0, clamp(ip + ivec2(i == 1 ? 1 : i == 2 ? -1 : 0, i == 3 ? 1 : i == 4 ? -1 : 0), ivec2(0), hi2), 0).r;
		float w = i == 0 ? 0.36 : 0.16;
		if (z < 0.3) continue;
		vec4 a = m0 * vec4(uv * 2.0 - 1.0, min(z, 0.999999) * 2.0 - 1.0, 1.0); float dist = z >= 0.999999 ? 1e6 : length(a.xyz / a.w - p0.xyz);
		vc += w * smoothstep(-0.7, 0.5, dist - tn); vg += w * smoothstep(-4.0 - hn, 3.0, dist - tn);
	}
	if (p10.z > 0.5)
	{	// how dense the light is, not how bright: the last picture step lets it cover what is behind it, so it looks the same in every room
		float h = max(hn - p1.w * mix(1.0, p6.x, clamp(s / L, 0.0, 1.0)), 0.0), inner = exp(-h / p7.x), f = (p7.y * inner + p7.w * exp(-h / p7.z)) * (1.0 - smoothstep(4.0, 6.0, h / p7.z));
		if (drawn) f = max(f, strokeGlow * 1.6);
		vec3 x = (p5.rgb * f + 0.12 * p7.y * inner) * (p8.w * vg) - log(1.0 - 0.997 * clamp(max(cov, stroke) * vc, 0.0, 1.0));
		o = vec4(p10.z > 1.5 ? pow(1.0 - exp(-x), vec3(2.2)) * p10.w : x, 0.0);
		return;
	}
	hot *= sqrt(clamp(cov, 0.0, 1.0));
	if (drawn) { if (stroke > cov) hot = 1.0; cov = max(cov, stroke * 0.92); }
	vec3 white = mix(vec3(1.0), p5.rgb, 0.10), deep = pow(p5.rgb, vec3(1.7));
	vec3 core = p9.w > 0.5 ? mix(vec3(1.6, 1.8, 2.1), vec3(0.0), hot) : mix(p5.rgb * 1.35 + 0.05, white, hot) * p5.w;
	if (p9.w < 0.5) core *= mix(1.0, 0.5, fan);	// a wide white shape: as bright as a thin one it would drown its rim in the glow of the lens
	cov *= vc;
	float over = p9.w > 0.5 ? 1.0 : min(cov * 1.5, 1.0);	// the rod hides what is behind it
	over = min(over, cov > 0.0 ? 1.0 : 0.0);
	o = vec4(core * min(cov * (drawn ? 1.0 : 1.5), 1.0) + ((p5.rgb + 0.01) * g.x + (deep + 0.004) * g.y) * (vg * (1.0 - 0.8 * cov)), p9.w > 0.5 ? cov : over);
}
)";

// where two blades meet. p0 eye p1 place, size  p2 colour, strength  p3 screen place, aspect, time
static const char* const fsClash = R"(
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz), v = p1.xyz - p0.xyz; float t = dot(v, rd);
	if (t < 1.0) discard;
	float h = length(v - rd * t);
	float z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r, vis = 1.0;
	if (z >= 0.3 && z < 0.999999) { vec4 a = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); vis = smoothstep(-14.0, 2.0, length(a.xyz / a.w - p0.xyz) - t); }
	float S = p1.w, core = 9.0 * exp(-h * h / (S * S * 0.40));	// a round ball of light that swallows both blades
	float halo = 1.15 * exp(-h / (S * 1.15)) + 0.20 / (1.0 + h * h / (S * S * 9.0)) * max(1.0 - h / 70.0, 0.0);
	vec2 e = (uv - p3.xy) * vec2(p3.z, 1.0);	// the lens: a faint blue line across
	float line = exp(-abs(e.y) * 260.0) * exp(-abs(e.x) * 5.0) * 0.16 * p3.w;
	o = vec4((vec3(core) + p2.rgb * halo + vec3(0.25, 0.45, 1.0) * line) * p2.w * vis, 0.0);
}
)";

// a spark: p1 head, thickness  p2 tail, heat
static const char* const fsSpark = R"(
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz);
	vec3 a = p1.xyz - p0.xyz, ab = p2.xyz - p1.xyz; float L = max(length(ab), 1e-3); vec3 d = ab / L;
	float k = dot(rd, d), s = clamp((k * dot(a, rd) - dot(a, d)) / max(1.0 - k * k, 1e-4), 0.0, L); vec3 v = a + d * s; float t = dot(v, rd);
	if (t < 1.0) discard;
	float h = length(v - rd * t), w = max(p1.w, p0.w * t * 0.6), z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r;
	if (z >= 0.3 && z < 0.999999) { vec4 b = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); if (length(b.xyz / b.w - p0.xyz) < t - 0.5) discard; }
	float c = exp(-h * h / (w * w)) * (p1.w / w) * (1.0 - 0.6 * s / L), g = 0.05 * exp(-h / 0.35);
	vec3 col = mix(vec3(1.0, 0.16, 0.02), vec3(1.0, 0.80, 0.52), smoothstep(0.05, 0.75, p2.w));
	o = vec4(col * (c * 14.0 + g) * p2.w, 0.0);
}
)";

// the Darksaber, walked to through its distance field. p0 eye, pixel  p1 base, half width  p2 direction, length  p3 p4 when the shutter opened
// p5 edge direction, brightness  p6 time, over everything, halo
static const char* const fsDark = R"(
uniform vec4 p5, p6;
float H1(float x) { float i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f); return mix(fract(sin(i * 91.7) * 43758.5453), fract(sin((i + 1.0) * 91.7) * 43758.5453), f); }
float H2(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); vec4 h = fract(sin(vec4(dot(i, vec2(127.1, 311.7)), dot(i + vec2(1.0, 0.0), vec2(127.1, 311.7)), dot(i + vec2(0.0, 1.0), vec2(127.1, 311.7)), dot(i + 1.0, vec2(127.1, 311.7)))) * 43758.5453); return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y); }
// the outline of the game's own picture (black_line): s along, y towards the back. the edge runs straight to the point, the back
// is cut away in one long slant over the last third and a short one at the tip. distance to it, < 0 inside
float Shape(vec2 q)
{
	float L = p2.w, W = p1.w;
	vec2 v[5] = vec2[5](vec2(0.0, -W), vec2(L, -W), vec2(0.962 * L, -0.08 * W), vec2(0.694 * L, W), vec2(0.0, W));
	float d = dot(q - v[0], q - v[0]), s = 1.0;
	for (int i = 0, j = 4; i < 5; j = i, i++)
	{
		vec2 e = v[j] - v[i], w = q - v[i], b = w - e * clamp(dot(w, e) / dot(e, e), 0.0, 1.0);
		d = min(d, dot(b, b));
		bvec3 c = bvec3(q.y >= v[i].y, q.y < v[j].y, e.x * w.y > e.y * w.x);
		if (all(c) || all(not(c))) s = -s;
	}
	return s * sqrt(d);
}
// how far a place on the blade is from its back
float Back(vec2 q)
{
	float L = p2.w, W = p1.w; vec2 a = vec2(0.694 * L, W), b = vec2(0.962 * L, -0.08 * W), e = b - a;
	return min(W - q.y, q.x > a.x ? abs(e.x * (q.y - a.y) - e.y * (q.x - a.x)) / length(e) : 1e3);
}
// nearest pass of the ray: distance, place on the blade, how far
float March(vec3 b, vec3 dir, vec3 rd, out vec3 P, out float T)
{
	vec3 e = normalize(p5.xyz - dir * dot(p5.xyz, dir)), f = cross(dir, e), ro = p0.xyz - b;
	vec3 O = vec3(dot(ro, dir), -dot(ro, e), dot(ro, f)), D = vec3(dot(rd, dir), -dot(rd, e), dot(rd, f));
	float k = dot(D.yz, D.yz), tc = k > 1e-5 ? -dot(O.yz, D.yz) / k : 0.0, h = 16.0 / sqrt(max(k, 0.02)), t = max(tc - h, 0.0), te = tc + h, best = 1e9; P = O; T = t;
	for (int i = 0; i < 40 && t < te; i++)
	{
		vec3 X = O + D * t; float s = Shape(X.xy), th = 0.24 * p1.w * clamp(-s / (0.6 * p1.w), 0.15, 1.0);	// thin towards the edges
		vec2 w = vec2(s, abs(X.z) - th); float dist = min(max(w.x, w.y), 0.0) + length(max(w, 0.0));
		if (dist < best) { best = dist; T = t; P = X; }
		if (dist < 0.008) break;
		t += max(dist * 0.85, 0.015);
	}
	return best;
}
// ray against the axis: s along the blade (not cut at its ends), t along the ray, x signed distance
void Line(vec3 b, vec3 d, vec3 rd, out float s, out float t, out float x)
{
	vec3 w = b - p0.xyz, c = cross(rd, d); float a = dot(rd, d), den = max(dot(c, c), 1e-7);
	s = (a * dot(w, rd) - dot(w, d)) / den;
	t = dot(w, rd) + s * a;
	x = dot(w, c) / sqrt(den);
}
void main()
{
	vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(q.xyz / q.w - p0.xyz), P; float T;
	float best = March(p1.xyz, p2.xyz, rd, P, T), px = p0.w * max(T, 1.0), solid = clamp(1.0 - (best - 0.012) / max(px, 0.02), 0.0, 1.0);
	float s = P.x, a = H1(s * 0.9 - p6.x * 23.0) * 0.6 + H1(s * 2.7 + p6.x * 41.0) * 0.4, inside = -Shape(P.xy);
	// the outline: a hard white line, a little of it runs into the black
	float line = (0.12 + 0.05 * a) * p1.w, rim = best > 0.02 ? exp(-max(best - 0.03, 0.0) / max((0.12 + 0.08 * a) * p1.w, px * 0.6)) : smoothstep(line + max(px, 0.02), line * 0.4, inside);
	float vein = abs(H2(vec2(s * 4.5 + floor(p6.x * 14.0) * 3.1, P.y * 2.2 / p1.w)) - 0.5);	// fine threads that grow out of the back
	rim = max(rim, solid * smoothstep(0.045, 0.0, vein) * smoothstep(0.75, 0.2, Back(P.xy) / p1.w) * 0.08 * clamp(0.10 * p1.w / px, 0.0, 1.0));
	float halo = (0.42 * exp(-max(best, 0.0) / 0.55) + 0.085 / (1.0 + best * best * 0.45) * smoothstep(9.0, 4.0, best)) * (0.85 + 0.3 * a);
	if (p6.w > 1.5) { solid = rim = halo = 0.0; best = 1e3; }	// the game's own picture is the blade, only the swing is missing
	// a swing (2026-12-31): all it passed while the shutter was open is black, with one white outline and a white glow around it
	if (p3.w > 0.5)
	{
		float W = p1.w, L = p2.w, way = length(p1.xyz + p2.xyz * L - p3.xyz - p4.xyz * L), fan = smoothstep(3.0 * W, 7.0 * W, way);	// slower than that it is the blade itself, a second outline beside it looked like a ghost
		float s0, t0_, x0, s1, t1, x1, u = 1.0; Line(p3.xyz, p4.xyz, rd, s0, t0_, x0); Line(p1.xyz, p2.xyz, rd, s1, t1, x1);
		u = clamp(x0 / (abs(x0 - x1) < 1e-4 ? 1e-4 : x0 - x1), 0.0, 1.0);
		float ua = 0.0, ub = 1.0, xa = x0, xb = x1;
		for (int i = 0; i < 5 && xa * xb < 0.0; i++)
		{
			u = clamp(ua + (ub - ua) * xa / (xa - xb), 0.0, 1.0); float si, ti, xi; Line(mix(p3.xyz, p1.xyz, u), normalize(mix(p4.xyz, p2.xyz, u)), rd, si, ti, xi);
			if (xi * xa > 0.0) { ua = u; xa = xi; } else { ub = u; xb = xi; }
		}
		float sf, tf, xf; Line(mix(p3.xyz, p1.xyz, u), normalize(mix(p4.xyz, p2.xyz, u)), rd, sf, tf, xf);
		bool crossed = x0 * x1 < 0.0;	// not where the ray runs along the blade, see the other blades
		if (crossed && abs(xf) > W + 0.3 * min(abs(x0), abs(x1))) { crossed = false; u = abs(x1) < abs(x0) ? 1.0 : 0.0; Line(mix(p3.xyz, p1.xyz, u), normalize(mix(p4.xyz, p2.xyz, u)), rd, sf, tf, xf); }
		vec2 side = vec2(W) + abs(vec2(x0, x1)) * (crossed ? vec2(1.0) : abs(x1) < abs(x0) ? vec2(1.0, -1.0) : vec2(-1.0, 1.0)), C = vec2(W) + min(vec2(1.6, 0.3) * W, vec2(0.5, 0.2) * way);
		vec2 q0 = C.x - vec2(side.x, L - sf), q1 = C.y - vec2(side.y, L - sf);
		float sd = max(min(max(q0.x, q0.y), 0.0) + length(max(q0, 0.0)) - C.x, min(max(q1.x, q1.y), 0.0) + length(max(q1, 0.0)) - C.y); sd = max(sd, -sf);
		if (tf > 1.0)
		{
			float b1 = H1(sf * 0.9 - p6.x * 29.0) * 0.6 + H1(sf * 2.7 + p6.x * 37.0) * 0.4, lw = (0.20 + 0.10 * b1) * W, pf = p0.w * tf;
			float in_ = clamp(0.5 - sd / max(pf, 0.02), 0.0, 1.0) * fan, edge = sd > 0.0 ? exp(-sd / max((0.16 + 0.10 * b1) * W, pf * 0.6)) : smoothstep(lw + max(pf, 0.02), lw * 0.4, -sd);
			float deep = fan * smoothstep(0.0, lw, -sd);	// the outline of the blade as it is now is not seen inside
			if (fan > 0.0 && sd < best) T = tf;
			rim = max(rim * (1.0 - deep), edge * fan); solid = max(solid, in_);
			halo = max(halo, fan * (0.95 * exp(-max(sd, 0.0) / (0.95 * W)) + 0.10 / (1.0 + sd * sd * 0.45) * smoothstep(9.0, 4.0, sd)) * (0.85 + 0.3 * b1));
		}
	}
	float vis = 1.0;
	if (p6.y < 0.5)
	{
		float z = texelFetch(t0, ivec2(gl_FragCoord.xy), 0).r; if (z < 0.3) discard;
		if (z < 0.999999) { vec4 c = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); vis = smoothstep(-0.8, 0.5, length(c.xyz / c.w - p0.xyz) - T); }
	}
	vec3 light = vec3(0.94, 0.97, 1.0) * rim * p5.w * 0.8 + vec3(0.72, 0.84, 1.0) * halo * p6.z * (1.0 - solid);
	if ((p6.w > 0.5 && p6.w < 1.5) || p6.w > 2.5) { o = vec4(0.0, 0.0, 0.0, solid * vis); return; }
	o = vec4(light * vis, max(solid, clamp(rim, 0.0, 1.0)) * vis);
}
)";
// the swing of a drawn style, a polygon on the screen. lp its outer edge lc its inner edge: place in pixels, 1 / distance, age
// p0 how many, size of the picture, units per pixel at distance 1   p1 p2 the blade, hilt and tip: place, 1 / distance, radius and taper
// p3 colour, strength   p4 halo as in the blade: reach and density, twice   p5 1 over the finished picture 2 light in it, what white is worth there, over everything, time
// p6 where the camera looks, rough edge   p7 eye
static const char* const fsSwing = R"(
uniform vec4 lp[16], lc[16], p5, p6, p7;
float N1(float x) { float i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f); return mix(fract(sin(i * 127.1) * 43758.5453), fract(sin((i + 1.0) * 127.1) * 43758.5453), f); }
vec2 P; float gH = 1e9, gW = 1.0, gAge = 0.0, gIn = 0.0;
void Edge(vec4 a, vec4 b, float inner)
{
	vec2 e = b.xy - a.xy; float t = clamp(dot(P - a.xy, e) / max(dot(e, e), 1e-6), 0.0, 1.0), w = mix(a.z, b.z, t), h = length(P - a.xy - e * t) * p0.w / w;
	if (h < gH) { gH = h; gW = w; gAge = mix(a.w, b.w, t); gIn = inner; }
}
float gFront = 0.0;
void Fill(vec3 a, vec3 b, vec3 c)
{
	vec2 u = b.xy - a.xy, v = c.xy - a.xy, q = P - a.xy; float d = u.x * v.y - u.y * v.x; if (abs(d) < 1e-5) return;
	float s = (q.x * v.y - q.y * v.x) / d, t = (u.x * q.y - u.y * q.x) / d;
	if (s >= 0.0 && t >= 0.0 && s + t <= 1.0) gFront = max(gFront, a.z + (b.z - a.z) * s + (c.z - a.z) * t);
}
vec2 Halo(float h) { h = max(h, 0.0); float i = exp(-h / p4.x); return vec2(p4.y * i + p4.w * exp(-h / p4.z), i) * (1.0 - smoothstep(4.0, 6.0, h / p4.z)); }
void main()
{
	P = uv * p0.yz; int n = int(p0.x);
	vec2 be = p2.xy - p1.xy; float bt = clamp(dot(P - p1.xy, be) / max(dot(be, be), 1e-6), 0.0, 1.0), bw = mix(p1.z, p2.z, bt);
	float blade = length(P - p1.xy - be * bt) * p0.w / bw - p1.w * mix(1.0, p2.w, bt);	// what the blade itself lights already
	for (int i = 0; i + 1 < n; i++)
	{
		Edge(lp[i], lp[i + 1], 0.0); Edge(lc[i], lc[i + 1], 1.0);
		Fill(lp[i].xyz, lc[i].xyz, lp[i + 1].xyz); Fill(lc[i].xyz, lc[i + 1].xyz, lp[i + 1].xyz);
	}
	Edge(lp[0], lc[0], 0.0); Edge(lp[n - 1], lc[n - 1], 0.0);
	float px = p0.w / gW, r = max(p1.w * mix(1.0, 0.35, gAge), 0.8 * px);
	if (p6.w > 0.0) { float f = floor(p5.w * 18.0) * 7.31 + gIn * 31.7, q = N1(gAge * 23.0 + f) * 0.65 + N1(gAge * 61.0 - f) * 0.35; r += p6.w * p1.w * smoothstep(0.03, 0.25, gAge) * (gIn > 0.5 ? 3.2 * q * q * q * 2.0 : q - 0.5); }	// a dry brush, drawn anew 18 times a second
	float sd = gFront > 0.0 ? -r : gH - r, w = gFront > 0.0 ? gFront : gW, cov = clamp(0.5 - sd / px, 0.0, 1.0);
	float vis = 1.0, soft = 1.0;
	if (p5.z < 0.5)
	{
		vec4 q = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); float t = 1.0 / (w * max(dot(normalize(q.xyz / q.w - p7.xyz), p6.xyz), 0.1));
		ivec2 ip = ivec2(uv * vec2(textureSize(t0, 0))), hi = textureSize(t0, 0) - 1; vis = soft = 0.0;
		for (int i = 0; i < 5; i++)
		{
			float z = texelFetch(t0, clamp(ip + ivec2(i == 1 ? 1 : i == 2 ? -1 : 0, i == 3 ? 1 : i == 4 ? -1 : 0), ivec2(0), hi), 0).r, k = i == 0 ? 0.36 : 0.16;
			if (z < 0.3) continue;
			vec4 a = m0 * vec4(uv * 2.0 - 1.0, min(z, 0.999999) * 2.0 - 1.0, 1.0); float d = z >= 0.999999 ? 1e6 : length(a.xyz / a.w - p7.xyz);
			vis += k * smoothstep(-0.7, 0.5, d - t); soft += k * smoothstep(-4.0 - max(sd, 0.0), 3.0, d - t);
		}
	}
	vec2 g = max(Halo(min(sd, blade)) - Halo(blade), vec2(0.0)) * mix(1.0, 0.75, gAge);
	vec3 x = (p3.rgb * g.x + 0.12 * p4.y * g.y) * (p3.w * soft) - log(1.0 - 0.997 * cov * vis);
	o = vec4(p5.x > 1.5 ? pow(1.0 - exp(-x), vec3(2.2)) * p5.y : 1.0 - exp(-x), 0.0);
}
)";
