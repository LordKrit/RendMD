"""python sets.py OUTDIR: the two film sets of RendMD, maps, pictures and settings, all made here.
rmd_studio: grey cyclorama with grey ball, chrome ball and colour chart. rmd_stage: dark temple hall with columns, dais, rubble and a hole in the ceiling."""
import sys, os, numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates
from bsp import Map
OUT = sys.argv[1] if len(sys.argv) > 1 else 'out'; R = np.random.default_rng(7)
def srgb(l): l = np.clip(l, 0, 1); return np.where(l < .0031308, l * 12.92, 1.055 * l ** (1 / 2.4) - .055)
def lin(s): s = np.asarray(s, float); return np.where(s < .04045, s / 12.92, ((s + .055) / 1.055) ** 2.4)
def noise(n, f0, octaves=5, gain=.5):
    o = np.zeros((n, n)); a = 1.
    for k in range(octaves):
        f = min(n, f0 * 2 ** k); g = R.standard_normal((f, f)); y, x = np.mgrid[0:n, 0:n] * f / n
        o += a * map_coordinates(g, [y, x], order=3, mode='grid-wrap'); a *= gain
    return (o - o.min()) / (o.max() - o.min())
def normal(h, k):                             # OpenGL height -> normal, green up like the other pictures of RendMD (see PBR guide: rend2 reads y as it is)
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k
    n = np.stack([-dx, dy, np.ones_like(h)], 2); return n / np.linalg.norm(n, axis=2, keepdims=True) * .5 + .5
def img(a): return Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))
def tex(mp, name, base, h=None, k=0., rough=.6, metal=0., ao=1.):
    """base linear colour; roughness as artists give it; packed R AO, G roughness, B metal as in the PBR guide -> RendMD's _rmo is R roughness G metal B occlusion"""
    n = base.shape[0]; d = f'{OUT}/textures/rmd/'; os.makedirs(d, exist_ok=True); img(srgb(base)).save(d + name + '.jpg', quality=94)
    m = f'{OUT}/rendmd/{mp}/textures/rmd/'; os.makedirs(m, exist_ok=True)
    f = lambda v: np.broadcast_to(np.asarray(v, float), (n, n))
    img(np.stack([f(rough), f(metal), f(ao)], 2)).save(m + name + '_rmo.png')
    if h is not None: img(normal(h, k)).save(m + name + '_n.png')
def col(c, n=256): return np.broadcast_to(np.asarray(c, float), (n, n, 3)).copy()

# ---- pictures
def studio_pictures():
    g = noise(512, 8, 6); tex('rmd_studio', 'cyc', col((.18,) * 3, 512) * (.985 + .03 * g[..., None]), rough=.86)
    tex('rmd_studio', 'grey18', col((.18,) * 3, 64), rough=.7); tex('rmd_studio', 'chrome', col((.93, .93, .94), 64), rough=.02, metal=1.)
    tex('rmd_studio', 'black', col((.012,) * 3, 64), rough=.55)
    patches = [(115, 82, 68), (194, 150, 130), (98, 122, 157), (87, 108, 67), (133, 128, 177), (103, 189, 170), (214, 126, 44), (80, 91, 166), (193, 90, 99), (94, 60, 108), (157, 188, 64), (224, 163, 46),
               (56, 61, 150), (70, 148, 73), (175, 54, 60), (231, 199, 31), (187, 86, 149), (8, 133, 161), (243, 243, 242), (200, 200, 200), (160, 160, 160), (122, 122, 121), (85, 85, 85), (52, 52, 52)]
    c = np.full((512, 768, 3), .03); s = 128
    for i, p in enumerate(patches): y, x = i // 6 * s, i % 6 * s; c[y + 9:y + s - 9, x + 9:x + s - 9] = np.asarray(p) / 255
    d = f'{OUT}/textures/rmd/'; img(np.asarray(Image.fromarray((c * 255).astype(np.uint8)).resize((512, 512), 3)) / 255.).save(d + 'chart.png')
    m = f'{OUT}/rendmd/rmd_studio/textures/rmd/'; img(col((.75, 0, 1), 16)).save(m + 'chart_rmo.png')
def marble(n, tint, vein, k):
    w = noise(n, 3, 6, .55); y, x = np.mgrid[0:n, 0:n] / n; a = noise(n, 4, 6, .55)
    v = np.exp(-np.abs(np.sin(2 * np.pi * (x * 2 + y + 1.6 * w))) * 26) + .5 * np.exp(-np.abs(np.sin(2 * np.pi * (y * 3 - x + 2.2 * a))) * 34)
    return np.clip(np.asarray(tint) * (.72 + .5 * w[..., None]) * (1 - .55 * v[..., None]) + np.asarray(vein) * v[..., None] * k, 0, 1), v
def stage_pictures():
    n = 1024; A, va = marble(n, (.36, .30, .23), (.25, .17, .09), .6); B, vb = marble(n, (.055, .05, .048), (.3, .25, .2), .8)
    y, x = np.mgrid[0:n, 0:n] / n * 2; fx, fy = x % 1 - .5, y % 1 - .5; dia = np.abs(fx) + np.abs(fy); inner = dia < .30; band = (np.maximum(np.abs(fx), np.abs(fy)) > .46)
    base = np.where((inner | band)[..., None], B, A); joint = np.minimum(np.abs(dia - .30), np.minimum(np.abs(np.maximum(np.abs(fx), np.abs(fy)) - .46), .5 - np.maximum(np.abs(fx), np.abs(fy))))
    j = np.clip(joint * n / 2 / 2.2, 0, 1); dirt = noise(n, 6, 7, .62); dust = np.clip((dirt - .52) * 4, 0, 1)
    base = base * (.25 + .75 * j[..., None]); base = base * (1 - .5 * dust[..., None]) + np.array((.20, .175, .145)) * .5 * dust[..., None]
    tex('rmd_stage', 'floor', base, gaussian_filter(j, .8) * 1.2 + noise(n, 128, 3) * .12, .9, np.clip(.34 + .40 * dust + .3 * (1 - j) + .10 * noise(n, 64, 4), .2, 1), ao=.4 + .6 * j)
    S = noise(n, 5, 8, .62); f = noise(n, 90, 4, .7); T = np.array((.23, .20, .165)) * (.55 + .75 * S[..., None]) * (.86 + .28 * f[..., None])
    y, x = np.mgrid[0:n, 0:n]; row = y // 256; e = np.minimum(np.minimum(y % 256, 255 - y % 256), np.minimum((x + row * 171) % 512, 511 - (x + row * 171) % 512)) / 5.; e = np.clip(e, 0, 1)
    tone = R.uniform(.82, 1.15, (4, 2))[row, ((x + row * 171) // 512) % 2]
    tex('rmd_stage', 'wall', np.clip(T * (.4 + .6 * e[..., None]) * tone[..., None], 0, 1), gaussian_filter(e, 1.4) * 2 + S * 3 + f * .5, 1.6, np.clip(.78 + .2 * f, 0, 1), ao=.5 + .5 * e)
    C, vc = marble(n, (.27, .225, .17), (.12, .09, .06), .7); g = noise(n, 5, 6); tex('rmd_stage', 'column', C * (.6 + .6 * g[..., None]), noise(n, 100, 4) + g, .5, np.clip(.46 + .3 * g, 0, 1))
    r = noise(n, 6, 8, .66); tex('rmd_stage', 'rubble', np.array((.24, .205, .165)) * (.45 + .9 * r[..., None]), r * 9, 1.8, np.clip(.86 + .12 * f, 0, 1), ao=.5 + .5 * np.clip(r * 1.6, 0, 1))
    tex('rmd_stage', 'bronze', np.array((.56, .40, .22)) * (.35 + .8 * S[..., None]), f + S * 3, .5, np.clip(.34 + .3 * S, 0, 1), metal=1.)
    tex('rmd_stage', 'dark', col((.03, .027, .025), 64), rough=.9)
    y = np.linspace(0, 1, 256)[:, None]; sk = noise(256, 3, 7, .6); img(srgb(np.stack([.20 + .5 * sk, .24 + .5 * sk, .32 + .48 * sk], 2))).save(f'{OUT}/textures/rmd/skyhole.jpg', quality=95)
def flames():
    d = f'{OUT}/textures/rmd/'; H, W, F = 256, 128, 14; n1, n2 = noise(256, 5, 5, .6), noise(256, 9, 4, .6); y, x = np.mgrid[0:H, 0:W]; v = 1 - y / (H - 1); u = (x - W / 2 + .5) / (W / 2)
    for k in range(F):                        # noise that climbs a whole picture in one round: no jump at the end
        t = k / F; sx = map_coordinates(n1, [(y + t * 256) % 256, (x * 1.3) % 256], order=1, mode='grid-wrap') - .5; q = map_coordinates(n2, [(y * 1.5 + t * 512) % 256, (x * 1.6 + 60 * sx) % 256], order=1, mode='grid-wrap')
        w = (.62 * np.sin(np.pi * np.clip(v * .92 + .10, 0, 1)) ** .75) * (1 - v * .45); r = np.abs(u + sx * 1.5 * v) / np.maximum(w, 1e-3)
        a = np.clip(1.15 - r ** 1.6 - (1 - q) * (.35 + 1.5 * v), 0, 1) * np.clip(v * 9, 0, 1) * np.clip((1 - v) * 5, 0, 1); a = gaussian_filter(a, 1.0)
        img(np.stack([np.clip(a * 1.9, 0, 1), np.clip(a * 1.35 - .16, 0, 1) ** 1.25, np.clip(a * 1.1 - .55, 0, 1) ** 1.4], 2)).save(d + f'flame{k:02d}.jpg', quality=93)
    e = noise(256, 14, 5, .7) ** 2.2; img(np.stack([.10 + 1.3 * e, .02 + .5 * e ** 1.4, .1 * e ** 2], 2)).save(d + 'coals.jpg', quality=93)
def shaders():
    os.makedirs(f'{OUT}/shaders', exist_ok=True)
    open(f'{OUT}/shaders/rmd_sets.shader', 'w').write('''// RendMD film sets (rendmd/tools/studio)
textures/rmd/softbox
{
	surfaceparm nolightmap
	surfaceparm nomarks
	{
		map $whiteimage
		rgbGen const ( 1 1 1 )
		glow
	}
}
textures/rmd/skyhole
{
	surfaceparm nolightmap
	surfaceparm nomarks
	{
		map textures/rmd/skyhole
		rgbGen identity
	}
}
textures/rmd/coals
{
	surfaceparm nolightmap
	{
		map textures/rmd/coals
		rgbGen wave noise 0.8 0.2 0 3
		glow
	}
}
textures/rmd/flame
{
	surfaceparm nolightmap
	surfaceparm nomarks
	surfaceparm trans
	cull disable
	deformVertexes autosprite2
	{
		animMap 17 ''' + ' '.join(f'textures/rmd/flame{k:02d}' for k in range(14)) + '''
		blendFunc GL_ONE GL_ONE
		rgbGen identity
		glow
	}
}
''')

# ---- light in the vertices: big soft lamps and an even bounce
def lamps(L, amb, bounce_up=.0):
    def f(P, N):
        o = np.zeros((len(P), 3)) + np.asarray(amb) * (1 + bounce_up * np.clip(-N[:, 2:], 0, 1))
        for c, u, v, col in L:
            c, u, v = map(np.asarray, (c, u, v)); n = np.cross(u, v); A = 4 * np.linalg.norm(n); n = n / np.linalg.norm(n)
            for a in np.linspace(-.75, .75, 4):
                for b in np.linspace(-.75, .75, 4):
                    d = c + a * u + b * v - P; r2 = (d * d).sum(1); d /= np.sqrt(r2)[:, None]
                    o += (np.clip((d * N).sum(1), 0, 1) * np.clip(-(d @ n), 0, 1) * A / 16 / np.pi / np.maximum(r2, 400))[:, None] * np.asarray(col)
        return srgb(o) * 255
    return f

def studio():
    m = Map(ambient=(105, 105, 107), direct=(120, 120, 120), sun=(-.35, .15, .92))
    m.light = lamps([((-150, 0, 700), (420, 0, 0), (0, -420, 0), (2.3, 2.3, 2.35)), ], (.30, .30, .31))
    W, D, H, r = 900., 760., 900., 400.; tx = 'textures/rmd/cyc'
    # cove: floor, back (+x) and both sides in one sweep, as a grid around a rounded rectangle
    prof = [(0., 0.)] + [(1 - 0., 0.)] ; n_arc = 14; P, N, UV, T = [], [], [], []
    def outline(rad, k=40):                    # half stadium: from open front left along back to front right
        c = 420. ; pts, nr = [], []
        pts += [(-D, W - rad + 0) for _ in range(1)]
        return pts
    ring = []                                 # plan outline of the wall foot line at offset q from the wall
    C = 420.                                  # radius of the corners in plan
    s_front = np.linspace(-1100, D - C, 18); ang = np.linspace(np.pi / 2, 0, 15)[1:]; mid = np.linspace(W - C, -(W - C), 12)[1:]
    path = [((x, W), (0, 1)) for x in s_front] + [((D - C + C * np.cos(a), W - C + C * np.sin(a)), (np.cos(a), np.sin(a))) for a in ang] + [((D, y), (1, 0)) for y in mid]
    path += [((D - C + C * np.cos(-a), -(W - C) + C * np.sin(-a)), (np.cos(-a), np.sin(-a))) for a in ang[::-1]][0:0]
    path += [((D - C + C * np.cos(a), -(W - C) + C * np.sin(a)), (np.cos(a), np.sin(a))) for a in np.linspace(0, -np.pi / 2, 15)[1:]] + [((x, -W), (0, -1)) for x in s_front[::-1][1:]]
    s_ = np.linspace(0, 1, 401); th = np.pi / 2 * (s_ ** 3 * (6 * s_ ** 2 - 15 * s_ + 10)); cx, cz = np.cumsum(np.cos(th)), np.cumsum(np.sin(th)); cx, cz = (cx - cx[0]) / (cx[-1] - cx[0]) * r, (cz - cz[0]) / (cz[-1] - cz[0]) * r     # bends slowly at both ends: no line where the wall begins
    sweep = [(r - cx[i], cz[i], -np.sin(th[i]), np.cos(th[i])) for i in np.linspace(0, 400, 2 * n_arc).astype(int)] + [(0., z, -1., 0.) for z in np.linspace(r, H, 10)[1:]]
    run = 0.
    for i, (p, o) in enumerate(path):
        p, o = np.array(p), np.array(o); run += 0 if i == 0 else np.linalg.norm(p - np.array(path[i - 1][0])); h = 0.
        for j, (inn, z, no, nz) in enumerate(sweep):
            q = p - o * inn; h += 0 if j == 0 else np.hypot(inn - sweep[j - 1][0], z - sweep[j - 1][1]); P.append((*q, z)); N.append((*(o * no), nz)); UV.append((run / 256, h / 256))
    k = len(sweep)
    for i in range(len(path) - 1):
        for j in range(k - 1): a, b = i * k + j, (i + 1) * k + j; T += [(a, b, b + 1), (a, b + 1, a + 1)]
    P, N, T = map(np.array, (P, N, T)); t = P[T]; fn = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); bad = (fn * N[T].mean(1)).sum(1) < 0; T[bad] = T[bad][:, ::-1]; m.mesh(tx, P, N, UV, T)
    foot = [np.array(p) - np.array(o) * r for p, o in path]; F = np.array([(x, y, 0.) for x, y in foot]); mid = F.copy(); K = len(F) // 2     # floor: strips between the left and the right half of the foot line
    L_, R_ = F[:K + 1], F[::-1][:K + 1]; g = np.linspace(0, 1, 20); fp, ft = [], []
    for a, b in zip(L_, R_): fp += [a * (1 - u) + b * u for u in g]
    for i in range(K):
        for j in range(19): a = i * 20 + j; ft += [(a, a + 1, a + 21), (a, a + 21, a + 20)]
    fp, ft = np.array(fp), np.array(ft); t = fp[ft]; fn = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); ok = np.abs(fn[:, 2]) > .1; ft, fn = ft[ok], fn[ok]; ft[fn[:, 2] < 0] = ft[fn[:, 2] < 0][:, ::-1]
    m.mesh(tx, fp, np.repeat([[0, 0, 1.]], len(fp), 0), fp[:, :2] / 256, ft)
    # what the chrome ball sees: black room above and behind, one big soft lamp
    m.box('textures/rmd/black', (-1500, -W - 60, H), (D + 60, W + 60, H + 16), faces='z', step=256, solid=False); m.box('textures/rmd/black', (-1500, -W - 60, -8), (-1484, W + 60, H), faces='X', step=256, solid=False)
    m.box('textures/rmd/black', (-1500, -W - 8, -8), (-1100, -W, H), faces='Y', step=256, solid=False); m.box('textures/rmd/black', (-1500, W, -8), (-1100, W + 8, H), faces='y', step=256, solid=False)
    m.box('textures/rmd/black', (-1500, -W, -8), (-1100, W, -1), faces='Z', step=256, solid=False)
    m.quad('textures/rmd/softbox', (-570, 420, 896), (840, 0, 0), (0, -840, 0), step=2000)
    # balls and chart on thin stands, left of the mark and a little behind it
    def ball(name, o, r, rough=48):
        a = np.linspace(-np.pi / 2, np.pi / 2, 33); m.lathe(name, o, [(r * np.cos(t), r * np.sin(t)) for t in a], seg=64)
    for y, z, t in ((67, 100, 'grey18'), (45, 100, 'chrome')): ball('textures/rmd/' + t, (46, y, z), 9.5)
    for y in (67, 45): m.lathe('textures/rmd/black', (46.6, y, 88), [(.6, 0), (.6, 4)], seg=12)
    m.quad('textures/rmd/chart', (46, 74, 52), (0, -36, 0), (0, 0, 36), step=99, uv='fit')
    m.box('textures/rmd/black', (46.2, 37, 51), (47.4, 75, 89), solid=False, step=64); m.lathe('textures/rmd/black', (47, 56, 0), [(8, 0), (8, 1.2), (.8, 1.6), (.8, 51)], seg=16)
    m.solid((-1500, -W - 60, -32), (D + 60, W + 60, 0)); m.solid((-1500, -W - 60, H), (D + 60, W + 60, H + 32))
    for lo, hi in (((-1532, -W - 60, 0), (-1484, W + 60, H)), ((D - 60, -W - 60, 0), (D + 60, W + 60, H)), ((-1500, W - 60, 0), (D, W + 60, H)), ((-1500, -W - 60, 0), (D, -W + 60, H))): m.solid(lo, hi)
    m.ent(classname='worldspawn', message='RendMD studio', ambient='10', gridsize='64 64 128')
    for c in ('info_player_start', 'info_player_deathmatch'): m.ent(classname=c, origin='0 0 26', angle='180')
    os.makedirs(f'{OUT}/maps', exist_ok=True); m.write(f'{OUT}/maps/rmd_studio.bsp')

def rock(m, o, s, seed, tex='textures/rmd/rubble'):
    from itertools import product
    g = np.random.default_rng(seed); n = 13 if max(s) > 9 else 6; V, T = [], []
    for ax, sg in product(range(3), (-1, 1)):
        b = len(V); u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(-1, 1, n)); q = np.zeros((n * n, 3)); q[:, ax] = sg; q[:, (ax + 1) % 3] = u.ravel(); q[:, (ax + 2) % 3] = v.ravel(); V += q.tolist()
        for i in range(n - 1):
            for j in range(n - 1): a = b + i * n + j; t = [(a, a + 1, a + n + 1), (a, a + n + 1, a + n)]; T += t if sg > 0 else [x[::-1] for x in t]
    V, T = np.array(V), np.array(T); d = V / np.linalg.norm(V, axis=1)[:, None]; r = np.full(len(V), 1.12)
    for _ in range(17):                       # a stone is cut by planes: flat faces, sharp edges
        w = g.standard_normal(3); w /= np.linalg.norm(w); c = d @ w; r = np.minimum(r, np.where(c > .05, g.uniform(.74, 1.02) / np.maximum(c, .05), 9.))
    for _ in range(5): w = g.standard_normal(3) * 7; r *= 1 + .018 * np.sin(d @ w + g.uniform(0, 6))
    P = d * r[:, None] * np.asarray(s); a = g.uniform(0, 6.3); c, q = np.cos(a), np.sin(a); P = P @ np.array(((c, q, 0), (-q, c, 0), (0, 0, 1))); P = P + o
    t = P[T]; fn = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); fn /= np.maximum(np.linalg.norm(fn, axis=1), 1e-6)[:, None]; N = np.zeros_like(P); np.add.at(N, T.ravel(), np.repeat(fn, 3, 0)); N /= np.maximum(np.linalg.norm(N, axis=1), 1e-6)[:, None]
    A = np.abs(N).argmax(1); UV = np.stack([np.where(A == 0, P[:, 1], P[:, 0]), np.where(A == 2, P[:, 1], P[:, 2])], 1) / 110; m.mesh(tex, P, N, UV, T); 
    if min(s) > 14: k = .62 * np.asarray(s); m.solid(o - k, o + k)

def stage():
    m = Map(ambient=(64, 66, 74), direct=(84, 88, 100), sun=(.1, 0, .99)); m.light = lamps([((260, 0, 1000), (170, 0, 0), (0, -170, 0), (30., 34., 40.))], (.075, .078, .092), .3)
    X0, X1, Y, H = -1300., 1300., 760., 1050.; f = 'textures/rmd/floor'; w = 'textures/rmd/wall'
    m.quad(f, (X0, -Y, 0), (X1 - X0, 0, 0), (0, 2 * Y, 0), step=48, scale=256)
    m.quad(w, (X1, Y, 0), (0, -2 * Y, 0), (0, 0, H), step=64, scale=384); m.quad(w, (X0, -Y, 0), (0, 2 * Y, 0), (0, 0, H), step=64, scale=384)
    m.quad(w, (X0, -Y, 0), (0, 0, H), (X1 - X0, 0, 0), step=64, scale=384); m.quad(w, (X1, Y, 0), (0, 0, H), (X0 - X1, 0, 0), step=64, scale=384)
    # ceiling with a broken hole: a ring of teeth from the hole to a square, then plain pieces
    h = np.array((260., 0.)); a = np.linspace(0, 2 * np.pi, 97); g = np.random.default_rng(3); rr = 175 + 26 * np.sin(3 * a + 1) + 14 * np.sin(7 * a) + np.r_[g.uniform(-13, 13, 96), 0]; rr[-1] = rr[0]; S = 420.
    sq = S / np.maximum(np.abs(np.cos(a)), np.abs(np.sin(a)))
    for i in range(96):
        p = [np.array((*(h + q * np.array((np.cos(t), np.sin(t)))), H)) for q, t in ((rr[i], a[i]), (rr[i + 1], a[i + 1]), (sq[i + 1], a[i + 1]), (sq[i], a[i]))]
        P = np.array(p); m.mesh(w, P, [(0, 0, -1)] * 4, P[:, :2] / 384, [(0, 1, 2), (0, 2, 3)] if np.cross(P[1] - P[0], P[2] - P[0])[2] < 0 else [(2, 1, 0), (3, 2, 0)])
        up = np.array((0, 0, 60.)); q = np.array([P[0], P[1], P[1] + up, P[0] + up]); n = np.array((*(h - (P[0, :2] + P[1, :2]) / 2), 0)); n /= np.linalg.norm(n); t = [(0, 1, 2), (0, 2, 3)]
        if np.cross(q[1] - q[0], q[2] - q[0]) @ n < 0: t = [x[::-1] for x in t]
        m.mesh(w, q, [n] * 4, np.array(((0, 0), (.1, 0), (.1, .15), (0, .15))), t)
    for lo, hi in (((X0, -Y), (h[0] - S, Y)), ((h[0] + S, -Y), (X1, Y)), ((h[0] - S, S), (h[0] + S, Y)), ((h[0] - S, -Y), (h[0] + S, -S))): m.box(w, (*lo, H), (*hi, H + 60), faces='z', solid=False, step=96, scale=384)
    m.box(w, (X0, -Y, H + 60), (h[0] - S, Y, H + 61), faces='Z', solid=False, step=512)
    m.quad('textures/rmd/skyhole', (h[0] - 700, 700, H + 520), (1400, 0, 0), (0, -1400, 0), step=4000, uv='fit')
    # columns: base, shaft with a slight swell, capital
    prof = [(78, 0), (78, 16), (72, 18), (76, 24), (76, 30), (66, 36), (60, 44)] + [(58 - 6 * t + 3 * np.sin(np.pi * t), 44 + t * (H - 170)) for t in np.linspace(0, 1, 26)] + [(56, H - 122), (60, H - 116), (60, H - 104), (54, H - 98), (66, H - 60), (84, H - 34), (84, H)]
    for x in np.linspace(-1040, 1040, 6):
        for y in (-470, 470): m.lathe('textures/rmd/column', (x, y, 0), prof, seg=40); m.solid((x - 58, y - 58, 0), (x + 58, y + 58, H))
        for y in (-Y, Y): m.box(w, (x - 60, y - 34, 0), (x + 60, y + 34, H), faces='xXy' if y > 0 else 'xXY', step=64, scale=384)
    for y in (-560, 560): m.box(w, (X0, y - 14 if y > 0 else y - 14, H - 34), (X1, y + 14, H), faces='yYz', step=96, scale=384, solid=False)
    # dais at the far end with four steps
    for i in range(5): m.box(f if i == 4 else 'textures/rmd/column', (820 + i * 26, -330 + i * 26, 0 if i == 0 else i * 11), (X1, 330 - i * 26, (i + 1) * 11), faces='xyYZ', step=48, scale=256)
    for y in (-118, 92): m.box('textures/rmd/bronze', (1262, y, 55), (1300, y + 26, 420), faces='xyYZ', step=32)
    m.box('textures/rmd/bronze', (1254, -130, 420), (1300, 130, 452), faces='xyYzZ', step=32); m.box('textures/rmd/dark', (1292, -92, 55), (1299, 92, 420), faces='x', step=48, solid=False)
    m.lathe('textures/rmd/bronze', (1240, 0, 55), [(30, 0), (30, 5), (12, 10), (10, 52), (17, 58), (34, 62), (34, 66), (0.1, 66)], seg=32); m.solid((1214, -26, 55), (1266, 26, 121))
    # rubble under the hole and along the walls
    g = np.random.default_rng(11)
    for i in range(26):
        q, d = g.uniform(0, 6.28), 120 + 210 * g.random() ** .7; s = np.array((g.uniform(12, 44), g.uniform(12, 38), g.uniform(9, 27))) * (1.25 if i < 5 else .8); x, y = h[0] + d * np.cos(q), h[1] + d * np.sin(q) * 1.25; x = x if x > 150 or abs(y) > 170 else 420 - x; rock(m, np.array((x, y, s[2] * .45)), s, 100 + i)
    for i in range(90): q, d = g.uniform(0, 6.28), 60 + 330 * g.random(); s = g.uniform(1.6, 6.5, 3); rock(m, np.array((h[0] + d * np.cos(q), h[1] + d * np.sin(q), s[2] * .5)), s, 300 + i)
    for i in range(18): x, y = g.uniform(X0 + 60, X1 - 60), g.choice((-1, 1)) * g.uniform(560, 690); s = np.array((g.uniform(10, 38), g.uniform(10, 34), g.uniform(8, 24))); rock(m, np.array((x, y, s[2] * .4)), s, 500 + i)
    # fire bowls
    for x, y in ((-200, 330), (-200, -330), (700, 330), (700, -330)):
        m.lathe('textures/rmd/bronze', (x, y, 0), [(20, 0), (20, 4), (6, 8), (5, 44), (8, 50), (24, 62), (27, 70), (24, 70), (18, 63), (18, 62)], seg=28); m.lathe('textures/rmd/coals', (x, y, 0), [(19, 64), (12, 67), (.1, 69)], seg=20, scale=60)
        m.quad('textures/rmd/flame', (x, y - 15, 62), (0, 30, 0), (0, 0, 58), step=99, uv='fit'); m.solid((x - 14, y - 14, 0), (x + 14, y + 14, 70))
    m.solid((X0 - 60, -Y - 60, -40), (X1 + 60, Y + 60, 0)); m.solid((X0 - 60, -Y - 60, H + 600), (X1 + 60, Y + 60, H + 640))
    for lo, hi in (((X0 - 60, -Y - 60, 0), (X0, Y + 60, H + 600)), ((X1, -Y - 60, 0), (X1 + 60, Y + 60, H + 600)), ((X0, Y, 0), (X1, Y + 60, H + 600)), ((X0, -Y - 60, 0), (X1, -Y, H + 600))): m.solid(lo, hi)
    m.ent(classname='worldspawn', message='RendMD stage', gridsize='64 64 128')
    for c in ('info_player_start', 'info_player_deathmatch'): m.ent(classname=c, origin='60 0 26', angle='180')
    m.write(f'{OUT}/maps/rmd_stage.bsp')
if __name__ == '__main__': studio_pictures(); stage_pictures(); flames(); shaders(); studio(); stage()
