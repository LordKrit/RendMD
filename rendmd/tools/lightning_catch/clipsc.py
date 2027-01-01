# Puts the clips of the lightning catch behind the last frame of the clips pack (zzz_zz_dooku_clips.pk3): all three skeletons, and their names into animation.cfg.
#   clipsc.py <pack.pk3> <out.pk3>
# Every frame that is in the pack keeps its number. ext_data/md_catch.txt says where ours begin. Only standard Python.
import zipfile, struct, array, zlib, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); DAT = 'ext_data/md_catch.txt'; CFG = 'models/players/_humanoid/animation.cfg'; BIG = 294106
#        name in the game              first, frames, loops, a second
CLIPS = (('BOTH_FORCEABSORBSTART',       0, 14, -1, 30),     # palms up, it hits him
         ('BOTH_FORCEABSORBIDLE',       14, 60,  0, 30),     # holds it off
         ('BOTH_FORCEBARRIER',          74, 16, -1, 30),     # pulls it together
         ('BOTH_FORCEBARRIERIDLE',      90, 48,  0, 30),     # one ball before his chest
         ('BOTH_FORCEBARRIERRELEASE',  138, 40, -1, 30),     # throws it back (at frame 6)
         ('BOTH_FORCEREPULSE',         184, 26, -1, 20))     # Yoda's own Force Repulse (opens at frame 5)
class Bad(Exception): pass
def data():
    d = zlib.decompress(open(os.path.join(HERE, 'install', 'frames_catch.bin'), 'rb').read()); nb, n, k = struct.unpack_from('<3i', d); o = 12
    names = [d[o + 64 * i:o + 64 * i + 64].split(b'\0')[0].decode('latin1').lower() for i in range(nb)]; o += 64 * nb
    pool = d[o:o + 14 * k]; o += 14 * k; a = array.array('I'); a.frombytes(d[o:])
    if len(a) != n * nb or max(a) >= k: raise Bad('frames_catch.bin is damaged')
    if n != max(c[1] + c[2] for c in CLIPS): raise Bad('frames_catch.bin has another length')
    return names, n, pool, a, None
def u24(a):
    b = a.tobytes(); t = bytearray(len(a) * 3)
    for k in range(3): t[k::3] = b[k::4]
    return bytes(t)
def head(d):
    if d[:4] != b'2LGA': raise Bad('no skeleton file')
    n, of, nb, op, os_, oe = struct.unpack_from('<6i', d, 76); names = []
    for i in range(nb):
        o = 100 + struct.unpack_from('<i', d, 100 + 4 * i)[0]; names.append(d[o:o + 64].split(b'\0')[0].decode('latin1').lower())
    if not (of + n * nb * 3 <= op <= oe == len(d)): raise Bad('a skeleton file is laid out in a way this program does not know')
    return n, of, nb, op, oe, names
def extend(d, D, keep):
    """keep: frames of the pack that stay (an earlier version of these clips behind them is taken off)"""
    names, cnt, pool, a, t = D; n, of, nb, op, oe, have = head(d); snb = len(names)
    miss = [x for x in names if x not in have]
    if miss: raise Bad('bones are missing: ' + ', '.join(miss[:4]))
    body = d[of:of + keep * nb * 3]
    if keep < n:                                                                   # poses of the earlier version go as well
        ix = array.array('I', bytes(4 * keep * nb)); b = bytearray(ix.tobytes())
        for k in range(3): b[k::4] = body[k::3]
        ix = array.array('I'); ix.frombytes(bytes(b)); old = max(ix) + 1; oe = op + 14 * old
    old = (oe - op) // 14; last = [int.from_bytes(body[(keep - 1) * nb * 3 + 3 * b:(keep - 1) * nb * 3 + 3 * b + 3], 'little') for b in range(nb)]
    if old + len(pool) // 14 >= 1 << 24: raise Bad('no room for more poses')
    ix = array.array('I', bytes(4 * cnt * nb))
    for b, name in enumerate(have):
        if name == 'robe_cuff' and name not in names: name = 'rradiusx'
        if name in names: s = names.index(name); ix[b::nb] = array.array('I', [x + old for x in a[s::snb]])
        else: ix[b::nb] = array.array('I', [last[b]]) * cnt
    h = bytearray(d[:of]); h += body; h += u24(ix); h += bytes(-len(h) % 4); no = len(h)
    struct.pack_into('<i', h, 76, keep + cnt); struct.pack_into('<i', h, 88, no); struct.pack_into('<i', h, 96, no + oe - op + len(pool))
    return b''.join((h, d[op:oe], pool)), keep + cnt
def scan(p):
    """(full skeletons {name: frames}, first of our frames if they are in it already or None)"""
    r = {}; was = None
    with zipfile.ZipFile(p) as z:
        for i in z.infolist():
            n = i.filename.replace('\\', '/').lower()
            if n == DAT: was = int(z.read(i).split()[0])
            if n.startswith('models/players/_humanoid/') and n.endswith('.gla'):
                with z.open(i) as f: h = f.read(100)
                k = struct.unpack_from('<i', h, 76)[0]
                if h[:4] == b'2LGA' and k >= BIG: r[i.filename] = k
    return r, was
def names(d, first):
    """animation.cfg with our six names, pointing at our frames"""
    nl = b'\r\n' if b'\r\n' in d else b'\n'; mine = {c[0].encode() for c in CLIPS}; L = [x for x in d.split(nl) if (x.split() or [b''])[0] not in mine and b'lightning catch' not in x]
    while L and not L[-1].strip(): L.pop()
    L.append(b'// lightning catch'); L += [('%s\t%d\t%d\t%d\t%d' % (n, first + f, k, lp, fps)).encode() for n, f, k, lp, fps in CLIPS]
    return nl.join(L) + nl
def pack(src, dst, D, say=print):
    G, was = scan(src); tmp = dst + '.part'
    if len(G) < 3: raise Bad('not all three skeletons are in the pack: ' + ', '.join(G))
    if len(set(G.values())) != 1: raise Bad('the skeletons do not have the same length')
    keep = was or next(iter(G.values())); cfg = 0
    try:
        with zipfile.ZipFile(src) as A, zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as Z:
            for i in A.infolist():
                n = i.filename
                if i.is_dir() or n.replace('\\', '/').lower() == DAT: continue
                if n in G:
                    d, k = extend(A.read(i), D, keep); x = zipfile.ZipInfo(n, i.date_time); x.compress_type = zipfile.ZIP_DEFLATED; Z.writestr(x, d, compresslevel=6)
                    say('      %s: %d -> %d frames' % (n.split('/')[-1], G[n], k)); del d
                elif n.replace('\\', '/').lower() == CFG: cfg += 1; x = zipfile.ZipInfo(n, i.date_time); x.compress_type = zipfile.ZIP_DEFLATED; Z.writestr(x, names(A.read(i), keep))
                else:
                    x = zipfile.ZipInfo(n, i.date_time); x.compress_type = i.compress_type; x.external_attr = i.external_attr; Z.writestr(x, A.read(i))
            if cfg != 1: raise Bad('animation.cfg is not in the pack')
            Z.writestr(DAT, '%d %d\n' % (keep, D[1]))
        with zipfile.ZipFile(tmp) as Z:
            b = Z.testzip()
            if b: raise Bad('the new pack is damaged: ' + b)
        os.replace(tmp, dst)
    finally:
        if os.path.exists(tmp): os.remove(tmp)
    return keep
if __name__ == '__main__': print(pack(sys.argv[1], sys.argv[2], data()))
