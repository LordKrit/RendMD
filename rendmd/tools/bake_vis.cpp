/*
bake_vis: which surfaces of a map can be seen from where. Writes rendmd/<map>/vis.rmd, the renderer (tr_outdoor.cpp) then leaves out
what is behind walls. For maps that are one single cluster (triangle maps made by our own tools have no vis of their own).

	bake_vis <game folder> <map> <out.rmd> [cell=108] [coarse=4] [minutes=25] [join=10] [xmin ymin zmin xmax ymax zmax]

Walls, floors and all other closed surfaces hide what is behind them, seen from their front. Leaves, glass, water, blended things and
everything that moves hide nothing. A line is drawn through a point where an eye can be, both ways up to the first wall: everything it
passes and both its ends are seen from every cube on it (Bittner et al. 2009, adaptive global visibility sampling). Where a line finds
something new, more lines are drawn close to it (Wonka et al. 2006, guided visibility sampling).
Then rays are aimed at everything that cubes close by see and this one does not, and at what touches things seen: small things behind
gaps. AGAIN=<file> starts from a finished file in place of the lines, NOAIM=1 leaves the aimed rays out. Needs Embree 4: g++ -O3 -march=native -fopenmp bake_vis.cpp -lembree4 -o bake_vis
*/
#include <embree4/rtcore.h>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <omp.h>
#include <glob.h>
#include <strings.h>
using namespace std;
typedef unsigned char u8;
struct V { float x, y, z; float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
static V operator+(V a, V b) { return { a.x + b.x,a.y + b.y,a.z + b.z }; }
static V operator-(V a, V b) { return { a.x - b.x,a.y - b.y,a.z - b.z }; }
static V operator*(V a, float s) { return { a.x * s,a.y * s,a.z * s }; }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V cross(V a, V b) { return { a.y * b.z - a.z * b.y,a.z * b.x - a.x * b.z,a.x * b.y - a.y * b.x }; }
static float len(V a) { return sqrtf(dot(a, a)); }
struct Rng { uint64_t s; uint32_t u() { s = s * 6364136223846793005ull + 1442695040888963407ull; uint32_t x = (uint32_t)(((s >> 18) ^ s) >> 27), r = s >> 59; return x >> r | x << ((32 - r) & 31); } float f() { return (u() >> 8) * (1.0f / 16777216.0f); } };

static vector<u8> Load(const string& f) { vector<u8> d; if (FILE* h = fopen(f.c_str(), "rb")) { fseek(h, 0, SEEK_END); d.resize(ftell(h)); fseek(h, 0, SEEK_SET); if (fread(d.data(), 1, d.size(), h) != d.size()) d.clear(); fclose(h); } return d; }

enum { K_WALL = 1, K_TWO = 2, K_THIN = 4, K_SKY = 8 };	// hides, seen from both sides, hides nothing, always drawn
static int Kind(const string& text)
{
	if (text.empty()) return K_WALL;
	int k = 0;
	auto has = [&](const char* w) { return strcasestr(text.c_str(), w) != nullptr; };
	if (has("skyparms") || has("surfaceparm sky")) return K_SKY;
	if (has("cull none") || has("cull disable") || has("cull twosided")) k |= K_TWO;
	bool thin = has("alphaFunc") || has("deformVertexes") || has("surfaceparm nodraw");
	const char* p = strcasestr(text.c_str(), "{");	// the first stage decides whether one can see through
	if (p) { const char* q = strchr(p, '}'); string st(p, q ? q - p : strlen(p)); if (strcasestr(st.c_str(), "blendFunc")) thin = true; }
	return k | (thin ? K_THIN : K_WALL);
}

struct Surf { int first, count; int kind; float area; V lo, hi; };	// triangles
struct Tri { V a, b, c; };	// wound so that the normal comes out of the front
static vector<Surf> S; static vector<Tri> T; static vector<float> A;	// A: running area in a surface
static vector<int> ownW, ownT;	// Embree primitive -> surface
static RTCScene wall, thin;
static vector<char> oneSided;
static thread_local int s_through;	// one-sided surfaces the last ray went through from behind

static void Filter(const RTCFilterFunctionNArguments* a)
{	// the back of a one-sided surface is not drawn: one looks through it
	for (unsigned i = 0; i < a->N; i++)
	{
		if (a->valid[i] != -1) continue;
		const unsigned g = RTCHitN_primID(a->hit, a->N, i);
		if (!oneSided[ownW[g]]) continue;
		const float d = RTCRayN_dir_x(a->ray, a->N, i) * RTCHitN_Ng_x(a->hit, a->N, i) + RTCRayN_dir_y(a->ray, a->N, i) * RTCHitN_Ng_y(a->hit, a->N, i) + RTCRayN_dir_z(a->ray, a->N, i) * RTCHitN_Ng_z(a->hit, a->N, i);
		if (d > 0.0f) { a->valid[i] = 0; s_through++; }
	}
}
static int First(V o, V d, float far_, float* t = nullptr, bool raw = false)
{	// the first wall on the way: surface, -1 none; raw: also from behind, then the answer is 1 = back, 0 = front, -1 none
	RTCRayHit h; h.ray = { o.x,o.y,o.z,0.0f,d.x,d.y,d.z,0.0f,far_,0xffffffffu,0,0 }; h.hit.geomID = RTC_INVALID_GEOMETRY_ID; h.hit.primID = RTC_INVALID_GEOMETRY_ID; h.hit.instID[0] = RTC_INVALID_GEOMETRY_ID;
	RTCIntersectArguments a; rtcInitIntersectArguments(&a); if (!raw) { a.filter = Filter; a.flags = RTC_RAY_QUERY_FLAG_INVOKE_ARGUMENT_FILTER; }
	rtcIntersect1(wall, &h, &a);
	if (h.hit.geomID == RTC_INVALID_GEOMETRY_ID) return -1;
	if (t) *t = h.ray.tfar;
	if (raw) return oneSided[ownW[h.hit.primID]] && d.x * h.hit.Ng_x + d.y * h.hit.Ng_y + d.z * h.hit.Ng_z > 0.0f;
	return ownW[h.hit.primID];
}
static bool Blocked(V o, V d, float far_)
{
	RTCRay r = { o.x,o.y,o.z,0.0f,d.x,d.y,d.z,0.0f,far_,0xffffffffu,0,0 };
	RTCOccludedArguments a; rtcInitOccludedArguments(&a); a.filter = Filter; a.flags = RTC_RAY_QUERY_FLAG_INVOKE_ARGUMENT_FILTER;
	rtcOccluded1(wall, &r, &a); return r.tfar < 0.0f;
}

struct Pass { RTCRayQueryContext c; int n, at[256]; float t[256]; };
static void Collect(const RTCFilterFunctionNArguments* a)
{	// everything thin on the way
	Pass* p = (Pass*)a->context;
	for (unsigned i = 0; i < a->N; i++) if (a->valid[i] == -1) { if (p->n < 256) { p->t[p->n] = RTCRayN_tfar(a->ray, a->N, i); p->at[p->n++] = ownT[RTCHitN_primID(a->hit, a->N, i)]; } a->valid[i] = 0; }
}
static void Thin(V o, V d, float far_, Pass& p)
{
	p.n = 0; rtcInitRayQueryContext(&p.c); RTCRay r = { o.x,o.y,o.z,0.0f,d.x,d.y,d.z,0.0f,far_,0xffffffffu,0,0 };
	RTCOccludedArguments a; rtcInitOccludedArguments(&a); a.context = &p.c; a.filter = Collect; a.flags = RTC_RAY_QUERY_FLAG_INVOKE_ARGUMENT_FILTER; rtcOccluded1(thin, &r, &a);
}

typedef vector<uint64_t> Bits;
static void Set(Bits& b, int i) { b[i >> 6] |= 1ull << (i & 63); }
static bool Has(const Bits& b, int i) { return b[i >> 6] >> (i & 63) & 1; }

static vector<V> Points(V lo, V hi, int want, Rng& r)
{	// places in a box where an eye can be: not inside a wall and not under the ground, where most ways end at the back of something
	vector<V> P;
	for (int n = 0; n < want * 12 && (int)P.size() < want; n++)
	{
		V p = { lo.x + (hi.x - lo.x) * r.f(), lo.y + (hi.y - lo.y) * r.f(), lo.z + (hi.z - lo.z) * r.f() };
		int back = 0, all = 0;
		for (int k = 0; k < 26; k++)
		{
			V d; if (k < 6) d = { k == 0 ? 1.f : k == 1 ? -1.f : .013f, k == 2 ? 1.f : k == 3 ? -1.f : .017f, k == 4 ? 1.f : k == 5 ? -1.f : .011f }; else { const float z = 2.0f * r.f() - 1.0f, a = 6.2831853f * r.f(), q = sqrtf(max(0.0f, 1.0f - z * z)); d = { q * cosf(a), q * sinf(a), z }; }
			const int h = First(p, d, 3e5f, nullptr, true); if (h >= 0) { all++; back += h; }
		}
		if (back * 100 <= all * 15) P.push_back(p);	// an eye in a gap inside a wall sees many backs
	}
	return P;
}

static size_t Count(const Bits& b, int ns) { size_t t = 0; for (int i = 0; i < ns; i++) if (Has(b, i)) t += S[i].count + 40; return t; }	// a surface costs something by itself
static void Merge(vector<vector<uint32_t>>& cells, vector<Bits>& sets, int ns, float more)
{	// neighbours that see nearly the same share one set: what one of them sees is drawn for all. A share of "more" at most is drawn for nothing
	vector<Bits> out(1); std::map<Bits, int> known; const size_t before = sets.size();
#pragma omp parallel for schedule(dynamic, 4)
	for (size_t m = 0; m < cells.size(); m++)
	{
		vector<uint32_t> id; for (uint32_t q : cells[m]) if (q && find(id.begin(), id.end(), q) == id.end()) id.push_back(q);
		struct G { Bits b; size_t t, least; vector<uint32_t> of; }; vector<G> g; for (uint32_t q : id) { G x; x.b = sets[q]; x.t = x.least = Count(x.b, ns); x.of = { q }; g.push_back(x); }
		sort(g.begin(), g.end(), [](const G& a, const G& b) { return a.t > b.t; });
		vector<G> h; for (G& x : g)
		{
			int best = -1; size_t bt = ~size_t(0); Bits bb;
			for (size_t k = 0; k < h.size(); k++) { Bits u = h[k].b; for (size_t i = 0; i < u.size(); i++) u[i] |= x.b[i]; const size_t t = Count(u, ns), l = min(h[k].least, x.least); if (t <= l * (1.0 + more) + 3000 && t < bt) { bt = t; best = k; bb = u; } }
			if (best < 0) h.push_back(x); else { h[best].b = bb; h[best].t = bt; h[best].least = min(h[best].least, x.least); h[best].of.push_back(x.of[0]); }
		}
		vector<int> now(h.size());
#pragma omp critical(put)
		for (size_t k = 0; k < h.size(); k++) { auto it = known.find(h[k].b); if (it == known.end()) { now[k] = out.size(); known[h[k].b] = now[k]; out.push_back(h[k].b); } else now[k] = it->second; }
		for (uint32_t& q : cells[m]) if (q) for (size_t k = 0; k < h.size(); k++) if (find(h[k].of.begin(), h[k].of.end(), q) != h[k].of.end()) { q = now[k]; break; }
	}
	sets.swap(out); printf("%zu sets joined into %zu\n", before, sets.size());
}

static void Write(const char* file, const vector<vector<uint32_t>>& cells, const vector<Bits>& sets, const int* N, int coarse, float cell, V lo, int ns, int figures)
{
	const int nb = ns + figures;
	// file: "RVIS" 2, surfaces, figures, coarse cells, fine per coarse, cell, corner, then the cells and the sets, zero bytes packed
	FILE* o = fopen(file, "wb"); auto W = [&](const void* p, size_t n) { fwrite(p, 1, n, o); }; auto WI = [&](int i) { W(&i, 4); };
	W("RVIS", 4); WI(2); WI(ns); WI(figures); W(N, 12); WI(coarse); W(&cell, 4); W(&lo, 12); WI((int)sets.size());
	for (auto& q : cells) { WI((int)q.size()); W(q.data(), q.size() * 4); }
	const size_t bytes = (nb + 7) / 8; vector<u8> pk;
	for (size_t s = 1; s < sets.size(); s++) { const u8* p = (const u8*)sets[s].data(); pk.clear(); for (size_t i = 0; i < bytes;) { if (p[i]) { pk.push_back(p[i++]); continue; } int n = 0; while (i < bytes && !p[i] && n < 255) { n++; i++; } pk.push_back(0); pk.push_back(n); } WI((int)pk.size()); W(pk.data(), pk.size()); }
	printf("%zu sets, %ld bytes\n", sets.size(), ftell(o)); fclose(o);
}

int main(int c, char** v)
{
	if (c < 4) { puts("bake_vis <game folder> <map> <out.rmd> [cell] [coarse] [minutes] [join] [box]"); return 1; }
	auto arg = [&](int i, float d) { return c > i ? (float)atof(v[i]) : d; };
	const string root = v[1], map_ = v[2]; const float cell = arg(4, 108), minutes = arg(6, 25), more = arg(7, 10) * 0.01f; const int coarse = (int)arg(5, 4);
	// shaders
	unordered_map<string, string> text; glob_t g;
	if (!glob((root + "/shaders/*.shader").c_str(), 0, 0, &g)) for (size_t i = 0; i < g.gl_pathc; i++)
	{
		auto d = Load(g.gl_pathv[i]); string s; bool com = false; for (size_t k = 0; k < d.size(); k++) { if (!com && d[k] == '/' && k + 1 < d.size() && d[k + 1] == '/') com = true; if (d[k] == '\n') com = false; if (!com) s += (char)d[k]; }
		size_t p = 0; while (p < s.size())
		{
			size_t b = s.find('{', p); if (b == string::npos) break; string n = s.substr(p, b - p); n.erase(remove_if(n.begin(), n.end(), [](char x) { return isspace((u8)x); }), n.end());
			int depth = 0; size_t e = b; for (; e < s.size(); e++) { if (s[e] == '{') depth++; if (s[e] == '}' && !--depth) break; }
			for (char& x : n) x = tolower(x); if (!text.count(n)) text[n] = s.substr(b + 1, e - b - 1); p = e + 1;
		}
	}
	vector<u8> B = Load(root + "/maps/" + map_ + ".bsp"); if (B.empty()) { puts("no map"); return 1; }
	const int* L = (const int*)(B.data() + 8); auto lump = [&](int i) { return B.data() + L[i * 2]; };
	const int ns = L[13 * 2 + 1] / 148; const int* I = (const int*)lump(11);
	S.resize(ns); oneSided.resize(ns); vector<float> xyz; vector<unsigned> ix;
	int walls = 0;
	for (int s = 0; s < ns; s++)
	{
		const int* d = (const int*)(lump(13) + 148 * s); string n = (const char*)(lump(1) + 72 * d[0]); for (char& x : n) x = tolower(x);
		Surf& u = S[s]; u.first = T.size(); u.kind = Kind(text.count(n) ? text[n] : ""); u.area = 0; u.lo = { 1e9f,1e9f,1e9f }; u.hi = { -1e9f,-1e9f,-1e9f };
		oneSided[s] = !(u.kind & K_TWO);
		if (d[2] == 4 || d[2] == 2) u.kind |= K_SKY;	// flares and curves: always there
		else for (int i = 0; i + 2 < d[6]; i += 3)
		{
			V p[3], q = { 0,0,0 }; for (int k = 0; k < 3; k++) { const float* w = (const float*)(lump(10) + 80ull * (d[3] + I[d[5] + i + k])); p[k] = { w[0],w[1],w[2] }; const float* m = w + 13; q = q + V{ m[0], m[1], m[2] }; }
			V x = cross(p[1] - p[0], p[2] - p[0]); const float a = len(x) * 0.5f; if (a < 1e-4f) continue;
			swap(p[1], p[2]);	// the renderer goes by the order of the corners, whatever their normals say
			u.area += a; T.push_back({ p[0],p[1],p[2] }); A.push_back(u.area);
			for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) { u.lo[j] = min(u.lo[j], p[k][j]); u.hi[j] = max(u.hi[j], p[k][j]); }
			if (u.kind & K_WALL && !(u.kind & K_SKY)) { for (int k = 0; k < 3; k++) { ix.push_back(xyz.size() / 3); for (int j = 0; j < 3; j++) xyz.push_back(p[k][j]); } ownW.push_back(s); }
		}
		u.count = T.size() - u.first; walls += (u.kind & K_WALL) != 0;
	}
	// figures of actors.cfg that stand still: seen or not as a box
	vector<string> actor; { auto d = Load(root + "/rendmd/" + map_ + "/actors.cfg"); string s(d.begin(), d.end()); std::map<string, pair<V, V>> box; std::map<string, float> size;
		size_t p = 0; while (p < s.size()) { size_t e = s.find('\n', p); if (e == string::npos) e = s.size(); string l = s.substr(p, e - p); p = e + 1; char a[64] = "", b[64] = "", m[128] = ""; float q[6] = { 0,0,0,0,0,1 };
			if (sscanf(l.c_str(), "%63s %63s", a, b) < 2) continue;
			if (!strcmp(a, "model") && sscanf(l.c_str(), "%*s %*s %127s %f %f", m, q, q + 1) == 3) { auto f = Load(root + "/" + m); V lo = { 1e9f,1e9f,1e9f }, hi = { -1e9f,-1e9f,-1e9f }; if (f.size() > 108) { const int nf = *(int*)&f[76], of = *(int*)&f[92]; for (int i = 0; i < nf; i++) { const float* w = (float*)&f[of + 56 * i]; for (int j = 0; j < 3; j++) { lo[j] = min(lo[j], w[j]); hi[j] = max(hi[j], w[3 + j]); } } } box[b] = { lo, hi }; size[b] = q[1] > 0 ? q[1] : 1; }
			else if (!strcmp(a, "glm") || !strcmp(a, "walk")) { Surf u{}; u.kind = K_SKY; if (!strcmp(a, "walk")) { S.push_back(u); oneSided.push_back(0); actor.push_back(b); } }
			else if (!strcmp(a, "actor") && sscanf(l.c_str(), "%*s %*s %f %f %f %f %f %f", q, q + 1, q + 2, q + 3, q + 4, q + 5) >= 3)
			{
				Surf u{}; u.first = T.size(); u.kind = K_TWO | K_THIN; if (!box.count(b)) u.kind = K_SKY;
				else { float k = size[b] * (q[5] > 0 ? q[5] : 1); V lo = box[b].first * k, hi = box[b].second * k; const float r = max({ fabsf(lo.x),fabsf(lo.y),fabsf(hi.x),fabsf(hi.y) }); if (q[3] != 0) { lo.x = lo.y = -r * 1.42f; hi.x = hi.y = r * 1.42f; }
					V m = { q[0],q[1],q[2] }; lo = lo + m; hi = hi + m; for (int f = 0; f < 6; f++) for (int h = 0; h < 2; h++) { V e[3]; const int ax = f / 2, o1 = (ax + 1) % 3, o2 = (ax + 2) % 3; const int uv[2][3][2] = { {{0,0},{1,0},{1,1}},{{0,0},{1,1},{0,1}} }; for (int i = 0; i < 3; i++) { e[i][ax] = f & 1 ? hi[ax] : lo[ax]; e[i][o1] = uv[h][i][0] ? hi[o1] : lo[o1]; e[i][o2] = uv[h][i][1] ? hi[o2] : lo[o2]; } u.area += len(cross(e[1] - e[0], e[2] - e[0])) * .5f; T.push_back({ e[0],e[1],e[2] }); A.push_back(u.area); }
					u.count = 12; }
				S.push_back(u); oneSided.push_back(0); actor.push_back(b);
			}
		} }
	const int nb = S.size(); const size_t nw = (nb + 63) / 64;
	printf("%d surfaces (%d hide), %zu figures, %zu triangles, %zu hide\n", ns, walls, actor.size(), T.size(), ownW.size()); fflush(stdout);
	B.clear(); B.shrink_to_fit();
	RTCDevice dev = rtcNewDevice(nullptr);
	const auto Scene = [&](const vector<float>& xyz, const vector<unsigned>& ix) { RTCScene s = rtcNewScene(dev); rtcSetSceneFlags(s, RTC_SCENE_FLAG_FILTER_FUNCTION_IN_ARGUMENTS | RTC_SCENE_FLAG_COMPACT);
		if (!ix.empty()) { RTCGeometry m = rtcNewGeometry(dev, RTC_GEOMETRY_TYPE_TRIANGLE); void* p = rtcSetNewGeometryBuffer(m, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, 12, xyz.size() / 3); memcpy(p, xyz.data(), xyz.size() * 4); p = rtcSetNewGeometryBuffer(m, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3, 12, ix.size() / 3); memcpy(p, ix.data(), ix.size() * 4); rtcCommitGeometry(m); rtcAttachGeometry(s, m); rtcReleaseGeometry(m); }
		rtcCommitScene(s); return s; };
	wall = Scene(xyz, ix); xyz.clear(); ix.clear();
	for (int s = 0; s < nb; s++) if (S[s].kind & K_THIN && !(S[s].kind & K_SKY)) for (int t = S[s].first; t < S[s].first + S[s].count; t++) for (int k = 0; k < 3; k++) { if (!k) ownT.push_back(s); const V& p = k == 0 ? T[t].a : k == 1 ? T[t].b : T[t].c; ix.push_back(xyz.size() / 3); for (int j = 0; j < 3; j++) xyz.push_back(p[j]); }
	thin = Scene(xyz, ix); vector<float>().swap(xyz); vector<unsigned>().swap(ix);

	// where the eye can be: fine cells near floors one can stand on, coarse ones around
	if (c < 14) { puts("the box is missing"); return 1; }
	V lo = { arg(8, 0), arg(9, 0), arg(10, 0) }, hi = { arg(11, 0), arg(12, 0), arg(13, 0) };
	int N[3]; for (int j = 0; j < 3; j++) { N[j] = (int)ceilf((hi[j] - lo[j]) / (cell * coarse)); }
	const int M = N[0] * N[1] * N[2]; const int n3 = coarse * coarse * coarse; vector<char> fine((size_t)M * n3);
	const int F[3] = { N[0] * coarse, N[1] * coarse, N[2] * coarse };
	auto FI = [&](int x, int y, int z) { return x / coarse + (size_t)N[0] * (y / coarse + (size_t)N[1] * (z / coarse)); };
	auto FK = [&](int x, int y, int z) { return FI(x, y, z) * n3 + x % coarse + coarse * (y % coarse + coarse * (z % coarse)); };
	for (int s = 0; s < ns; s++) if (S[s].kind & K_WALL && !(S[s].kind & K_SKY)) for (int t = S[s].first; t < S[s].first + S[s].count; t++)
	{
		const Tri& q = T[t]; V n = cross(q.b - q.a, q.c - q.a); if (n.z < 0.7f * len(n)) continue;
		int a[3], b[3]; for (int j = 0; j < 3; j++) { float l = min({ q.a[j],q.b[j],q.c[j] }), h = max({ q.a[j],q.b[j],q.c[j] }); if (j == 2) h += 250.0f; a[j] = max(0, (int)floorf((l - lo[j]) / cell)); b[j] = min(F[j] - 1, (int)floorf((h - lo[j]) / cell)); }
		for (int z = a[2]; z <= b[2]; z++) for (int y = a[1]; y <= b[1]; y++) for (int x = a[0]; x <= b[0]; x++) fine[FK(x, y, z)] = 1;
	}
	size_t nf = 0; for (char x : fine) nf += x; printf("%d x %d x %d coarse cells, %zu fine ones\n", N[0], N[1], N[2], nf); fflush(stdout);
	// every fine cell and every coarse one without fine ones has bits of its own
	vector<int> row((size_t)M * n3, -1); int rows = 0; vector<V> at_; vector<float> side;
	for (int m = 0; m < M; m++)
	{
		const V a = { lo.x + (m % N[0]) * cell * coarse, lo.y + (m / N[0] % N[1]) * cell * coarse, lo.z + (m / N[0] / N[1]) * cell * coarse }; bool any = false; for (int k = 0; k < n3; k++) any |= fine[(size_t)m * n3 + k];
		for (int k = 0; k < n3; k++) { if (any || !k) { at_.push_back(any ? a + V{ (k % coarse) * cell, (k / coarse % coarse) * cell, (k / coarse / coarse) * cell } : a); side.push_back(any ? cell : cell * coarse); rows++; } row[(size_t)m * n3 + k] = rows - 1; }
	}
	vector<uint64_t> bits(rows * nw); vector<uint32_t> lines(rows); vector<vector<V>> P(rows);
#pragma omp parallel for schedule(dynamic, 64)
	for (int i = 0; i < rows; i++) { Rng r{ (uint64_t)i * 7919 + 13 }; P[i] = Points(at_[i], at_[i] + V{ side[i],side[i],side[i] }, side[i] > cell ? 48 : 64, r); }
	vector<int> live; for (int i = 0; i < rows; i++) if (!P[i].empty()) live.push_back(i);
	printf("%d cells with bits, %zu with room for an eye\n", rows, live.size()); fflush(stdout);
	const char* const again = getenv("AGAIN");
	if (again)
	{
		auto d = Load(again); const u8* p = d.data() + 8; auto RI = [&]() { int i; memcpy(&i, p, 4); p += 4; return i; }; const int o0 = RI(), o1 = RI(); for (int j = 0; j < 3; j++) if (RI() != N[j]) { puts("another box"); return 1; } if (RI() != coarse || o0 != ns || o1 != (int)actor.size()) { puts("another map"); return 1; } p += 16; const int st = RI();
		vector<vector<int>> ce(M); for (auto& x : ce) { x.resize(RI()); for (auto& y : x) y = RI(); } vector<pair<const u8*, int>> at(st); for (int i = 1; i < st; i++) { const int k = RI(); at[i] = { p, k }; p += k; }
		for (int m = 0; m < M; m++) for (int k = 0; k < n3; k++)
		{
			const int me = row[(size_t)m * n3 + k], set = ce[m].size() == 1 ? ce[m][0] : ce[m][k]; if (!set) continue; lines[me] = 1000000;
			u8* o = (u8*)&bits[me * nw]; for (const u8* q = at[set].first, * e = q + at[set].second; q < e;) { if (*q) *o++ |= *q++; else { o += q[1]; q += 2; } }
		}
	}
	else
	{
	const double start = omp_get_wtime(); size_t total = 0, news = 0; double said = start;
#pragma omp parallel
	{
		Rng r{ (uint64_t)omp_get_thread_num() * 104729 + 77 }; struct Next { int row; V to; float size; }; vector<Next> todo; vector<int> way; Pass pass; size_t n = 0, found = 0;
		const auto Mark = [&](int c, int s) { uint64_t& w = bits[c * nw + (s >> 6)]; const uint64_t b = 1ull << (s & 63); if (w & b) return false; __atomic_fetch_or(&w, b, __ATOMIC_RELAXED); found++; return true; };
		const auto Walk = [&](V o, V d, float far_)
		{	// the cells on a line, far_ long
			int c[3], step[3]; float t[3], dt[3]; for (int j = 0; j < 3; j++) { const float g = (o[j] - lo[j]) / cell; c[j] = (int)floorf(g); step[j] = d[j] > 0 ? 1 : -1; dt[j] = fabsf(d[j]) < 1e-7f ? 1e30f : cell / fabsf(d[j]); t[j] = fabsf(d[j]) < 1e-7f ? 1e30f : ((d[j] > 0 ? c[j] + 1 - g : g - c[j]) * dt[j]); }
			for (int last = -1;;) { if (c[0] < 0 || c[1] < 0 || c[2] < 0 || c[0] >= F[0] || c[1] >= F[1] || c[2] >= F[2]) return; const int k = row[FK(c[0], c[1], c[2])]; if (k != last) way.push_back(last = k); const int j = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2); if (t[j] > far_) return; t[j] += dt[j]; c[j] += step[j]; }
		};
		for (;; n++)
		{
			if ((n & 1023) == 0)
			{
				const double now = omp_get_wtime(); if (now - start > minutes * 60.0) break;
				if (omp_get_thread_num() == 0 && now - said > 60.0) { said = now; printf("%.0f min, %zu lines a thread, %.4f new ones a line\n", (now - start) / 60.0, n, double(found) / 1e6 / max(1.0, double(n - news) / 1e6)); news = n; found = 0; fflush(stdout); }
			}
			int c; V d; V o; float size = 0.0f;
			if (!todo.empty() && n % 3) { const Next q = todo.back(); todo.pop_back(); c = q.row; o = P[c][r.u() % P[c].size()]; const V to = q.to + V{ r.f() * 2 - 1, r.f() * 2 - 1, r.f() * 2 - 1 } * q.size; d = to - o; const float l = len(d); if (l < 1.0f) continue; d = d * (1.0f / l); size = q.size; }
			else { c = live[r.u() % live.size()]; o = P[c][r.u() % P[c].size()]; const float z = 2.0f * r.f() - 1.0f, a = 6.2831853f * r.f(), s = sqrtf(max(0.0f, 1.0f - z * z)); d = { s * cosf(a), s * sinf(a), z }; }
			float f = 3e5f, b = 3e5f; const V e = d * -1.0f; s_through = 0; const int A = First(o, d, 3e5f, &f), tA = s_through; s_through = 0; const int B = First(o, e, 3e5f, &b); const bool clear = !tA && !s_through;
			way.clear(); Walk(o, d, f); const size_t half = way.size(); Walk(o, e, b);
			bool fresh = false; if (A >= 0) fresh = Mark(c, A); if (B >= 0) Mark(c, B);
			for (size_t i = 0; i < way.size(); i++) { __atomic_fetch_add(&lines[way[i]], 1u, __ATOMIC_RELAXED); if (A >= 0 && (clear || i < half)) Mark(way[i], A); if (B >= 0 && (clear || i >= half)) Mark(way[i], B); }
			Thin(o, d, f, pass); for (int i = 0; i < pass.n; i++) { const int s = pass.at[i]; if (clear) for (int w : way) Mark(w, s); else for (size_t w = 0; w < half; w++) Mark(way[w], s); fresh |= Mark(c, s); }
			if (clear || !tA) { Thin(o, e, b, pass); for (int i = 0; i < pass.n; i++) { const int s = pass.at[i]; if (clear) for (int w : way) Mark(w, s); else for (size_t w = half; w < way.size(); w++) Mark(way[w], s); } }
			if (fresh && todo.size() < 100000)
			{	// something new: look around it, near and wide
				const V h = o + d * min(f, 60000.0f); const float l = min(f, 60000.0f); for (int k = 0; k < 10; k++) todo.push_back({ c, h, l * (k < 3 ? 0.01f : k < 6 ? 0.03f : k < 8 ? 0.08f : 0.2f) });
			}
		}
#pragma omp atomic
		total += n;
	}
	printf("%zu lines in %.0f min\n", total, (omp_get_wtime() - start) / 60.0);
	}
	if (!getenv("NOAIM"))
	{	// small things behind gaps: rays aimed at what is seen close by, and at what touches things seen
		const double from = omp_get_wtime(); vector<vector<int>> touch(nb);
#pragma omp parallel for schedule(dynamic, 64)
		for (int a = 0; a < nb; a++) if (S[a].count && !(S[a].kind & K_SKY)) for (int b = 0; b < nb; b++) if (a != b && S[b].count && !(S[b].kind & K_SKY)) { bool o = true; for (int j = 0; j < 3; j++) o &= S[a].lo[j] - 6 < S[b].hi[j] && S[b].lo[j] - 6 < S[a].hi[j]; if (o) touch[a].push_back(b); }
		vector<V> ctr(rows); vector<int> fx(rows, -1), fy(rows), fz(rows); for (int z = 0; z < F[2]; z++) for (int y = 0; y < F[1]; y++) for (int x = 0; x < F[0]; x++) { const int k = row[FK(x, y, z)]; fx[k] = x; fy[k] = y; fz[k] = z; }
		size_t shot = 0, got = 0; int did = 0;
#pragma omp parallel for schedule(dynamic, 16) reduction(+:shot, got)
		for (int me = 0; me < rows; me++)
		{
			if (P[me].empty() || !lines[me]) continue;
			Rng r{ (uint64_t)me * 6151 + 99 }; Bits c(nw); const bool f = side[me] <= cell; const int R = f ? 2 : 0; uint64_t* const own = &bits[me * nw];
			for (int dz = -R; dz <= R; dz++) for (int dy = -R; dy <= R; dy++) for (int dx = -R; dx <= R; dx++) { const int x = fx[me] + dx, y = fy[me] + dy, z = fz[me] + dz; if (x < 0 || y < 0 || z < 0 || x >= F[0] || y >= F[1] || z >= F[2]) continue; const int h = row[FK(x, y, z)]; if (h != me) for (size_t i = 0; i < nw; i++) c[i] |= bits[h * nw + i]; }
			for (int s = 0; s < nb; s++) if (own[s >> 6] >> (s & 63) & 1) for (int q : touch[s]) Set(c, q);
			vector<int> list; for (int s = 0; s < nb; s++) if (Has(c, s) && !(own[s >> 6] >> (s & 63) & 1)) list.push_back(s);
			for (size_t li = 0; li < list.size(); li++)
			{
				const int s = list[li]; const Surf& u = S[s]; if (!u.count || u.kind & K_SKY) continue;
				for (int k = 0; k < 32; k++)
				{
					const int t = k & 1 ? u.first + r.u() % u.count : (int)(lower_bound(A.begin() + u.first, A.begin() + u.first + u.count - 1, r.f() * u.area) - A.begin()); const Tri& q = T[t]; float a = r.f(), b = r.f(); if (a + b > 1.0f) { a = 1 - a; b = 1 - b; }
					const V e = q.a + (q.b - q.a) * a + (q.c - q.a) * b, o = P[me][r.u() % P[me].size()], d = e - o; if (!(u.kind & K_TWO) && dot(d, cross(q.b - q.a, q.c - q.a)) >= 0.0f) continue;
					const float l = len(d); shot++; if (l > 1.0f && Blocked(o, d, 1.0f - min(0.5f, 1.0f / l))) continue;
					__atomic_fetch_or(&own[s >> 6], 1ull << (s & 63), __ATOMIC_RELAXED); got++; for (int w : touch[s]) if (!Has(c, w)) { Set(c, w); if (!(own[w >> 6] >> (w & 63) & 1)) list.push_back(w); } break;
				}
			}
#pragma omp critical(say)
			if (++did % 4000 == 0) { printf("aimed: %d of %d cells, %.0f min\n", did, rows, (omp_get_wtime() - from) / 60.0); fflush(stdout); }
		}
		printf("aimed: %zu rays found %zu more\n", shot, got); fflush(stdout);
	}
	for (int i = 0; i < rows; i++) for (int s = 0; s < nb; s++) if (S[s].kind & K_SKY || S[s].area <= 0.0f || !S[s].count) bits[i * nw + (s >> 6)] |= 1ull << (s & 63);
	// neighbours up to two cubes away that look at each other lend each other what they see: gaps the rays have missed; a cell with next to no room for an eye takes all from those around it
	const int lend = getenv("LEND") ? atoi(getenv("LEND")) : 2;
	vector<uint64_t> own = bits; size_t sumTris = 0, sumN = 0, none = 0; vector<vector<uint32_t>> cells(M); vector<Bits> sets(1); std::map<Bits, int> known;
	for (int m = 0; m < M; m++)
	{
		const int X = m % N[0] * coarse, Y = m / N[0] % N[1] * coarse, Z = m / N[0] / N[1] * coarse; const bool one = row[(size_t)m * n3] == row[(size_t)m * n3 + n3 - 1]; const int parts = one ? 1 : n3;
		for (int k = 0; k < parts; k++)
		{
			const int me = row[(size_t)m * n3 + k]; Bits o(own.begin() + me * nw, own.begin() + (me + 1) * nw); const bool thinCell = P[me].size() < 5 || lines[me] < 20000; bool any = lines[me] > 0;
			if (!one) for (int dz = -2; dz <= 2; dz++) for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++)
			{
				if (!(dx | dy | dz) || abs(dx) + abs(dy) + abs(dz) > lend) continue;
				const int x = X + k % coarse + dx, y = Y + k / coarse % coarse + dy, z = Z + k / coarse / coarse + dz; if (x < 0 || y < 0 || z < 0 || x >= F[0] || y >= F[1] || z >= F[2]) continue;
				const int h = row[FK(x, y, z)]; if (h == me || !lines[h]) continue;
				if (!thinCell) { if (P[h].empty() || P[me].empty()) continue; bool sees = false; for (int k2 = 0; k2 < 16 && !sees; k2++) { const V a = P[me][(k2 * 29 + 7 * h) % P[me].size()], q = P[h][(k2 * 37 + 3 * me) % P[h].size()]; sees = !Blocked(a, q - a, 1.0f) && !Blocked(q, a - q, 1.0f); } if (!sees) continue; }
				any = true; for (size_t i = 0; i < nw; i++) o[i] |= own[h * nw + i];
			}
			if (!any) { cells[m].push_back(0); none++; continue; }
			for (int i = 0; i < ns; i++) if (Has(o, i)) sumTris += S[i].count; sumN++;
			auto it = known.find(o); if (it == known.end()) { known[o] = sets.size(); cells[m].push_back(sets.size()); sets.push_back(o); } else cells[m].push_back(it->second);
		}
	}
	printf("%zu cells know nothing, mean %.0f triangles of %zu\n", none, double(sumTris) / max<size_t>(1, sumN), T.size()); fflush(stdout);
	Merge(cells, sets, ns, more);
	Write(v[3], cells, sets, N, coarse, cell, lo, ns, (int)actor.size()); return 0;
}
