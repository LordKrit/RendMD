/*
========================================================================
RendMD9 lightning (2026-12-31). The game draws force lightning as one flat line with the same picture all along it, with new kinks in
every frame (RT_ELECTRICITY). This path takes where those lines start and end and grows real bolts there: several strands from the
hand, forks that fork again, arcs that crawl over a wall or a body where they hit. Every piece is a round rod in the world with a hot
core and a glow, worked out per pixel, so it has depth, gets thicker up close and goes behind things. A strike stays for a moment and
writhes instead of being a new one in every frame, and it lights the room along its whole length like a saber blade.
Reference for the look: Battlefront II (2017), "Better Force lightning" by zatomos. Nothing of it is used here, only its pictures.
Included by tr_aaa.cpp after tr_aaa_saber.inl.
========================================================================
*/
struct rod_t { vec3_t a, b; float power, reach; };	// light along a line, in the places the saber blades leave free
static rod_t s_rod[8]; static int s_rods;

struct boltSeg_t { vec4_t a, b, hue, more; };		// ends with radius; colour, reach of the glow; brightness at a and b, no depth test, glow
static std::vector<boltSeg_t> s_boltSeg;
static const int BOLT_ROW = 256, BOLT_ROWS = 96, BOLT_MAX = BOLT_ROW * BOLT_ROWS;

struct strike_t
{
	int key; const shader_t* sh;
	vec3_t a, b, n; int hit;		// n: surface it hit. hit 0 nothing 1 world 2 somebody
	vec3_t hue; float radius, chaos;
	int born, seen, turn; uint32_t seed; int source; bool nearHack, tapered, burnt;
};
static void Burn(const vec3_t at, const vec3_t n, float size, float dark, int now);	// tr_aaa_burn.inl
static bool BurnTrace(const vec3_t from, const vec3_t to, vec3_t at, vec3_t n);
static void BurnAlong(const vec3_t from, const vec3_t tip, float size, float dark, int now);
static void DrawBurns(trRefdef_t* rd);
#ifdef REND2_SP
static void BodyBurn(const trRefdef_t* rd, const vec3_t from, const vec3_t victim, int now);
static void BodyBurns(const trRefdef_t* rd, int now);
#endif
struct boltBlade_t { vec3_t base, dir; float len; };
static std::vector<boltBlade_t> s_boltBlades; static const boltBlade_t* s_boltBlade[8];	// a lit blade the one who is hit holds in front of himself: the bolts go there
struct goal_t { vec3_t at, n; int hit; };
struct ground_t { float x; vec3_t to, n; bool ok, lit; int from, until; };	// a side bolt that found the floor or something near
struct channel_t { int born, life; uint32_t seed; vec3_t aim, n; int hit; bool first; ground_t g[2]; float c0; int burnt; };	// one bolt of the films. It lives much longer than a strike of the game
struct source_t	// a hand that throws lightning
{
	vec3_t at, hue; int seen, born, victimSeen; vec3_t victim, lastEnd; float floor, size, lit, radius; int turn;
	goal_t goal[3]; int goals; channel_t ch[3]; int spark, flash, caught; vec3_t lastAt; int burnt, scorched;
};
struct spark_t { vec3_t p, v, hue; int born; float life, floor, r; };
static std::vector<spark_t> s_sparks; static uint32_t s_sparkSeed = 1;
static std::vector<strike_t> s_strike;
/*
Lightning that somebody catches (Movie Duels, md_catch.cpp): the game marks the balls of it in his hands and the shockwave he throws back
with an RT_ELECTRICITY whose saberLength is -7000 - energy or -8000 - energy (0 to 1). shaderTime is the radius, for a wave shaderTexCoord[0]
how much of its time is over and axis[0] where it goes.
*/
struct ball_t { vec3_t at; float r, power; }; struct wave_t { vec3_t at, way; float r, power, over; };
static std::vector<ball_t> s_balls; static std::vector<wave_t> s_waves; static vec3_t s_catch[8][2]; static int s_catches[8];
static const vec3_t BALL_HUE = { 0.030f, 0.34f, 1.0f };
static source_t s_source[8];
static int s_boltTime; static int s_boltStyle;	// rmd_lightningStyle
static const int STRIKE_STAYS = 90;	// ms a long strike goes on after the game dropped it

static uint32_t BoltHash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static uint32_t BoltHash(const uint32_t a, const uint32_t b) { return BoltHash(a * 0x9e3779b9U ^ BoltHash(b + 0x632be5abU)); }
static float R01(const uint32_t h) { return (h & 0xffffff) * (1.0f / 16777216.0f); }
static float R11(const uint32_t h) { return R01(h) * 2.0f - 1.0f; }
// corners at whole x joined by straight lines: that is what makes it lightning. Every corner wanders with time
static float Kinks(const uint32_t seed, const float x, const float t)
{
	const float fx = floorf(x), ft = floorf(t), u = x - fx, v = t - ft, s = v * v * (3.0f - 2.0f * v);
	const auto at = [&](const int k) { const uint32_t h = BoltHash(seed, static_cast<uint32_t>(k)); return R11(BoltHash(h, static_cast<uint32_t>(static_cast<int>(ft)))) * (1.0f - s) + R11(BoltHash(h, static_cast<uint32_t>(static_cast<int>(ft) + 1))) * s; };
	return at(static_cast<int>(fx)) * (1.0f - u) + at(static_cast<int>(fx) + 1) * u;
}

static void BoltSeg(const vec3_t a, const vec3_t b, const float ra, const float rb, const float ia, const float ib, const vec3_t hue, const float glow, const bool nearHack)
{
	if (static_cast<int>(s_boltSeg.size()) >= BOLT_MAX) return;
	boltSeg_t s;
	VectorSet4(s.a, a[0], a[1], a[2], ra);
	VectorSet4(s.b, b[0], b[1], b[2], rb);
	VectorSet4(s.hue, hue[0], hue[1], hue[2], (1.1f + 2.4f * Q_max(ra, rb)) * glow);
	VectorSet4(s.more, ia, ib, (nearHack ? 1.0f : 0.0f) + 2.0f * s_boltStyle, glow);
	s_boltSeg.push_back(s);
}

// a ball of it (kind 1, b: time) or a wave (kind 2, b: where it goes)
static void BoltOrb(const int kind, const vec3_t at, const float r, const vec3_t b, const float i, const float x, const float glow)
{
	if (static_cast<int>(s_boltSeg.size()) >= BOLT_MAX) return;
	boltSeg_t s; VectorSet4(s.a, at[0], at[1], at[2], r); VectorSet4(s.b, b[0], b[1], b[2], r); VectorSet4(s.hue, BALL_HUE[0], BALL_HUE[1], BALL_HUE[2], (0.9f + 0.55f * r) * glow); VectorSet4(s.more, i, x, 8.0f * kind, glow);
	s_boltSeg.push_back(s);
}

// the same with round curves
static float Waves(const uint32_t seed, const float x, const float t)
{
	const float fx = floorf(x), ft = floorf(t), u = x - fx, v = t - ft, s = v * v * (3.0f - 2.0f * v), w = u * u * u * (u * (u * 6.0f - 15.0f) + 10.0f);
	const auto at = [&](const int k) { const uint32_t h = BoltHash(seed, static_cast<uint32_t>(k)); return R11(BoltHash(h, static_cast<uint32_t>(static_cast<int>(ft)))) * (1.0f - s) + R11(BoltHash(h, static_cast<uint32_t>(static_cast<int>(ft) + 1))) * s; };
	return 2.0f * (at(static_cast<int>(fx)) * u * (1.0f - w) + at(static_cast<int>(fx) + 1) * (u - 1.0f) * w);
}

/*
One bolt, in the shape Battlefront II paints them: a long round curve, and all along it tight little crinkles and barbs with a knot here
and there. forks end in the air, threads leave the bolt and come back to it. n: when not zero it hugs the surface it starts on.
*/
struct strand_t { float radius, power, wild; bool held; int forks; float glow; const float* n; int threads; float grow; float c0 = 0.0f, c1 = 1.0f; float calm = 1.0f; };	// c0 c1: the part of it that is there
static vec3_t s_boltEye; struct point_t { vec3_t p; }; static std::vector<point_t> s_boltPath[4];
static void Strand(const vec3_t a, const vec3_t b, const uint32_t seed, const strand_t& st, const vec3_t hue, const float t, const bool nearHack, const int depth)
{
	std::vector<point_t>& path = s_boltPath[Q_min(depth, 3)];
	vec3_t dir, rt, up; VectorSubtract(b, a, dir);
	const float len = VectorNormalize(dir);
	if (len < 0.5f || depth > 3) return;
	MakeNormalVectors(dir, rt, up);
	if (st.n) { VectorCopy(st.n, up); CrossProduct(dir, up, rt); VectorNormalize(rt); }
	const float R = st.radius, fine = Com_Clamp(0.55f, 1.6f, 0.55f + R * 1.1f) * Q_min(1.0f, len / 14.0f + 0.25f);
	const float wl0 = len * 0.52f, wl1 = Q_max(len * 0.19f, 6.0f), amp0 = Q_min(len * 0.150f, 52.0f) * st.wild, amp1 = Q_min(len * 0.085f, 20.0f) * st.wild;
	const float off0 = R01(BoltHash(seed, 77)), off1 = R01(BoltHash(seed, 78)), off2 = R01(BoltHash(seed, 79)) * 50.0f, tt = t + R01(BoltHash(seed, 99)) * 9.0f;
	const float flow = st.calm < 1.0f ? t * 46.0f : 0.0f, calm = st.calm;	// the bolts of the films last, and what they are made of runs to the target
	path.clear(); path.push_back({}); VectorCopy(a, path[0].p);
	vec3_t was; VectorCopy(a, was); float wasR = R * (1.0f - 0.55f * st.grow), wasI = st.power, s = 0.0f; int barb = -1;
	while (s < len)
	{
		const float away = Distance(was, s_boltEye);
		s += Com_Clamp(1.25f, 14.0f, away * 0.0052f); if (s > len - 0.4f) s = len;
		const float x = s / len, rest = len - s;
		const float e0 = Q_min(1.0f, s / (wl0 * 0.6f)) * (st.held ? Q_min(1.0f, rest / (wl0 * 0.6f)) : 1.0f), e1 = Q_min(1.0f, s / wl1) * (st.held ? Q_min(1.0f, rest / wl1) : 1.0f), e2 = Q_min(1.0f, s / 4.0f) * (st.held ? Q_min(1.0f, rest / 4.0f) : 1.0f);
		const float q = 0.5f + 0.5f * Kinks(BoltHash(seed, 50), s / 15.0f + off1, tt * 4.0f), knot = q * q * q * q * 2.6f * Q_min(1.0f, len / 30.0f);
		float o[3];
		for (int j = 0; j < 3; j++)
		{
			const uint32_t h = BoltHash(seed, j);
			o[j] = (j == 2 ? 0.0f : e0 * amp0 * Waves(h + 1, s / wl0 + off0 - flow * 0.35f / wl0, tt * 1.7f * calm)) + (j == 2 ? 0.5f : 1.0f) * e1 * amp1 * Waves(h + 2, s / wl1 + off1 - flow * 0.8f / wl1, tt * 4.0f * calm)
				+ e2 * (fine * (1.20f * Kinks(h + 3, (s + off2 - flow) / 3.1f, tt * 18.0f * calm) + 0.62f * Kinks(h + 4, (s + off2) / 1.5f, tt * 24.0f)) + (0.9f + 2.6f * knot) * Kinks(h + 5, (s + off2 - flow) / 6.2f, tt * 11.0f * calm));
		}
		vec3_t p; VectorMA(a, s + o[2], dir, p); VectorMA(p, o[0], rt, p); VectorMA(p, st.n ? fabsf(o[1]) * 0.35f + 0.15f : o[1], up, p);
		path.push_back({}); VectorCopy(p, path.back().p);
		const float in = x < st.c0 || x > st.c1 ? 0.0f : Q_min(st.c0 > 0.0f ? Q_min(1.0f, (x - st.c0) * len / 16.0f + 0.12f) : 1.0f, st.c1 < 1.0f ? Q_min(1.0f, (st.c1 - x) * len / 26.0f + 0.10f) : 1.0f);
		const bool scrap = st.c0 > 0.12f && st.c0 < 0.97f && x > st.c0 - 0.14f && x < st.c0 - 0.07f;	// torn off and left behind
		const float r = (scrap ? 0.45f : in) * R * (1.0f + 0.30f * Kinks(BoltHash(seed, 51), s / 9.0f, tt * 9.0f)) * (1.0f - 0.55f * st.grow + 1.1f * st.grow * x) * (st.held ? 1.0f : Q_min(1.0f, (1.0f - x) * 2.2f + 0.16f));
		const float I = st.power * (scrap ? 0.5f : 1.0f) * (st.held ? 1.0f : 1.0f - 0.75f * x * x);
		if (in <= 0.0f && !scrap) { VectorCopy(p, was); wasR = 0.02f; wasI = I; continue; }
		BoltSeg(was, p, wasR, r, wasI, I, hue, st.glow, nearHack);
		const int cell = static_cast<int>((s + off2) / 2.4f);
		if (away < 420.0f && cell != barb)
		{	// barbs
			barb = cell; const uint32_t h = BoltHash(BoltHash(seed, 2000 + cell), static_cast<uint32_t>(tt * 20.0f));
			if (R01(h) < 0.17f)
			{
				vec3_t q0; const float an = R01(BoltHash(h, 1)) * 6.283f, l = fine * (0.9f + 2.6f * R01(BoltHash(h, 2)));
				VectorMA(p, l * 0.9f * R11(BoltHash(h, 3)), dir, q0); VectorMA(q0, l * cosf(an), rt, q0); VectorMA(q0, l * (st.n ? 0.2f * fabsf(sinf(an)) : sinf(an)), up, q0);
				BoltSeg(p, q0, r * 0.55f, r * 0.22f, I * 0.8f, I * 0.35f, hue, st.glow * 0.6f, nearHack);
			}
		}
		VectorCopy(p, was); wasR = r; wasI = I;
	}
	if (depth >= 3) return;
	const int N = static_cast<int>(path.size()) - 1;
	for (int k = 0; k < st.threads; k++)
	{
		const uint32_t h = BoltHash(seed, 600 + k); const int i0 = static_cast<int>((k + 0.8f * R01(h)) / st.threads * 0.85f * N), i1 = Q_min(N, i0 + 3 + static_cast<int>((0.10f + 0.24f * R01(BoltHash(h, 1))) * N));
		if (i0 < st.c0 * N || i1 > st.c1 * N) continue;
		strand_t f = { Q_max(0.085f, R * 0.34f), st.power * 0.7f, 2.2f, true, 0, st.glow * 0.7f, st.n, 0, 0.0f }; f.calm = st.calm;
		vec3_t p0, p1; VectorCopy(path[i0].p, p0); VectorCopy(path[i1].p, p1);
		Strand(p0, p1, h, f, hue, t, nearHack, 3);
	}
	for (int k = 0; k < st.forks; k++)
	{
		const uint32_t h = BoltHash(seed, 700 + k); const float x = 0.12f + 0.82f * (k + R01(h)) / st.forks; const int i0 = static_cast<int>(x * N);
		const float an = R01(BoltHash(h, 1)) * 6.283f, off = 0.30f + 0.65f * R01(BoltHash(h, 2)), l = Com_Clamp(4.0f, 74.0f, len * (0.10f + 0.20f * R01(BoltHash(h, 3))) * (1.2f - 0.5f * x));
		vec3_t way, p0, e; VectorCopy(path[i0].p, p0);
		for (int j = 0; j < 3; j++) way[j] = dir[j] * (1.0f - off * 0.55f) + (rt[j] * cosf(an) + up[j] * (st.n ? 0.06f * fabsf(sinf(an)) : sinf(an))) * off;
		VectorNormalize(way); VectorMA(p0, l, way, e);
		if (x < st.c0 + 0.05f || x > st.c1 - 0.05f) continue;
		strand_t f = { Q_max(0.09f, R * 0.52f), st.power * 0.8f, 1.5f, false, l > 22.0f ? 1 : 0, st.glow * 0.8f, st.n, 0, 0.0f }; f.calm = st.calm;
		Strand(p0, e, h, f, hue, t, nearHack, depth + 1);
	}
}

// the colour of a bolt: from the name of its picture, or from what the effect says
static void BoltHue(const shader_t* sh, const byte* rgba, vec3_t out)
{
	static const struct { const char* key; vec3_t c; } hue[] = {
		{ "red",{ 1.0f, 0.045f, 0.030f } },{ "orange",{ 1.0f, 0.30f, 0.030f } },{ "yellow",{ 1.0f, 0.66f, 0.10f } },{ "green",{ 0.08f, 1.0f, 0.12f } },
		{ "purple",{ 0.46f, 0.085f, 1.0f } },{ "blue",{ 0.040f, 0.21f, 1.0f } },{ "shock",{ 0.16f, 0.42f, 1.0f } } };
	static const vec3_t blue[3] = { { 0.042f, 0.090f, 1.0f },{ 0.005f, 0.19f, 1.0f },{ 0.040f, 0.21f, 1.0f } };	// violet blue, cyan blue, blue
	const char* file = COM_SkipPath(const_cast<char*>(sh->name));
	VectorCopy(blue[s_boltStyle - 1], out);
	for (const auto& h : hue) if (Q_stristr(file, h.key)) { if (Q_stricmp(h.key, "blue")) VectorCopy(h.c, out); break; }
	const int hi = Q_max(rgba[0], Q_max(rgba[1], rgba[2])), lo = Q_min(rgba[0], Q_min(rgba[1], rgba[2]));
	if (hi - lo > 90)	// the effect colours it
		for (int i = 0; i < 3; i++) out[i] = 0.03f + 0.97f * powf(rgba[i] / static_cast<float>(hi), 2.2f);
}

// what stands at the end of a strike
static int BoltHit(const vec3_t from, const vec3_t dir, vec3_t at, vec3_t n)
{
	trace_t tr = {}; vec3_t a, b;
	VectorMA(from, -6.0f, dir, a); VectorMA(from, 10.0f, dir, b);
#ifdef REND2_SP
	ri.SV_Trace(&tr, a, nullptr, nullptr, b, ENTITYNUM_NONE, CONTENTS_SOLID | CONTENTS_BODY, G2_NOCOLLIDE, 0);
	const bool body = tr.fraction < 1.0f && (tr.contents & CONTENTS_BODY);
#else
	ri.CM_BoxTrace(&tr, a, b, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
	const bool body = false;
#endif
	if (tr.fraction >= 1.0f || tr.startsolid) return 0;
	VectorCopy(tr.endpos, at); VectorCopy(tr.plane.normal, n);
	return body ? 2 : 1;
}
static bool BoltTrace(const vec3_t from, const vec3_t to, vec3_t at, vec3_t n)
{
	trace_t tr = {};
#ifdef REND2_SP
	ri.SV_Trace(&tr, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	ri.CM_BoxTrace(&tr, from, to, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
#endif
	if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid) return false;
	VectorCopy(tr.endpos, at); VectorCopy(tr.plane.normal, n);
	return true;
}
static float BoltFloor(const vec3_t from)
{
	trace_t tr = {}; vec3_t b; VectorCopy(from, b); b[2] -= 110.0f;
#ifdef REND2_SP
	ri.SV_Trace(&tr, from, nullptr, nullptr, b, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	ri.CM_BoxTrace(&tr, from, b, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
#endif
	return tr.fraction < 1.0f ? tr.endpos[2] : -1e9f;
}

// arcs around somebody who is hit, and from him down to the floor
static void Electrocuted(const source_t& so, const float power, const float size, const float t, const uint32_t seed, const float few)
{
	const float* c = so.victim; const float R = 9.5f;
	const auto around = [&](const float an, const float z, vec3_t p) { VectorSet(p, c[0] + cosf(an) * R, c[1] + sinf(an) * R, c[2] + z); };
	for (int i = 0; i < 6; i++)
	{	// over the body, along a cylinder
		const float clock = t * 9.0f + i * 0.37f; const uint32_t h = BoltHash(seed + i * 131, static_cast<uint32_t>(clock)); const float life = clock - floorf(clock);
		if (R01(BoltHash(h, 90)) > few) continue;
		const float a0 = R01(h) * 6.283f, a1 = a0 + R11(BoltHash(h, 1)) * 2.6f, z0 = -20.0f + 44.0f * R01(BoltHash(h, 2)), z1 = Com_Clamp(-22.0f, 27.0f, z0 + R11(BoltHash(h, 3)) * 30.0f);
		vec3_t was; around(a0, z0, was);
		for (int k = 1; k <= 4; k++)
		{
			const float x = k / 4.0f; vec3_t p; around(a0 + (a1 - a0) * x + R11(BoltHash(h, 10 + k)) * 0.3f, z0 + (z1 - z0) * x + R11(BoltHash(h, 30 + k)) * 3.5f, p);
			const strand_t st = { 0.19f * size, power * (1.0f - 0.6f * life), 0.8f, true, 0, 0.8f, nullptr, 0, 0.0f };
			Strand(was, p, h + k, st, so.hue, t, false, 3); VectorCopy(p, was);
		}
	}
	for (int i = 0; i < 7; i++)
	{	// from the body down and away, those that find the floor end on it
		const float clock = t * 6.5f + i * 0.61f; const uint32_t h = BoltHash(seed + i * 719 + 5000, static_cast<uint32_t>(clock)); const float life = clock - floorf(clock);
		if (R01(BoltHash(h, 90)) > few * few) continue;
		const float an = R01(h) * 6.283f, far_ = 20.0f + 46.0f * R01(BoltHash(h, 1)); vec3_t a, b;
		const bool down = so.floor > -1e8f && i < 5;
		around(an + R11(BoltHash(h, 2)) * 0.5f, down ? -14.0f + 26.0f * R01(BoltHash(h, 3)) : 8.0f + 20.0f * R01(BoltHash(h, 3)), a);
		VectorSet(b, c[0] + cosf(an) * (R + far_), c[1] + sinf(an) * (R + far_), down ? so.floor + 0.4f : a[2] + 26.0f * R11(BoltHash(h, 4)) + 8.0f);
		if (!down)
		{	// over to whatever stands near
			vec3_t d, far2, n; VectorSubtract(b, a, d); VectorNormalize(d); VectorMA(a, 120.0f, d, far2);
			if (BoltTrace(a, far2, far2, n)) VectorCopy(far2, b);
		}
		const strand_t st = { 0.25f * size, power * (1.0f - 0.75f * life), 1.0f, false, 3, 0.85f, nullptr, 1, 0.0f };
		Strand(a, b, h, st, so.hue, t, false, 1);
	}
}

// white hot bits from where it hits: they fly off n, fall and jump once from the floor
static void Burst(const vec3_t at, const vec3_t n, const int count, const float speed, const float floor, const vec3_t hue, const int now)
{
	if (V(V_BOLTSPARKS) <= 0.0f) return;
	for (int i = 0; i < static_cast<int>(count * Q_min(3.0f, V(V_BOLTSPARKS))) && s_sparks.size() < 420; i++)
	{
		const uint32_t h = BoltHash(s_sparkSeed++); spark_t s; VectorCopy(at, s.p);
		for (int j = 0; j < 3; j++) s.v[j] = n[j] * 0.75f + 0.85f * R11(BoltHash(h, j));
		s.v[2] += 0.35f; VectorScale(s.v, speed * (0.25f + R01(BoltHash(h, 4)) * R01(BoltHash(h, 5)) * 1.6f), s.v);
		for (int j = 0; j < 3; j++) s.hue[j] = 0.72f + 0.28f * hue[j];
		s.born = now - static_cast<int>(12.0f * R01(BoltHash(h, 6))); s.life = 0.22f + 0.75f * R01(BoltHash(h, 7)) * R01(BoltHash(h, 8)); s.floor = floor; s.r = 0.055f + 0.07f * R01(BoltHash(h, 9));
		s_sparks.push_back(s);
	}
}
static void DrawSparks(const int now)
{
	const auto at = [](const spark_t& s, float t, vec3_t p)
	{
		const float G = 480.0f; float vz = s.v[2], z = s.p[2];
		if (s.floor > -1e8f && z > s.floor)
		{
			const float hit = (vz + sqrtf(Q_max(0.0f, vz * vz + 2.0f * G * (z - s.floor - 0.3f)))) / G;
			if (t > hit) { const float in = vz - G * hit; z = s.floor + 0.3f; vz = -0.38f * in; const float u = t - hit; z = Q_max(s.floor + 0.3f, z + vz * u - 0.5f * G * u * u); t = hit + u * 0.6f; p[0] = s.p[0] + s.v[0] * t; p[1] = s.p[1] + s.v[1] * t; p[2] = z; return; }
		}
		p[0] = s.p[0] + s.v[0] * t; p[1] = s.p[1] + s.v[1] * t; p[2] = z + vz * t - 0.5f * G * t * t;
	};
	s_sparks.erase(std::remove_if(s_sparks.begin(), s_sparks.end(), [&](const spark_t& s) { return now < s.born || (now - s.born) * 0.001f > s.life; }), s_sparks.end());
	for (const spark_t& s : s_sparks)
	{
		const float t = (now - s.born) * 0.001f, u = t / s.life; vec3_t a, b; at(s, Q_max(0.0f, t - 0.013f), a); at(s, t, b);
		BoltSeg(a, b, s.r * 0.5f, s.r, (1.0f - u) * 0.4f, (1.0f - u * u) * 1.25f, s.hue, 0.30f, false);
	}
}

static void Rod(trRefdef_t* rd, const vec3_t a, const vec3_t b, const float power, const float reach, const vec3_t hue)
{
	if (s_blades + s_rods >= 8 || power <= 0.0f) return;
	dlight_t* d = NewLight(rd); if (!d) return;
	rod_t& r = s_rod[s_rods++]; VectorCopy(a, r.a); VectorCopy(b, r.b); r.power = power; r.reach = reach;
	for (int j = 0; j < 3; j++) { d->origin[j] = 0.5f * (a[j] + b[j]); d->color[j] = hue[j] * 0.97f + 0.03f; }
	d->radius = reach; d->blade = s_blades + s_rods;
}

void R_AAA_Bolts(trRefdef_t* rd)
{
	if (rd->rdflags & RDF_NOWORLDMODEL) return;
	if (s_cubemapPass || (rd->rdflags & RDF_SKYBOXPORTAL)) { s_rods = 0; return; }
	s_rods = 0; s_boltSeg.clear(); s_boltStyle = static_cast<int>(Com_Clamp(1.0f, 3.0f, V(V_BOLTSTYLE)) + 0.5f); const bool film = s_boltStyle < 3; VectorCopy(rd->vieworg, s_boltEye);
	if (!s_active || V(V_BOLTS) <= 0.0f) { s_strike.clear(); DrawBurns(rd); return; }	// (wipes the marks)
	const int now = rd->time;
	DrawBurns(rd);
	const int frame = Com_Clampi(0, 100, now - s_boltTime);
	if (now < s_boltTime || now - s_boltTime > 1500) { s_strike.clear(); s_sparks.clear(); for (source_t& s : s_source) s.seen = s.victimSeen = -100000; }
	s_boltTime = now;
	const float size = Com_Clamp(0.2f, 4.0f, V(V_BOLTSIZE)), glowing = Com_Clamp(0.0f, 4.0f, V(V_BOLTGLOW)), light = Com_Clamp(0.0f, 4.0f, V(V_BOLTLIGHT));

	s_boltBlades.clear(); s_balls.clear(); s_waves.clear();
	for (int i = 0; i < rd->num_entities; i++)
	{
		const refEntity_t& e = rd->entities[i].e;
		if (e.reType != RT_SABER_GLOW && e.reType != RT_LINE) continue;
		const shader_t* sh = R_GetShaderByHandle(e.customShader); boltBlade_t b;
		if (!SaberPicture(sh)) continue;
		if (e.reType == RT_SABER_GLOW) { VectorCopy(e.origin, b.base); VectorCopy(e.axis[0], b.dir); b.len = e.saberLength; }
		else { if (!CoreShader(sh)) continue; VectorCopy(e.oldorigin, b.base); VectorSubtract(e.origin, e.oldorigin, b.dir); b.len = VectorNormalize(b.dir); }
		if (b.len > 12.0f && b.len < 200.0f) s_boltBlades.push_back(b);
	}
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* ent = &rd->entities[i]; const refEntity_t& e = ent->e;
		if (e.reType != RT_ELECTRICITY) continue;
		if (e.renderfx & RF_THIRD_PERSON) continue;
		ent->rmdHidden = 1;
		if (e.saberLength <= -7000.0f)
		{	// caught lightning
			if (e.saberLength > -7999.0f) { ball_t b; VectorCopy(e.origin, b.at); b.r = e.shaderTime; b.power = -7000.0f - e.saberLength; if (b.r > 0.05f) s_balls.push_back(b); }
			else { wave_t w; VectorCopy(e.origin, w.at); VectorCopy(e.axis[0], w.way); w.r = e.shaderTime; w.power = -8000.0f - e.saberLength; w.over = Com_Clamp(0.0f, 1.0f, e.shaderTexCoord[0]); if (w.r > 1.0f) s_waves.push_back(w); }
			continue;
		}
		const shader_t* sh = R_GetShaderByHandle(e.customShader);
		vec3_t way; VectorSubtract(e.oldorigin, e.origin, way);
		const float len = VectorNormalize(way);
		if (len < 1.0f || e.radius <= 0.0f || !(len < 20000.0f)) continue;
		const int key = e.frame ? e.frame : 1 + i;
		strike_t* s = nullptr;
		for (strike_t& k : s_strike) if (k.key == key && k.sh == sh) { s = &k; break; }
		if (!s)
		{
			if (s_strike.size() >= 64) continue;
			s_strike.push_back({}); s = &s_strike.back();
			s->key = key; s->sh = sh; s->born = now; s->seed = BoltHash(static_cast<uint32_t>(key), static_cast<uint32_t>(now)); s->source = -1;
			BoltHue(sh, e.shaderRGBA, s->hue);
#ifdef REND2_SP
			s->chaos = Com_Clamp(0.75f, 1.5f, 0.8f + 0.15f * e.angles[0]);
#else
			s->chaos = Com_Clamp(0.75f, 1.5f, 0.8f + 0.15f * e.axis[0][0]);
#endif
			s->nearHack = (e.renderfx & RF_DEPTHHACK) != 0; s->tapered = (e.renderfx & RF_TAPERED) != 0;
			vec3_t at; VectorCopy(e.oldorigin, at);
			s->hit = BoltHit(e.oldorigin, way, at, s->n);
			VectorCopy(e.oldorigin, s->b);
#ifdef REND2_SP
			if (len > 80.0f && s->hit != 2)
			{	// the game's line only ends at walls and goes through people. The bolts end at whoever is in the way (from a step before the hand, or it finds who throws it)
				trace_t tr = {}; vec3_t from; VectorMA(e.origin, 24.0f, way, from);
				ri.SV_Trace(&tr, from, nullptr, nullptr, e.oldorigin, ENTITYNUM_NONE, CONTENTS_SOLID | CONTENTS_BODY, G2_NOCOLLIDE, 0);
				if (tr.fraction < 1.0f && !tr.startsolid && (tr.contents & CONTENTS_BODY)) { s->hit = 2; VectorCopy(tr.endpos, s->b); VectorCopy(tr.endpos, at); VectorCopy(tr.plane.normal, s->n); }
			}
#endif
			if (len > 80.0f)
			{	// thrown from a hand: which one
				int best = -1, oldest = 0;
				for (int k = 0; k < 8; k++)
				{
					if (now - s_source[k].seen < 300 && Distance(s_source[k].at, e.origin) < 20.0f) { best = k; break; }
					if (s_source[k].seen < s_source[oldest].seen) oldest = k;
				}
				if (best < 0) { best = oldest; s_source[best] = {}; s_source[best].born = now; s_source[best].victimSeen = -100000; }
				source_t& so = s_source[best];
				if (now - so.seen > 130) { so.born = now; so.goals = 0; for (channel_t& c : so.ch) c.life = 0; }	// he starts again
				so.radius = e.radius; VectorCopy(s->hue, so.hue); so.size = Com_Clamp(0.5f, 1.8f, e.radius / 5.0f); s->source = best; s->turn = so.turn++;
				goal_t& g = so.goal[s->turn % 3]; VectorCopy(s->b, g.at); VectorCopy(s->n, g.n); g.hit = s->hit;
				if (!so.goals) for (goal_t& o : so.goal) o = g;	// the first one shows the way for all
				so.goals++;
				if (s->hit == 2)
				{
					if (now - so.victimSeen > 400 || Distance(so.victim, at) > 40.0f) { vec3_t c; VectorMA(at, 8.0f, way, c); VectorCopy(c, so.victim); so.floor = BoltFloor(c); if (so.floor > -1e8f) so.victim[2] = so.floor + 25.0f; }
					else { vec3_t c; VectorMA(at, 8.0f, way, c); for (int j = 0; j < 2; j++) so.victim[j] += (c[j] - so.victim[j]) * 0.5f; }
					so.victimSeen = now;
				}
			}
		}
		s->seen = now; VectorCopy(e.origin, s->a); s->radius = e.radius;
		if (s->source < 0) VectorCopy(e.oldorigin, s->b);	// bolted to something that moves
		else { s_source[s->source].seen = now; VectorCopy(e.origin, s_source[s->source].at); }
	}

	s_strike.erase(std::remove_if(s_strike.begin(), s_strike.end(), [&](const strike_t& s) { return now - s.seen > (s.source >= 0 ? STRIKE_STAYS : 45); }), s_strike.end());
	bool after = !s_sparks.empty(); for (const source_t& so : s_source) after |= now - so.seen < 1300;
	if (s_strike.empty() && !after && s_balls.empty() && s_waves.empty()) return;

	for (int k = 0; k < 8; k++)
	{
		s_boltBlade[k] = nullptr; s_catches[k] = 0; const source_t& so = s_source[k];
		for (const ball_t& b : s_balls)
		{	// somebody near the way of it catches it
			if (!so.goals || now - so.seen > 1000 || s_catches[k] >= 2) break;
			vec3_t way, d; VectorSubtract(so.goal[0].at, so.at, way); const float far_ = VectorNormalize(way); VectorSubtract(b.at, so.at, d); const float x = DotProduct(d, way); VectorMA(d, -x, way, d);
			if (x > 26.0f && x < far_ + 50.0f && VectorLength(d) < 30.0f + 0.15f * x) VectorCopy(b.at, s_catch[k][s_catches[k]++]);
		}
		if (s_catches[k]) { s_source[k].caught = now; continue; }
		if (now - so.victimSeen > 1300) continue;
		for (const ball_t& b : s_balls)
			if (s_catches[k] < 2 && fabsf(b.at[0] - so.victim[0]) < 42.0f && fabsf(b.at[1] - so.victim[1]) < 42.0f && fabsf(b.at[2] - so.victim[2]) < 52.0f) VectorCopy(b.at, s_catch[k][s_catches[k]++]);
		if (s_catches[k]) { s_source[k].caught = now; continue; }
		vec3_t to; VectorSubtract(so.at, so.victim, to); to[2] = 0.0f; VectorNormalize(to);
		for (const boltBlade_t& b : s_boltBlades)
		{
			vec3_t mid, d; VectorMA(b.base, 0.5f * b.len, b.dir, mid); VectorSubtract(mid, so.victim, d); const float front = DotProduct(d, to); d[2] *= 0.5f;
			if (front > 7.0f && VectorLength(d) < 42.0f) { s_boltBlade[k] = &b; break; }
		}
	}
	const float t = (now % 1000000) * 0.001f;
	float srcPower[8] = {}; vec3_t srcEnd[8] = {}; int srcHits[8] = {}; vec3_t loose[3] = {}; float looseP[3] = {}; vec3_t looseHue[3] = {};
	for (strike_t& s : s_strike)
	{
		const source_t* const so = s.source >= 0 ? &s_source[s.source] : nullptr;
		if (so && film) continue;	// those have bolts of their own, below
		vec3_t a, way, tip; VectorCopy(so ? so->at : s.a, a); VectorCopy(s.b, tip);
		const boltBlade_t* const blade = so && s.hit == 2 ? s_boltBlade[s.source] : nullptr;
		const bool caught = so && s_catches[s.source]; if (caught) VectorCopy(s_catch[s.source][s.seed % s_catches[s.source]], tip);
		if (blade) VectorMA(blade->base, blade->len * (0.12f + 0.80f * R01(BoltHash(s.seed, 61))), blade->dir, tip);
		VectorSubtract(tip, a, way);
		const float len = VectorNormalize(way), age = (now - s.born) * 0.001f, gone = (now - s.seen) / static_cast<float>(so ? STRIKE_STAYS : 45);
		if (len < 1.0f) continue;
		const float flick = 0.82f + 0.36f * R01(BoltHash(s.seed, static_cast<uint32_t>(now / 33)));
		const float power = (1.0f + 1.1f * expf(-age * 30.0f)) * (1.0f - gone) * (1.0f - gone) * flick;
		if (power < 0.03f) continue;
		// how thick: a strike of the game is 4 to 7 wide, most of that the soft edge of its picture
		const float R = Com_Clamp(0.12f, 1.0f, s.radius * 0.056f) * size * (so ? 1.0f : 0.55f), wild = s.chaos * (so ? 1.0f : 1.7f);
		const int strands = !so ? 1 : R01(BoltHash(s.seed, 3)) < 0.35f ? 3 : 2;
		vec3_t rt, up; MakeNormalVectors(way, rt, up);
		for (int k = 0; k < strands; k++)
		{
			const uint32_t h = BoltHash(s.seed, 40 + k); vec3_t from, to; VectorCopy(a, from); VectorCopy(tip, to);
			if (so) for (int j = 0; j < 3; j++) from[j] += R11(BoltHash(h, 5 + j)) * 1.7f;	// out of the fingers
			const float off = blade ? 0.3f : caught ? 1.0f : s.hit == 2 ? 6.0f : s.hit ? 5.0f : len * 0.085f, an = R01(BoltHash(h, 1)) * 6.283f, rr = k ? off * (0.35f + 0.65f * R01(BoltHash(h, 2))) : 0.0f;
			if (s.hit == 1) { vec3_t u, v; MakeNormalVectors(s.n, u, v); VectorMA(to, rr * cosf(an), u, to); VectorMA(to, rr * sinf(an), v, to); }
			else { VectorMA(to, rr * cosf(an), rt, to); VectorMA(to, rr * sinf(an) * (s.hit == 2 ? 2.0f : 1.0f), up, to); }
			const float share = k == 0 ? 1.0f : k == 1 ? 0.62f : 0.42f;
			strand_t st = { R * share, power * (0.62f + 0.38f * share), wild * (!so ? 0.8f : k ? 1.5f : 1.0f), s.hit != 0, so ? k == 0 ? 3 : 1 : len > 18.0f ? 2 : 1, glowing * (0.72f + 0.28f * share), nullptr, 1, 0.0f };
			if (so) { st.c1 = Com_Clamp(0.08f, 1.0f, (now - so->born + 12) / 110.0f); if (now - so->seen > 25) st.c0 = Com_Clamp(0.0f, 1.0f, (now - so->seen - 25) / 100.0f); }
			Strand(from, to, h, st, s.hue, t, s.nearHack, so ? 0 : 1);
		}
		if (s.hit == 1 && len > 30.0f && !caught)
		{	// it spreads over the wall
			vec3_t u, v; MakeNormalVectors(s.n, u, v);
			const uint32_t h0 = BoltHash(s.seed, 900 + (now - s.born) / 80);
			for (int k = 0; k < (so ? 4 : 2); k++)
			{
				const uint32_t h = BoltHash(h0, k); const float an = R01(h) * 6.283f, l = (so ? 12.0f : 5.0f) + (so ? 30.0f : 9.0f) * R01(BoltHash(h, 1)) ; vec3_t from, to;
				VectorMA(s.b, 0.3f, s.n, from); VectorMA(from, l * cosf(an), u, to); VectorMA(to, l * sinf(an), v, to);
				const strand_t st = { R * 0.55f, power * 0.8f, 1.1f, false, 2, glowing * 0.75f, s.n, 1, 0.0f };
				Strand(from, to, h, st, s.hue, t, s.nearHack, 1);
			}
			if (so && !s.burnt) { s.burnt = true; BurnAlong(so->at, s.b, 9.0f + 7.0f * R01(BoltHash(s.seed, 62)), 0.8f, now); }
			const vec3_t at = { s.b[0] + s.n[0] * 0.8f, s.b[1] + s.n[1] * 0.8f, s.b[2] + s.n[2] * 0.8f };
			if (so) BoltSeg(at, at, R * 1.6f, R * 1.6f, power * 0.9f, power * 0.9f, s.hue, glowing * 1.5f, s.nearHack);
		}
		if (so)
		{
			const int k = s.source; const float w = power;
			srcPower[k] += w; if (s.hit) srcHits[k]++;
			for (int j = 0; j < 3; j++) srcEnd[k][j] += tip[j] * w;
		}
		else
		{	// small ones (sparks, a droid, somebody who smokes): a soft light for each nest of them
			vec3_t mid; for (int j = 0; j < 3; j++) mid[j] = 0.5f * (a[j] + s.b[j]);
			for (int k = 0; k < 3; k++)
				if (looseP[k] <= 0.0f || Distance(loose[k], mid) < 60.0f)
				{
					const float w = power * Q_min(1.0f, len / 30.0f), sum = looseP[k] + w;
					for (int j = 0; j < 3; j++) { loose[k][j] = (loose[k][j] * looseP[k] + mid[j] * w) / Q_max(sum, 1e-4f); looseHue[k][j] = s.hue[j]; }
					looseP[k] = sum; break;
				}
		}
	}

	/*
	The films (watched frame by frame). Leaving the hand: a spurt at the fingers, half the way, all of it, in three pictures. Then two to
	four bolts that last, bend slowly and run to the target, each torn off and replaced now and then. Letting go: they come off the hand
	and are drawn along to the target in a quarter of a second, a scrap stays behind, and what glows there goes last.
	*/
	float rodFrom[8] = {}, rodTo[8]; for (float& x : rodTo) x = 1.0f;
	for (int k = 0; k < 8 && film; k++)
	{
		source_t& so = s_source[k]; const int quiet = now - so.seen;
		if (!so.goals || quiet > 1000) continue;
		const bool letGo = quiet > 40; const float leave = letGo ? Com_Clamp(0.0f, 1.0f, (quiet - 40) / 250.0f) : 0.0f;
		bool pair = false; for (int o = 0; o < 8; o++) pair |= o != k && now - s_source[o].seen < 400 && Distance(s_source[o].at, so.at) < 45.0f;
		const int count = pair ? 2 : 3; const float flick = 0.88f + 0.24f * R01(BoltHash(static_cast<uint32_t>(k), static_cast<uint32_t>(now / 40)));
		const float R = Com_Clamp(0.12f, 1.0f, so.radius * 0.056f) * size; float head = 0.0f, foot = 1.0f;
		for (int c = 0; c < count; c++)
		{
			channel_t& ch = so.ch[c]; goal_t goal = so.goal[c]; if (s_catches[k]) { goal.hit = 2; VectorCopy(s_catch[k][(c + k) % s_catches[k]], goal.at); } const boltBlade_t* const blade = goal.hit == 2 ? s_boltBlade[k] : nullptr;
			if (!letGo && (ch.life <= 0 || now >= ch.born + ch.life))
			{
				ch.first = ch.life <= 0; ch.born = ch.first ? so.born + c * 30 : now; ch.seed = BoltHash(BoltHash(static_cast<uint32_t>(so.born), k * 8 + c), static_cast<uint32_t>(ch.born)); ch.life = 300 + static_cast<int>(300.0f * R01(BoltHash(ch.seed, 1)));
				VectorCopy(goal.at, ch.aim); VectorCopy(goal.n, ch.n); ch.hit = goal.hit; ch.c0 = 0.0f;
				vec3_t d; VectorSubtract(goal.at, so.at, d); const float far_ = VectorNormalize(d);
				for (int i = 0; i < 2; i++)
				{	// is there something near for a side bolt
					ground_t& g = ch.g[i]; const uint32_t h = BoltHash(ch.seed, 20 + i); vec3_t o, w, e;
					g.x = 0.22f + 0.70f * R01(h); VectorMA(so.at, far_ * g.x, d, o);
					for (int j = 0; j < 3; j++) w[j] = R11(BoltHash(h, 2 + j)) + d[j] * 0.5f; w[2] = w[2] * 0.7f - 0.55f; VectorNormalize(w); VectorMA(o, 130.0f, w, e);
					g.ok = far_ > 60.0f && BoltTrace(o, e, g.to, g.n); g.lit = false; g.from = ch.born + 60 + static_cast<int>(R01(BoltHash(h, 7)) * ch.life * 0.6f); g.until = g.from + 110 + static_cast<int>(130.0f * R01(BoltHash(h, 8)));
				}
				if (goal.hit == 1) { vec3_t back; VectorMA(goal.at, 1.0f, goal.n, back); Burst(back, goal.n, 12, 170.0f, BoltFloor(back), so.hue, now); so.flash = now; }
			}
			const int age = now - ch.born; if (age < 0 || ch.life <= 0) continue;
			ch.hit = goal.hit;
			vec3_t want; VectorCopy(goal.at, want);
			if (blade) { const float u = 0.56f + 0.22f * Waves(ch.seed + 5, t * 3.0f, 0.0f) * (c ? 1.5f : 1.0f); VectorMA(blade->base, blade->len * u, blade->dir, want); }
			else if (goal.hit == 2) { want[2] = so.victim[2] + 15.0f * R11(BoltHash(ch.seed, 31)); want[0] += 4.0f * R11(BoltHash(ch.seed, 32)); want[1] += 4.0f * R11(BoltHash(ch.seed, 33)); }
			const bool caught = goal.hit == 2 && s_catches[k]; if (caught) VectorCopy(s_catch[k][(c + k) % s_catches[k]], want);	// into his hands
			const float pull = blade || caught ? 1.0f : 1.0f - expf(-frame / 45.0f); for (int j = 0; j < 3; j++) ch.aim[j] += (want[j] - ch.aim[j]) * pull;
			const float tear = Com_Clamp(0.0f, 1.0f, 1.0f - (ch.born + ch.life - now) / 150.0f), c0 = letGo ? Q_max(ch.c0, leave * leave * (3.0f - 2.0f * leave)) : tear * tear;
			if (!letGo) ch.c0 = c0;
			const float c1 = Com_Clamp(0.0f, 1.0f, (age + 10) / (ch.first ? 115.0f : 80.0f)); if (c0 >= 0.99f) continue;
			head = Q_max(head, c1); foot = Q_min(foot, c0);
			static const float thick[2][3] = { { 1.50f, 0.80f, 0.50f },{ 2.40f, 1.00f, 0.50f } }; const float T = thick[s_boltStyle - 1][(c + k) % count == 0 ? 0 : count == 2 ? 1 : c ? c : 1];
			const float power = flick * (1.0f + 0.7f * expf(-age / 45.0f)) * (T > 0.9f ? 1.0f : 0.8f); const bool big = T > 0.9f;
			vec3_t from; for (int j = 0; j < 3; j++) from[j] = so.at[j] + R11(BoltHash(ch.seed, 5 + j)) * 1.7f;
			strand_t st = { R * T, power, 1.0f, ch.hit != 0, big ? 3 : 2, glowing * (big ? 1.0f : 0.8f), nullptr, big ? 2 : 1, s_boltStyle == 1 ? 0.25f : 0.75f }; st.c0 = c0; st.c1 = c1; st.calm = 0.42f;
			Strand(from, ch.aim, ch.seed, st, so.hue, t, false, 0);
			static std::vector<point_t> path; path = s_boltPath[0]; const float len = Distance(from, ch.aim);
			for (ground_t& g : ch.g)
			{
				if (!g.ok || now < g.from || now > g.until || g.x < c0 || g.x > c1 || path.size() < 4) continue;
				vec3_t o; VectorCopy(path[static_cast<int>(g.x * (path.size() - 1))].p, o); if (Distance(o, g.to) > 165.0f) continue;
				const float in = Com_Clamp(0.1f, 1.0f, (now - g.from + 8) / 50.0f), out = Com_Clamp(0.0f, 1.0f, 1.0f - (g.until - now) / 70.0f);
				strand_t sg = { Q_max(0.12f, R * 0.62f), power * 0.9f, 1.2f, true, 1, glowing * 0.85f, nullptr, 1, 0.0f }; sg.c0 = out; sg.c1 = in; sg.calm = 0.6f;
				Strand(o, g.to, ch.seed + 77, sg, so.hue, t, false, 1);
				if (in < 1.0f) continue;
				if (!g.lit) { g.lit = true; BurnAlong(o, g.to, 6.0f + 5.0f * R01(BoltHash(ch.seed, 42)), 0.8f, now); vec3_t back; VectorMA(g.to, 1.0f, g.n, back); Burst(back, g.n, 10 + static_cast<int>(14.0f * R01(BoltHash(ch.seed, 41))), 190.0f, g.n[2] > 0.7f ? g.to[2] : BoltFloor(back), so.hue, now); so.flash = now; }
				vec3_t u, v; MakeNormalVectors(g.n, u, v);
				for (int i = 0; i < 2; i++)
				{	// and runs on over it
					const uint32_t h = BoltHash(ch.seed + 300 + i, static_cast<uint32_t>(now / 90)); const float an = R01(h) * 6.283f, l = 9.0f + 20.0f * R01(BoltHash(h, 1)); vec3_t a, e;
					VectorMA(g.to, 0.3f, g.n, a); VectorMA(a, l * cosf(an), u, e); VectorMA(e, l * sinf(an), v, e);
					const strand_t sa = { Q_max(0.1f, R * 0.4f), power * 0.75f * (1.0f - out), 1.1f, false, 1, glowing * 0.7f, g.n, 0, 0.0f };
					Strand(a, e, h, sa, so.hue, t, false, 1);
				}
			}
			if (ch.hit == 1 && c1 >= 1.0f)
			{	// over the wall
				if (now - ch.burnt > 90 || now < ch.burnt) { ch.burnt = now; BurnAlong(so.at, ch.aim, (big ? 13.0f : 9.0f) * (0.8f + 0.5f * R01(BoltHash(ch.seed, 43))), big ? 0.92f : 0.8f, now); }
				vec3_t u, v; MakeNormalVectors(ch.n, u, v);
				for (int i = 0; i < 3; i++)
				{
					const uint32_t h = BoltHash(ch.seed + 400 + i, static_cast<uint32_t>(now / 100)); const float an = R01(h) * 6.283f, l = 12.0f + 34.0f * R01(BoltHash(h, 1)); vec3_t a, e;
					VectorMA(ch.aim, 0.3f, ch.n, a); VectorMA(a, l * cosf(an), u, e); VectorMA(e, l * sinf(an), v, e);
					const strand_t sa = { Q_max(0.1f, R * 0.5f), power * 0.8f * (1.0f - c0), 1.1f, false, 2, glowing * 0.75f, ch.n, 1, 0.0f };
					Strand(a, e, h, sa, so.hue, t, false, 1);
				}
				BoltSeg(ch.aim, ch.aim, R * 2.2f, R * 2.2f, power * (1.0f - c0), power * (1.0f - c0), so.hue, glowing * 1.6f, false);
			}
			if (ch.hit && c1 >= 1.0f) srcHits[k]++;
			const float w = T * (len > 1.0f ? 1.0f : 0.0f);
			srcPower[k] += w; for (int j = 0; j < 3; j++) srcEnd[k][j] += ch.aim[j] * w;
		}
		if (srcPower[k] > 0.0f)
		{	// as the strikes of the other style count it
			const float w = srcPower[k], on = (letGo ? 1.0f - leave : 1.0f) * flick * 1.9f; for (int j = 0; j < 3; j++) srcEnd[k][j] *= on / w; srcPower[k] = Q_max(0.02f, on);
			rodFrom[k] = Q_min(foot, 0.9f); rodTo[k] = head;
		}
		// bits of him and of the blade
		const bool there = s_catches[k] || (so.goal[0].hit == 2 && now - so.victimSeen < 200);
		if (there && !letGo && head >= 1.0f && now >= so.spark)
		{
			const uint32_t h = BoltHash(static_cast<uint32_t>(now), 17 + k); vec3_t n, at; VectorSubtract(so.at, s_catches[k] ? s_catch[k][0] : so.victim, n); VectorNormalize(n);
			if (s_boltBlade[k]) VectorMA(s_boltBlade[k]->base, s_boltBlade[k]->len * 0.56f, s_boltBlade[k]->dir, at);
			else if (s_catches[k]) VectorMA(s_catch[k][h % s_catches[k]], 3.0f, n, at);
			else { VectorMA(so.victim, 9.0f, n, at); at[2] = so.victim[2] - 14.0f + 32.0f * R01(h); }
			Burst(at, n, 10 + static_cast<int>(34.0f * R01(BoltHash(h, 1)) * R01(BoltHash(h, 2))), 170.0f, so.floor, so.hue, now);
			so.spark = now + 140 + static_cast<int>(420.0f * R01(BoltHash(h, 3))); so.flash = now;
		}
	}

	// the hands, whoever is hit, and the light of it all
	int keep = 0;
	for (int i = 0; i < rd->num_dlights; i++)
	{	// the small light the game's effect brings along
		bool mine = false; for (int k = 0; k < 8; k++) mine |= srcPower[k] > 0.0f && !rd->dlights[i].blade && Distance(rd->dlights[i].origin, s_source[k].at) < 14.0f;
		if (!mine) rd->dlights[keep++] = rd->dlights[i];
	}
	rd->num_dlights = keep;
	for (int i = 0; i < rd->num_entities; i++)
	{	// and its flat flare in the hand
		trRefEntity_t* ent = &rd->entities[i]; if (ent->e.reType != RT_SPRITE || ent->rmdHidden) continue;
		for (int k = 0; k < 8; k++) if (srcPower[k] > 0.0f && Distance(ent->e.origin, s_source[k].at) < 14.0f) { const char* n = R_GetShaderByHandle(ent->e.customShader)->name; if (Q_stristr(n, "lightning") || Q_stristr(n, "flash") || Q_stristr(n, "glow")) ent->rmdHidden = 1; }
	}
	for (int k = 0; k < 8; k++)
	{
		source_t& so = s_source[k]; const int sinceHit = now - so.victimSeen; const float still = film && sinceHit > 200 && (!so.caught || now < so.caught || now - so.caught > 3000) ? Com_Clamp(0.0f, 1.0f, 1.0f - (sinceHit - 200) / 850.0f) : 0.0f;
		if (srcPower[k] <= 0.0f && still <= 0.0f) { so.lit = 0.0f; continue; }
		const float p = Q_min(1.35f, srcPower[k] * 0.55f), hand = film ? Com_Clamp(0.0f, 1.0f, 1.0f - (now - so.seen - 40) / 90.0f) : 1.0f;
		so.lit += (p - so.lit) * 0.5f;	// the room flickers less than the bolts
		const uint32_t seed = BoltHash(static_cast<uint32_t>(so.born), 31 + k);
		if (hand > 0.0f) BoltSeg(so.at, so.at, 0.9f * size * so.size, 0.9f * size * so.size, p * 0.9f * hand, p * 0.9f * hand, so.hue, glowing * 2.0f, false);
		for (int i = 0; i < 8 && hand > 0.3f; i++)
		{	// a web over the hand
			const float clock = t * 12.0f + i * 0.31f; const uint32_t h = BoltHash(seed + i * 57, static_cast<uint32_t>(clock)); vec3_t a, b;
			for (int j = 0; j < 3; j++) { a[j] = so.at[j] + 2.6f * R11(BoltHash(h, 10 + j)); b[j] = so.at[j] + (4.0f + 7.0f * R01(BoltHash(h, 4))) * R11(BoltHash(h, 20 + j)); }
			const strand_t st = { 0.13f * size, p, 1.6f, false, 1, glowing * 0.7f, nullptr, 0, 0.0f };
			Strand(a, b, h, st, so.hue, t, false, 2);
		}
		for (int o = 0; o < k; o++)
			if (hand > 0.3f && srcPower[o] > 0.0f && Distance(s_source[o].at, so.at) < 45.0f)
				for (int i = 0; i < 2; i++)	// and from one hand to the other
				{
					const uint32_t h = BoltHash(seed + i * 91 + 7, static_cast<uint32_t>(t * 9.0f + i * 0.5f));
					const strand_t st = { 0.15f * size, p * 0.9f, 1.5f, true, 1, glowing * 0.8f, nullptr, 1, 0.0f };
					if (R01(h) < 0.7f) Strand(so.at, s_source[o].at, h, st, so.hue, t, false, 1);
				}
#ifdef REND2_SP
		if (sinceHit < 200 && rodTo[k] >= 1.0f && srcPower[k] > 0.0f && !s_catches[k] && !s_boltBlade[k] && (!so.caught || now < so.caught || now - so.caught > 900))
		{	// it burns him, and the floor he stands on
			if (now - so.burnt > 320 || now < so.burnt) { so.burnt = now; BodyBurn(rd, so.at, so.victim, now); }
			if (now - so.scorched > 260 || now < so.scorched)
			{
				so.scorched = now; const uint32_t h = BoltHash(s_sparkSeed++, 55); const float an = R01(h) * 6.283f, far_ = 10.0f + 38.0f * R01(BoltHash(h, 1)); vec3_t a, b, at, n;
				VectorSet(a, so.victim[0] + cosf(an) * far_, so.victim[1] + sinf(an) * far_, so.victim[2] - 4.0f); VectorCopy(a, b); b[2] -= 70.0f;
				if (BurnTrace(a, b, at, n)) Burn(at, n, 4.5f + 4.5f * R01(BoltHash(h, 2)), 0.75f, now);
			}
		}
#endif
		const bool hitBody = sinceHit < 200 && rodTo[k] >= 1.0f && !s_catches[k] && (!so.caught || now < so.caught || now - so.caught > 900); const float pv = hitBody ? p : still;
		if ((hitBody || (still > 0.45f)) && s_boltBlade[k])
		{	// it crawls along the blade and jumps off it
			const boltBlade_t& b = *s_boltBlade[k]; vec3_t rt, up; MakeNormalVectors(b.dir, rt, up);
			for (int i = 0; i < 6; i++)
			{
				const float clock = t * 10.0f + i * 0.37f; const uint32_t h = BoltHash(seed + i * 211 + 900, static_cast<uint32_t>(clock)); const float u0 = R01(h), an = R01(BoltHash(h, 1)) * 6.283f; vec3_t a, e;
				if (R01(BoltHash(h, 90)) > (hitBody ? 1.0f : still)) continue;
				VectorMA(b.base, b.len * u0, b.dir, a);
				if (i < 3) { VectorMA(b.base, b.len * Com_Clamp(0.0f, 1.0f, u0 + 0.5f * R11(BoltHash(h, 2))), b.dir, e); }
				else { const float l = 7.0f + 15.0f * R01(BoltHash(h, 3)); VectorMA(a, l * cosf(an), rt, e); VectorMA(e, l * sinf(an), up, e); VectorMA(e, l * 0.6f * R11(BoltHash(h, 4)), b.dir, e); }
				const strand_t st = { 0.17f * size, pv, 1.6f, i < 3, i < 3 ? 1 : 2, glowing * 0.8f, nullptr, 0, 0.0f };
				Strand(a, e, h, st, so.hue, t, false, 1);
			}
			// the glare where it meets the blade, drawn out sideways by the lens
			const float I = pv * (0.85f + 0.3f * R01(BoltHash(seed, static_cast<uint32_t>(now / 40)))); vec3_t at, l, r; VectorMA(b.base, b.len * 0.56f, b.dir, at); VectorMA(at, 46.0f, rd->viewaxis[1], l); VectorMA(at, -46.0f, rd->viewaxis[1], r);
			BoltSeg(at, at, 0.75f * size, 0.75f * size, I, I, so.hue, glowing * 3.0f, false);
			BoltSeg(at, l, 0.02f, 0.02f, I * 0.22f, 0.0f, so.hue, glowing * 2.0f, false); BoltSeg(at, r, 0.02f, 0.02f, I * 0.22f, 0.0f, so.hue, glowing * 2.0f, false);
		}
		else if (hitBody || still > 0.0f) Electrocuted(so, film ? pv * 0.9f : p * 0.95f * Q_max(0.0f, 1.0f - sinceHit / 200.0f), size, t, seed, hitBody ? film ? 0.8f : 1.0f : 0.9f * still);
		if (srcPower[k] <= 0.0f) { if (still > 0.0f && light > 0.0f && r_dynamiclight->integer && !s_boltBlade[k]) { vec3_t up; VectorCopy(so.victim, up); up[2] += 22.0f; vec3_t lo; VectorCopy(so.victim, lo); Rod(rd, lo, up, 2500.0f * still * light * R01(BoltHash(seed, static_cast<uint32_t>(now / 70))), 150.0f, so.hue); } continue; }

		vec3_t end; VectorScale(srcEnd[k], 1.0f / srcPower[k], end);
		if (now - so.born < 60) VectorCopy(end, so.lastEnd);
		for (int j = 0; j < 3; j++) { so.lastEnd[j] += (end[j] - so.lastEnd[j]) * 0.4f; end[j] = so.lastEnd[j]; }
		if (light <= 0.0f || !r_dynamiclight->integer) continue;
		vec3_t w, tip; VectorSubtract(end, so.at, w); float len = Q_min(VectorNormalize(w), 420.0f); if (hitBody) len = Q_max(20.0f, Q_min(len, Distance(so.at, so.victim) - 24.0f)); VectorMA(so.at, len * rodTo[k], w, tip);
		vec3_t base; VectorMA(so.at, len * rodFrom[k], w, base); const float burst = 1.0f + 0.7f * Com_Clamp(0.0f, 1.0f, 1.0f - (now - so.flash) / 80.0f);	// the room flashes with every burst of sparks
		Rod(rd, base, tip, 30000.0f * so.lit * light * burst * Q_max(0.25f, rodTo[k] - rodFrom[k]), Q_max(420.0f, len * 1.1f), so.hue);	// along the bolts, as the sabers do it
		if ((srcHits[k] || hitBody) && rodTo[k] >= 1.0f)
		{	// the flash where it hits
			vec3_t at; if (hitBody && !s_boltBlade[k]) { VectorMA(so.victim, -30.0f, w, at); at[2] += 6.0f; } else VectorMA(end, -14.0f, w, at);	// well clear of him, or his own shadow blinks
			VectorMA(at, -6.0f, w, tip);
			Rod(rd, at, tip, 15000.0f * so.lit * light * burst, 260.0f, so.hue);
		}
	}
#ifdef REND2_SP
	BodyBurns(rd, now);
#endif
	if (!s_balls.empty())
	{	// what he holds: a ball of light with arcs all over it, and some that jump off
		vec3_t mid = {}; float sum = 0.0f; const vec3_t clock = { t, 0.0f, 0.0f };
		for (size_t i = 0; i < s_balls.size(); i++)
		{
			const ball_t& b = s_balls[i]; const uint32_t seed = BoltHash(4711, static_cast<uint32_t>(i)); const float I = (0.70f + 0.35f * b.power) * (0.92f + 0.16f * R01(BoltHash(seed, static_cast<uint32_t>(now / 40)))), r = b.r * size * (1.0f + 0.05f * Waves(seed, t * 5.0f, 0.0f));
			BoltOrb(1, b.at, r, clock, I, b.power, glowing);
			const auto dir = [](const uint32_t h, vec3_t d) { const float z = R11(h), an = R01(BoltHash(h, 1)) * 6.283f, q = sqrtf(Q_max(0.0f, 1.0f - z * z)); VectorSet(d, q * cosf(an), q * sinf(an), z); };
			for (int j = 0; j < 9; j++)
			{
				const float c = t * (j < 5 ? 8.0f : 6.0f) + j * 0.37f; const uint32_t h = BoltHash(seed + j * 131, static_cast<uint32_t>(c)); const float life = c - floorf(c); vec3_t d0, d1, a, e;
				dir(h, d0); dir(BoltHash(h, 9), d1); VectorMA(b.at, r * 1.02f, d0, a);
				if (j < 5) { for (int k = 0; k < 3; k++) d1[k] = d0[k] + 0.9f * d1[k]; VectorNormalize(d1); VectorMA(b.at, r * 1.10f, d1, e); }
				else { for (int k = 0; k < 3; k++) d1[k] = d0[k] + 0.6f * d1[k]; VectorNormalize(d1); VectorMA(b.at, r + (3.0f + 9.0f * R01(BoltHash(h, 3))) * (0.5f + b.power), d1, e); }
				const strand_t st = { Com_Clamp(0.05f, 0.20f, 0.035f * r + 0.03f) * size, I * (1.0f - 0.7f * life), 1.2f, j < 5, j < 5 ? 0 : 1, glowing * 0.6f, nullptr, 0, 0.0f };
				Strand(a, e, h, st, BALL_HUE, t, false, 2);
			}
			const float w = (0.35f + b.power) * r; for (int k = 0; k < 3; k++) mid[k] += b.at[k] * w; sum += w;
		}
		if (light > 0.0f && r_dynamiclight->integer && sum > 0.0f)
		{
			VectorScale(mid, 1.0f / sum, mid); vec3_t up; VectorCopy(mid, up); up[2] += 3.0f;
			Rod(rd, mid, up, Q_min(16000.0f, 1500.0f + 2100.0f * sum) * light * (0.9f + 0.2f * R01(BoltHash(77, static_cast<uint32_t>(now / 50)))), 300.0f, BALL_HUE);
		}
	}
	for (const wave_t& w : s_waves)
	{	// what he throws back: a shell that flies apart, torn by arcs
		const float u = w.over, I = (1.0f - u) * (1.0f - u) * (0.65f + 0.6f * w.power); if (I < 0.01f) continue;
		BoltOrb(2, w.at, w.r, w.way, I, u, glowing);
		const uint32_t seed = BoltHash(static_cast<uint32_t>(static_cast<int>(w.at[0] * 7.0f + w.at[1] * 13.0f)), 5); vec3_t rt, up; MakeNormalVectors(w.way, rt, up);
		for (int j = 0; j < 22 && u < 0.8f; j++)
		{
			const uint32_t h = BoltHash(seed, j); const float an = R01(h) * 6.283f, open = 0.10f + 1.25f * R01(BoltHash(h, 1)); vec3_t d, a, e, n;
			for (int k = 0; k < 3; k++) d[k] = w.way[k] * cosf(open) + (rt[k] * cosf(an) + up[k] * sinf(an)) * sinf(open);
			VectorMA(w.at, w.r * (0.25f + 0.55f * u), d, a); VectorMA(w.at, w.r * (0.80f + 0.25f * R01(BoltHash(h, 2))), d, e);
			vec3_t wall; if (BoltTrace(w.at, e, wall, n)) { VectorCopy(wall, e); if (u < 0.45f && j % 3 == 0) BurnAlong(w.at, e, 9.0f, 0.8f, now); if (Distance(w.at, a) > Distance(w.at, e) - 4.0f) continue; }
			const strand_t st = { (0.16f + 0.30f * R01(BoltHash(h, 3)) * (0.5f + w.power)) * size, I * 1.15f, 1.2f, false, 2, glowing * 0.8f, nullptr, 1, 0.3f };
			Strand(a, e, h, st, BALL_HUE, t, false, 1);
		}
		static int burst = -1000; if (u < 0.12f && now - burst > 400) { burst = now; Burst(w.at, w.way, 40, 420.0f, BoltFloor(w.at), BALL_HUE, now); }
		if (light > 0.0f && r_dynamiclight->integer) { vec3_t p, q; VectorMA(w.at, Q_min(30.0f, w.r * 0.2f), w.way, p); VectorMA(w.at, Q_min(120.0f, w.r * 0.6f), w.way, q); Rod(rd, p, q, 52000.0f * (0.4f + w.power) * (1.0f - u) * (1.0f - u) * light, 620.0f, BALL_HUE); }
	}
	DrawSparks(now);
	for (int k = 0; k < 3 && light > 0.0f && r_dynamiclight->integer; k++)
		if (looseP[k] > 0.05f) { vec3_t up; VectorCopy(loose[k], up); up[2] += 2.0f; Rod(rd, loose[k], up, 6000.0f * Q_min(1.0f, looseP[k] * 0.5f) * light, 150.0f, looseHue[k]); }
}

// every piece is a flat card around its rod as the camera sees it, the rod itself is worked out per pixel
// t1 the pieces, vp view projection, p0 eye, units per pixel at distance 1   p1 1 / aspect, scale of the projection, two pixels
static const char* const vsBolt = R"(
uniform sampler2D t1;
uniform vec4 p0, p1;
uniform mat4 vp;
out vec2 uv;
flat out vec4 A, B, C, D;
void main()
{
	int s = gl_VertexID / 6, c = gl_VertexID % 6; ivec2 at = ivec2((s % 256) * 4, s / 256);
	A = texelFetch(t1, at, 0); B = texelFetch(t1, at + ivec2(1, 0), 0); C = texelFetch(t1, at + ivec2(2, 0), 0); D = texelFetch(t1, at + ivec2(3, 0), 0);
	if (D.z > 15.0)
	{	// a wave: the camera may be in it
		vec2 q = vec2(c == 1 || c == 2 || c == 4 ? 1.0 : -1.0, c == 2 || c == 4 || c == 5 ? 1.0 : -1.0); gl_Position = vec4(q, 0.0, 1.0); uv = q * 0.5 + 0.5; return;
	}
	vec4 a = vp * vec4(A.xyz, 1.0), b = D.z > 7.0 ? a : vp * vec4(B.xyz, 1.0); const float n = 2.0;
	gl_Position = vec4(2.0, 2.0, 2.0, 1.0); uv = vec2(0.0);
	if (a.w < n && b.w < n) return;
	if (a.w < n) a = mix(a, b, (n - a.w) / (b.w - a.w)); else if (b.w < n) b = mix(b, a, (n - b.w) / (a.w - b.w));
	vec2 k = vec2(1.0 / p1.x, 1.0), sa = a.xy / a.w * k, sb = b.xy / b.w * k, d = sb - sa; float l = length(d);
	d = l > 1e-5 ? d / l : vec2(1.0, 0.0);
	float reach = max(A.w, B.w) + C.w * 3.2, ra = reach * p1.y / a.w + p1.z, rb = reach * p1.y / b.w + p1.z;
	bool end = c == 1 || c == 2 || c == 4; float side = c == 2 || c == 4 || c == 5 ? 1.0 : -1.0;
	vec2 q = (end ? sb + d * rb : sa - d * ra) + vec2(-d.y, d.x) * side * (end ? rb : ra);
	gl_Position = vec4(q / k, 0.0, 1.0); uv = q / k * 0.5 + 0.5;
}
)";
// t0 depth   m0 inverse view projection   o the bolt itself, o1 the coloured light that the wide glow is made of. The brightest piece
// wins at every pixel (GL_MAX): joints do not show, and a bundle does not burn out to one white patch
static const char* const fsBolt = R"(
flat in vec4 A, B, C, D;
layout(location = 1) out vec4 o1;
float Cell(vec3 p) { p = fract(p * 0.3183099 + vec3(0.11, 0.17, 0.13)); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float Noise(vec3 p)
{
	vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(Cell(i), Cell(i + vec3(1, 0, 0)), f.x), mix(Cell(i + vec3(0, 1, 0)), Cell(i + vec3(1, 1, 0)), f.x), f.y),
		mix(mix(Cell(i + vec3(0, 0, 1)), Cell(i + vec3(1, 0, 1)), f.x), mix(Cell(i + vec3(0, 1, 1)), Cell(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
// thin bright threads where the noise crosses its middle
float Threads(vec3 p) { float n = Noise(p) * 0.65 + Noise(p * 2.3 + 5.0) * 0.35; return exp(-abs(n - 0.5) * 34.0); }
void Orb(vec3 rd)
{
	vec3 w = p0.xyz - A.xyz; float R = A.w, b = dot(rd, w), h2 = max(dot(w, w) - b * b, 0.0), h = sqrt(h2), x = h / R, I = D.x, px = p0.w * max(-b, 1.0) / R;
	float z = texelFetch(t0, clamp(ivec2(gl_FragCoord.xy), ivec2(0), textureSize(t0, 0) - 1), 0).r, there = 1e6;
	if (z < 0.999999) { vec4 q = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); there = length(q.xyz / q.w - p0.xyz); }
	float in_ = sqrt(max(R * R - h2, 0.0));
	if (D.z < 15.0)
	{	// the ball
		if (b > 0.0) discard;
		float vis = smoothstep(-0.9 * R - 1.0, 0.25 * R, there + b), veil = smoothstep(-3.0 - R, 2.0, there + b), t = B.x;
		vec3 n = (w + rd * (-b - in_)) / R;
		float body = 1.0 - smoothstep(0.94 - px, 1.03 + px, x), rim = smoothstep(0.35, 0.97, x) * body, core = exp(-x * x * (9.0 - 4.0 * D.y));
		float th = Threads(n * 2.6 + vec3(0.0, t * 1.7, t * 0.9)) + 0.6 * Threads(n.zxy * 4.1 - vec3(t * 2.3, 0.0, t * 1.1));
		float y = max(h - R, 0.0) / C.w, edge = clamp(1.0 - y / 3.2, 0.0, 1.0), halo = (exp(-1.7 * y) * 0.9 + 0.25 / (1.0 + 3.0 * y * y)) * edge * edge * D.w * mix(0.12, 1.0, smoothstep(0.80, 1.06, x));
		vec3 c = vec3(0.80, 1.0, 1.0) * core * 1.15 + vec3(0.015, 0.30, 0.78) * body * 0.30 + vec3(0.03, 0.55, 1.0) * rim * 0.42 + vec3(0.45, 0.92, 1.0) * th * body * (0.22 + 0.45 * x);
		o = vec4((c * vis + vec3(0.030, 0.40, 1.0) * halo * 0.75 * veil) * I, 1.0);
		o1 = vec4(C.rgb * (body * vis * 0.20 + core * vis * 0.5 + 0.12 * halo * veil) * I * 1.6 / (1.0 + 0.28 * R), 1.0);
		return;
	}
	vec3 sum = vec3(0.0); float glow = 0.0, age = D.y;
	float q0 = exp(-max(h - R, 0.0) / (2.0 + R * 0.02)) * (b < 0.0 ? 1.0 : 0.0);	// the edge of it against the air
	if (h < R) for (int i = 0; i < 2; i++)
	{
		float t = -b + (i == 0 ? -in_ : in_); if (t < 2.0) continue;
		vec3 n = (w + rd * t) / R; float vis = smoothstep(-4.0, 4.0, there - t) * smoothstep(4.0, 40.0, t), on = mix(0.14, 1.0, smoothstep(-0.35, 0.55, dot(n, B.xyz)));
		float rim = pow(1.0 - abs(dot(n, rd)), 3.0), th = Threads(n * 3.4 + age * 1.3) + 0.5 * Threads(n.yzx * 7.0 - age * 2.0);
		float m = (0.012 + rim * 0.70 + th * (0.05 + 0.40 * rim)) * on * vis;
		sum = max(sum, mix(vec3(0.05, 0.50, 1.0), vec3(0.75, 1.0, 1.0), clamp(rim * 0.8 + th * 0.35, 0.0, 1.0)) * m); glow = max(glow, m);
	}
	else if (b < 0.0 && -b < there) { float on = mix(0.14, 1.0, smoothstep(-0.35, 0.55, dot((w - rd * b) / max(h, 1.0), B.xyz))); sum = vec3(0.10, 0.60, 1.0) * q0 * 0.55 * on; glow = q0 * 0.3 * on; }
	if (there < 1e5)
	{	// the ring where it runs over the floor and everything else
		vec3 v = p0.xyz + rd * there - A.xyz; float far_ = length(v), d = far_ - R, on = mix(0.14, 1.0, smoothstep(-0.35, 0.55, dot(v / max(far_, 1.0), B.xyz)));
		float ring = (exp(-abs(d) / (1.6 + R * 0.012)) + (d < 0.0 ? 0.14 * exp(d / (6.0 + R * 0.06)) : 0.0)) * on * smoothstep(10.0, 60.0, there);
		ring *= 0.55 + 0.9 * Noise(v * 0.16 + age * 3.0); sum = max(sum, mix(vec3(0.04, 0.46, 1.0), vec3(0.8, 1.0, 1.0), clamp(ring * 0.8, 0.0, 1.0)) * ring * 0.9); glow = max(glow, ring * 0.5);
	}
	o = vec4(sum * I, 1.0); o1 = vec4(C.rgb * glow * I * 0.7, 1.0);
}
void main()
{
	vec4 f = m0 * vec4(uv * 2.0 - 1.0, 1.0, 1.0); vec3 rd = normalize(f.xyz / f.w - p0.xyz);
	if (D.z > 7.0) { Orb(rd); return; }
	vec3 u = B.xyz - A.xyz, w = p0.xyz - A.xyz; float a = dot(u, u), b = dot(u, rd), d = dot(u, w), e = dot(rd, w), den = a - b * b;
	float s = den > 1e-5 ? clamp((d - b * e) / den, 0.0, 1.0) : 0.0, t = max(b * s - e, 0.0);
	if (a > 1e-6) s = clamp((d + b * t) / a, 0.0, 1.0);	// the near end counts when the nearest place lies behind it
	t = max(b * s - e, 0.0);
	float h = length(w + rd * t - u * s), r = mix(A.w, B.w, s), I = mix(D.x, D.y, s), px = p0.w * max(t, 1.0);
	if (t < 1.5) discard;
	float rr = max(r, px * 0.85), thin = sqrt(r / rr);	// far away: never thinner than a pixel, but dimmer
	float cov = 1.0 - smoothstep(rr * 0.55 - px * 0.3, rr + px * 0.6, h), hot = 1.0 - smoothstep(0.30, 1.05, h / rr);
	float x = h / C.w, edge = clamp(1.0 - x / 3.2, 0.0, 1.0), halo = (exp(-1.9 * x) + 0.22 / (1.0 + 3.0 * x * x)) * edge * edge * D.w;
	float z = texelFetch(t0, clamp(ivec2(gl_FragCoord.xy), ivec2(0), textureSize(t0, 0) - 1), 0).r, vc = 1.0, vg = 1.0;
	if (fract(D.z * 0.5) < 0.25 && z < 0.999999)
	{
		vec4 q = m0 * vec4(uv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0); float there = length(q.xyz / q.w - p0.xyz);
		vc = smoothstep(-1.0, 0.3, there - t); vg = smoothstep(-3.0 - h, 2.0, there - t);
	}
	vec3 close = C.rgb; float style = floor(D.z * 0.5);
	if (C.b > 0.8 && C.r < 0.2) close += (style < 1.5 ? vec3(0.10, 0.13, 0.0) : style < 2.5 ? vec3(0.0, 0.40, 0.0) : vec3(0.0, 0.26, 0.0)) * exp(-0.9 * x);	// the glow near a blue bolt: lilac, cyan
	vec3 core = mix(close * 1.6 + 0.10, style < 1.5 ? vec3(1.0, 0.95, 1.0) : style < 2.5 ? vec3(1.0, 0.97, 0.80) : vec3(1.0), hot);
	o = vec4((core * cov * vc * 1.35 + (close + 0.012) * halo * 0.85 * vg) * I * thin, 1.0);
	o1 = vec4((C.rgb + 0.015) * (cov * vc + 0.25 * halo * vg) * I * thin * (0.6 + r), 1.0);
}
)";
// the finished lightning over a picture: t0 itself t1 its light, smaller and smaller   p0 1 / size, brightness, glow
static const char* const fsBoltOver = R"(
vec3 Soft(float l)
{
	vec2 s = exp2(l) * p0.xy; vec3 c = textureLod(t1, uv, l).rgb * 4.0;
	c += (textureLod(t1, uv + vec2(s.x, 0), l).rgb + textureLod(t1, uv - vec2(s.x, 0), l).rgb + textureLod(t1, uv + vec2(0, s.y), l).rgb + textureLod(t1, uv - vec2(0, s.y), l).rgb) * 2.0;
	c += textureLod(t1, uv + s, l).rgb + textureLod(t1, uv - s, l).rgb + textureLod(t1, uv + vec2(s.x, -s.y), l).rgb + textureLod(t1, uv + vec2(-s.x, s.y), l).rgb;
	return c / 16.0;
}
void main()
{
	vec3 c = textureLod(t0, uv, 0.0).rgb, g = Soft(1.0) * 0.55 + Soft(2.0) * 0.60 + Soft(3.0) * 0.55 + Soft(4.0) * 0.50 + Soft(5.0) * 0.45;
	g *= p0.w; g /= 1.0 + 0.55 * max(g.r, max(g.g, g.b));	// many bolts behind each other: still bolts, not one white patch
	o = vec4((c + g) * p0.z, 0.0);
}
)";
