// shaders of the film mode. t0 depth, t1 colour + roughness, t2 normal, metal, kind, t8 clouds, t9 the lamps' shadow maps
static const char* const fsFilmCommon = R"(
uniform mat4 m1; uniform sampler3D t8; uniform sampler2DArray t9; uniform vec4 p5, p6, p7, p8, p9;
uniform vec4 la[8], lu[8], lf[8], lk[8], lz[8], fu[8], ff[8], fz[8], lv[8], fv[8];	// place, size | left axis, square | front axis, cos outer | colour * power, cos inner | shadow layer, tan, haze, reach | the people's shadow map: left axis, layer | front axis, tan | reach, 1: not a lamp of the map, how far the air round it does not glow (below 0: nothing to see there), how much stronger it is on the room | the third axes of both
const float PI = 3.14159265;
vec3 Up(int i) { return lv[i].xyz; }
float LampZf(float f, float d) { float n = 4.0; return 2.0 * n * f / (f + n - (d * 2.0 - 1.0) * (f - n)); }
float LampZe(float f, float d) { return d > 0.99999 ? 1e7 : LampZf(f, d); }	// nothing there: open, however far away the wall behind it is
float LampZ(int i, float d) { return LampZe(lz[i].w, d); }
float Cone(int i, float cs) { return lk[i].w > 1.5 ? clamp((cs - lf[i].w) * 1.02, 0.0, 1.0) : smoothstep(lf[i].w, max(lk[i].w, lf[i].w + 1e-4), cs); }
vec3 At(vec2 u, float d) { vec4 q = m0 * vec4(u * 2.0 - 1.0, min(d, 0.999999) * 2.0 - 1.0, 1.0); return q.xyz / q.w; }
float Hash(vec2 p, float k) { return fract(52.9829189 * fract(dot(p + k * 5.588238, vec2(0.06711056, 0.00583715)))); }
)";

// p0 eye, lamps; p1 1/size, sample, quality; p2 clip z scale and bias; p3 debug
static const char* const fsFilmLight = R"(
uniform sampler2D t5, t6;	// shadows traced by rays, 4 lamps each
float ShadowIn(int i, vec3 U_, vec3 F, vec3 W, float layer, float tn, float far_, vec3 P, vec3 N, float rnd, bool weak, out float thick)
{
	thick = 0.0; if (layer < 0.0) return 1.0;
	vec3 Q = P - la[i].xyz; float zr = dot(Q, F); if (zr < 5.0) return 1.0;
	float texel = 2.0 * zr * tn / p4.x; Q += N * (texel * 1.2 + 0.12); zr = dot(Q, F);
	vec2 c = vec2(-dot(Q, U_), dot(Q, W)) / (zr * tn); if (max(abs(c.x), abs(c.y)) > 1.0) return 1.0;
	float dn = dot(N, Q); vec2 ng = vec2(-dot(N, U_), dot(N, W)) * tn; float nf = dot(N, F);	// depth of the surface's own plane along each ray of the lamp
	int nb = p1.w > 2.5 ? 16 : p1.w > 1.5 ? 10 : 6, np = p1.w > 2.5 ? 28 : p1.w > 1.5 ? 18 : 10; if (weak) { nb = min(nb, 6); np = min(np, 8); } float s = la[i].w, ang = rnd * 6.2831853;
	float wide = min(s / (tn * zr) * 1.6, 0.16), bz = 0.0, bn = 0.0;
	for (int k = 0; k < nb; k++)
	{
		float a = ang + float(k) * 2.3999632; vec2 o_ = c + vec2(cos(a), sin(a)) * sqrt((float(k) + 0.5) / float(nb)) * wide;
		float z = LampZe(far_, textureLod(t9, vec3(o_ * 0.5 + 0.5, layer), 0.0).r), m = dn / min(nf + dot(ng, o_), -1e-3); if (dn >= 0.0 || m < zr * 0.7 || m > zr * 1.4) m = zr;
		if (z < m - 0.35 - texel) { bz += z; bn += 1.0; }
	}
	if (bn < 0.5) return 1.0;
	bz /= bn; thick = zr - bz; float pen = clamp(s * (zr - bz) / (zr * bz * tn), 1.2 / p4.x * 2.0, 0.2), lit = 0.0;
	if (bn > float(nb) - 0.5 && pen <= wide) return 0.0;	// dark all over a wider circle than the edge of this shadow
	for (int k = 0; k < np; k++)
	{
		float a = ang * 1.7 + float(k) * 2.3999632; vec2 o_ = c + vec2(cos(a), sin(a)) * sqrt((float(k) + 0.5) / float(np)) * pen;
		float z = LampZe(far_, textureLod(t9, vec3(o_ * 0.5 + 0.5, layer), 0.0).r), m = dn / min(nf + dot(ng, o_), -1e-3); if (dn >= 0.0 || m < zr * 0.7 || m > zr * 1.4) m = zr;
		lit += step(m - 0.35 - texel, z);
	}
	return lit / float(np);
}
float Shadow(int i, vec3 P, vec3 N, float rnd, bool weak, out float thick)
{
	float a = ShadowIn(i, lu[i].xyz, lf[i].xyz, lv[i].xyz, lz[i].x, lz[i].y, lz[i].w, P, N, rnd, weak, thick); if (a <= 0.0 || fu[i].w < 0.0) return a;
	float th, b = ShadowIn(i, fu[i].xyz, ff[i].xyz, fv[i].xyz, fu[i].w, ff[i].w, fz[i].x, P, N, rnd, weak, th); thick = max(thick, th); return a * b;
}
// does the lamp get to this spot of the room at all? a few looks at its shadow map
float Reaches(int i, vec3 P, vec3 N)
{
	vec3 Q = P + N * 3.0 - la[i].xyz; float zr = dot(Q, lf[i].xyz), tn = lz[i].y, r = 0.0; if (zr < 5.0 || lz[i].x < 0.0) return 1.0; float tx = 2.0 * zr * tn / p4.x; vec2 c = vec2(-dot(Q, lu[i].xyz), dot(Q, Up(i))) / (zr * tn);
	for (int k = 0; k < 4; k++) { vec2 o_ = c + (vec2(k & 1, k >> 1) - 0.5) * 6.0 / p4.x; r += step(zr - 2.0 - tx * 5.0, LampZ(i, textureLod(t9, vec3(o_ * 0.5 + 0.5, lz[i].x), 0.0).r)); }
	return r * 0.25;
}
float GGX(float nh, float a) { float a2 = a * a, d = nh * nh * (a2 - 1.0) + 1.0; return a2 / (PI * d * d); }
float Vis(float nv, float nl, float a) { float a2 = a * a; return 0.5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2) + nv * sqrt(nl * nl * (1.0 - a2) + a2), 1e-4); }
// what of the picture hides the lamp close to the surface: buckles, collars, fingers, too fine for the shadow map
float Contact(vec3 P, vec3 N, vec3 L, float rnd)
{
	float len = 7.0, hit = 0.0;
	for (int k = 0; k < 8; k++)
	{
		float t = len * (float(k) + 0.35 + rnd * 0.65) / 8.0; vec3 X = P + N * 0.18 + L * t; vec4 c = m1 * vec4(X, 1.0); if (c.w < 1.0) break; vec2 u = c.xy / c.w * 0.5 + 0.5;
		if (max(abs(u.x - 0.5), abs(u.y - 0.5)) > 0.5) break;
		float d = textureLod(t0, u, 0.0).r, z = p2.x / (d * 2.0 - 1.0 + p2.y), b = c.w - z; if (d > 0.3 && b > 0.10 + t * 0.03 && b < 3.5) { hit = 1.0 - float(k) / 9.0; break; }
	}
	return 1.0 - hit * 0.9;
}
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy); o = vec4(0.0, 0.0, 0.0, 1.0); float d = texelFetch(t0, ip, 0).r; vec4 A = texelFetch(t1, ip, 0), B = texelFetch(t2, ip, 0);
	if (d < 0.3 || d >= 0.999999 || B.w <= 0.0) return;
	vec3 P = At((vec2(ip) + 0.5) * p1.xy, d), E = normalize(p0.xyz - P); vec2 f = B.xy * 4.0 - 2.0; vec3 N; { vec2 e = B.xy * 2.0 - 1.0; N = vec3(e, 1.0 - abs(e.x) - abs(e.y)); float t = max(-N.z, 0.0); N.xy -= vec2(N.x >= 0.0 ? t : -t, N.y >= 0.0 ? t : -t); N = normalize(N); }
	vec3 base = A.rgb * A.rgb; float kd = floor(B.w * 8.0), ao = fract(B.w * 8.0) / 0.98, rough = max(A.a * A.a, 0.004); int kind = int(kd);
	float metal = B.z > 0.5 ? B.z * 2.0 - 1.0 : 0.0; vec3 f0 = mix(vec3(B.z > 0.5 ? 0.04 : B.z * 0.32), base, metal), diff = base * (1.0 - metal);
	float nv = max(abs(dot(N, E)), 1e-3), rnd = Hash(gl_FragCoord.xy, p1.z); vec3 R = reflect(-E, N), sum = vec3(0.0);
	if (dot(N, E) < 0.0) N = normalize(N - E * (dot(N, E) * 1.05));
	bool room = false; if (p3.z > 0.5 && kind == 0 && p3.x < 6.5)
	{	// the room is lit already. Only what the people keep from it is taken away: this lamp's share of the light there
		float all = p6.x, lost = 0.0, more = 0.0, sh[8]; bool any_ = false;
		for (int i = 0; i < int(p0.w); i++)
		{
			// first only the question whether this is in the people's shadow map of the lamp at all
			sh[i] = 1.0; if (fz[i].y > 0.5) { more = 1.0; continue; } if (fu[i].w < 0.0) continue;
			vec3 Q = P - la[i].xyz; float zr = dot(Q, ff[i].xyz) * ff[i].w * 1.05; if (zr <= 0.0 || abs(dot(Q, fu[i].xyz)) > zr || abs(dot(Q, fv[i].xyz)) > zr) continue;
			vec3 L0 = la[i].xyz - P; float d2 = dot(L0, L0), di = sqrt(d2), ss = clamp(la[i].w / di, 0.0, 0.9), NL = dot(N, L0) / di, nl = NL >= ss ? NL : NL <= -ss ? 0.0 : (NL + ss) * (NL + ss) / (4.0 * ss);
			float e = Luma(lk[i].rgb) * fz[i].w * Cone(i, -dot(L0, lf[i].xyz) / di) * nl / max(d2, la[i].w * la[i].w * 0.5); if (e < 1e-5) continue;
			float th; sh[i] = ShadowIn(i, fu[i].xyz, ff[i].xyz, fv[i].xyz, fu[i].w, ff[i].w, fz[i].x, P, N, rnd, false, th); any_ = any_ || sh[i] < 1.0;
		}
		// most of a room is in nobody's shadow: done. Only else it counts how much of each lamp gets here
		if (any_) for (int i = 0; i < int(p0.w); i++)
		{
			if (fz[i].y > 0.5) continue; vec3 L0 = la[i].xyz - P; float d2 = dot(L0, L0), di = sqrt(d2), ss = clamp(la[i].w / di, 0.0, 0.9), NL = dot(N, L0) / di, nl = NL >= ss ? NL : NL <= -ss ? 0.0 : (NL + ss) * (NL + ss) / (4.0 * ss);
			float e = Luma(lk[i].rgb) * fz[i].w * Cone(i, -dot(L0, lf[i].xyz) / di) * nl / max(d2, la[i].w * la[i].w * 0.5); if (e < 1e-5) continue; e *= Reaches(i, P, N); all += e; if (e >= 1e-5) lost += e * (1.0 - sh[i]);
		}
		o.a = 1.0 - clamp(p6.y * lost / max(all, 1e-5), 0.0, 0.94); if (more < 0.5) return; room = true;
	}
	if (kind == 6) kind = 0;
	float top = 0.0; for (int i = 0; i < int(p0.w); i++) { vec3 q = la[i].xyz - P; float d2 = dot(q, q); top += Luma(lk[i].rgb) * Cone(i, -dot(q, lf[i].xyz) / sqrt(d2)) / max(d2, la[i].w * la[i].w * 0.5); }
	for (int i = 0; i < int(p0.w); i++)
	{
		if (room && fz[i].y < 0.5) continue;
		vec3 L0 = la[i].xyz - P; float d2 = dot(L0, L0), di = sqrt(d2); vec3 L = L0 / di; float cs = -dot(L, lf[i].xyz), cone = Cone(i, cs); float share = Luma(lk[i].rgb) * cone / (max(top, 1e-9) * max(d2, la[i].w * la[i].w * 0.5)); if (cone <= 0.0 || share < 0.003) continue;
		float s = la[i].w, NL = dot(N, L), ss = clamp(s / di, 0.0, 0.9), back = kind == 1 || kind == 2 || kind == 4 ? 1.0 : 0.0;
		// a big lamp still lights what already turns away from its middle
		float nl = NL >= ss ? NL : NL <= -ss ? 0.0 : (NL + ss) * (NL + ss) / (4.0 * ss); if (nl <= 0.0 && NL < -0.35 - ss) continue;
		float thick = 6.0, sh; if (p3.y > 0.5) { vec4 r = i < 4 ? texelFetch(t5, ip, 0) : texelFetch(t6, ip, 0); sh = r[i & 3]; } else sh = nl > 0.0 || back > 0.0 ? Shadow(i, P, NL < 0.0 ? -N : N, rnd, share < 0.08, thick) : 0.0; if (p3.y < 0.5 && sh > 0.0 && nl > 0.0 && share > 0.05 && lz[i].x >= 0.0) sh *= Contact(P, N, L, rnd);
		vec3 I = lk[i].rgb * (cone / max(d2, s * s * 0.5)), c3 = vec3(0.0);
		if (sh > 0.0 || back > 0.0)
		{
			// the point of the lamp that a mirror here would show
			vec3 Lc = L0;
			if (lu[i].w > 0.5) { float rf = dot(R, lf[i].xyz); if (rf < -1e-3) { vec3 h = R * (dot(L0, lf[i].xyz) / rf) - L0; Lc += lu[i].xyz * clamp(dot(h, lu[i].xyz), -s, s) + Up(i) * clamp(dot(h, Up(i)), -s, s); } }
			else { vec3 h = dot(L0, R) * R - L0; Lc += h * clamp(s / max(length(h), 1e-3), 0.0, 1.0); }
			vec3 Ls = normalize(Lc), H = normalize(Ls + E); float ns = clamp(dot(N, Ls), 0.0, 1.0), nh = clamp(dot(N, H), 0.0, 1.0), vh = clamp(dot(E, H), 0.0, 1.0);
			float a = kind == 3 ? 0.035 : rough, edge = kind == 0 || kind == 3 ? 1.0 : mix(0.22, 1.0, smoothstep(0.06, 0.42, nv));	// lamps behind somebody: a soft rim, not a burnt one
			float wid = clamp(a + ss * 0.5, a, 1.0), k = a / wid; k *= k;
			vec3 F = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0) * (kind == 0 ? 1.0 - a * 0.6 : 1.0);
			vec3 spec = min(GGX(nh, a) * k * Vis(nv, max(ns, 1e-3), a) * F * ns * PI, vec3(kind == 1 ? 5.0 : 24.0)) * edge, dif = diff * nl;
			if (kind == 5) { float ca = 0.03, cw = ca + ss * 0.5, fr = 0.04 + 0.96 * pow(1.0 - vh, 5.0); spec += min(GGX(nh, ca) * (ca * ca / (cw * cw)) * Vis(nv, max(ns, 1e-3), ca) * fr * ns * PI, 16.0) * 0.55; }	// lacquer over the plate
			if (kind == 1)
			{	// skin: red goes further in than blue. soft terminator, warm edge of shadows, two layers of shine
				vec3 w = vec3(0.34, 0.13, 0.07); vec3 v = clamp((vec3(max(NL, -1.0)) + w) / (1.0 + w), 0.0, 1.0); v = v * v * (3.0 - 2.0 * v) * 0.35 + v * 0.65;
				vec3 s3 = pow(vec3(sh), vec3(0.80, 0.97, 1.05)); float tr = exp(-max(thick, 0.0) * 0.8) * (1.0 - sh) * clamp(-NL * 1.6 - 0.35, 0.0, 1.0);	// ears and nostrils against a lamp
				float a2 = min(rough * 1.9, 1.0); spec = spec * 0.55 + min(GGX(nh, a2) * Vis(nv, max(ns, 1e-3), a2) * F * ns * PI, vec3(3.0)) * 0.35 * edge;
				c3 = diff * v * s3 + spec * sh + diff * vec3(1.0, 0.24, 0.10) * tr * 0.7;
			}
			else if (kind == 2)
			{	// hair: light runs along the strands and through thin ends
				vec3 T = normalize(cross(N, cross(vec3(0.0, 0.0, 1.0), N) + vec3(1e-3))); float th = dot(T, H), h1 = pow(sqrt(max(1.0 - th * th, 0.0)), 60.0), th2 = dot(normalize(T - N * 0.12), H), h2 = pow(sqrt(max(1.0 - th2 * th2, 0.0)), 14.0);
				float nw = clamp((NL + 0.4) / 1.4, 0.0, 1.0); c3 = (diff * nw + (vec3(0.06) * h1 + diff * 1.2 * h2) * nw * 2.2) * sh + diff * exp(-max(thick, 0.0) * 0.35) * (1.0 - sh) * clamp(-dot(E, L), 0.0, 1.0) * 0.8;
			}
			else if (kind == 4)
			{	// cloth: no shine in the middle, fuzz that catches light at the edges
				float sn = 1.0 - nh * nh, D = 4.86 * pow(max(sn, 0.0), 1.43) / (2.0 * PI), V_ = 1.0 / (4.0 * (nl + nv - nl * nv) + 1e-3); vec3 fz = sqrt(diff) * 0.30 + 0.012;
				c3 = (dif + spec * 0.35 + fz * D * V_ * nl * PI) * sh + diff * exp(-max(thick, 0.0) * 0.9) * (1.0 - sh) * clamp(-NL, 0.0, 1.0) * 0.25;
			}
			else c3 = (dif + spec) * sh;
		}
		sum += c3 * I;
	}
	o.rgb = min(sum * mix(1.0, ao, 0.65), vec3(400.0));
	if (p3.x > 6.5) o.rgb = p3.x > 9.5 ? vec3(kd / 7.0) : p3.x > 8.5 ? N * 0.5 + 0.5 : p3.x > 7.5 ? vec3(A.a, metal, ao) : base;
}
)";

// the air at half size. p0 eye, lamps; p1 1/size, sample, reach; p2 steps, forward, clouds, seconds; p3 density, floor, fall-off, blades; p4 shadow size; p5 own glow; p6 wind; lp/lc/lb blades: base + strength, tip + reach, colour
static const char* const fsFilmHaze = R"(
uniform vec4 lp[12], lc[12], lb[12];
float Phase(float mu, float g) { float g2 = g * g, q = max(1.0 + g2 - 2.0 * g * mu, 1e-3); return (1.0 - g2) / (q * sqrt(q)); }
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy); float d = texelFetch(t0, ip * 2, 0).r; o = vec4(0.0, 0.0, 0.0, 1.0); if (d < 0.3) return;
	vec3 v = At((vec2(ip * 2) + 0.5) * p1.xy, d) - p0.xyz, rd = normalize(v), E = p0.xyz; float len = min(length(v), p1.w), T = 1.0; vec3 S = vec3(0.0);
	int K = int(p2.x); float n = Hash(gl_FragCoord.xy, p1.z), was = 0.0;
	// the lamps this ray sees anything of: the most each can bring at its nearest point, and only if the ray comes in front of it
	int use = 0; { float b[8], all = 0.0; for (int i = 0; i < int(p0.w); i++)
	{
		b[i] = 0.0; vec3 q = E - la[i].xyz; if (lz[i].z <= 0.0 || max(dot(q, lf[i].xyz), dot(q + rd * len, lf[i].xyz)) < 1.0) continue;
		float t = clamp(-dot(q, rd), 0.0, len), d2 = dot(q + rd * t, q + rd * t), r2 = fz[i].z * fz[i].z, m = fz[i].z < 0.0 ? max(d2, r2) : d2; b[i] = Luma(lk[i].rgb) * lz[i].z * fz[i].w * (fz[i].z < 0.0 ? m / ((m + r2) * (m + r2)) : 1.0 / (m + r2)); all += b[i];
	}
	for (int i = 0; i < int(p0.w); i++) if (b[i] > all * 0.006) use |= 1 << i; }
	for (int k = 0; k < K; k++)
	{
		float f = (float(k) + n) / float(K), t = len * f * mix(f, 1.0, 0.35), f1 = float(k + 1) / float(K), t1_ = len * f1 * mix(f1, 1.0, 0.35), dt = t1_ - was; was = t1_; vec3 X = E + rd * t;
		float dens = p3.x * exp(-clamp((X.z - p3.y) * p3.z, -0.5, 30.0));
		if (p2.z > 0.0) { vec3 w = X + p6.xyz * p2.w; float c = texture(t8, w * 0.0014).r * 0.62 + texture(t8, w * 0.0052 + 0.37).r * 0.38; dens *= max(0.0, 1.0 + (c - 0.5) * 3.4 * p2.z); }
		if (dens <= 0.0) continue;
		vec3 I = p5.rgb;
		for (int i = 0; i < int(p0.w); i++)
		{
			if ((use >> i & 1) == 0) continue; vec3 Q = X - la[i].xyz; float z = dot(Q, lf[i].xyz); if (z < 1.0) continue; float d2 = dot(Q, Q), cs = z / sqrt(d2), cone = Cone(i, cs); if (cone <= 0.0) continue;
			if (lz[i].x >= 0.0) { vec2 c = vec2(-dot(Q, lu[i].xyz), dot(Q, Up(i))) / (z * lz[i].y); if (LampZ(i, textureLod(t9, vec3(c * 0.5 + 0.5, lz[i].x), 0.0).r) < z) continue; }
			if (fu[i].w >= 0.0) { float zf = dot(Q, ff[i].xyz); vec2 c = vec2(-dot(Q, fu[i].xyz), dot(Q, fv[i].xyz)) / (max(zf, 1.0) * ff[i].w); if (zf > 5.0 && max(abs(c.x), abs(c.y)) < 1.0 && LampZe(fz[i].x, textureLod(t9, vec3(c * 0.5 + 0.5, fu[i].w), 0.0).r) < zf) continue; }
			float mu = dot(rd, -Q) / sqrt(d2), r2 = fz[i].z * fz[i].z, near_ = 1.0 / (d2 + r2); if (fz[i].z < 0.0) near_ *= d2 * near_;	// a ball of light in the air where no lamp is looks wrong: there it begins some way in front
			I += lk[i].rgb * (0.25 * cone * lz[i].z * fz[i].w * near_ * (0.72 * Phase(mu, p2.y) + 0.28 * Phase(mu, -0.25)));
		}
		for (int i = 0; i < int(p3.w); i++)
		{	// blades, shots and flames
			vec3 a = lp[i].xyz, ab = lc[i].xyz - a, q = X - a; q -= ab * clamp(dot(q, ab) / max(dot(ab, ab), 1e-3), 0.0, 1.0); float r2 = dot(q, q), h = r2 / (lc[i].w * lc[i].w); h = max(0.0, 1.0 - h * h);
			I += lb[i].rgb * (lp[i].w * h * h / (r2 + 60.0));
		}
		float e = exp(-dens * dt); S += I * (T * (1.0 - e)); T *= e; if (T < 0.004) break;
	}
	o = vec4(min(S, vec3(200.0)), T);
}
)";

// the air over the picture, in two steps: smoothed at half size (p1.x 1), then up to full size by depth. t0 depth t1 air; p0 1/size, clip z scale and bias
static const char* const fsFilmAir = R"(
float Z(float d) { return p0.z / (d * 2.0 - 1.0 + p0.w); }
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy), mx = textureSize(t1, 0) - 1, fm = textureSize(t0, 0) - 1; float w = 0.0; vec4 s = vec4(0.0);
	if (p1.x < 0.5)
	{
		float z = Z(max(texelFetch(t0, ip, 0).r, 0.3)); vec2 u = vec2(ip) * 0.5; ivec2 b = ivec2(u); vec2 f = (u - vec2(b)) * 0.8 + 0.1;
		for (int i = 0; i < 4; i++)
		{
			ivec2 q = ivec2(i & 1, i >> 1), g = min(b + q, mx); float zq = Z(max(texelFetch(t0, min(g * 2, fm), 0).r, 0.3)), k = (q.x == 1 ? f.x : 1.0 - f.x) * (q.y == 1 ? f.y : 1.0 - f.y) * exp(-abs(zq - z) / (0.03 * z + 1.5)) + 1e-5;
			s += texelFetch(t1, g, 0) * k; w += k;
		}
		o = s / w; return;
	}
	ivec2 hp = ip; float z = Z(max(texelFetch(t0, min(ip * 2, fm), 0).r, 0.3));
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++)
	{
		ivec2 q = clamp(hp + ivec2(x, y), ivec2(0), mx); float zq = Z(max(texelFetch(t0, min(q * 2, fm), 0).r, 0.3)), k = exp(-abs(zq - z) / (0.03 * z + 1.5)) * exp(-0.28 * float(x * x + y * y)) + 1e-5;
		s += texelFetch(t1, q, 0) * k; w += k;
	}
	o = s / w;
}
)";

// what the rays need to know of a point. p1 1/size, p2 every how many points
static const char* const fsFilmPack = R"(#version 330 core
layout(location = 0) out uvec4 o; uniform sampler2D t0, t1, t2; uniform vec4 p2;
uint S(float f) { return uint(int(round(clamp(f, -1.0, 1.0) * 32767.0))) & 0xffffu; }
void main()
{
	ivec2 q = min(ivec2(gl_FragCoord.xy) * int(p2.x), textureSize(t1, 0) - 1); vec4 A = texelFetch(t1, q, 0), B = texelFetch(t2, q, 0); uvec4 a = uvec4(A * 255.0 + 0.5); vec2 e = B.xy * 2.0 - 1.0;
	o = uvec4(floatBitsToUint(texelFetch(t0, q, 0).r), S(e.x) | S(e.y) << 16, a.r | a.g << 8 | a.b << 16 | a.a << 24, B.w > 0.0 ? 1u + uint(B.w * 8.0) : 0u);
}
)";

// smooths what few rays brought, along the surface. t0 depth t2 normals t3 rays; p1 step, scale to full size, mirrors; p2 clip z
static const char* const fsFilmRayBlur = R"(
float Z(float d) { return p2.x / (d * 2.0 - 1.0 + p2.y); }
vec3 Nm(ivec2 q) { vec2 e = texelFetch(t2, q, 0).xy * 2.0 - 1.0; vec3 n = vec3(e, 1.0 - abs(e.x) - abs(e.y)); float t = max(-n.z, 0.0); n.xy -= vec2(n.x >= 0.0 ? t : -t, n.y >= 0.0 ? t : -t); return normalize(n); }
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy), mx = textureSize(t3, 0) - 1, fm = textureSize(t0, 0) - 1; int f = int(p1.y); ivec2 c = min(ip * f, fm); float z = Z(max(texelFetch(t0, c, 0).r, 0.3)), w = 0.0; vec3 n = Nm(c); vec4 s = vec4(0.0);
	float r = texelFetch(t1, c, 0).a, reach = p1.z > 0.5 ? clamp(r * 5.0, 0.15, 1.0) : 1.0;
	for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++)
	{
		ivec2 q = clamp(ip + ivec2(x, y) * int(p1.x), ivec2(0), mx), qf = min(q * f, fm); float k = exp(-float(x * x + y * y) * 0.30 / (reach * reach)) * exp(-abs(Z(max(texelFetch(t0, qf, 0).r, 0.3)) - z) / (0.012 * z * p1.x + 0.4)) * pow(max(dot(n, Nm(qf)), 0.0), p1.z > 0.5 ? 64.0 : 12.0);
		vec4 v = texelFetch(t3, q, 0); if (any(isnan(v))) continue; k /= 1.0 + Luma(v.rgb) * p1.w; s += v * k; w += k;
	}
	o = w > 0.0 ? s / w : vec4(0.0);
}
)";

// what the rays brought in the frames before, where the same spot was. t0 depth t3 now t4 before (a: how far it was); m1 last frame's camera; p1 1/size, scale; p2 clip z, least share of the new
static const char* const fsFilmRayPast = R"(
float Z(float d) { return p2.x / (d * 2.0 - 1.0 + p2.y); }
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy), q = min(ip * int(p1.z), textureSize(t0, 0) - 1); float d = texelFetch(t0, q, 0).r; vec4 n = texelFetch(t3, ip, 0); if (any(isnan(n))) n = vec4(0.0); o = vec4(n.rgb, 0.0); if (d < 0.3) return;
	vec4 c = m1 * vec4(At((vec2(q) + 0.5) * p1.xy, d), 1.0); vec2 u = c.xy / c.w * 0.5 + 0.5; o.a = Z(d); if (p2.z >= 1.0 || max(abs(u.x - 0.5), abs(u.y - 0.5)) >= 0.5) return;
	vec4 lo = n, hi = n; for (int i = 0; i < 24; i++) { int k = i < 12 ? i : i + 1; vec4 s = texelFetch(t3, clamp(ip + ivec2(k % 5 - 2, k / 5 - 2) * 2, ivec2(0), textureSize(t3, 0) - 1), 0); lo = min(lo, s); hi = max(hi, s); }
	vec2 w = u * vec2(textureSize(t4, 0)) - 0.5, f = fract(w); ivec2 b = ivec2(floor(w)); vec3 s = vec3(0.0); float ws = 0.0;
	for (int i = 0; i < 4; i++) { ivec2 o_ = ivec2(i & 1, i >> 1), g = clamp(b + o_, ivec2(0), textureSize(t4, 0) - 1); vec4 h = texelFetch(t4, g, 0); if (abs(h.a - c.w) > 0.03 * c.w + 1.0) continue; float k = (o_.x == 1 ? f.x : 1.0 - f.x) * (o_.y == 1 ? f.y : 1.0 - f.y); s += h.rgb * k; ws += k; }
	if (ws > 0.05) o.rgb = mix(clamp(s / ws, lo.rgb, hi.rgb), n.rgb, p2.z);
}
)";

// light that bounced and mirrors, on the picture. t0 depth t1 t2 materials t3 bounce t4 mirrors; p0 eye; p1 1/size, scale; p2 clip z
static const char* const fsFilmRayAdd = R"(
float Z(float d) { return p2.x / (d * 2.0 - 1.0 + p2.y); }
vec4 Pick(sampler2D t, ivec2 ip, float z)
{
	int f = int(p1.z); if (f == 1) return texelFetch(t, ip, 0); vec2 u = (vec2(ip) - 0.5) / float(f); ivec2 b = ivec2(floor(u)), mx = textureSize(t, 0) - 1; vec2 r = u - vec2(b); vec4 s = vec4(0.0); float w = 0.0;
	for (int i = 0; i < 4; i++) { ivec2 o_ = ivec2(i & 1, i >> 1), q = clamp(b + o_, ivec2(0), mx); float k = (o_.x == 1 ? r.x : 1.0 - r.x) * (o_.y == 1 ? r.y : 1.0 - r.y) + 0.02; k *= exp(-abs(Z(max(texelFetch(t0, min(q * f, textureSize(t0, 0) - 1), 0).r, 0.3)) - z) / (0.01 * z + 0.3)) + 1e-4; s += texelFetch(t, q, 0) * k; w += k; }
	return s / w;
}
void main()
{
	ivec2 ip = ivec2(gl_FragCoord.xy); o = vec4(0.0, 0.0, 0.0, 1.0); float d = texelFetch(t0, ip, 0).r; vec4 A = texelFetch(t1, ip, 0), B = texelFetch(t2, ip, 0); if (d < 0.3 || d >= 0.999999 || B.w <= 0.0) return;
	vec3 P = At((vec2(ip) + 0.5) * p1.xy, d), E = normalize(p0.xyz - P), N; { vec2 e = B.xy * 2.0 - 1.0; N = vec3(e, 1.0 - abs(e.x) - abs(e.y)); float t = max(-N.z, 0.0); N.xy -= vec2(N.x >= 0.0 ? t : -t, N.y >= 0.0 ? t : -t); N = normalize(N); }
	vec3 base = A.rgb * A.rgb; float metal = B.z > 0.5 ? B.z * 2.0 - 1.0 : 0.0, ao = fract(B.w * 8.0) / 0.98; int kind = int(B.w * 8.0); vec3 f0 = mix(vec3(B.z > 0.5 ? 0.04 : B.z * 0.32), base, metal), diff = base * (1.0 - metal); float nv = max(abs(dot(N, E)), 1e-3), z = Z(d);
	vec4 g = Pick(t3, ip, z), m = Pick(t4, ip, z); if (any(isnan(g)) || any(isnan(m))) return;
	if (p3.z > 0.5 && kind == 0) { o.a = 1.0 - clamp(g.r * 0.85, 0.0, 0.9); g.rgb = g.g * vec3(2.0 * g.b, 1.0, 2.0 - 2.0 * g.b); g.rgb /= max(Luma(g.rgb) / max(g.g, 1e-6), 0.3); }	// the room: darker where people stand in the way, and what light they throw back
	else if (p3.z > 0.5) g.rgb *= p3.w;
	vec4 k = A.a * vec4(-1.0, -0.0275, -0.572, 0.022) + vec4(1.0, 0.0425, 1.04, -0.04); float a004 = min(k.x * k.x, exp2(-9.28 * nv)) * k.x + k.y; vec2 ab = vec2(-1.04, 1.04) * a004 + k.zw; float fade = 1.0 - smoothstep(0.52, 0.61, A.a);
	vec3 env = f0 * ab.x + ab.y * clamp(f0.g * 25.0, 0.0, 1.0); if (kind == 5) env += (0.04 + 0.96 * pow(1.0 - nv, 5.0)) * 0.5;
	g.rgb *= p3.x; m.rgb *= p3.y; o.rgb = diff * g.rgb * ao + m.rgb * env * fade + g.rgb * env * (1.0 - fade) * 0.6; if (kind == 1) o.rgb += diff * g.rgb * vec3(0.12, 0.02, 0.0);
}
)";

// oval lens blur. t0 picture t1 depth t2 smaller copies; p0 1/size, clip z; p1 focus, k in pixels, most pixels, oval; p2 1/size, sample
static const char* const fsFilmDof = R"(
float Z(vec2 u) { float d = textureLod(t1, u, 0.0).r; return d < 0.3 ? 30.0 : p0.z / (d * 2.0 - 1.0 + p0.w); }
float Coc(float z) { float c = p1.y * (1.0 / p1.x - 1.0 / z); return clamp(c * (c < 0.0 ? p3.x : p3.y), -p1.z, p1.z); }	// p3 how much in front and behind
void main()
{
	float coc = Coc(Z(uv)), ac = abs(coc), w = 1.0, ang = 0.3, most = p3.x > 0.0 ? p1.z : ac * 1.6; vec3 sum = textureLod(t0, uv, 0.0).rgb;
	for (int i = 1; i <= 72; i++)
	{
		float r = sqrt((float(i) - 0.5) / 72.0) * p1.z; if (r - 1.2 >= most) break;	// nothing further out reaches this point
		ang += 2.3999632; vec2 u = uv + vec2(cos(ang) / p1.w, sin(ang)) * r * p2.xy; float cs = Coc(Z(u)), reach = cs > coc ? min(abs(cs), ac * 1.6) : abs(cs);
		float k = smoothstep(r - 1.2, r + 0.6, reach); if (k <= 0.0) continue; vec3 s = textureLod(t0, u, 0.0).rgb; sum += s * k; w += k;
	}
	o = vec4(sum / w, 1.0);
}
)";

// streaks of an anamorphic lens. t0 source; p0 step x, first pass, threshold, mip
static const char* const fsFilmStreak = R"(
void main()
{
	vec3 s = vec3(0.0); float w = 0.0;
	for (int i = -4; i <= 4; i++)
	{
		vec3 c = textureLod(t0, uv + vec2(float(i) * p0.x, 0.0), p0.w).rgb; if (p0.y > 0.5) { float l = max(c.r, max(c.g, c.b)); c *= smoothstep(p0.z, p0.z * 3.0, l); c = min(c, vec3(60.0)); }
		float k = exp(-abs(float(i)) * 0.42); s += c * k; w += k;
	}
	o = vec4(s / w, 1.0);
}
)";

// lens, stock and print. t0 picture t1 glow t2 brightness t3 smaller copies t4 streaks t5 flat blades; p0 stops as a factor, auto, contrast, saturation; p1 shadow tint, grain; p2 light tint, vignette; p3 glow, halation, streaks, fringe; p4 aspect, bars, seconds, auto middle; p5 least of the automatic brightness, debug, sharpness, most
static const char* const fsFilmGrade = R"(
uniform sampler2D t5;
const mat3 AIn = mat3(0.59719, 0.35458, 0.04823, 0.07600, 0.90834, 0.01566, 0.02840, 0.13383, 0.83777), AOut = mat3(1.60475, -0.53108, -0.07367, -0.10208, 1.10813, -0.00605, -0.00327, -0.07276, 1.07602);
vec3 Aces(vec3 c) { c = c * AIn; c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081); return clamp(c * AOut, 0.0, 1.0); }
float R1(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float Grain(vec2 p, float s) { vec2 i = floor(p), f = fract(p); f *= f * (3.0 - 2.0 * f); return mix(mix(R1(i + s), R1(i + vec2(1.0, 0.0) + s), f.x), mix(R1(i + vec2(0.0, 1.0) + s), R1(i + vec2(1.0) + s), f.x), f.y) - 0.5; }
vec3 Seen(vec2 u) { return textureLod(t0, u, 0.0).rgb; }
void main()
{
	vec2 v = (uv - 0.5) * vec2(p4.x, 1.0); float r2 = dot(v, v);
	if (p4.y > 0.0) { float h = p4.x / p4.y; if (abs(uv.y - 0.5) * 2.0 > h) { o = vec4(0.0, 0.0, 0.0, 1.0); return; } }
	if (p5.y > 0.5) { o = vec4(pow(clamp(Seen(uv), 0.0, 1.0), vec3(1.0 / 2.2)), 1.0); return; }
	vec3 c = Seen(uv);
	if (p3.w > 0.0) { vec2 k = (uv - 0.5) * r2 * p3.w * 0.006; c.r = Seen(uv + k).r; c.b = Seen(uv - k).b; }
	vec2 px = 1.0 / vec2(textureSize(t0, 0)); vec3 soft = (Seen(uv + vec2(px.x, 0.0)) + Seen(uv - vec2(px.x, 0.0)) + Seen(uv + vec2(0.0, px.y)) + Seen(uv - vec2(0.0, px.y))) * 0.25;
	float le = Luma(c), ls = Luma(soft), ct = (le - ls) / (max(le, ls) + 0.02); c *= 1.0 + p5.z * ct * (1.0 - smoothstep(0.12, 0.45, abs(ct)));	// what the smoothing over time took, but no bright and dark lines along the edge of a figure
	vec3 b = textureLod(t1, uv, 0.0).rgb; c = mix(c, b, p3.x);
	if (p3.y > 0.0) { vec3 h = max(textureLod(t3, uv, 3.4).rgb * 0.6 + textureLod(t3, uv, 4.6).rgb * 0.4 - 0.35 / p0.x, vec3(0.0)); c += Luma(h) * vec3(1.0, 0.22, 0.045) * p3.y * 0.34; }	// light that went through the film and came back
	if (p3.z > 0.0) { vec3 s = textureLod(t4, uv, 0.0).rgb; c += mix(s, Luma(s) * vec3(0.45, 0.75, 1.25), 0.55) * p3.z; }
	if (p0.y > 0.0) { float avg = exp2(texelFetch(t2, ivec2(0), 0).g * 20.0 - 10.0); c *= mix(1.0, clamp(pow(0.105 / max(avg, 1e-5), 0.58), p5.x, p5.w), p0.y); }
	c *= p0.x * mix(1.0, 1.0 / pow(1.0 + r2 * 0.8, 2.0), p2.w);
	float l = max(Luma(c), 1e-6), e = log2(l / 0.18); c *= mix(p1.rgb, p2.rgb, smoothstep(-5.0, 1.5, e));
	c = 0.18 * pow(max(c, vec3(1e-6)) / 0.18, vec3(p0.z)); l = Luma(c); c = max(vec3(0.0), mix(vec3(l), c, p0.w * mix(0.80, 1.0, smoothstep(-6.0, -1.0, e))));
	// strong colours keep their hue, and burn out to white like on film
	float top = max(c.r, max(c.g, c.b)), sat = 1.0 - min(c.r, min(c.g, c.b)) / max(top, 1e-6); vec3 film = Aces(c * 1.5), pure = mix(c / max(top, 1e-6), vec3(1.0), smoothstep(1.6, 11.0, top) * 0.96) * Aces(vec3(top * 1.5)).g;
	c = mix(film, pure, smoothstep(0.70, 0.97, sat) * 0.85); c = mix(12.92 * c, 1.055 * pow(c, vec3(0.4166666)) - 0.055, greaterThanEqual(c, vec3(0.0031308)));
	if (p4.w > 0.5) c *= 1.0 - clamp(textureLod(t5, uv, 0.0).a, 0.0, 1.0) * (1.0 - smoothstep(0.12, 0.60, max(c.r, max(c.g, c.b))));	// the black of the Darksaber stays black
	if (p1.w > 0.0)
	{	// silver: coarser than a pixel, strongest in the middle tones
		float s = fract(p4.z * 7.13) * 91.0, sz = float(textureSize(t0, 0).y) / 1080.0; vec2 g = gl_FragCoord.xy / max(sz, 0.5); float q = Luma(c), a = 0.6 * Grain(g * 0.72, s) + 0.4 * Grain(g * 0.31, s + 31.0);
		vec3 n = vec3(a) + 0.35 * vec3(Grain(g * 0.6, s + 7.0), Grain(g * 0.6, s + 13.0), Grain(g * 0.6, s + 23.0)); c += n * p1.w * 0.16 * (0.12 + sqrt(max(q, 0.0)) * (1.0 - q));
	}
	o = vec4(c + (R1(gl_FragCoord.xy + fract(p4.z)) - 0.5) / 255.0, 1.0);
}
)";
static const char* const fsFilmResolve = "void main() { o = vec4(textureLod(t0, uv, 0.0).rgb * p0.x, 1.0); }\n";
static const char* const fsFilmClamp = "void main() { vec3 c = textureLod(t0, uv, 0.0).rgb; if (any(isnan(c)) || any(isinf(c))) c = vec3(0.0); o = vec4(min(c, vec3(p0.y)) * p0.x, 1.0); }\n";
