"""maps_pruefen.py - prueft exportierte Modelle (GLB) auf typische Fehler.

Aufruf:  python maps_pruefen.py ordner [bilder_ordner]
Sucht alle .glb im Ordner. Mit bilder_ordner entsteht je Verdacht ein Bild:
links die Farbe, rechts die Normal Map, darueber das UV-Netz des Modells.
Braucht: pip install numpy scipy pillow   und pbr_formeln.py im selben Ordner
"""
import io
import json
import struct
import sys
from collections import Counter
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

from pbr_formeln import maps_passen, normal_richtung, passt_zum_uv

TYP = {5120: "<i1", 5121: "<u1", 5122: "<i2", 5123: "<u2", 5125: "<u4", 5126: "<f4"}
ZAHL = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


class Glb:
    def __init__(self, pfad):
        roh = Path(pfad).read_bytes()
        n = struct.unpack("<I", roh[12:16])[0]
        self.j, self.b = json.loads(roh[20:20 + n]), roh[28 + n:]

    def werte(self, nr):
        a = self.j["accessors"][nr]
        v, t, z = self.j["bufferViews"][a["bufferView"]], np.dtype(TYP[a["componentType"]]), ZAHL[a["type"]]
        start, schritt = v.get("byteOffset", 0) + a.get("byteOffset", 0), v.get("byteStride") or z * t.itemsize
        x = np.ndarray((a["count"], z), t, self.b, start, (schritt, t.itemsize))
        return x / np.iinfo(t).max if a.get("normalized") else x

    def bild(self, ref):
        if ref is None:
            return None
        b = self.j["images"][self.j["textures"][ref["index"]]["source"]]
        if "bufferView" not in b:
            return None
        v = self.j["bufferViews"][b["bufferView"]]
        o = v.get("byteOffset", 0)
        return Image.open(io.BytesIO(self.b[o:o + v["byteLength"]])).convert("RGB")


def uv_raender(uv, dreiecke):
    k, zahl = np.round(uv * 4096).astype(int), Counter()
    for t in dreiecke:
        for a, b in ((0, 1), (1, 2), (2, 0)):
            zahl[tuple(sorted((tuple(k[t[a]]), tuple(k[t[b]]))))] += 1
    return [np.array(e) / 4096 for e, n in zahl.items() if n == 1]


def uv_netz(raender, s=512):
    b = Image.new("L", (s, s))
    d = ImageDraw.Draw(b)
    for e in raender:
        e = (e - np.floor(e.mean(0))) * s
        d.line([tuple(e[0]), tuple(e[1])], fill=255)
    return np.asarray(b) / 255


def uv_bild(farbe, normal, raender, ziel, s=900):
    aus = Image.new("RGB", (2 * s + 20, s), "white")
    for i, (b, ton) in enumerate(((farbe, "red"), (normal, "black"))):
        b = b.resize((s, s))
        d = ImageDraw.Draw(b)
        for e in raender:
            e = (e - np.floor(e.mean(0))) * s
            d.line([tuple(e[0]), tuple(e[1])], fill=ton)
        aus.paste(b, (i * (s + 20), 0))
    aus.save(ziel, quality=90)


def pruefen(pfad, bilder=None):
    g, name, meld = Glb(pfad), Path(pfad).stem, []
    teile = [p for m in g.j["meshes"] for p in m["primitives"]]
    punkte = [g.werte(p["attributes"]["POSITION"]) for p in teile]
    for i in range(len(teile)):
        for k in range(i):
            a, b = ({tuple(x) for x in np.round(punkte[t], 3).tolist()} for t in (i, k))
            if len(a & b) > 0.98 * max(len(a), len(b)):
                meld.append(f"WARNUNG: Teil {k} und {i} liegen genau uebereinander (doppelt, flimmert)")
    kanaele = sorted({a for p in teile for a in p["attributes"] if a.startswith("TEXCOORD")})
    for nr, m in enumerate(g.j.get("materials", [])):
        p, n = m.get("pbrMetallicRoughness", {}), m.get("name", nr)
        farbe, orm = g.bild(p.get("baseColorTexture")), g.bild(p.get("metallicRoughnessTexture"))
        normal = g.bild(m.get("normalTexture"))
        if farbe is None or normal is None:
            meld.append(f"HINWEIS: {n}: {'Farbe' if farbe is None else 'Normal Map'} fehlt")
            continue
        klein = lambda b: np.asarray(b.resize((1024, 1024), Image.BOX), float) / 255
        k, nk = klein(farbe), klein(normal) * 2 - 1
        maps = [k] + ([np.repeat(klein(orm)[..., i:i + 1], 3, 2) for i in (0, 1)] if orm else [])
        q = max(maps_passen(b, nk) for b in maps)          # Farbe, AO, Roughness gegen Normal
        t = [x for x in teile if x.get("material") == nr]
        kanten = [e for x in t for e in uv_raender(g.werte(x["attributes"]["TEXCOORD_0"]), g.werte(x["indices"]).reshape(-1, 3))]
        verdacht, u = False, 0
        if q <= 0.23:                                       # erst dann das UV-Netz fragen
            netz = uv_netz(kanten)
            graue = [np.asarray(farbe.convert("L").resize((512, 512), Image.BOX))]
            graue += [np.asarray(c.resize((512, 512), Image.BOX)) for c in orm.split()] if orm else []
            u = max(passt_zum_uv(b, netz) for b in graue)
            verdacht = u <= 3.6
        if verdacht and m.get("alphaMode", "OPAQUE") != "OPAQUE":
            meld.append(f"HINWEIS: {n}: Haare oder Blaetter, hier nicht pruefbar")
            verdacht = False
        else:
            stufe = "VERDACHT, UV-Bild ansehen" if verdacht else "OK"
            meld.append(f"{stufe}: {n}: F40 = {q:+.2f}" + (f", F42 = {u:.1f}" if u else ""))
        if orm is not None and np.asarray(orm)[..., 1].std() < 0.5:
            meld.append(f"HINWEIS: {n}: Roughness ist ueberall {np.asarray(orm)[..., 1].mean() / 255:.2f} (Platzhalter?)")
        if normal_richtung(np.asarray(normal, float) / 127.5 - 1) > 0.1:
            meld.append(f"WARNUNG: {n}: Normal Map ist DirectX, GLB braucht OpenGL")
        if farbe.size != normal.size:
            meld.append(f"HINWEIS: {n}: Farbe {farbe.size[0]}, Normal {normal.size[0]} Pixel")
        if orm is not None:
            o = np.asarray(orm.resize(farbe.size, Image.NEAREST))
            weiss = np.asarray(farbe).min(-1) >= 250
            weiss &= o[..., 1] > 150  # matt, also kein blankes Metall
            if weiss.mean() > 0.02 and (o[..., 2][weiss] > 229).mean() > 0.1:
                meld.append(f"HINWEIS: {n}: reinweisse Stellen mit Metallic 1 (Schnee auf Metall?)")
        if bilder and verdacht:
            Path(bilder).mkdir(parents=True, exist_ok=True)
            uv_bild(farbe, normal, kanten, Path(bilder) / f"{name}_{n}_UV.jpg")
    print(f"\n{name}  (UV-Kanaele: {', '.join(kanaele)})")
    for z in meld:
        print("  " + z)


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    for datei in sorted(Path(sys.argv[1]).rglob("*.glb")):
        pruefen(datei, sys.argv[2] if len(sys.argv) > 2 else None)
