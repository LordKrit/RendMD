"""Small writer for Jedi Academy maps (RBSP version 1), for the RendMD film sets. No Radiant, no q3map2.
Meshes are triangle soup with light in their vertices, brushes are boxes or convex wedges for the player to stand on."""
import struct, numpy as np
SOLID, CLIP = 1, 0x10

class Map:
    def __init__(s, ambient=(40, 40, 44), direct=(90, 90, 90), sun=(0.3, 0.2, 0.93)):
        s.ents, s.sh, s.shi, s.surf, s.brush, s.planes = [], [], {}, [], [], []
        s.V, s.I = [], []; s.ambient, s.direct, s.sun = ambient, direct, np.array(sun) / np.linalg.norm(sun)
        s.light = None                       # f(positions, normals) -> colours 0..255
    def shader(s, name, flags=0, contents=SOLID):
        k = (name, flags, contents)
        if k not in s.shi: s.shi[k] = len(s.sh); s.sh.append(struct.pack('<64sii', name.encode(), flags, contents))
        return s.shi[k]
    def mesh(s, tex, P, N, UV, T, col=None, flags=0):
        """P n*3, N n*3, UV n*2, T m*3 (counter clockwise seen from outside; the file wants it the other way round)"""
        P, N, UV, T = (np.asarray(a, float if i < 3 else int) for i, a in enumerate((P, N, UV, T)))
        if col is None: col = s.light(P, N) if s.light else np.full((len(P), 3), 128.)
        T = T[:, ::-1]
        for a in range(0, len(T), 1500):     # a surface stays small enough for every renderer
            t = T[a:a + 1500]; 
            while len(t):
                m = len(t)
                while len(np.unique(t[:m])) > 980: m = m * 4 // 5
                q = t[:m]; t = t[m:]
                u, inv = np.unique(q, return_inverse=True); inv = inv.reshape(-1)
                s.surf.append((s.shader(tex, flags), len(s.V), len(u), len(s.I), len(inv)))
                for i in u:
                    c = bytes(np.clip(col[i], 0, 255).astype(np.uint8)) + b'\xff'
                    s.V.append(struct.pack('<3f2f8f3f', *P[i], *UV[i], *([0.0] * 8), *N[i]) + c + b'\0\0\0\xff' * 3)
                s.I += inv.tolist()
    def quad(s, tex, o, a, b, step=64., scale=256., flags=0, uv=None, bump=None):
        """o + u*a + v*b, normal a x b, cut into pieces so that light in the vertices has something to stand on"""
        o, a, b = (np.asarray(x, float) for x in (o, a, b)); la, lb = np.linalg.norm(a), np.linalg.norm(b)
        n = np.cross(a, b); n /= np.linalg.norm(n); ku, kv = max(1, int(np.ceil(la / step))), max(1, int(np.ceil(lb / step)))
        U, W = np.meshgrid(np.linspace(0, 1, ku + 1), np.linspace(0, 1, kv + 1)); U, W = U.ravel(), W.ravel()
        P = o + U[:, None] * a + W[:, None] * b
        if uv == 'fit': UV = np.stack([U, 1 - W], 1)
        else:
            ax = np.argsort(-np.abs(n))[0]; q = [i for i in range(3) if i != ax]; UV = np.stack([P[:, q[0]], -P[:, q[1]]], 1) / scale
        i = np.arange(ku * (kv)).reshape(kv, ku); i = (np.arange(kv)[:, None] * (ku + 1) + np.arange(ku)).ravel()
        T = np.concatenate([np.stack([i, i + 1, i + ku + 2], 1), np.stack([i, i + ku + 2, i + ku + 1], 1)])
        s.mesh(tex, P, np.repeat(n[None], len(P), 0), UV, T, flags=flags)
    def box(s, tex, lo, hi, faces='xXyYzZ', solid=True, **k):
        (x, y, z), (X, Y, Z) = lo, hi; d = dict(x=((x, Y, z), (0, y - Y, 0), (0, 0, Z - z)), X=((X, y, z), (0, Y - y, 0), (0, 0, Z - z)), y=((x, y, z), (X - x, 0, 0), (0, 0, Z - z)),
                 Y=((X, Y, z), (x - X, 0, 0), (0, 0, Z - z)), z=((x, Y, z), (X - x, 0, 0), (0, y - Y, 0)), Z=((x, y, Z), (X - x, 0, 0), (0, Y - y, 0)))
        for f in faces: s.quad(tex, *d[f], **k)
        if solid: s.solid(lo, hi)
    def lathe(s, tex, o, prof, seg=32, scale=256., cap=False, **k):
        """turned around z at o; prof = [(radius, z)...] from bottom to top"""
        pr = np.asarray(prof, float); P, N, UV, T = [], [], [], []
        d = np.diff(pr, axis=0); nr = np.stack([d[:, 1], -d[:, 0]], 1); nr /= np.maximum(np.linalg.norm(nr, axis=1), 1e-6)[:, None]
        run = 0.
        for j in range(len(d)):               # every step of the profile has its own edge, unless it is smooth
            a0 = len(P); L = np.hypot(*d[j]); 
            n0 = nr[j] if j == 0 or nr[j] @ nr[j - 1] < .8 else nr[j] + nr[j - 1]; n1 = nr[j] if j == len(d) - 1 or nr[j] @ nr[j + 1] < .8 else nr[j] + nr[j + 1]
            for r, n, v in ((pr[j], n0 / np.linalg.norm(n0), run), (pr[j + 1], n1 / np.linalg.norm(n1), run + L)):
                for i in range(seg + 1):
                    w = 2 * np.pi * i / seg; c, q = np.cos(w), np.sin(w)
                    P.append((o[0] + r[0] * c, o[1] + r[0] * q, o[2] + r[1])); N.append((n[0] * c, n[0] * q, n[1])); UV.append((w * max(pr[:, 0]) / scale, -v / scale))
            run += L
            for i in range(seg):
                p, q = a0 + i, a0 + i + seg + 1; T += [(p, p + 1, q + 1), (p, q + 1, q)]
        s.mesh(tex, P, N, UV, T, **k)
    def solid(s, lo, hi, tex='textures/system/clip', contents=SOLID):
        s.convex([((-1, 0, 0), -lo[0]), ((1, 0, 0), hi[0]), ((0, -1, 0), -lo[1]), ((0, 1, 0), hi[1]), ((0, 0, -1), -lo[2]), ((0, 0, 1), hi[2])], contents)
    def convex(s, pl, contents=SOLID):
        """first six planes are the box around it, as the engine expects"""
        first = len(s.planes); s.planes += [(n, float(d)) for n, d in pl]; s.brush.append((first, len(pl), contents))
    def ent(s, **k): s.ents.append(k)
    def write(s, path):
        V = b''.join(s.V); P = np.frombuffer(V, np.uint8).reshape(-1, 80)[:, :12].copy().view(np.float32); lo, hi = P.min(0) - 8, P.max(0) + 8
        lo, hi = np.floor(lo), np.ceil(hi); clip = s.shader('textures/system/clip', 0, SOLID)
        ents = ''.join('{\n' + ''.join('"%s" "%s"\n' % (a, b) for a, b in e.items()) + '}\n' for e in s.ents).encode() + b'\0'
        bs, br, planes = [], [], b''.join(struct.pack('<4f', *n, d) for n, d in s.planes)
        for f, n, c in s.brush:
            br.append(struct.pack('<iii', len(bs), n, clip)); bs += [struct.pack('<iii', f + i, clip, -1) for i in range(n)]
        root = len(s.planes); planes += struct.pack('<4f', 1, 0, 0, lo[0] - 4096)
        ilo, ihi = [int(v) for v in lo], [int(v) for v in hi]
        node = struct.pack('<iii3i3i', root, -2, -1, *ilo, *ihi)
        leaf = struct.pack('<ii3i3i4i', -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) + struct.pack('<ii3i3i4i', 0, 0, *ilo, *ihi, 0, len(s.surf), 0, len(br))
        model = struct.pack('<3f3f4i', *lo, *hi, 0, len(s.surf), 0, len(br))
        surf = b''.join(struct.pack('<7i', sh, -1, 3, fv, nv, fi, ni) + b'\0\xff\xff\xff' * 2 + struct.pack('<4i', -3, -3, -3, -3) + b'\0' * 32 + struct.pack('<2i3f9f2i', 0, 0, *([0.] * 12), 0, 0) for sh, fv, nv, fi, ni in s.surf)
        g = np.array([64, 64, 128.]); go = np.ceil(lo / g) * g; gn = (np.floor(hi / g) - np.ceil(lo / g) + 1).astype(int)
        la = int(np.arctan2(s.sun[1], s.sun[0]) / (2 * np.pi) * 255) & 255, int(np.arccos(s.sun[2]) / (2 * np.pi) * 255) & 255
        grid = bytes(s.ambient) + b'\0' * 9 + bytes(s.direct) + b'\0' * 9 + b'\0\xff\xff\xff' + bytes((la[1], la[0]))
        L = [ents, b''.join(s.sh), planes, node, leaf, struct.pack('<%di' % len(s.surf), *range(len(s.surf))), struct.pack('<%di' % len(br), *range(len(br))), model, b''.join(br), b''.join(bs), V,
             np.array(s.I, np.int32).tobytes(), b'', surf, b'', grid, b'', b'\0\0' * int(np.prod(gn))]
        o, h, out = 8 + 18 * 8, b'RBSP' + struct.pack('<i', 1), b''
        for x in L: h += struct.pack('<ii', o + len(out), len(x)); out += x + b'\0' * (-len(x) % 4)
        open(path, 'wb').write(h + out); print(path, len(h + out), 'surfaces', len(s.surf), 'vertices', len(s.V), 'brushes', len(br), 'grid', gn)
