// Wrinkles that come and go with the expression (rmd_wrinkles). The face has bones for brows, cheeks, lips and nose; how far those have moved from
// where the model was made tells how much the skin is folded: lines across the forehead where a brow lifts, two between the brows when they knit, lines
// beside the eyes and a fold from nose to mouth with a smile, lines on the nose with a sneer. lightall.glsl (FaceFolds) draws them by these nine times
// four numbers, in the place the landmarks of this very head say. Only heads with the bones of Face9 have them. The same is in Face9 Animator (model.js).
// Part of tr_ghoul2.cpp.
struct faceMarks_t
{
	const mdxmHeader_t* mdxm = nullptr; int size = 0; const mdxaHeader_t* mdxa = nullptr; bool there = false;
	int arch[2], corner[2], cheek[2], alar[2], skull;
	vec3_t archAt[2], cornerAt[2], cheekAt[2], alarAt[2], eyeAt[2];
	float io, mx, eyeZ, browZ, age, seed;
};
static const char* FaceBone(const mdxaHeader_t* h, const int i)
{
	const auto offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t));
	return reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t) + offsets->offsets[i])->name;
}
static bool FaceMean(const mdxmHeader_t* h, const int bone, vec3_t out)
{	// the middle of what hangs on a bone
	double sum[3] = {}, all = 0.0;
	const auto lod = reinterpret_cast<const mdxmLOD_t*>(reinterpret_cast<const byte*>(h) + h->ofsLODs);
	const auto at = reinterpret_cast<const mdxmLODSurfOffset_t*>(reinterpret_cast<const byte*>(lod) + sizeof(mdxmLOD_t));
	for (int s = 0; s < h->numSurfaces; s++)
	{
		const auto surf = reinterpret_cast<const mdxmSurface_t*>(reinterpret_cast<const byte*>(at) + at->offsets[s]);
		const auto refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surf) + surf->ofsBoneReferences);
		int k = 0; while (k < surf->numBoneReferences && refs[k] != bone) k++;
		if (k == surf->numBoneReferences) continue;
		const auto v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surf) + surf->ofsVerts);
		for (int i = 0; i < surf->numVerts; i++)
		{
			const int n = G2_GetVertWeights(&v[i]); float total = 0.0f;
			for (int j = 0; j < n; j++)
			{
				const float w = G2_GetVertBoneWeight(&v[i], j, total, n);
				if (w > 0.05f && G2_GetVertBoneIndex(&v[i], j) == k) { for (int a = 0; a < 3; a++) sum[a] += static_cast<double>(v[i].vertCoords[a]) * w * w; all += static_cast<double>(w) * w; }
			}
		}
	}
	if (all < 0.2) return false;
	for (int a = 0; a < 3; a++) out[a] = static_cast<float>(sum[a] / all);
	return true;
}
static const faceMarks_t& FaceMarks(const mdxmHeader_t* h, const mdxaHeader_t* a)
{
	static std::vector<faceMarks_t> cache;
	for (const auto& m : cache) if (m.mdxm == h && m.mdxa == a && m.size == h->ofsEnd + h->numSurfaces * 7919 + h->numBones) return m;
	if (cache.size() > 200) cache.clear();
	cache.emplace_back(); faceMarks_t& m = cache.back(); m.mdxm = h; m.mdxa = a; m.size = h->ofsEnd + h->numSurfaces * 7919 + h->numBones;
	const auto bone = [a](const char* name) { for (int i = 0; i < a->numBones; i++) if (!Q_stricmp(FaceBone(a, i), name)) return i; return -1; };
	m.skull = bone("cranium");
	static const char* const names[4][2] = { { "arch_l", "arch_r" },{ "corner_l", "corner_r" },{ "cheek_l", "cheek_r" },{ "alar_l", "alar_r" } };
	int* const to[4] = { m.arch, m.corner, m.cheek, m.alar }; vec3_t* const place[4] = { m.archAt, m.cornerAt, m.cheekAt, m.alarAt };
	if (m.skull < 0) return m;
	for (int k = 0; k < 4; k++) for (int s = 0; s < 2; s++) { to[k][s] = bone(names[k][s]); if (to[k][s] < 0 || !FaceMean(h, to[k][s], place[k][s])) return m; }
	for (int s = 0; s < 2; s++)
	{
		bool found = false;
		for (const char* n : { s ? "eyeball_r" : "eyeball_l", s ? "gaze_r" : "gaze_l", s ? "reye" : "leye" }) { const int b = bone(n); if (b >= 0 && FaceMean(h, b, m.eyeAt[s])) { found = true; break; } }
		if (!found) return m;
	}
	m.io = hypotf(m.eyeAt[0][0] - m.eyeAt[1][0], m.eyeAt[0][2] - m.eyeAt[1][2]);
	if (!(m.io > 0.5f && m.io < 40.0f)) return m;
	m.mx = (m.eyeAt[0][0] + m.eyeAt[1][0]) * 0.5f; m.eyeZ = (m.eyeAt[0][2] + m.eyeAt[1][2]) * 0.5f;
	m.browZ = Com_Clamp(m.eyeZ + 0.28f * m.io, m.eyeZ + 0.40f * m.io, (m.archAt[0][2] + m.archAt[1][2]) * 0.5f);
	m.age = 1.0f; m.seed = 0.0f; for (const char* c = h->name; *c; c++) m.seed += static_cast<float>(static_cast<unsigned char>(*c)); m.seed = fmodf(m.seed, 17.0f);
	for (const char* w : { "maul", "plagueis", "gunray", "yoda" }) if (Q_stristr(h->name, w)) m.age = 0.8f;
	for (const char* w : { "handmaiden", "olee", "ahsoka", "leia", "luke", "jobal", "anakin", "obiwan_ep1" }) if (Q_stristr(h->name, w)) m.age = 0.5f;
	for (const char* w : { "padme", "amidala" }) if (Q_stristr(h->name, w)) m.age = 0.2f;	// a girl of fourteen has hardly any
	m.there = true; return m;
}
static float FaceEase(const float v, const float a, const float b) { const float u = Com_Clamp(0.0f, 1.0f, (v - a) / (b - a)); return u * u * (3.0f - 2.0f * u); }
// how far a bone has carried that point of the head, in distances of the eyes
static void FaceShift(const mat3x4_t* bones, const faceMarks_t& m, const int bone, const float x, const float y, const float z, vec3_t out)
{
	const auto s = reinterpret_cast<const float(*)[4]>(&bones[m.skull]), b = reinterpret_cast<const float(*)[4]>(&bones[bone]); vec3_t d;
	for (int r = 0; r < 3; r++) d[r] = (b[r][0] - s[r][0]) * x + (b[r][1] - s[r][1]) * y + (b[r][2] - s[r][2]) * z + b[r][3] - s[r][3];
	for (int c = 0; c < 3; c++)
	{	// back into the axes of the head (its matrix turns and may scale)
		const float l = s[0][c] * s[0][c] + s[1][c] * s[1][c] + s[2][c] * s[2][c]; out[c] = l > 1e-9f ? (s[0][c] * d[0] + s[1][c] * d[1] + s[2][c] * d[2]) / l / m.io : 0.0f;
	}
}
static bool FaceFolds(const mdxmHeader_t* h, const mdxaHeader_t* a, const mat3x4_t* bones, float out[9][4])
{
	if (!h || !a) return false;
	const faceMarks_t& m = FaceMarks(h, a); if (!m.there) return false;
	Com_Memset(out, 0, 9 * sizeof(vec4_t)); float knit = 0.0f, nose = 0.0f; vec3_t d;
	for (int s = 0; s < 2; s++)
	{
		const float g = s ? -1.0f : 1.0f;
		FaceShift(bones, m, m.arch[s], m.mx + g * 0.24f * m.io, m.archAt[s][1], m.browZ, d); out[1][s * 2] = FaceEase(d[2], 0.008f, 0.07f); knit += 0.5f * FaceEase(-g * d[0] * 1.6f - d[2] * 0.5f, 0.006f, 0.07f);
		FaceShift(bones, m, m.arch[s], m.mx + g * 0.66f * m.io, m.archAt[s][1], m.browZ, d); out[1][s * 2 + 1] = FaceEase(d[2], 0.008f, 0.07f);
		FaceShift(bones, m, m.cheek[s], m.cheekAt[s][0], m.cheekAt[s][1], m.cheekAt[s][2], d); out[2][2 + s] = FaceEase(d[2], 0.012f, 0.06f);
		FaceShift(bones, m, m.corner[s], m.cornerAt[s][0], m.cornerAt[s][1], m.cornerAt[s][2], d); out[3][s] = FaceEase(d[2] * 0.8f + g * d[0] * 0.5f, 0.015f, 0.11f);
		FaceShift(bones, m, m.alar[s], m.alarAt[s][0], m.alarAt[s][1], m.alarAt[s][2], d); nose += 0.5f * d[2];
	}
	VectorSet4(out[0], m.mx, m.browZ, m.io, m.age); out[2][0] = knit; out[2][1] = FaceEase(nose, 0.012f, 0.05f);
	out[3][2] = (m.eyeZ - m.browZ) / m.io; out[3][3] = m.eyeAt[0][1];
	VectorSet4(out[4], fabsf(m.cornerAt[0][0] - m.cornerAt[1][0]) * 0.5f / m.io, ((m.cornerAt[0][2] + m.cornerAt[1][2]) * 0.5f - m.browZ) / m.io, fabsf(m.alarAt[0][0] - m.alarAt[1][0]) * 0.5f / m.io, ((m.alarAt[0][2] + m.alarAt[1][2]) * 0.5f - m.browZ) / m.io);
	const auto s = reinterpret_cast<const float(*)[4]>(&bones[m.skull]);
	out[5][0] = m.seed; float wide = 0.0f;
	for (int c = 0; c < 3; c++) { const float l = sqrtf(s[0][c] * s[0][c] + s[1][c] * s[1][c] + s[2][c] * s[2][c]); for (int r = 0; r < 3; r++) out[6 + c][r] = l > 1e-6f ? s[r][c] / l : 0.0f; wide += l / 3.0f; }
	// between the eyes, and how far apart they are, as they stand now
	for (int r = 0; r < 3; r++) out[6 + r][3] = s[r][0] * m.mx + s[r][1] * (m.eyeAt[0][1] + m.eyeAt[1][1]) * 0.5f + s[r][2] * m.eyeZ + s[r][3];
	out[5][1] = m.io * wide;
	return true;
}
