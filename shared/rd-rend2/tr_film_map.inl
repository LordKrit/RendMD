/*
========================================================================
Film mode with the light of the map. Nothing is hung up in front of the camera: the lamps are the map's own, where they are.
rendmd/<map>/lamps.cfg (made by rendmd/tools/lamps.py from what the light of the map was baked with):
  lamp x y z  nx ny nz  size  r g b  [1]     a square of that edge length that shines along n, brightness as in the baker's profile. 1: nothing to see there
  sun <yaw> <pitch> <r g b> [soft]
Without that file: the glowing surfaces of the map, as bright as the light grid says it is in front of them.

The map keeps its baked light. The lamps bring what a light grid cannot: a side on people that is lit and one that is not, highlights and
eyes, the shadows of the people on the floor, and beams with these shadows in the air. What a lamp gives to a figure is taken out of
the light grid's part, so nobody gets brighter than the room.
========================================================================
*/
static bool FilmSeen(const vec3_t a, const vec3_t b)
{
	if (!tr.world->vis) return true;
	vec3_t d, p; VectorSubtract(b, a, d); const float len = VectorNormalize(d);
	for (float t = 10.0f; t < len - 6.0f; t += Q_max(14.0f, len / 220.0f)) { VectorMA(a, t, d, p); if (FilmSolid(p)) return false; }
	return true;
}
// does the sun get here: the way to it ends at the sky
static bool FilmSky(const vec3_t a, const vec3_t way)
{
	vec3_t b; VectorMA(a, -9000.0f, way, b); trace_t t;
#ifdef SP_GAME
	ri.SV_Trace(&t, a, nullptr, nullptr, b, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	ri.CM_BoxTrace(&t, a, b, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
#endif
	return !t.startsolid && (t.fraction >= 1.0f || t.surfaceFlags & SURF_SKY);
}
static float FilmLum(const float* c) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; }
static void FilmGrid(const vec3_t p, vec3_t around, vec3_t side)	// linear, 1 = lights a white wall white
{
	vec3_t d; trRefEntity_t e; memset(&e, 0, sizeof(e)); VectorClear(around); VectorClear(side);
	if (R_AAA_BakeEntity(p, &e)) { VectorScale(e.ambientLight, 1.0f / 255.0f, around); VectorScale(e.directedLight, 1.0f / 255.0f, side); return; }
	if (!R_LightForPoint(const_cast<float*>(p), around, side, d)) return;
	for (int i = 0; i < 3; i++) { const float s = around[i] + side[i], k = s > 0.01f ? R_AAA_ToLinear(Q_min(s, 255.0f) / 255.0f) / s : 0.0f; around[i] *= k; side[i] *= k; }
}
static void FilmMapRead()
{
	if (!Q_stricmp(s_mapFor, s_map)) return;
	Q_strncpyz(s_mapFor, s_map, sizeof(s_mapFor)); s_mapLamps.clear();
	void* buf = nullptr; const char* file = va("rendmd/%s/lamps.cfg", s_dataMap[0] ? s_dataMap : s_map);
	if (ri.FS_ReadFile(file, &buf) > 0 && buf)
	{
		const char* p = static_cast<const char*>(buf); RMD_BeginParse();
		for (;;)
		{
			const char* t = COM_ParseExt(&p, qtrue); if (!t[0]) break; const bool sun = !Q_stricmp(t, "sun"); float v[11] = {}; int n = 0;
			while ((t = COM_ParseExt(&p, qfalse))[0]) if (n < 11) v[n++] = static_cast<float>(atof(t));
			mapLamp_t m = {}; m.sun = sun;
			if (sun && n >= 5) { const float y = DEG2RAD(v[0]), h = DEG2RAD(v[1]); VectorSet(m.n, -cosf(h) * cosf(y), -cosf(h) * sinf(y), -sinf(h)); VectorSet(m.color, v[2], v[3], v[4]); m.size = n > 5 ? v[5] : 1.0f; }
			else if (n >= 10) { m.hidden = v[10] > 0.5f; VectorCopy(v, m.at); VectorCopy(v + 3, m.n); m.size = v[6] * 0.5f; VectorScale(v + 7, v[6] * v[6] / static_cast<float>(M_PI), m.color); if (VectorNormalize(m.n) < 0.01f) VectorSet(m.n, 0.0f, 0.0f, -1.0f); }
			else continue;
			s_mapLamps.push_back(m);
		}
		RMD_EndParse(); ri.FS_FreeFile(buf); ri.Printf(PRINT_ALL, "film: %i lamps of the map\n", static_cast<int>(s_mapLamps.size())); return;
	}
	// glowing surfaces, near ones that face the same way are one lamp
	struct g_t { vec3_t lo, hi, n; }; std::vector<g_t> g; const world_t* w = tr.world;
	for (int i = 0; i < w->numsurfaces && g.size() < 6000; i++)
	{
		const msurface_t& f = w->surfaces[i]; if (!f.shader || f.shader->isSky || !(f.cullinfo.type & CULLINFO_BOX)) continue;
		bool glow = false; for (const shaderStage_t* st : f.shader->stages) if (st && st->active && st->glow) glow = true;
		if (!glow) continue;
		g_t a = {}; VectorCopy(f.cullinfo.bounds[0], a.lo); VectorCopy(f.cullinfo.bounds[1], a.hi); if (f.cullinfo.type & CULLINFO_PLANE) VectorCopy(f.cullinfo.plane.normal, a.n);
		if (a.hi[0] - a.lo[0] > 1500.0f || a.hi[1] - a.lo[1] > 1500.0f) continue;
		bool in = false;
		for (g_t& b : g)
		{
			if (DotProduct(a.n, b.n) < 0.8f && VectorLength(a.n) + VectorLength(b.n) > 0.1f) continue; bool close = true;
			for (int k = 0; k < 3 && close; k++) close = a.lo[k] < b.hi[k] + 20.0f && a.hi[k] > b.lo[k] - 20.0f && Q_max(a.hi[k], b.hi[k]) - Q_min(a.lo[k], b.lo[k]) < 260.0f;
			if (close) { for (int k = 0; k < 3; k++) { b.lo[k] = Q_min(a.lo[k], b.lo[k]); b.hi[k] = Q_max(a.hi[k], b.hi[k]); } in = true; break; }
		}
		if (!in) g.push_back(a);
	}
	for (const g_t& a : g)
	{
		mapLamp_t m = {}; vec3_t s; for (int k = 0; k < 3; k++) { m.at[k] = 0.5f * (a.lo[k] + a.hi[k]); s[k] = a.hi[k] - a.lo[k]; }
		const float edge = Q_max(s[0], Q_max(s[1], s[2])), other = s[0] + s[1] + s[2] - edge - Q_min(s[0], Q_min(s[1], s[2])); m.size = Com_Clamp(2.0f, 90.0f, 0.5f * sqrtf(Q_max(edge * Q_max(other, 4.0f), 4.0f)));
		VectorCopy(a.n, m.n); vec3_t around, side, best = {}; const float far_ = Q_max(56.0f, m.size * 2.0f); float bl = 0.0f;
		const float dirs[6][3] = { { 0, 0, -1 }, { 0, 0, 1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
		for (int k = 0; k < (VectorLength(a.n) > 0.5f ? 1 : 6); k++)
		{	// a lamp that is not flat shines to where it is brightest
			const float* d = VectorLength(a.n) > 0.5f ? a.n : dirs[k]; vec3_t p; VectorMA(m.at, far_, d, p); if (FilmSolid(p)) continue;
			FilmGrid(p, around, side); vec3_t c; for (int j = 0; j < 3; j++) c[j] = side[j] + 0.4f * around[j]; if (FilmLum(c) > bl) { bl = FilmLum(c); VectorCopy(c, best); VectorCopy(d, m.n); }
		}
		if (bl < 0.004f) continue;
		VectorScale(best, 0.8f * far_ * far_, m.color); VectorMA(m.at, 3.0f, m.n, m.at); s_mapLamps.push_back(m);
	}
	ri.Printf(PRINT_ALL, "film: %i glowing lamps found in the map\n", static_cast<int>(s_mapLamps.size()));
}

static struct { int lamp; float w; bool fresh; vec3_t at; } s_slot[FILM_LAMPS]; static int s_slotTurn, s_slotTime;
static float FilmReach(const mapLamp_t& m, const vec3_t p)	// how bright it is there, as seen from the front
{
	if (m.sun) return FilmLum(m.color); vec3_t d; VectorSubtract(p, m.at, d); const float d2 = DotProduct(d, d), ce = DotProduct(d, m.n) / sqrtf(Q_max(d2, 1.0f));
	return ce > 0.02f ? FilmLum(m.color) * ce / Q_max(d2, m.size * m.size * 1.4f) : 0.0f;
}
static bool FilmView(const trRefdef_t* rd, const vec3_t at, const vec3_t* ax, const float tn, const float reach, const int layer, const int flags)
{
	if (tr.numCachedViewParms >= static_cast<int>(ARRAY_LEN(tr.cachedViewParms)) - 4) return false;
	viewParms_t v; memset(&v, 0, sizeof(v)); v.viewportWidth = v.viewportHeight = s_film.size; v.fovX = v.fovY = RAD2DEG(atanf(tn)) * 2.0f; v.flags = VPF_DEPTHSHADOW | VPF_NOVIEWMODEL | VPF_FILMLAMP | flags; v.viewParmType = VPT_POINT_SHADOWS;
	v.zNear = 4.0f; v.zFar = reach; VectorCopy(at, v.ori.origin); for (int a = 0; a < 3; a++) VectorCopy(ax[a], v.ori.axis[a]); v.targetFbo = s_film.fbo[layer]; v.currentViewParm = tr.numCachedViewParms;
	R_RotateForViewer(&v.world, &v); R_SetupProjection(&v, v.zNear, v.zFar, qtrue); R_SetupProjectionZ(&v); tr.cachedViewParms[tr.numCachedViewParms++] = v; return true;
}
static void FilmAxes(const vec3_t to, vec3_t* ax) { VectorCopy(to, ax[0]); vec3_t up = { 0.0f, 0.0f, 1.0f }; if (fabsf(to[2]) > 0.95f) VectorSet(up, 0.0f, 1.0f, 0.0f); CrossProduct(up, ax[0], ax[1]); VectorNormalize(ax[1]); CrossProduct(ax[0], ax[1], ax[2]); }

static int FilmMapLamps(const trRefdef_t* rd, const look_t* l, int n)	// n: so many places are taken
{
	const int own = n, slots = FILM_LAMPS - own; for (int i = slots; i < FILM_LAMPS; i++) { s_slot[i].w = 0.0f; s_slot[i].lamp = -1; }
	FilmMapRead(); const int count = static_cast<int>(s_mapLamps.size());
	// the people round the one the camera looks at
	vec3_t mid, lo, hi; int people = 0; VectorCopy(s_film.target, mid); mid[2] += 8.0f; VectorCopy(mid, lo); VectorCopy(mid, hi);
	for (int i = 0; i < rd->num_entities; i++)
	{
		const refEntity_t& e = rd->entities[i].e; if (e.reType != RT_MODEL || !e.ghoul2 || e.renderfx & RF_FIRST_PERSON || e.radius < 30.0f || Distance(e.origin, s_film.target) > 420.0f) continue;
		for (int k = 0; k < 3; k++) { lo[k] = Q_min(lo[k], e.origin[k]); hi[k] = Q_max(hi[k], e.origin[k]); } people++;
	}
	if (people) for (int k = 0; k < 3; k++) mid[k] = 0.5f * (lo[k] + hi[k]) + (k == 2 ? 8.0f : 0.0f);
	s_film.fig = Q_min(480.0f, 0.5f * Distance(lo, hi) + 72.0f);
	{ vec3_t a, b; FilmGrid(mid, a, b); s_film.around = FilmLum(a) + 0.15f * FilmLum(b); }

	// the eight that matter here. One that takes over comes slowly
	std::vector<std::pair<float, int>> best;
	for (int i = 0; i < count; i++)
	{
		const mapLamp_t& m = s_mapLamps[i]; float s = FilmReach(m, mid); bool on = false; for (const auto& q : s_slot) on = on || (q.w > 0.0f && q.lamp == i);
		if (!m.sun && s > 0.0f) { vec3_t d; VectorSubtract(m.at, rd->vieworg, d); if (Distance(m.at, rd->vieworg) < 1500.0f && DotProduct(d, rd->viewaxis[0]) > 0.0f) s += 0.05f * FilmLum(m.color) / Q_max(4000.0f, DotProduct(d, d)); }
		if (s > 0.0008f) best.push_back({ s * (on ? 1.35f : 1.0f), i });
	}
	std::sort(best.begin(), best.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); if (best.size() > 24) best.resize(24);
	for (auto& b : best) { const mapLamp_t& m = s_mapLamps[b.second]; vec3_t a; if (m.sun) VectorMA(mid, -2600.0f, m.n, a); else VectorMA(m.at, 6.0f, m.n, a); if (!m.sun && !FilmSeen(mid, a)) b.first *= 0.12f; if (m.sun)
		{	// in a closed room the sun is no lamp: from the figure or from a few steps beside it it has to be seen
			int seen = 0; const float at[9][2] = { { 0, 0 }, { 140, 0 }, { -140, 0 }, { 0, 140 }, { 0, -140 }, { 420, 0 }, { -420, 0 }, { 0, 420 }, { 0, -420 } };
			for (const auto& o : at) { vec3_t f = { mid[0] + o[0], mid[1] + o[1], mid[2] }; if (FilmSky(f, m.n)) seen++; }
			if (!seen) b.first = 0.0f;
		} }
	best.erase(std::remove_if(best.begin(), best.end(), [](const std::pair<float, int>& b) { return b.first <= 0.0f; }), best.end());
	std::sort(best.begin(), best.end(), [](const auto& a, const auto& b) { return a.first > b.first; }); const int most = Com_Clampi(1, slots, s_film.res->integer); if (static_cast<int>(best.size()) > most) best.resize(most);
	const bool cut = s_film.targetFrame <= 0 || s_history < 2 || s_film.rec == 2 || rd->time < s_slotTime || rd->time > s_slotTime + 1000; const float step = cut ? 1.0f : (rd->time - s_slotTime) * 0.0014f; s_slotTime = rd->time;
	for (auto& q : s_slot) { bool want = false; for (const auto& b : best) want = want || (q.w > 0.0f && b.second == q.lamp); if (q.w > 0.0f) q.w = want ? Q_min(1.0f, q.w + step) : Q_max(0.0f, q.w - step); }
	for (const auto& b : best)
	{
		bool in = false; for (const auto& q : s_slot) in = in || (q.w > 0.0f && q.lamp == b.second); if (in) continue;
		for (int i = 0; i < slots; i++) { auto& q = s_slot[i]; if (q.w > 0.0f) continue; q.lamp = b.second; q.w = cut ? 1.0f : 0.001f; q.fresh = true; VectorClear(q.at); break; }
	}

	const bool shut = FilmShut(rd->time); s_slotTurn = (s_slotTurn + 1) % FILM_LAMPS; const float hero = Com_Clamp(0.2f, 4.0f, V(V_HERO));
	for (int i = 0; i < FILM_LAMPS; i++)
	{
		auto& slot = s_slot[i]; if (slot.w <= 0.0f || slot.lamp >= count) continue;
		const mapLamp_t& m = s_mapLamps[slot.lamp]; lit_t& q = s_film.lit[n++]; q.own = false; q.hidden = m.hidden || m.sun; float reach, tn, d;
		if (m.sun)
		{	// far away, round a place that moves in steps, or its shadows would swim
			vec3_t c; for (int k = 0; k < 3; k++) c[k] = floorf(mid[k] / 96.0f + 0.5f) * 96.0f; d = 6000.0f; VectorMA(c, -d, m.n, q.at); if (Distance(q.at, slot.at) > 1.0f) { slot.fresh = true; VectorCopy(q.at, slot.at); }
			tn = 1500.0f / d; reach = d + 3000.0f; VectorScale(m.color, slot.w * hero * l->figures, q.color); q.power = d * d; q.size = d * 0.009f * Com_Clamp(0.5f, 6.0f, m.size); q.co = 1.0f / sqrtf(1.0f + tn * tn); q.ci = 1.0f / sqrtf(1.0f + tn * tn * 0.49f);
		}
		else
		{
			VectorMA(m.at, 2.0f, m.n, q.at); d = Distance(q.at, mid); tn = 3.2f; reach = Com_Clamp(500.0f, 9000.0f, Q_max(d * 1.6f, sqrtf(FilmLum(m.color) * 160.0f)));
			VectorScale(m.color, slot.w * hero * l->figures, q.color); q.power = 1.0f; q.size = Q_max(1.5f, m.size); q.co = 0.02f; q.ci = 2.0f;	// 2: brightest straight ahead, less and less to the sides, as a flat lamp is
		}
		{	// a figure close to a strong lamp: bright, but not burnt out. The part that is missing stays with the light grid
			const float e = FilmReach(m, mid) * hero * l->figures, most = Q_max(0.35f, 5.0f * s_film.around); q.dim = e > most ? (most + (e - most) * 0.3f) / e : 1.0f; VectorScale(q.color, q.dim, q.color);
		}
		FilmAxes(m.n, q.ax); q.tanh = tn; q.reach = reach; q.square = !m.sun; q.haze = l->beams / (hero * Q_max(0.01f, l->figures)); q.layer = i; q.fig = -1;
		if (shut) continue;
		if (slot.fresh || i == s_slotTurn) { if (FilmView(rd, q.at, q.ax, tn, reach, i, VPF_FILMWORLD)) slot.fresh = false; else { q.layer = -1; continue; } }	// the room stands still: one of these views each frame is enough, for doors
		vec3_t to; VectorSubtract(mid, q.at, to); const float len = VectorNormalize(to);
		if (people && len > 8.0f && FilmReach(m, mid) > 0.0f) { FilmAxes(to, q.fx); q.ftan = Com_Clamp(0.01f, 3.2f, s_film.fig / Q_max(len - s_film.fig * 0.3f, 16.0f)); q.freach = len + s_film.fig * 2.0f + 200.0f; q.fig = FILM_LAMPS + i; if (!FilmView(rd, q.at, q.fx, q.ftan, q.freach, q.fig, VPF_FILMPEOPLE)) q.fig = -1; }
	}
	s_film.grid = n && R_FILM_Rays() ? 0.08f : 1.0f; return n;
}

// what the lamps of the map bring to this one leaves the light grid's part
void R_FILM_Entity(trRefEntity_t* ent, const vec3_t p)
{
	if (!s_film.map || !s_film.lits || ent->e.reType != RT_MODEL) return;
	vec3_t sum = {}, eye; float front = 0.0f; VectorSubtract(tr.refdef.vieworg, p, eye); VectorNormalize(eye); const float own = ent->e.ghoul2 ? 1.0f : 1.0f / Com_Clamp(0.2f, 4.0f, V(V_HERO));
	for (int i = 0; i < s_film.lits; i++)
	{
		const lit_t& q = s_film.lit[i]; if (q.own) continue; vec3_t d; VectorSubtract(p, q.at, d); const float d2 = Q_max(1.0f, DotProduct(d, d)), cs = DotProduct(d, q.ax[0]) / sqrtf(d2); if (cs <= q.co) continue;
		int seen = 0; for (int k = -1; k < 2; k++) { vec3_t a; VectorCopy(p, a); a[2] += 20.0f * k; vec3_t b; if (q.ci > 1.5f) VectorMA(q.at, 6.0f, q.ax[0], b); else VectorMA(q.at, 3400.0f, q.ax[0], b); seen += FilmSeen(a, b); }
		const float e = q.power / Q_max(d2, q.size * q.size * 0.5f) * (q.ci > 1.5f ? cs : Com_Clamp(0.0f, 1.0f, (cs - q.co) / (q.ci - q.co))) * seen / 3.0f * own; VectorMA(sum, e, q.color, sum); front += e * FilmLum(q.color) * Q_max(0.0f, -DotProduct(d, eye) / sqrtf(d2) * 0.8f + 0.2f);
	}
	s_film.front = 255.0f * front;	// how much of it falls on the side that the camera sees
	for (int i = 0; i < 3; i++) ent->directedLight[i] = Q_max(0.06f * ent->directedLight[i], ent->directedLight[i] - 255.0f * 0.92f * sum[i]);
	if (s_film.grid < 1.0f)
	{	// rays bring what comes from the walls
		for (int i = 0; i < 3; i++) { ent->ambientLight[i] *= s_film.grid; ent->directedLight[i] *= 0.4f; for (int f = 0; f < 6; f++) ent->ambientCube[f][i] *= s_film.grid; }
	}
}
float R_FILM_Front() { return s_film.front; }
bool R_FILM_MapLight() { return s_film.map && s_film.lits > 0; }
