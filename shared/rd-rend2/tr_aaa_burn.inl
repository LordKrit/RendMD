/*
========================================================================
RendMD9: what force lightning leaves behind (2027-01-01). Where a bolt of tr_aaa_bolt.inl touches a wall or the floor it burns a mark:
soot with fine branches that ran out over the surface, as lightning draws them, and embers in those branches that glow for a second or
two. A place that is held under fire gets darker and stays hot. Whoever is hit gets burns on his body, where the bolts really go in.
The pictures are made here when the renderer starts, no pack is needed. The game's own small marks fly at random in front of the
hand, they are left out while these are on (R_AAA_HidePoly, R_AAA_HideGore).
rmd_lightningMarks (how dark, 0 = off: the game's own), rmd_lightningMarksTime (seconds on walls and floors)
Included by tr_aaa.cpp after tr_aaa_bolt.inl.
========================================================================
*/
static const int BURN_MAX = 72, BURN_KINDS = 3;
struct burn_t
{
	vec3_t at, n; float size, dark, heat; int born, hot, kind;
	std::vector<polyVert_t> v; std::vector<int> parts;	// cut to the walls it lies on: how many corners each piece has
};
static std::vector<burn_t> s_burns; static char s_burnMap[MAX_QPATH]; static int s_burnTime;
static struct { int when; vec3_t from, at; bool ember; float size; int entity; } s_bodyBurn[8];	// a body burn is soot and, a picture later, its embers

static bool BurnsOn() { return s_active && V(V_BOLTS) > 0.0f && V(V_BOLTMARKS) > 0.0f; }
static bool GameBurn(const shader_t* sh) { return Q_stristr(sh->name, "burnmarks/lightningburn") != nullptr; }
bool R_AAA_HideGore(const shader_t* sh) { return BurnsOn() && GameBurn(sh); }

// the pictures: kind 0 to 2 soot (in the alpha), 3 to 5 the embers that go with it. size x size, 4 bytes
void R_AAA_BurnPicture(const int kind, const int size, byte* out)
{
	static std::vector<float> soot, hot; static int made = -1;	// both of a pair come from the same walk
	const int k = kind % BURN_KINDS; const float N = static_cast<float>(size), c = N * 0.5f;
	if (made != k + size * 8)
	{
		made = k + size * 8; soot.assign(static_cast<size_t>(size) * size, 0.0f); hot = soot;
		uint32_t seed = BoltHash(7919, k); const auto rnd = [&]() { return R01(seed = BoltHash(seed + 0x9e3779b9U)); };
		const auto stamp = [&](const float x, const float y, const float w, const float heat, const float dark)
		{	// a dot of a branch: the burnt line, its heat, and the soot around it
			const float wide = w * 3.2f + N * 0.005f; const int r = static_cast<int>(wide * 2.0f) + 1;
			for (int j = Q_max(0, static_cast<int>(y) - r); j <= Q_min(size - 1, static_cast<int>(y) + r); j++)
				for (int i = Q_max(0, static_cast<int>(x) - r); i <= Q_min(size - 1, static_cast<int>(x) + r); i++)
				{
					const float d2 = (i - x) * (i - x) + (j - y) * (j - y), line = expf(-d2 / (w * w)); const size_t q = static_cast<size_t>(j) * size + i;
					hot[q] = Q_max(hot[q], line * heat); soot[q] = Q_max(soot[q], Q_max(line, 0.34f * expf(-d2 / (wide * wide))) * dark);
				}
		};
		struct walk_t { float x, y, a, len, w; int depth; };
		std::vector<walk_t> todo; const int arms = 7 + static_cast<int>(rnd() * 4.0f); float turn = rnd() * 6.283f;
		for (int i = 0; i < arms; i++)
		{
			turn += 6.283f / arms * (0.6f + 0.8f * rnd()); const float l = N * (0.20f + 0.26f * rnd() * rnd() + 0.05f * rnd());
			todo.push_back({ c + cosf(turn) * N * 0.035f, c + sinf(turn) * N * 0.035f, turn, l, N * (0.0046f + 0.0042f * rnd()), 0 });
		}
		while (!todo.empty())
		{
			walk_t w = todo.back(); todo.pop_back(); const float all = w.len, step = Q_max(0.8f, N / 512.0f * 1.2f); const float straight = w.a; float next = all * (0.12f + 0.2f * rnd());
			for (float s = 0.0f; s < all; s += step)
			{
				const float u = s / all, edge = Com_Clamp(0.0f, 1.0f, (0.485f * N - sqrtf((w.x - c) * (w.x - c) + (w.y - c) * (w.y - c))) / (0.06f * N)); if (edge <= 0.0f) break;
				if (rnd() < 0.16f) w.a += (rnd() * 2.0f - 1.0f) * 0.75f;	// lightning goes in short straight pieces
				w.a += (straight - w.a) * 0.045f;
				w.x += cosf(w.a) * step; w.y += sinf(w.a) * step;
				const float thin = (1.0f - u * 0.75f); stamp(w.x, w.y, Q_max(0.55f, w.w * thin), (1.0f - 0.8f * u) * edge * (w.depth ? 0.72f : 1.0f), (1.0f - 0.45f * u) * edge * (w.depth ? 0.88f : 1.0f));
				if (s > next && w.depth < 3)
				{
					next = s + all * (0.07f + 0.16f * rnd()); const float side = rnd() < 0.5f ? -1.0f : 1.0f;
					todo.push_back({ w.x, w.y, w.a + side * (0.45f + 0.65f * rnd()), (all - s) * (0.30f + 0.45f * rnd()), w.w * thin * 0.72f, w.depth + 1 });
				}
			}
		}
		// where it went in: a burnt spot with a ragged edge, and a haze of soot around
		const uint32_t rag = BoltHash(seed, 3);
		for (int j = 0; j < size; j++) for (int i = 0; i < size; i++)
		{
			const float x = i + 0.5f - c, y = j + 0.5f - c, r = sqrtf(x * x + y * y) / N, an = atan2f(y, x) / 6.2832f; const size_t q = static_cast<size_t>(j) * size + i;
			const auto ring = [&](const uint32_t h, const int n) { const float f = (an + 0.5f) * n, fl = floorf(f); const float u = f - fl, e = u * u * (3.0f - 2.0f * u); const int i0 = static_cast<int>(fl) % n; return R11(BoltHash(h, i0)) * (1.0f - e) + R11(BoltHash(h, (i0 + 1) % n)) * e; };
			const float grain = R11(BoltHash(BoltHash(rag, i / 2), j / 2)), wob = 1.0f + 0.30f * ring(rag, 9) + 0.16f * ring(rag + 1, 23) + 0.07f * ring(rag + 2, 61);
			const float pit = expf(-powf(r / (0.085f * wob), 2.6f)), haze = 0.60f * expf(-powf(r / (0.150f * wob), 2.0f)) + 0.14f * expf(-powf(r / 0.30f, 2.0f));
			float d = 1.0f - (1.0f - soot[q]) * (1.0f - 0.97f * pit) * (1.0f - haze * (1.0f + 0.22f * grain));
			d *= Com_Clamp(0.0f, 1.0f, (0.495f - r) / 0.05f);
			soot[q] = Com_Clamp(0.0f, 1.0f, d); hot[q] = Com_Clamp(0.0f, 1.0f, powf(Q_max(hot[q], expf(-powf(r / (0.042f * wob), 2.0f)) * (0.85f + 0.15f * grain)), 1.5f));
		}
	}
	for (size_t q = 0; q < soot.size(); q++)
	{
		byte* p = out + q * 4;
		if (kind < BURN_KINDS) { p[0] = 7; p[1] = 5; p[2] = 4; p[3] = static_cast<byte>(soot[q] * 255.0f + 0.5f); }
		else { p[0] = p[1] = p[2] = static_cast<byte>(hot[q] * 255.0f + 0.5f); p[3] = 255; }
	}
	if (kind == BURN_KINDS * 2 - 1) { made = -1; soot = {}; hot = {}; }
}

// the world between two places. false: nothing there, or a door or a box, which would leave its mark behind in the air
static bool BurnTrace(const vec3_t from, const vec3_t to, vec3_t at, vec3_t n)
{
	trace_t tr = {};
#ifdef REND2_SP
	ri.SV_Trace(&tr, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
	if (tr.entityNum != ENTITYNUM_WORLD) return false;
#else
	ri.CM_BoxTrace(&tr, from, to, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
#endif
	if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid || (tr.surfaceFlags & (SURF_SKY | SURF_NOIMPACT | SURF_NOMARKS))) return false;
	VectorCopy(tr.endpos, at); VectorCopy(tr.plane.normal, n);
	return VectorLength(n) > 0.5f;
}

static void Burn(const vec3_t at, const vec3_t n, const float size, const float dark, const int now)
{
	if (!BurnsOn() || !tr.world) return;
	for (burn_t& b : s_burns)
		if (Distance(b.at, at) < b.size * 0.42f && DotProduct(b.n, n) > 0.7f && b.size > size * 0.6f)
		{	// the same place again: deeper, and hot
			b.hot = now; b.heat = Q_min(1.0f, b.heat + 0.3f); b.dark = Q_min(1.0f, b.dark + 0.10f * dark); b.born = now - Q_min(now - b.born, 200);
			return;
		}
	if (s_burns.size() >= BURN_MAX)
	{	// the oldest makes room
		size_t old = 0; for (size_t i = 1; i < s_burns.size(); i++) if (s_burns[i].hot < s_burns[old].hot) old = i;
		s_burns.erase(s_burns.begin() + old);
	}
	s_burns.push_back({}); burn_t& b = s_burns.back(); const uint32_t h = BoltHash(s_sparkSeed++, 77);
	VectorCopy(at, b.at); VectorCopy(n, b.n); b.size = size * (0.85f + 0.35f * R01(h)); b.dark = Com_Clamp(0.0f, 1.0f, dark); b.heat = 1.0f; b.born = b.hot = now; b.kind = BoltHash(h, 1) % BURN_KINDS;
	vec3_t u, w, x, y, pts[4], in; MakeNormalVectors(n, u, w); const float an = R01(BoltHash(h, 2)) * 6.283f;
	for (int j = 0; j < 3; j++) { x[j] = u[j] * cosf(an) + w[j] * sinf(an); y[j] = w[j] * cosf(an) - u[j] * sinf(an); }
	CrossProduct(x, y, in); if (DotProduct(in, n) > 0.0f) VectorScale(y, -1.0f, y);	// (the corners have to run clockwise around the normal, or nothing is inside)
	for (int j = 0; j < 3; j++)
	{
		pts[0][j] = at[j] - b.size * x[j] - b.size * y[j]; pts[1][j] = at[j] + b.size * x[j] - b.size * y[j];
		pts[2][j] = at[j] + b.size * x[j] + b.size * y[j]; pts[3][j] = at[j] - b.size * x[j] + b.size * y[j];
	}
	VectorScale(n, -20.0f, in);
	static vec3_t buf[640]; static markFragment_t part[128];
	const int models = r_marksOnTriangleMeshes->integer; r_marksOnTriangleMeshes->integer = 1;	// baked models and uneven ground burn as well. So few marks a second cost nothing there
	const int parts = R_MarkFragments(4, pts, in, 640, buf[0], 128, part);
	r_marksOnTriangleMeshes->integer = models;
	for (int i = 0; i < parts; i++)
	{
		const int c = Q_min(part[i].numPoints, 10); if (c < 3) continue;
		vec3_t way = {};	// no smears down the sides of things, and not on their backs
		for (int j = 1; j + 1 < c; j++) { vec3_t e, f, g; VectorSubtract(buf[part[i].firstPoint + j], buf[part[i].firstPoint], e); VectorSubtract(buf[part[i].firstPoint + j + 1], buf[part[i].firstPoint], f); CrossProduct(f, e, g); VectorAdd(way, g, way); }
		if (VectorNormalize(way) <= 0.0f || DotProduct(way, n) < 0.35f) continue;
		for (int j = 0; j < c; j++)
		{
			polyVert_t v = {}; vec3_t d; VectorMA(buf[part[i].firstPoint + j], 0.11f, n, v.xyz); VectorSubtract(v.xyz, at, d);
			v.st[0] = 0.5f + DotProduct(d, x) * 0.5f / b.size; v.st[1] = 0.5f + DotProduct(d, y) * 0.5f / b.size; b.v.push_back(v);
		}
		b.parts.push_back(c);
	}
	if (b.parts.empty()) s_burns.pop_back();	// (nothing that takes a mark: glass, a model)
}
// where a bolt from a hand meets the wall: its tip drifts while the hand turns, so look once more
static void BurnAlong(const vec3_t from, const vec3_t tip, const float size, const float dark, const int now)
{
	if (!BurnsOn()) return;
	vec3_t d, to, at, n; VectorSubtract(tip, from, d); if (VectorNormalize(d) < 1.0f) return; VectorMA(tip, 20.0f, d, to);
	if (BurnTrace(from, to, at, n) && Distance(at, tip) < 40.0f) Burn(at, n, size, dark, now);
}

#ifdef REND2_SP
// somebody who is hit: a burn on the spot of his body the bolt goes into
static void BodyBurn(const trRefdef_t* rd, const vec3_t from, const vec3_t victim, const int now)
{
	const uint32_t h = BoltHash(s_sparkSeed++, 99); int slot = 0;
	for (int i = 0; i < 8; i++) if (now < s_bodyBurn[i].when || s_bodyBurn[i].when < s_bodyBurn[slot].when) slot = i;
	auto& b = s_bodyBurn[slot]; b.when = now; b.ember = false; b.size = 5.5f + 4.0f * R01(BoltHash(h, 1)); b.entity = -1;
	VectorCopy(from, b.from); VectorCopy(victim, b.at); b.at[2] += 11.0f + 17.0f * R11(BoltHash(h, 2)); b.at[0] += 4.5f * R11(BoltHash(h, 3)); b.at[1] += 4.5f * R11(BoltHash(h, 4));
	float best = 34.0f;
	for (int i = 0; i < rd->num_entities; i++)
	{
		const refEntity_t& e = rd->entities[i].e;
		if (e.reType != RT_MODEL || !e.ghoul2 || (e.renderfx & RF_THIRD_PERSON) || !e.ghoul2->IsValid() || e.ghoul2->size() < 1) continue;
		const model_t* m = R_GetModelByHandle((*e.ghoul2)[0].mModel); if (!m || m->type != MOD_MDXM || !Q_stristr(m->name, "models/players/")) continue;
		const float flat = sqrtf((e.origin[0] - victim[0]) * (e.origin[0] - victim[0]) + (e.origin[1] - victim[1]) * (e.origin[1] - victim[1]));
		if (flat < best && fabsf(e.origin[2] - victim[2]) < 60.0f) { best = flat; b.entity = i; }
	}
	if (b.entity < 0) b.when = -100000;
}
static void BodyBurns(const trRefdef_t* rd, const int now)
{
	for (auto& b : s_bodyBurn)
	{
		if (b.when != now && !(b.ember && now > b.when && now - b.when < 200)) continue;
		if (!b.ember)
		{	// (the list of things is a new one in every picture: what it was is found again by its place)
			if (b.entity < 0 || b.entity >= rd->num_entities) continue;
		}
		else
		{
			float best = 40.0f; b.entity = -1;
			for (int i = 0; i < rd->num_entities; i++)
			{
				const refEntity_t& e = rd->entities[i].e; if (e.reType != RT_MODEL || !e.ghoul2 || (e.renderfx & RF_THIRD_PERSON) || !e.ghoul2->IsValid() || e.ghoul2->size() < 1) continue;
				const model_t* m = R_GetModelByHandle((*e.ghoul2)[0].mModel); if (!m || m->type != MOD_MDXM || !Q_stristr(m->name, "models/players/")) continue;
				const float flat = sqrtf((e.origin[0] - b.at[0]) * (e.origin[0] - b.at[0]) + (e.origin[1] - b.at[1]) * (e.origin[1] - b.at[1])); if (flat < best && fabsf(e.origin[2] - b.at[2]) < 70.0f) { best = flat; b.entity = i; }
			}
			if (b.entity < 0) { b.when = -100000; continue; }
		}
		const refEntity_t& e = rd->entities[b.entity].e;
		SSkinGoreData g; memset(static_cast<void*>(&g), 0, sizeof(g));
		g.growDuration = -1; g.goreScaleStartFraction = 1.0f; g.frontFaces = true; g.useTheta = true; g.theta = 6.283f * R01(BoltHash(static_cast<uint32_t>(b.at[2] * 97.0f)));
		g.depthStart = -1000.0f; g.depthEnd = 1000.0f; g.currentTime = now; g.entNum = ENTITYNUM_NONE; g.SSize = g.TSize = b.size;
		g.lifeTime = b.ember ? 950 : 25000; g.fadeOutTime = b.ember ? 1500 : 7000;	// (embers: never white, glowing down from the start)
		 g.fadeRGB = b.ember;
		g.shader = tr.burnShader[b.ember ? 7 : 6]->index;
		VectorCopy(e.modelScale, g.scale); VectorSubtract(b.at, b.from, g.rayDirection); VectorNormalize(g.rayDirection); VectorCopy(b.at, g.hitLocation); VectorCopy(e.origin, g.position);
		g.angles[YAW] = atan2f(e.axis[0][1], e.axis[0][0]) * 180.0f / M_PI;
		G2API_AddSkinGore(*e.ghoul2, g);
		b.ember = !b.ember; if (!b.ember) b.when = -100000;
	}
}
#endif

// into the scene, cooling and fading. first of all a new map or a loaded game: clean walls
static void DrawBurns(trRefdef_t* rd)
{
	const int now = rd->time;
	if (!BurnsOn() || !tr.world || now < s_burnTime || Q_stricmp(s_burnMap, tr.world->name))
	{
		s_burns.clear(); for (auto& b : s_bodyBurn) { b.when = -100000; b.ember = false; }
		Q_strncpyz(s_burnMap, tr.world ? tr.world->name : "", sizeof(s_burnMap));
	}
	s_burnTime = now;
	if (s_burns.empty() || !tr.burnShader[0]) return;
	const float life = Com_Clamp(2.0f, 600.0f, V(V_BOLTMARKSTIME)) * 1000.0f, much = Com_Clamp(0.0f, 2.0f, V(V_BOLTMARKS));
	const int before = r_numpolys; const burn_t* lamp[2] = {}; float lit[2] = {};
	for (size_t i = 0; i < s_burns.size(); )
	{
		burn_t& b = s_burns[i]; const float age = static_cast<float>(now - b.born), cold = static_cast<float>(now - b.hot);
		if (age > life) { s_burns.erase(s_burns.begin() + i); continue; }
		i++;
		if (Distance(b.at, rd->vieworg) > 5000.0f) continue;
		const float in = Com_Clamp(0.0f, 1.0f, (age + 25.0f) / 120.0f), out = Com_Clamp(0.0f, 1.0f, (life - age) / (0.35f * life)), a = Q_min(1.0f, b.dark * much) * in * out;
		// white hot at once, orange for a second, and out before it is a dull red: that looked like blood
		const float heat = Q_max(0.0f, b.heat * (0.45f * expf(-cold / 220.0f) + 0.75f * expf(-cold / 1150.0f)) - 0.20f) * (0.94f + 0.06f * sinf(now * 0.021f + i * 2.3f)); if (cold > 60.0f && heat < 0.01f) b.heat = 0.0f;
		const float ember = heat * Q_min(1.0f, much);
		size_t at = 0;
		for (const int c : b.parts)
		{
			polyVert_t v[10]; memcpy(v, &b.v[at], sizeof(polyVert_t) * c); at += c;
			for (int k = 0; k < c; k++) { v[k].modulate[0] = v[k].modulate[1] = v[k].modulate[2] = 255; v[k].modulate[3] = static_cast<byte>(a * 255.0f + 0.5f); }
			RE_AddPolyToScene(tr.burnShader[b.kind]->index, c, v, 1);
			if (ember < 0.025f) continue;
			for (int k = 0; k < c; k++) { v[k].modulate[0] = static_cast<byte>(ember * 255.0f); v[k].modulate[1] = static_cast<byte>(ember * ember * 190.0f); v[k].modulate[2] = static_cast<byte>(ember * ember * ember * 130.0f); v[k].modulate[3] = 255; }
			RE_AddPolyToScene(tr.burnShader[BURN_KINDS + b.kind]->index, c, v, 1);
		}
		const int slot = lit[0] <= lit[1] ? 0 : 1; if (ember > lit[slot]) { lit[slot] = ember; lamp[slot] = &b; }
	}
	rd->numPolys += r_numpolys - before;
	for (int k = 0; k < 2; k++)
		if (lamp[k] && lit[k] > 0.10f && r_dynamiclight->integer)
			if (dlight_t* d = NewLight(rd)) { const float q = lit[k] * lit[k]; VectorMA(lamp[k]->at, 9.0f, lamp[k]->n, d->origin); VectorSet(d->color, 0.60f * q, 0.20f * q, 0.05f * q); d->radius = 110.0f; }
}
