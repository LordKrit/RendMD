// rmd_filmRays: the scene as the graphics card's ray tracing wants it, see tr_film_rays.cpp. Part of tr_aaa.cpp
#include "tr_film_rays.h"
#include <unordered_map>
#include <unordered_set>
bool R_FILM_Skin(const CRenderableSurface* surf, const trRefEntity_t* ent, std::vector<float>& xyz, std::vector<float>& nrm, std::vector<float>& uv, const float** st, const int** tris, int* numTris);	// tr_ghoul2.cpp

static struct
{
	bool tried, off; char why[256]; const world_t* world; bool worldOk;
	std::unordered_map<const image_t*, int> layer; std::vector<byte> pics; bool picsNew;
	std::vector<float> pos; std::vector<rayTri_t> tri; std::unordered_set<uint64_t> seen; int seenFrame;
	GLuint pack, tex[4], blur[2], past[4]; int turn, pastFrame; int w, h; bool now;	// this frame has rays
	int ms;
} s_rays;
static constexpr int RAY_PIC = 128;

static void RaysDrop(const bool contextLost)
{
	for (GLuint* t : { &s_rays.pack, &s_rays.tex[0], &s_rays.tex[1], &s_rays.tex[2], &s_rays.tex[3], &s_rays.blur[0], &s_rays.blur[1], &s_rays.past[0], &s_rays.past[1], &s_rays.past[2], &s_rays.past[3] }) { if (*t && !contextLost) qglDeleteTextures(1, t); *t = 0; }
	s_rays.w = s_rays.h = 0; s_rays.world = nullptr; s_rays.layer.clear(); s_rays.pics.clear(); s_rays.now = false; s_rays.pos.clear(); s_rays.tri.clear(); s_rays.seen.clear();
	if (contextLost) { RAY_Shutdown(); s_rays.tried = false; }
}
static bool RaysOn() { const int k = s_film.rays->integer; return FilmOn() && !s_rays.off && (k >= 2 || (k == 1 && s_film.rec)); }

// the picture of a shader, 128 x 128 and in its own colours. 0 is grey
static int RayPicture(const image_t* img)
{
	if (s_rays.pics.empty()) s_rays.pics.assign(RAY_PIC * RAY_PIC * 4, 128);
	if (!img || img->flags & IMGFLAG_CUBEMAP) return 0;
	const auto it = s_rays.layer.find(img); if (it != s_rays.layer.end()) return it->second;
	const int n = static_cast<int>(s_rays.pics.size() / (RAY_PIC * RAY_PIC * 4)); if (n >= 1024) return 0;
	GL_BindToTMU(const_cast<image_t*>(img), 0); GL_SelectTexture(0); GLint w = 0, h = 0; int level = 0; qglGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w); qglGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
	if (img->flags & IMGFLAG_MIPMAP) while ((w > RAY_PIC || h > RAY_PIC) && level < 12) { GLint a = 0, b = 0; qglGetTexLevelParameteriv(GL_TEXTURE_2D, level + 1, GL_TEXTURE_WIDTH, &a); qglGetTexLevelParameteriv(GL_TEXTURE_2D, level + 1, GL_TEXTURE_HEIGHT, &b); if (a <= 0 || b <= 0) break; w = a; h = b; level++; }
	if (w <= 0 || h <= 0 || w > 4096 || h > 4096) { s_rays.layer[img] = 0; return 0; }
	std::vector<byte> px(static_cast<size_t>(w) * h * 4); GLint pack = 4; qglGetIntegerv(GL_PACK_ALIGNMENT, &pack); qglPixelStorei(GL_PACK_ALIGNMENT, 4); qglGetTexImage(GL_TEXTURE_2D, level, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); qglPixelStorei(GL_PACK_ALIGNMENT, pack);
	const size_t at = s_rays.pics.size(); s_rays.pics.resize(at + RAY_PIC * RAY_PIC * 4);
	for (int y = 0; y < RAY_PIC; y++) for (int x = 0; x < RAY_PIC; x++) memcpy(&s_rays.pics[at + (y * RAY_PIC + x) * 4], &px[(static_cast<size_t>(y * h / RAY_PIC) * w + x * w / RAY_PIC) * 4], 4);
	s_rays.picsNew = true; s_rays.layer[img] = n; return n;
}
// what a shader looks like to a ray, or false: rays go through it
static bool RayMaterial(const shader_t* sh, uint32_t* mat)
{
	if (!sh || sh->isSky || sh->sort > SS_OPAQUE + 0.01f && sh->sort != SS_SEE_THROUGH || sh->surfaceFlags & (SURF_NODRAW | SURF_SKY)) return false;
	const image_t* pic = nullptr; bool glow = false;
	for (int i = 0; i < MAX_SHADER_STAGES && sh->stages[i]; i++)
	{
		const shaderStage_t* st = sh->stages[i]; if (!st->active) continue;
		if (st->glow) glow = true;
		if (!pic && st->bundle[TB_DIFFUSEMAP].image[0] && !st->bundle[TB_DIFFUSEMAP].isLightmap) { if (i == 0 && st->stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) return false; pic = st->bundle[TB_DIFFUSEMAP].image[0]; }
	}
	if (!pic) return false;
	*mat = static_cast<uint32_t>(RayPicture(pic)) | (glow && !sh->stages[1] ? 24u : 0u) << 12; return true;
}
static uint32_t RayLight(const float* rgb) { uint32_t o = 0; for (int i = 0; i < 3; i++) o |= static_cast<uint32_t>(Com_Clamp(0.0f, 255.0f, sqrtf(Q_max(0.0f, rgb[i]) * 0.25f) * 255.0f)) << (8 * i); return o; }

// the map's light on a face, from its light volume
static bool RayFace(const vec3_t mid, const vec3_t n, vec3_t out)
{
	vec3_t p, l; VectorMA(mid, 10.0f, n, p); trRefEntity_t e; memset(&e, 0, sizeof(e));
	if (R_AAA_BakeEntity(p, &e)) { VectorCopy(e.lightDir, l); const float s = Q_max(0.0f, DotProduct(l, n)); for (int i = 0; i < 3; i++) { out[i] = e.directedLight[i] * s / 255.0f; for (int a = 0; a < 3; a++) out[i] += n[a] * n[a] * e.ambientCube[a * 2 + (n[a] < 0.0f ? 1 : 0)][i] / 255.0f; } }
	else return false;
	return true;
}
static void RaysWorld()
{
	if (s_rays.world == tr.world) return;
	s_rays.world = tr.world; s_rays.worldOk = false; std::vector<float> pos; std::vector<rayTri_t> tri; size_t n = 0;
	for (int i = 0; i < tr.world->numWorldSurfaces; i++) { const msurface_t& s = tr.world->surfaces[i]; if (*s.data == SF_FACE || *s.data == SF_GRID || *s.data == SF_TRIANGLES) n += reinterpret_cast<const srfBspSurface_t*>(s.data)->numIndexes / 3; }
	if (n > 6000000) { ri.Printf(PRINT_WARNING, "film: %i triangles are too many for rays\n", static_cast<int>(n)); return; }
	pos.reserve(n * 9); tri.reserve(n);
	for (int i = 0; i < tr.world->numWorldSurfaces; i++)
	{
		const msurface_t& s = tr.world->surfaces[i]; if (*s.data != SF_FACE && *s.data != SF_GRID && *s.data != SF_TRIANGLES) continue;
		const srfBspSurface_t* f = reinterpret_cast<const srfBspSurface_t*>(s.data); uint32_t mat; if ((!f->verts && !f->thin) || !RayMaterial(s.shader, &mat)) continue;
		for (int k = 0; k + 2 < f->numIndexes; k += 3)
		{
			rayTri_t t = {}; t.mat = mat; vec3_t l = {}, p[3];
			for (int c = 0; c < 3; c++)
			{
				const int v = f->indexes[k + c];
				if (f->verts) { const srfVert_t& q = f->verts[v]; VectorCopy(q.xyz, p[c]); t.uv[c][0] = q.st[0]; t.uv[c][1] = q.st[1]; t.n[c] = RAY_Oct(q.normal); VectorMA(l, 1.0f / 3.0f, q.vertexColors[0], l); }
				else VectorCopy(f->thin[v].xyz, p[c]);
			}
			if (!f->verts) { vec3_t a, b, m; VectorSubtract(p[1], p[0], a); VectorSubtract(p[2], p[0], b); CrossProduct(b, a, m); VectorNormalize(m); t.n[0] = t.n[1] = t.n[2] = RAY_Oct(m); }
			{ vec3_t a, b, m, mid, q; VectorSubtract(p[1], p[0], a); VectorSubtract(p[2], p[0], b); CrossProduct(b, a, m); if (VectorNormalize(m) > 0.0f) { for (int c = 0; c < 3; c++) mid[c] = (p[0][c] + p[1][c] + p[2][c]) / 3.0f; if (RayFace(mid, m, q)) VectorCopy(q, l); } }
			t.light = RayLight(l); tri.push_back(t); for (const vec3_t& q : p) pos.insert(pos.end(), q, q + 3);
		}
	}
	s_rays.worldOk = !tri.empty() && RAY_World(pos.data(), tri.data(), static_cast<int>(tri.size()));
	ri.Printf(PRINT_ALL, "film: rays see %i triangles of the map%s\n", static_cast<int>(tri.size()), s_rays.worldOk ? "" : ", but the graphics card refused them");
}

// every view of the frame brings what it draws: the lamps see what the camera does not
void R_FILM_Gather(const drawSurf_t* surfs, const int count)
{
	if (!s_rays.now || !(backEnd.viewParms.viewParmType == VPT_MAIN || (backEnd.viewParms.targetFbo && backEnd.viewParms.targetFbo->depthBuffer == 0 && backEnd.viewParms.viewParmType == VPT_POINT_SHADOWS)) || backEnd.refdef.rdflags & RDF_NOWORLDMODEL) return;
	const int frame = backEndData->realFrameNumber; if (frame != s_rays.seenFrame) { s_rays.seenFrame = frame; s_rays.seen.clear(); s_rays.pos.clear(); s_rays.tri.clear(); }
	static std::vector<float> xyz, nrm, uv;
	for (int i = 0; i < count; i++)
	{
		const surfaceType_t type = *surfs[i].surface; if (type != SF_MDX && type != SF_VBO_MDVMESH && type != SF_MDV) continue;
		int num, cube, post; shader_t* sh; R_DecomposeSort(surfs[i].sort, &num, &sh, &cube, &post); if (num == REFENTITYNUM_WORLD || num >= backEnd.refdef.num_entities) continue;
		const trRefEntity_t* ent = backEnd.refdef.entities + num; if (ent->e.renderfx & (RF_FIRST_PERSON | RF_NOSHADOW) || s_rays.tri.size() > 1500000) continue;
		const void* what = type == SF_MDX ? static_cast<const void*>(reinterpret_cast<const CRenderableSurface*>(surfs[i].surface)->surfaceData) : surfs[i].surface;
		// in a lamp's view many shaders are one plain one: the surface comes with the camera's view, or grey if only the lamp sees it
		const uint64_t key = reinterpret_cast<uintptr_t>(what) * 31u + num; uint32_t mat; if (s_rays.seen.count(key) || !RayMaterial(sh, &mat)) continue;
		vec3_t l; for (int k = 0; k < 3; k++) l[k] = (ent->ambientLight[k] / s_film.grid + ent->directedLight[k] * 0.3f) / 255.0f; const uint32_t light = RayLight(l);
		const auto add = [&](const float* P, const float* N, const float* st, const int a, const int b, const int c)
			{
				rayTri_t t = {}; t.mat = mat; t.light = light; int k = 0; for (const int v : { a, b, c }) { t.uv[k][0] = st[v * 2]; t.uv[k][1] = st[v * 2 + 1]; t.n[k++] = RAY_Oct(N + v * 3); s_rays.pos.insert(s_rays.pos.end(), P + v * 3, P + v * 3 + 3); }
				s_rays.tri.push_back(t);
			};
		if (type == SF_MDX)
		{
			const CRenderableSurface* rs = reinterpret_cast<const CRenderableSurface*>(surfs[i].surface); const float* st; const int* tr3; int n;
			if (!R_FILM_Skin(rs, ent, xyz, nrm, uv, &st, &tr3, &n)) continue;
			for (int k = 0; k < n; k++) add(xyz.data(), nrm.data(), st, tr3[k * 3], tr3[k * 3 + 1], tr3[k * 3 + 2]);
		}
		else
		{
			const mdvSurface_t* m = type == SF_MDV ? reinterpret_cast<const mdvSurface_t*>(surfs[i].surface) : reinterpret_cast<const srfVBOMDVMesh_t*>(surfs[i].surface)->mdvSurface; if (!m || !m->verts) continue;
			const int fr = m->model && m->model->numFrames > 0 ? Com_Clampi(0, m->model->numFrames - 1, ent->e.frame) : 0; const mdvVertex_t* v = m->verts + static_cast<size_t>(fr) * m->numVerts; xyz.resize(static_cast<size_t>(m->numVerts) * 3); nrm.resize(xyz.size());
			for (int k = 0; k < m->numVerts; k++) for (int r = 0; r < 3; r++)
			{
				xyz[static_cast<size_t>(k) * 3 + r] = ent->e.origin[r] + ent->e.axis[0][r] * v[k].xyz[0] + ent->e.axis[1][r] * v[k].xyz[1] + ent->e.axis[2][r] * v[k].xyz[2];
				nrm[static_cast<size_t>(k) * 3 + r] = ent->e.axis[0][r] * v[k].normal[0] + ent->e.axis[1][r] * v[k].normal[1] + ent->e.axis[2][r] * v[k].normal[2];
			}
			for (int k = 0; k + 2 < m->numIndexes; k += 3) add(xyz.data(), nrm.data(), &m->st[0].st[0], m->indexes[k], m->indexes[k + 1], m->indexes[k + 2]);
		}
		s_rays.seen.insert(key);
	}
}
// before the views of a frame: will there be rays
static void RaysBegin(const int now)
{
	s_rays.now = false; if (!RaysOn() || FilmShut(now)) return;
	if (!s_rays.tried) { s_rays.tried = true; s_rays.off = !RAY_Init(s_rays.why, sizeof(s_rays.why)); ri.Printf(PRINT_ALL, s_rays.off ? "film: no ray tracing: %s\n" : "film: ray tracing on %s\n", s_rays.why); }
	s_rays.now = !s_rays.off;
}
// true: s_rays.tex holds bounce, mirrors and the shadows of the lamps for this frame
static bool RaysTrace()
{
	if (!s_rays.now) return false;
	const int t0 = ri.Milliseconds(), f = s_film.rec ? 1 : 2, w = (s_width + f - 1) / f, h = (s_height + f - 1) / f; const look_t* l = FilmLook();
	RaysWorld(); if (!s_rays.worldOk) return false;
	if (s_rays.w != w || s_rays.h != h)
	{
		for (GLuint* t : { &s_rays.pack, &s_rays.tex[0], &s_rays.tex[1], &s_rays.tex[2], &s_rays.tex[3], &s_rays.blur[0], &s_rays.blur[1], &s_rays.past[0], &s_rays.past[1], &s_rays.past[2], &s_rays.past[3] }) { if (*t) qglDeleteTextures(1, t); *t = 0; }
		DropTargets(false); s_rays.w = w; s_rays.h = h;	// a new picture may get the name of an old one
		for (int i = 0; i < 4; i++) s_rays.tex[i] = MakeTex(w, h, 1, i < 2 ? GL_RGBA16F : GL_RGBA8, GL_NEAREST); for (GLuint& t : s_rays.blur) t = MakeTex(w, h, 1, GL_RGBA16F, GL_NEAREST); for (GLuint& t : s_rays.past) t = MakeTex(w, h, 1, GL_RGBA16F, GL_NEAREST); s_rays.pastFrame = -9;
		qglGenTextures(1, &s_rays.pack); GL_SelectTexture(0); qglBindTexture(GL_TEXTURE_2D, s_rays.pack); glState.currenttextures[0] = s_rays.pack; qglTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32UI, w, h, 0, GL_RGBA_INTEGER, GL_UNSIGNED_INT, nullptr);
		qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	}
	uint32_t* in = RAY_Input(w, h); if (!in) return false;
	GL_State(GLS_DEPTHTEST_DISABLE); Target(s_rays.pack, 0, w, h); const prog_t* p = Use(P_FPACK); U(p->p[2], static_cast<float>(f)); GL_BindToTMU(tr.hdrDepthImage, 0); Tex(1, s_film.a); Tex(2, s_film.b); Draw();
	qglPixelStorei(GL_PACK_ALIGNMENT, 4); qglReadPixels(0, 0, w, h, GL_RGBA_INTEGER, GL_UNSIGNED_INT, in);
	if (s_rays.picsNew) { if (!RAY_Pictures(s_rays.pics.data(), RAY_PIC, static_cast<int>(s_rays.pics.size() / (RAY_PIC * RAY_PIC * 4)))) return false; s_rays.picsNew = false; }
	rayParams_t r = {}; memcpy(r.inv, s_curInvVP, sizeof(r.inv)); VectorCopy(backEnd.viewParms.ori.origin, r.eye); r.width = w; r.height = h; r.seed = s_film.rec ? s_film.sample : backEndData->realFrameNumber & 1023; r.lamps = s_film.lits;
	VectorCopy(l->glow, r.amb); r.amb[3] = l->house; const int q = Com_Clampi(1, 3, s_film.quality->integer); r.shadowRays = s_film.rec && !s_film.map ? 1 : 0; r.bounceRays = q; r.bounces = s_film.rec ? 3 : 2; r.mirrors = s_film.map ? 3 : 1;
	for (int i = 0; i < s_film.lits; i++)
	{
		const lit_t& a = s_film.lit[i]; rayLamp_t& o = r.lamp[i]; VectorSet4(o.at, a.at[0], a.at[1], a.at[2], a.size); VectorSet4(o.left, a.ax[1][0], a.ax[1][1], a.ax[1][2], a.square ? 1.0f : 0.0f); VectorSet4(o.front, a.ax[0][0], a.ax[0][1], a.ax[0][2], a.co); VectorSet4(o.color, a.color[0] * a.power, a.color[1] * a.power, a.color[2] * a.power, a.ci); o.more[0] = a.own ? 0.0f : 1.0f;
	}
	const bool dyn = s_rays.seenFrame == backEndData->realFrameNumber; const uint32_t* out = RAY_Trace(r, s_rays.pos.data(), s_rays.tri.data(), dyn ? static_cast<int>(s_rays.tri.size()) : 0);
	if (!out) { ri.Printf(PRINT_WARNING, "film: the graphics card gave up on the rays, off\n"); s_rays.off = true; return false; }
	const size_t n = static_cast<size_t>(w) * h; qglPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	Tex(0, s_rays.tex[0]); qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_HALF_FLOAT, out); Tex(0, s_rays.tex[1]); qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_HALF_FLOAT, out + n * 2);
	if (r.shadowRays)
	{
		static std::vector<uint32_t> sh; sh.resize(n * 2); for (size_t i = 0; i < n; i++) { sh[i] = out[n * 4 + i * 2]; sh[n + i] = out[n * 4 + i * 2 + 1]; }
		for (int i = 0; i < 2; i++) { Tex(0, s_rays.tex[2 + i]); qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, sh.data() + n * i); }
	}
	s_rays.ms = ri.Milliseconds() - t0; return true;
}
// what bounced and what mirrors show, added to the picture
static void RaysAdd(const GLuint pic)
{
	GLuint src[2] = { s_rays.tex[0], s_rays.tex[1] }; const int f = s_film.rec ? 1 : 2; const float* m = backEnd.viewParms.projectionMatrix;
	const bool known = s_rays.pastFrame == backEndData->realFrameNumber - 1 && s_history > 0; if (!s_film.rec) { s_rays.pastFrame = backEndData->realFrameNumber; s_rays.turn ^= 1; }
	for (int k = 0; k < 2; k++)
	{
		if (!s_film.rec)
		{
			const GLuint dst = s_rays.past[k * 2 + s_rays.turn]; GL_State(GLS_DEPTHTEST_DISABLE); Target(dst, 0, s_rays.w, s_rays.h); const prog_t* p = Use(P_FRAYPAST); qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP); qglUniformMatrix4fv(Loc(p, "m1"), 1, GL_FALSE, s_prevVP);
			U(p->p[1], 1.0f / s_width, 1.0f / s_height, static_cast<float>(f)); U(p->p[2], m[14], m[10], known ? k ? 0.12f : 0.06f : 1.0f); GL_BindToTMU(tr.hdrDepthImage, 0); Tex(3, src[k]); Tex(4, s_rays.past[k * 2 + (s_rays.turn ^ 1)]); Draw(); src[k] = dst;
		}
		for (int i = 0; i < (k && s_film.rec ? 2 : 3); i++)
		{	// smoothed along the surfaces, wider every time
			const GLuint dst = i & 1 ? s_rays.tex[k] : s_rays.blur[k]; GL_State(GLS_DEPTHTEST_DISABLE); Target(dst, 0, s_rays.w, s_rays.h); const prog_t* p = Use(P_FRAYBLUR); U(p->p[1], i == 0 ? 1.0f : i == 1 ? 2.0f : 4.0f, static_cast<float>(f), static_cast<float>(k), s_film.rec ? 0.02f : 0.4f); U(p->p[2], m[14], m[10]);
			GL_BindToTMU(tr.hdrDepthImage, 0); Tex(1, s_film.a); Tex(2, s_film.b); Tex(3, src[k]); Draw(); src[k] = dst;
		}
	}
	Target(pic, 0, s_width, s_height); GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_SRC_ALPHA); const prog_t* p = Use(P_FRAYADD); const float* e = backEnd.viewParms.ori.origin; qglUniformMatrix4fv(p->m0, 1, GL_FALSE, s_curInvVP);
	U(p->p[0], e[0], e[1], e[2]); U(p->p[1], 1.0f / s_width, 1.0f / s_height, static_cast<float>(f)); U(p->p[2], m[14], m[10]); U(p->p[3], FilmLook()->bounce, FilmLook()->mirror, s_film.map ? 1.0f : 0.0f, Com_Clamp(0.2f, 4.0f, V(V_HERO))); GL_BindToTMU(tr.hdrDepthImage, 0); Tex(1, s_film.a); Tex(2, s_film.b); Tex(3, src[0]); Tex(4, src[1]); Draw(); GL_State(GLS_DEPTHTEST_DISABLE);
}
