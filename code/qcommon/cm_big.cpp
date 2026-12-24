/*
Open world maps: collision for landscapes and thousands of buildings that brushes cannot hold.
maps/<map>.hit is read next to maps/<map>.bsp when it exists; every other map goes through here untouched.

  "BIGC", 1 (version)
  int N; float x0, y0, cell, zlo, zscale; uint16 height[N * N]           the ground, a field of heights
  uint holes, each: int cell (y * 4096 + x), byte[8] (8 x 8 parts of the cell, bit = open)
  uint materials, each: char name[32]
  uint shapes, each: uint firstVert, verts, firstTri, tris; float lo[3], hi[3]
  uint verts, float[3] each; uint tris, uint[3] each; byte material for each tri (corners counted within the shape)
  uint places, each: uint shape; float matrix[12]                        a shape standing in the world

A triangle is tried as a thin plate, half to each side (the ground: a hand deep, below only), with the same rules and the same epsilon as CM_TraceThroughBrush, so walking, sliding
and stair steps behave as on any map. Everything is worked out relative to the start of the trace: a float has only
1/32 unit left at the far ends of a 512K map. Nothing is written after the load, so traces may run side by side.
*/
#include "cm_local.h"
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

extern int CM_OrOfAllContentsFlagsInMap;

namespace
{
	constexpr int BLOCK = 8;			// cells in the smallest square of the ground's tree
	constexpr float GROUND_THICK = 12.0f, WALL_THICK = 0.5f, EPS = SURFACE_CLIP_EPSILON;

	struct v3 { float x, y, z; float operator[](const int i) const { return (&x)[i]; } float& operator[](const int i) { return (&x)[i]; } };
	struct box_t { v3 lo{ 1e30f, 1e30f, 1e30f }, hi{ -1e30f, -1e30f, -1e30f }; };
	struct node_t { v3 lo; int first; v3 hi; int count; };	// count 0: children first and first + 1
	struct shape_t { uint32_t fv, nv, ft, nt; v3 lo, hi; int root; };
	struct place_t { uint32_t shape; float m[12]; float inv[9]; float mid[3]; };	// inv: 3 x 3, back to the shape
	struct open_t { uint8_t b[8]; };

	struct big_t
	{
		bool on = false;
		int n = 0; float x0 = 0, y0 = 0, cell = 0, zlo = 0, zs = 0;
		std::vector<uint16_t> h;
		std::vector<std::vector<uint16_t>> lo, hi;		// ground tree, [0] = squares of BLOCK cells
		std::vector<int> side;
		std::unordered_map<int, open_t> open;
		std::vector<int> flags;							// surfaceFlags by material
		std::vector<shape_t> shapes;
		std::vector<v3> verts;
		std::vector<uint32_t> tris;
		std::vector<uint8_t> mat;
		std::vector<int> order;							// triangles in the order of the trees
		std::vector<node_t> nodes;
		std::vector<place_t> places;
		std::vector<int> placeOrder;
		std::vector<node_t> top;
	};
	big_t big;

	void Grow(box_t& b, const v3& p) { for (int i = 0; i < 3; i++) { b.lo[i] = std::min(b.lo[i], p[i]); b.hi[i] = std::max(b.hi[i], p[i]); } }
	void Grow(box_t& b, const box_t& o) { Grow(b, o.lo); Grow(b, o.hi); }
	float Area(const box_t& b) { const float x = b.hi.x - b.lo.x, y = b.hi.y - b.lo.y, z = b.hi.z - b.lo.z; return x < 0.0f ? 0.0f : x * y + y * z + z * x; }

	// boxes[item] and items[first .. first + count) -> a tree in out, its root returned
	int Build(const std::vector<box_t>& boxes, int* items, const int first, const int count, std::vector<node_t>& out)
	{
		struct job_t { int node, a, b; };
		const int root = static_cast<int>(out.size());
		out.push_back({});
		std::vector<job_t> jobs{ { root, first, first + count } };
		while (!jobs.empty())
		{
			const job_t j = jobs.back(); jobs.pop_back();
			box_t all, mids;
			for (int i = j.a; i < j.b; i++)
			{
				const box_t& b = boxes[items[i]]; Grow(all, b);
				Grow(mids, v3{ (b.lo.x + b.hi.x) * 0.5f, (b.lo.y + b.hi.y) * 0.5f, (b.lo.z + b.hi.z) * 0.5f });
			}
			node_t& nd = out[j.node]; nd.lo = all.lo; nd.hi = all.hi; nd.first = j.a; nd.count = j.b - j.a;
			if (nd.count <= 4) continue;
			constexpr int BINS = 12;
			float best = Area(all) * nd.count; int ax = -1, cut = 0;
			for (int a = 0; a < 3; a++)
			{
				const float w = mids.hi[a] - mids.lo[a];
				if (w <= 1e-6f) continue;
				box_t bb[BINS]; int bn[BINS] = {};
				for (int i = j.a; i < j.b; i++)
				{
					const box_t& b = boxes[items[i]];
					const int k = std::clamp(static_cast<int>(((b.lo[a] + b.hi[a]) * 0.5f - mids.lo[a]) / w * BINS), 0, BINS - 1);
					Grow(bb[k], b); bn[k]++;
				}
				float right[BINS] = {}; box_t r; int rn = 0;
				for (int k = BINS - 1; k > 0; k--) { if (bn[k]) { Grow(r, bb[k]); rn += bn[k]; } right[k] = Area(r) * rn; }
				box_t l; int ln = 0;
				for (int k = 1; k < BINS; k++)
				{
					if (bn[k - 1]) { Grow(l, bb[k - 1]); ln += bn[k - 1]; }
					const float c = Area(l) * ln + right[k];
					if (ln && ln < nd.count && c < best) { best = c; ax = a; cut = k; }
				}
			}
			int m;
			if (ax < 0)
			{
				if (nd.count <= 16) continue;
				m = (j.a + j.b) / 2;
			}
			else
			{
				const float w = mids.hi[ax] - mids.lo[ax], o = mids.lo[ax];
				m = static_cast<int>(std::partition(items + j.a, items + j.b, [&](const int it) { const box_t& b = boxes[it]; return std::clamp(static_cast<int>(((b.lo[ax] + b.hi[ax]) * 0.5f - o) / w * BINS), 0, BINS - 1) < cut; }) - items);
				if (m == j.a || m == j.b) m = (j.a + j.b) / 2;
			}
			const int c = static_cast<int>(out.size());
			nd.first = c; nd.count = 0;		// before the vector may move
			out.push_back({}); out.push_back({});
			jobs.push_back({ c, j.a, m }); jobs.push_back({ c + 1, m, j.b });
		}
		return root;
	}

	int FlagsOf(const char* name)
	{
		static const struct { const char* n; int f; } known[] = { { "sand", MATERIAL_SAND }, { "rock", MATERIAL_ROCK }, { "plaster", MATERIAL_PLASTER }, { "solidmetal", MATERIAL_SOLIDMETAL },
			{ "solidwood", MATERIAL_SOLIDWOOD }, { "canvas", MATERIAL_CANVAS }, { "tiles", MATERIAL_TILES }, { "greenleaves", MATERIAL_GREENLEAVES } };
		for (const auto& k : known) if (!Q_stricmp(name, k.n)) return k.f;
		return MATERIAL_SAND;
	}

	// ---------------------------------------------------------------- one trace
	struct sweep_t
	{
		traceWork_t* tw;
		double s[3];				// start in the world
		float d[3], e[3];			// way, half size
	};

	// where the way enters a box grown by e; false when it misses it or gets there too late
	inline bool Slab(const float* lo, const float* hi, const float* o, const float* d, const float* e, const float best)
	{
		float a = 0.0f, b = best;
		for (int i = 0; i < 3; i++)
		{
			const float l = lo[i] - e[i] - 0.25f - o[i], h = hi[i] + e[i] + 0.25f - o[i];
			if (d[i] > -1e-9f && d[i] < 1e-9f) { if (l > 0.0f || h < 0.0f) return false; continue; }
			const float k = 1.0f / d[i]; float t0 = l * k, t1 = h * k;
			if (t0 > t1) std::swap(t0, t1);
			a = std::max(a, t0); b = std::min(b, t1);
			if (a > b) return false;
		}
		return true;
	}

	// p: corners relative to the start of the trace. up: the solid side is always below (ground)
	void Triangle(const sweep_t& w, const v3 p[3], const int flags, const bool up)
	{
		const v3 u{ p[1].x - p[0].x, p[1].y - p[0].y, p[1].z - p[0].z }, v{ p[2].x - p[0].x, p[2].y - p[0].y, p[2].z - p[0].z };
		v3 n{ u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x };
		const float l = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
		if (l < 1e-4f) return;
		n.x /= l; n.y /= l; n.z /= l;
		float dist = n.x * p[0].x + n.y * p[0].y + n.z * p[0].z;
		if (up ? n.z < 0.0f : dist > 0.0f) { n.x = -n.x; n.y = -n.y; n.z = -n.z; dist = -dist; }	// walls: the side the trace starts on

		bool startout = false, getout = false;
		float enter = -1.0f, leave = 1.0f; v3 cn{ 0, 0, 0 }; float cd = 0.0f;
		// as CM_TraceThroughBrush; o = plane distance from the start of the trace
		auto plane = [&](const v3& q, const float o) -> bool
		{
			const float d1 = -(o + std::fabs(q.x) * w.e[0] + std::fabs(q.y) * w.e[1] + std::fabs(q.z) * w.e[2]);
			const float d2 = d1 + q.x * w.d[0] + q.y * w.d[1] + q.z * w.d[2];
			if (d2 > 0.0f) getout = true;
			if (d1 > 0.0f) startout = true;
			if (d1 > 0.0f && (d2 >= EPS || d2 >= d1)) return false;
			if (d1 <= 0.0f && d2 <= 0.0f) return true;
			if (d1 > d2)
			{
				const float f = std::max(0.0f, (d1 - EPS) / (d1 - d2));
				if (f > enter) { enter = f; cn = q; cd = o; }
			}
			else leave = std::min(leave, std::min(1.0f, (d1 + EPS) / (d1 - d2)));
			return true;
		};
		// how far the plate reaches past the triangle along a direction q
		auto past = [&](const v3& q) { const float k = q.x * n.x + q.y * n.y + q.z * n.z; return up ? std::max(0.0f, -k * GROUND_THICK) : std::fabs(k) * WALL_THICK * 0.5f; };
		auto side = [&](const v3& q, const float o) { return plane(q, o + past(q)); };
		if (!side(n, dist)) return;
		for (int i = 0; i < 3; i++)
		{
			const float lo = std::min(p[0][i], std::min(p[1][i], p[2][i])), hi = std::max(p[0][i], std::max(p[1][i], p[2][i]));
			v3 q{ 0, 0, 0 };
			q[i] = 1.0f; if (!side(q, hi)) return;
			q[i] = -1.0f; if (!side(q, -lo)) return;
		}
		if (!side(v3{ -n.x, -n.y, -n.z }, -dist)) return;
		for (int k = 0; k < 3; k++)
		{
			const v3& a = p[k], & b = p[(k + 1) % 3], & c = p[(k + 2) % 3];
			const v3 g{ b.x - a.x, b.y - a.y, b.z - a.z };
			for (int i = 0; i < 4; i++)
			{	// edge x axis, and the plane that stands on the edge
				v3 q = i == 0 ? v3{ 0, g.z, -g.y } : i == 1 ? v3{ -g.z, 0, g.x } : i == 2 ? v3{ g.y, -g.x, 0 } : v3{ g.y * n.z - g.z * n.y, g.z * n.x - g.x * n.z, g.x * n.y - g.y * n.x };
				const float m = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
				if (m < 1e-3f) continue;
				q.x /= m; q.y /= m; q.z /= m;
				float oa = q.x * a.x + q.y * a.y + q.z * a.z, oc = q.x * c.x + q.y * c.y + q.z * c.z;
				if (oc > oa) { q.x = -q.x; q.y = -q.y; q.z = -q.z; oa = -oa; oc = -oc; }
				if (!side(q, oa)) return;
				if (i < 3 && !side(v3{ -q.x, -q.y, -q.z }, -oc)) return;
			}
		}

		trace_t& t = w.tw->trace;
		if (!startout)
		{
			t.startsolid = qtrue; t.contents |= CONTENTS_SOLID | CONTENTS_OPAQUE;
			if (!getout) { t.allsolid = qtrue; t.fraction = 0; }
			return;
		}
		if (enter < leave && enter > -1.0f && enter < t.fraction)
		{
			t.fraction = enter;
			t.plane.normal[0] = cn.x; t.plane.normal[1] = cn.y; t.plane.normal[2] = cn.z;
			t.plane.dist = static_cast<float>(cd + cn.x * w.s[0] + cn.y * w.s[1] + cn.z * w.s[2]);
			t.plane.type = PlaneTypeForNormal(t.plane.normal);
			SetPlaneSignbits(&t.plane);
			t.surfaceFlags = flags;
			t.contents = CONTENTS_SOLID | CONTENTS_OPAQUE;
		}
	}

	inline float High(const int x, const int y) { return big.zlo + big.zs * big.h[static_cast<size_t>(y) * big.n + x]; }

	void Cell(const sweep_t& w, const int x, const int y)
	{
		const float ox = static_cast<float>(big.x0 + static_cast<double>(x) * big.cell - w.s[0]), oy = static_cast<float>(big.y0 + static_cast<double>(y) * big.cell - w.s[1]), c = big.cell;
		const float sz = static_cast<float>(w.s[2]);
		const float h00 = High(x, y) - sz, h10 = High(x + 1, y) - sz, h01 = High(x, y + 1) - sz, h11 = High(x + 1, y + 1) - sz;
		const bool alt = ((x ^ y) & 1) != 0;
		const auto it = big.open.empty() ? big.open.end() : big.open.find(y * 4096 + x);
		if (it == big.open.end())
		{
			const v3 a{ ox, oy, h00 }, b{ ox + c, oy, h10 }, d{ ox, oy + c, h01 }, e{ ox + c, oy + c, h11 };
			if (alt) { const v3 p[3] = { a, b, d }, q[3] = { b, e, d }; Triangle(w, p, MATERIAL_SAND, true); Triangle(w, q, MATERIAL_SAND, true); }
			else { const v3 p[3] = { a, b, e }, q[3] = { a, e, d }; Triangle(w, p, MATERIAL_SAND, true); Triangle(w, q, MATERIAL_SAND, true); }
			return;
		}
		auto at = [&](const float u, const float v)
		{
			if (alt) return u + v < 1.0f ? h00 + (h10 - h00) * u + (h01 - h00) * v : h11 + (h01 - h11) * (1.0f - u) + (h10 - h11) * (1.0f - v);
			return u > v ? h00 + (h10 - h00) * u + (h11 - h10) * v : h00 + (h11 - h01) * u + (h01 - h00) * v;
		};
		for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++)
		{
			if (it->second.b[j] >> i & 1) continue;
			const float u0 = i / 8.0f, v0 = j / 8.0f, u1 = u0 + 0.125f, v1 = v0 + 0.125f;
			const v3 a{ ox + c * u0, oy + c * v0, at(u0, v0) }, b{ ox + c * u1, oy + c * v0, at(u1, v0) }, d{ ox + c * u0, oy + c * v1, at(u0, v1) }, e{ ox + c * u1, oy + c * v1, at(u1, v1) };
			const float lo[3] = { a.x, a.y, std::min(std::min(a.z, b.z), std::min(d.z, e.z)) - GROUND_THICK }, hi[3] = { e.x, e.y, std::max(std::max(a.z, b.z), std::max(d.z, e.z)) }, zero[3] = {};
			if (!Slab(lo, hi, zero, w.d, w.e, w.tw->trace.fraction)) continue;
			if (alt) { const v3 p[3] = { a, b, d }, q[3] = { b, e, d }; Triangle(w, p, MATERIAL_SAND, true); Triangle(w, q, MATERIAL_SAND, true); }
			else { const v3 p[3] = { a, b, e }, q[3] = { a, e, d }; Triangle(w, p, MATERIAL_SAND, true); Triangle(w, q, MATERIAL_SAND, true); }
		}
	}

	void Ground(const sweep_t& w)
	{
		if (big.lo.empty()) return;
		struct job_t { int level, x, y; } stack[64]; int sp = 0;
		stack[sp++] = { static_cast<int>(big.lo.size()) - 1, 0, 0 };
		const float zero[3] = {};
		while (sp > 0)
		{
			const job_t j = stack[--sp];
			const int side = big.side[j.level]; const float sz = BLOCK * big.cell * (1 << j.level);
			const size_t at = static_cast<size_t>(j.y) * side + j.x;
			float lo[3], hi[3];
			lo[0] = static_cast<float>(big.x0 + static_cast<double>(j.x) * sz - w.s[0]); hi[0] = lo[0] + sz;
			lo[1] = static_cast<float>(big.y0 + static_cast<double>(j.y) * sz - w.s[1]); hi[1] = lo[1] + sz;
			lo[2] = static_cast<float>(big.zlo + big.zs * big.lo[j.level][at] - GROUND_THICK - w.s[2]); hi[2] = static_cast<float>(big.zlo + big.zs * big.hi[j.level][at] - w.s[2]);
			if (!Slab(lo, hi, zero, w.d, w.e, w.tw->trace.fraction)) continue;
			if (j.level > 0)
			{	// the nearer quarter is taken off the stack first
				const int s = big.side[j.level - 1], fx = w.d[0] < 0.0f, fy = w.d[1] < 0.0f;
				for (int k = 3; k >= 0; k--)
				{
					const int x = j.x * 2 + ((k & 1) ^ fx), y = j.y * 2 + ((k >> 1) ^ fy);
					if (x < s && y < s) stack[sp++] = { j.level - 1, x, y };
				}
				continue;
			}
			for (int y = j.y * BLOCK; y < (j.y + 1) * BLOCK && y < big.n - 1; y++) for (int x = j.x * BLOCK; x < (j.x + 1) * BLOCK && x < big.n - 1; x++)
			{
				const size_t k = static_cast<size_t>(y) * big.n + x;
				const uint16_t a = big.h[k], b = big.h[k + 1], c = big.h[k + big.n], d = big.h[k + big.n + 1];
				const float cl[3] = { static_cast<float>(big.x0 + static_cast<double>(x) * big.cell - w.s[0]), static_cast<float>(big.y0 + static_cast<double>(y) * big.cell - w.s[1]), static_cast<float>(big.zlo + big.zs * std::min(std::min(a, b), std::min(c, d)) - GROUND_THICK - w.s[2]) };
				const float ch[3] = { cl[0] + big.cell, cl[1] + big.cell, static_cast<float>(big.zlo + big.zs * std::max(std::max(a, b), std::max(c, d)) - w.s[2]) };
				if (Slab(cl, ch, zero, w.d, w.e, w.tw->trace.fraction)) Cell(w, x, y);
			}
		}
	}

	void Shape(const sweep_t& w, const place_t& pl)
	{
		const shape_t& s = big.shapes[pl.shape];
		if (s.root < 0) return;
		// the way, seen from the shape
		float o[3], d[3], e[3]; double r[3];
		for (int i = 0; i < 3; i++) r[i] = w.s[i] - pl.m[i * 4 + 3];
		for (int i = 0; i < 3; i++)
		{
			const float* q = pl.inv + i * 3;
			o[i] = static_cast<float>(q[0] * r[0] + q[1] * r[1] + q[2] * r[2]);
			d[i] = q[0] * w.d[0] + q[1] * w.d[1] + q[2] * w.d[2];
			e[i] = std::fabs(q[0]) * (w.e[0] + 1.25f) + std::fabs(q[1]) * (w.e[1] + 1.25f) + std::fabs(q[2]) * (w.e[2] + 1.25f) - 0.2499f;	// Slab adds a quarter
		}
		const float off[3] = { static_cast<float>(pl.m[3] - w.s[0]), static_cast<float>(pl.m[7] - w.s[1]), static_cast<float>(pl.m[11] - w.s[2]) };
		int stack[96]; int sp = 0; stack[sp++] = s.root;
		while (sp > 0)
		{
			const node_t& n = big.nodes[stack[--sp]];
			if (!Slab(&n.lo.x, &n.hi.x, o, d, e, w.tw->trace.fraction)) continue;
			if (!n.count) { if (sp < 94) { stack[sp++] = n.first; stack[sp++] = n.first + 1; } continue; }
			for (int i = n.first; i < n.first + n.count; i++)
			{
				const int t = big.order[i]; const uint32_t* ix = &big.tris[static_cast<size_t>(t) * 3];
				v3 p[3]; float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
				for (int k = 0; k < 3; k++)
				{
					const v3& v = big.verts[ix[k]];
					for (int c = 0; c < 3; c++) { const float f = pl.m[c * 4] * v.x + pl.m[c * 4 + 1] * v.y + pl.m[c * 4 + 2] * v.z + off[c]; p[k][c] = f; lo[c] = std::min(lo[c], f); hi[c] = std::max(hi[c], f); }
				}
				const float zero[3] = {}, g[3] = { w.e[0] + 1.0f, w.e[1] + 1.0f, w.e[2] + 1.0f };
				if (Slab(lo, hi, zero, w.d, g, w.tw->trace.fraction)) Triangle(w, p, big.flags[big.mat[t]], false);
			}
		}
	}

	void Places(const sweep_t& w)
	{
		if (big.top.empty()) return;
		const float o[3] = { static_cast<float>(w.s[0]), static_cast<float>(w.s[1]), static_cast<float>(w.s[2]) }, g[3] = { w.e[0] + 1.0f, w.e[1] + 1.0f, w.e[2] + 1.0f };
		int stack[96]; int sp = 0; stack[sp++] = 0;
		while (sp > 0)
		{
			const node_t& n = big.top[stack[--sp]];
			if (!Slab(&n.lo.x, &n.hi.x, o, w.d, g, w.tw->trace.fraction)) continue;
			if (!n.count) { if (sp < 94) { stack[sp++] = n.first; stack[sp++] = n.first + 1; } continue; }
			for (int i = n.first; i < n.first + n.count; i++) Shape(w, big.places[big.placeOrder[i]]);
		}
	}
}

void CM_BigFree() { big = big_t(); }
bool CM_BigActive() { return big.on; }

void CM_BigLoad(const char* bspName)
{
	CM_BigFree();
	char path[MAX_QPATH];
	COM_StripExtension(bspName, path, sizeof path);
	Q_strcat(path, sizeof path, ".hit");
	void* buf = nullptr;
	const int len = FS_ReadFile(path, &buf);
	if (len < 40 || !buf) { if (buf) FS_FreeFile(buf); return; }

	const int from = Sys_Milliseconds();
	const uint8_t* p = static_cast<const uint8_t*>(buf), * end = p + len;
	bool ok = true;
	auto take = [&](void* to, const size_t bytes) { if (!ok || static_cast<size_t>(end - p) < bytes) { ok = false; return; } if (bytes) memcpy(to, p, bytes); p += bytes; };
	auto number = [&]() { uint32_t v = 0; take(&v, 4); return v; };
	auto fits = [&](const size_t count, const size_t each) { if (count > static_cast<size_t>(end - p) / each) ok = false; return ok; };

	char id[4] = {}; take(id, 4);
	if (memcmp(id, "BIGC", 4) || number() != 1) ok = false;
	take(&big.n, 4); take(&big.x0, 4); take(&big.y0, 4); take(&big.cell, 4); take(&big.zlo, 4); take(&big.zs, 4);
	if (ok && (big.n < 2 || big.n > 16385 || !(big.cell > 0.0f))) ok = false;
	if (ok && fits(static_cast<size_t>(big.n) * big.n, 2)) { big.h.resize(static_cast<size_t>(big.n) * big.n); take(big.h.data(), big.h.size() * 2); }
	const uint32_t holes = number();
	if (ok && fits(holes, 12)) { big.open.reserve(holes * 2); for (uint32_t i = 0; i < holes; i++) { int c = 0; open_t o{}; take(&c, 4); take(o.b, 8); big.open[c] = o; } }
	const uint32_t mats = number();
	if (ok && fits(mats, 32)) for (uint32_t i = 0; i < mats; i++) { char name[33] = {}; take(name, 32); big.flags.push_back(FlagsOf(name)); }
	big.flags.resize(256, MATERIAL_SAND);
	const uint32_t shapes = number();
	if (ok && fits(shapes, 40)) for (uint32_t i = 0; i < shapes; i++) { shape_t s{}; take(&s.fv, 16); take(&s.lo, 12); take(&s.hi, 12); big.shapes.push_back(s); }
	const uint32_t verts = number();
	if (ok && fits(verts, 12)) { big.verts.resize(verts); take(big.verts.data(), static_cast<size_t>(verts) * 12); }
	const uint32_t tris = number();
	if (ok && fits(tris, 13)) { big.tris.resize(static_cast<size_t>(tris) * 3); take(big.tris.data(), static_cast<size_t>(tris) * 12); big.mat.resize(tris); take(big.mat.data(), tris); }
	const uint32_t places = number();
	if (ok && fits(places, 52)) for (uint32_t i = 0; i < places; i++) { place_t q{}; take(&q.shape, 4); take(q.m, 48); big.places.push_back(q); }
	FS_FreeFile(buf);

	for (const shape_t& s : big.shapes)
	{	// a triangle counts its corners from the first of its shape
		if (static_cast<uint64_t>(s.ft) + s.nt > tris || static_cast<uint64_t>(s.fv) + s.nv > verts) { ok = false; break; }
		for (size_t i = static_cast<size_t>(s.ft) * 3; i < (static_cast<size_t>(s.ft) + s.nt) * 3; i++)
		{
			if (big.tris[i] >= s.nv) { ok = false; break; }
			big.tris[i] += s.fv;
		}
	}
	for (const place_t& q : big.places) if (q.shape >= big.shapes.size()) ok = false;
	if (!ok) { CM_BigFree(); Com_Error(ERR_DROP, "%s is damaged", path); }

	// ground: lowest and highest point of ever larger squares
	for (int s = (big.n - 1 + BLOCK - 1) / BLOCK, level = 0; ; s = (s + 1) / 2, level++)
	{
		std::vector<uint16_t> lo(static_cast<size_t>(s) * s, 65535), hi(static_cast<size_t>(s) * s, 0);
		if (!level)
			for (int y = 0; y < big.n; y++) for (int x = 0; x < big.n; x++)
			{
				const uint16_t v = big.h[static_cast<size_t>(y) * big.n + x];
				for (int j = std::max(0, y - 1) / BLOCK; j <= y / BLOCK && j < s; j++) for (int i = std::max(0, x - 1) / BLOCK; i <= x / BLOCK && i < s; i++)
				{
					const size_t k = static_cast<size_t>(j) * s + i; lo[k] = std::min(lo[k], v); hi[k] = std::max(hi[k], v);
				}
			}
		else
		{
			const int q = big.side.back();
			for (int y = 0; y < q; y++) for (int x = 0; x < q; x++)
			{
				const size_t k = static_cast<size_t>(y / 2) * s + x / 2, f = static_cast<size_t>(y) * q + x;
				lo[k] = std::min(lo[k], big.lo.back()[f]); hi[k] = std::max(hi[k], big.hi.back()[f]);
			}
		}
		big.side.push_back(s); big.lo.push_back(std::move(lo)); big.hi.push_back(std::move(hi));
		if (s <= 1) break;
	}

	std::vector<box_t> boxes(tris);
	big.order.resize(tris);
	for (uint32_t i = 0; i < tris; i++) { big.order[i] = static_cast<int>(i); for (int k = 0; k < 3; k++) Grow(boxes[i], big.verts[big.tris[static_cast<size_t>(i) * 3 + k]]); }
	big.nodes.reserve(tris);
	for (shape_t& s : big.shapes) s.root = !s.nt ? -1 : Build(boxes, big.order.data(), static_cast<int>(s.ft), static_cast<int>(s.nt), big.nodes);

	std::vector<box_t> pb(places);
	big.placeOrder.resize(places);
	for (uint32_t i = 0; i < places; i++)
	{
		place_t& q = big.places[i]; const float* m = q.m; big.placeOrder[i] = static_cast<int>(i);
		const double a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], k = m[10];
		const double det = a * (e * k - f * h) - b * (d * k - f * g) + c * (d * h - e * g), r = std::fabs(det) > 1e-12 ? 1.0 / det : 0.0;
		const double inv[9] = { (e * k - f * h) * r, (c * h - b * k) * r, (b * f - c * e) * r, (f * g - d * k) * r, (a * k - c * g) * r, (c * d - a * f) * r, (d * h - e * g) * r, (b * g - a * h) * r, (a * e - b * d) * r };
		for (int j = 0; j < 9; j++) q.inv[j] = static_cast<float>(inv[j]);
		const shape_t& s = big.shapes[q.shape];
		for (int j = 0; j < 8; j++)
		{
			const v3 v{ j & 1 ? s.hi.x : s.lo.x, j & 2 ? s.hi.y : s.lo.y, j & 4 ? s.hi.z : s.lo.z };
			Grow(pb[i], v3{ m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3], m[4] * v.x + m[5] * v.y + m[6] * v.z + m[7], m[8] * v.x + m[9] * v.y + m[10] * v.z + m[11] });
		}
	}
	if (places) Build(pb, big.placeOrder.data(), 0, static_cast<int>(places), big.top);
	big.on = true;
	CM_OrOfAllContentsFlagsInMap |= CONTENTS_SOLID | CONTENTS_OPAQUE;
	Com_Printf("Open world collision: %i x %i ground, %u shapes, %u triangles, %u places (%i ms)\n", big.n, big.n, shapes, tris, places, Sys_Milliseconds() - from);
}

void CM_BigTrace(traceWork_t* tw)
{
	if (!big.on || !(tw->contents & (CONTENTS_SOLID | CONTENTS_OPAQUE)) || tw->trace.allsolid) return;
	sweep_t w; w.tw = tw;
	for (int i = 0; i < 3; i++) { w.s[i] = tw->start[i]; w.d[i] = static_cast<float>(static_cast<double>(tw->end[i]) - tw->start[i]); w.e[i] = tw->size[1][i]; }
	Ground(w);
	if (!tw->trace.allsolid) Places(w);
}
