/*
========================================================================
RendMD holograms (2026-12-31). The films laid them over the finished shot: the actor as a blue picture, mostly dark, through which the
set can be seen, with fine lines and a soft bright edge. So that is what is done here. The add-on of the console command "holo" draws a
character several times (depth, skin, a coat of light, seven shells for the edge). Of those only the skin is kept; it
goes to a picture of its own (how much light falls on it, how bright the thing itself is), fsHolo makes the hologram of it after the last
picture step. Without MSAA only: with it the add-on's coats are drawn as before. Included by tr_aaa.cpp.
========================================================================
*/
struct holo_t { const void* who; vec3_t org; float size; int look; bool own, solid; vec3_t tint; float fade; };
static const int MAX_HOLOS = 8;
static holo_t s_holo[MAX_HOLOS]; static int s_holos; static bool s_holoOk, s_holoOn; static GLuint s_texHolo, s_texHoloSoft[2];
static signed char s_holoOf[MAX_REFENTITIES + 1];

// what the pass of the scene writes to: 0..3 always, 4 5 the film mode, 6 the holograms
static void SceneTargets(const bool film)
{
	GLenum b[7]; int n = 4;
	for (int i = 0; i < 7; i++) b[i] = GL_COLOR_ATTACHMENT0 + i;
	if (film) n = 6; else b[4] = b[5] = GL_NONE;
	if (s_holoOn) n = 7;
	qglDrawBuffers(n, b);
}
static bool HoloAttach(const bool on)
{
	if (on == s_holoOn) return on;
	FBO_Bind(tr.renderFbo);
	qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 6, GL_TEXTURE_2D, on ? s_texHolo : 0, 0);
	s_holoOn = on; SceneTargets(R_FILM_Buffers());
	if (on && qglCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		ri.Printf(PRINT_WARNING, "holograms: render target refused, drawn as before\n");
		qglFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + 6, GL_TEXTURE_2D, 0, 0); s_holoOk = s_holoOn = false; SceneTargets(R_FILM_Buffers());
	}
	FBO_Bind(nullptr);
	return s_holoOn;
}
bool R_AAA_HoloLayer() { return s_holoOn && s_holos > 0 && !s_cubemapPass && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && !(backEnd.viewParms.flags & VPF_DEPTHSHADOW); }
int R_AAA_HoloIndex(const trRefEntity_t* ent)
{
	if (!s_holos || !ent || ent < tr.refdef.entities || ent >= tr.refdef.entities + MAX_REFENTITIES) return -1;
	return s_holoOf[ent - tr.refdef.entities];
}
// the lamp as it is in the three films: in front of him, on his right; straight from below; high, on his left. in front, left, up
void R_AAA_HoloLight(const trRefEntity_t* ent, vec3_t dir)
{
	static const vec3_t lamp[] = { { 0.76f, -0.52f, 0.34f },{ 0.66f, 0.26f, -0.70f },{ 0.42f, 0.40f, 0.82f } };
	const int i = R_AAA_HoloIndex(ent);
	if (i < 0) return;
	const float* d = lamp[s_holo[i].look];
	for (int a = 0; a < 3; a++) dir[a] = ent->e.axis[0][a] * d[0] + ent->e.axis[1][a] * d[1] + ent->e.axis[2][a] * d[2];
	VectorNormalize(dir);
}
static void FindHolos(const trRefdef_t* rd)
{
	// the colours the add-on gives each look when nobody asked for another one (looks.h)
	static const struct { const char* name; vec3_t tint; } looks[] = { { "tpm", { 0.15f, 0.48f, 1.0f } },{ "esb", { 0.52f, 0.75f, 1.0f } },{ "rots", { 0.27f, 0.56f, 1.0f } } };
	s_holos = 0;
	memset(s_holoOf, -1, sizeof(s_holoOf));
	if (!s_holoOk || rd->entities != tr.refdef.entities) return;
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* e = &rd->entities[i];
		if (e->e.reType != RT_MODEL || !e->e.customShader || !R_IsHologram(e)) continue;
		const char* n = R_GetShaderByHandle(e->e.customShader)->name;
		if (Q_stricmpn(n, "gfx/holo/", 9)) continue;
		int look = -1;
		for (int k = 0; k < 3; k++) if (!Q_stricmp(n + 9, looks[k].name)) look = k;
		if (look < 0 || s_holos >= MAX_HOLOS) continue;
		holo_t& h = s_holo[s_holos]; h.who = e->e.ghoul2; h.look = look; h.solid = false; VectorCopy(e->e.origin, h.org);
		h.size = e->e.modelScale[2] > 0.0f ? e->e.modelScale[2] : 1.0f;
		vec3_t c; for (int a = 0; a < 3; a++) c[a] = e->e.shaderRGBA[a] / 255.0f;
		const float top = Q_max(c[0], Q_max(c[1], c[2]));
		h.fade = Com_Clamp(0.0f, 1.0f, top / 0.95f);	// the add-on's flicker stays around 0.93
		for (int a = 0; a < 3; a++) h.tint[a] = top > 0.01f ? c[a] / top : looks[look].tint[a];
		h.own = Distance(h.tint, looks[look].tint) > 0.12f;
		bool body = false;
		for (int k = 0; k < rd->num_entities; k++)
		{
			trRefEntity_t* s = &rd->entities[k];
			if (s->e.reType != RT_MODEL || s->e.ghoul2 != h.who || !R_IsHologram(s)) continue;
			if (!s->e.customShader) { s_holoOf[k] = static_cast<signed char>(s_holos); body = true; h.solid = s->e.shaderRGBA[3] == 255; }
		}
		if (body) s_holos++;
	}
	if (!HoloAttach(s_holos > 0)) { s_holos = 0; memset(s_holoOf, -1, sizeof(s_holoOf)); return; }
	for (int i = 0; i < rd->num_entities; i++)
	{	// the coat, the shells and the depth: the skin writes that itself
		trRefEntity_t* e = &rd->entities[i];
		if (e->e.reType != RT_MODEL || !e->e.customShader || !R_IsHologram(e)) continue;
		const char* n = R_GetShaderByHandle(e->e.customShader)->name;
		if (Q_stricmpn(n, "gfx/holo/", 9)) continue;
		for (int k = 0; k < s_holos; k++) if (s_holo[k].who == e->e.ghoul2) e->rmdHidden = 3;
	}
}

// t0 the picture of the holograms, t1 the same one small and soft (x cover, y brightness: about half a unit wide; z w: a unit and a half)
// p0 size of t0, which one, what to do: 0 how much of the room comes through, 1 the light, 2 make it small, 3 make it soft (p1: a step)
// t2 flat blades (p4.x)   p5 p6, p7 p8, p9 p10 three solid blades: ends on the screen; pixels wide and distance at both ends
// p1 tint, look   p2 pixels for a unit, brightness, height on the screen (pixels), solid   p3 time, colour of its own, jitter of this frame
static const char* const fsHolo = R"(
uniform vec4 p5, p6, p7, p8, p9, p10;
float R1(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec4 S(vec2 px) { ivec2 i = clamp(ivec2(px), ivec2(0), ivec2(p0.xy) - 1); vec4 h = texelFetch(t0, i, 0); return h.a > 0.5 && abs(floor(h.b) - p0.z) < 0.5 ? vec4(h.rg, fract(h.b) / 0.9, 1.0) : vec4(0.0); }
// light on it and its own brightness to the brightness of the picture. black cloth and skin lie much nearer together than in life
float Value(vec4 h, float look)
{
	float deep = look < 0.5 ? 1.7 : look < 1.5 ? 1.5 : 3.0, gain = look < 0.5 ? 1.0 : look < 1.5 ? 1.5 : 3.6;
	return 1.0 - exp(-gain * (look > 1.5 ? 0.38 + 5.0 * h.g : 0.25 + 10.5 * h.g) * pow(h.r, deep));	// the shadows fall off into black
}
// a saber in front of him is not behind him
float Blade(vec2 P, vec4 a, vec4 b, float dist)
{
	if (b.x <= 0.0) return 0.0;
	vec2 d = a.zw - a.xy; float t = clamp(dot(P - a.xy, d) / max(dot(d, d), 1.0), 0.0, 1.0);
	if (mix(b.z, b.w, t) > dist + 1.0) return 0.0;
	float w = mix(b.x, b.y, t); return 1.0 - smoothstep(w, w * 4.5, length(P - a.xy - d * t));
}
void main()
{
	if (p0.w > 2.5)
	{	// soft: one direction at a time, both widths at once
		vec4 a = vec4(0.0); float sum = 0.0;
		for (int i = -8; i <= 8; i++)
		{
			float x = float(i) * 0.375, w = exp(-0.5 * x * x);
			a += w * vec4(texture(t0, uv + p1.xy * x).xy, texture(t0, uv + p1.zw * x).zw); sum += w;
		}
		o = a / sum; return;
	}
	if (p0.w > 1.5)
	{
		vec2 at = floor(gl_FragCoord.xy) * 4.0; float n = 0.0, v = 0.0;
		for (int i = 0; i < 16; i++) { vec4 h = S(at + vec2(i % 4, i / 4) + 0.5); n += h.a; v += h.a * Value(h, p1.w); }
		o = vec4(n, v, n, v) / 16.0; return;
	}
	vec2 P = uv * p0.xy + p3.zw; float U = p2.x, look = p1.w, t = p3.x;
	vec4 soft = texture(t1, P / p0.xy); if (soft.z < 0.004) discard;
	float in_ = 0.0, v = 0.0, face = 0.0;
	for (int i = 0; i < 4; i++) { vec4 h = S(P + vec2(i % 2 == 0 ? -0.35 : 0.35, i < 2 ? -0.35 : 0.35)); in_ += 0.25 * h.a; v += 0.25 * h.a * Value(h, look); face += 0.25 * h.a * h.b; }
	if (look > 1.5) v = mix(v, soft.y / max(soft.x, 0.05) * in_, 0.70) * 1.45;	// out of focus and overexposed
	// the outline: soft, a little inside of him, and a breath of it in the air
	float n = soft.x * 0.84, line = 4.0 * n * (1.0 - n), turn = in_ * pow(1.0 - clamp(face / max(in_, 0.01), 0.0, 1.0), 3.0), broad = in_ * (1.0 - smoothstep(0.45, 1.0, soft.z));
	line *= line;
	// lines of the picture, never finer than the screen can show
	float step_ = max(0.14 * U, 3.0), lines = 0.5 + 0.5 * cos(6.28318 * ((P.y - p2.z) / step_ + t * 0.55)), deep = look < 0.5 ? 0.13 : look < 1.5 ? 0.30 : 0.10;
	float l = 1.0 - deep + 2.0 * deep * lines, grain = (R1(floor(P) + fract(t * 7.0) * 91.0) - 0.5) * 0.06;
	float bar = 1.0 + 0.06 * smoothstep(0.75, 1.0, sin((P.y - p2.z) / U * 0.085 + t * 2.1));	// a wider band that wanders through
	v = clamp(v * l * bar * (1.0 + grain), 0.0, 1.0);
	vec3 col, edge, glow, through;
	if (look < 0.5)
	{	// The Phantom Menace, measured on the film: one blue from dark to light, pale skin, what is behind him shines through at a fifth
		col = v * vec3(0.33, 0.55, 1.0); col = mix(col, vec3(0.44, 0.57, 0.82) * (v + 0.10), smoothstep(0.50, 0.80, v)); col = mix(col, vec3(0.72, 0.89, 0.98), smoothstep(0.84, 1.0, v));
		edge = vec3(0.235, 0.415, 0.80) * clamp(0.84 * line + 0.08 * broad + 0.24 * turn, 0.0, 1.0) * mix(1.0, l, 0.5); glow = vec3(0.05, 0.09, 0.20) * soft.z * (1.0 - soft.x); through = vec3(0.19, 0.25, 0.38);
	}
	else if (look < 1.5)
	{	// The Empire Strikes Back: steel blue, burnt out where it is bright
		col = v * mix(vec3(0.42, 0.60, 0.86), vec3(0.80, 0.93, 1.0), smoothstep(0.35, 0.85, v)); col = mix(col, vec3(0.97, 0.99, 1.0), smoothstep(0.80, 1.0, v));
		edge = vec3(0.34, 0.50, 0.70) * clamp(0.55 * line + 0.10 * broad + 0.25 * turn, 0.0, 1.0) * l; glow = vec3(0.07, 0.11, 0.16) * soft.z * (1.0 - soft.x); through = vec3(0.24, 0.31, 0.40);
	}
	else
	{	// Revenge of the Sith: hardly there but for its light, cyan that burns to white and bleeds into the air
		float w = pow(v, 1.3), a = soft.w / max(soft.z, 0.05);
		col = w * mix(vec3(0.17, 0.57, 0.92), vec3(0.50, 0.86, 1.0), smoothstep(0.25, 0.70, w)); col = mix(col, vec3(0.93, 1.0, 1.0), smoothstep(0.72, 1.0, w));
		edge = vec3(0.16, 0.55, 0.78) * clamp((0.35 + 0.9 * a) * line + 0.25 * turn, 0.0, 1.0) * l; glow = vec3(0.04, 0.24, 0.40) * (soft.w * 1.9 + soft.z * 0.22); through = vec3(0.44, 0.55, 0.66);
	}
	if (p3.y > 0.5)
	{	// a colour of its own (holo red, green, color): the same picture in it
		float a = max(col.r, max(col.g, col.b)), b = max(edge.r, max(edge.g, edge.b)), d = max(glow.r, max(glow.g, glow.b)), e = max(through.r, max(through.g, through.b)), w = smoothstep(0.80, 1.0, a);
		col = a * mix(p1.rgb, vec3(1.0), w * 0.75); edge = b * p1.rgb; glow = d * p1.rgb; through = e * mix(vec3(0.55), p1.rgb, 0.6);
	}
	if (p2.w > 0.5) through *= 0.25;
	float dist = texelFetch(t0, clamp(ivec2(P), ivec2(0), ivec2(p0.xy) - 1), 0).a, saber = max(Blade(P, p5, p6, dist), max(Blade(P, p7, p8, dist), Blade(P, p9, p10, dist)));
	if (p4.x > 0.5) { vec3 f = texture(t2, P / p0.xy).rgb; saber = max(saber, smoothstep(0.02, 0.35, max(f.r, max(f.g, f.b)))); }
	through = mix(through, vec3(1.0), saber);
	if (p0.w < 0.5) { o = vec4(mix(vec3(1.0), through, smoothstep(0.0, 1.0, in_) * p2.y), 1.0); return; }
	vec3 x = 1.0 - (1.0 - clamp(col, 0.0, 1.0)) * (1.0 - clamp(edge, 0.0, 1.0)) * (1.0 - clamp(glow, 0.0, 1.0));
	o = vec4(x * p2.y * (1.0 - 0.85 * saber), 0.0);
}
)";
