"""pbr_formeln.py - alle Formeln aus dem PBR-Leitfaden als fertige Funktionen.

Selbsttest:  python pbr_formeln.py
Braucht:     pip install numpy scipy
Bilder sind float-Arrays von 0 bis 1. Zeile 0 ist oben, y zeigt nach unten.
"Farbe" heisst sRGB, "lin" heisst linear, Masken sind 0 oder 1.
"""
import numpy as np
from scipy.ndimage import distance_transform_edt, gaussian_filter


# --- F1 bis F3: Farbraum und Helligkeit -------------------------------------
def srgb_zu_linear(c):                                                   # F1
    c = np.asarray(c, float)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def linear_zu_srgb(x):                                                   # F2
    x = np.clip(x, 0, None)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - 0.055)


def luminanz(lin):                                                       # F3
    return lin @ np.array([0.2126, 0.7152, 0.0722])


# --- F4 bis F7: Base Color --------------------------------------------------
def farbe_einheitlich(farbe, maske):                                     # F4
    """Lack, Kunststoff, Metallteile: ein Farbwert je Maske und Druckfarbe."""
    aus = farbe.copy()
    aus[maske] = np.median(farbe[maske], axis=0)
    return aus


def licht_entfernen(farbe, maske, radius, staerke=0.8):                  # F5
    """Stoff, Leder, Stein: grosses Hell-Dunkel weg, feine Struktur bleibt."""
    lin, m = srgb_zu_linear(farbe), maske.astype(float)
    hell = luminanz(lin)
    tief = gaussian_filter(hell * m, radius) / (gaussian_filter(m, radius) + 1e-6)
    ziel = np.median(hell[maske])
    faktor = np.clip((ziel / (tief + 1e-4)) ** staerke, 0.4, 2.5)
    neu = linear_zu_srgb(lin * faktor[..., None])
    return np.where(maske[..., None], np.clip(neu, 0, 1), farbe)


def grenzen_nichtmetall(farbe, unten=30):                                # F6
    """30 bis 240 sRGB am hellsten Kanal, Farbton bleibt erhalten.
    Schwarze Ruestung, schwarzer Stoff und schwarzes Leder: unten=20."""
    v = farbe.max(-1, keepdims=True)
    return farbe * np.clip(v, unten / 255, 240 / 255) / np.maximum(v, 1e-4)


def farbe_metall(farbe, maske, katalog_rgb, muster=0.05):                # F7
    """Katalogfarbe mal kleine Schwankung aus der Vorlage."""
    h = luminanz(farbe)
    d = h - gaussian_filter(h, 6)
    d = np.clip(d / (2 * d[maske].std() + 1e-6), -1, 1) * muster
    aus = farbe.copy()
    aus[maske] = np.clip(np.array(katalog_rgb) / 255 * (1 + d[maske][:, None]), 0, 1)
    return aus


# --- F8 bis F11: Metallic und Roughness -------------------------------------
def material_index(masken):                                              # F8
    """Jedes Pixel genau ein Material, Luecken aus dem naechsten Nachbarn."""
    masken = np.asarray(masken, float)
    belegt = masken.max(0) > 0.5
    y, x = distance_transform_edt(~belegt, return_distances=False,
                                  return_indices=True)
    return masken.argmax(0)[y, x]


def roughness(farbe, start, streuung=0.05):                              # F9
    h = farbe.mean(-1)
    d = h - gaussian_filter(h, 6)
    d = np.clip(d / (2 * d.std() + 1e-6), -1, 1)
    return np.clip(start - d * min(streuung, 0.1), 0.04, 1)


def glanz_zu_roughness(glossiness):                                      # F10
    return 1 - glossiness


def exponent_zu_roughness(n):                                            # F11
    """Alter Glanzexponent (Blinn-Phong): alpha^2 = 2 / (n + 2)."""
    return (2 / (n + 2)) ** 0.25


# --- F12 bis F16: Normal Map und AO -----------------------------------------
def relief(maske, hoehe, fase):                                          # F12
    t = np.clip((distance_transform_edt(maske) - 0.5) / max(fase, 1), 0, 1)
    return hoehe * t * t * (3 - 2 * t)


def normal_aus_hoehe(h, staerke=1.0, directx=True):                      # F13
    dy, dx = np.gradient(h)
    vz = -1 if directx else 1
    n = np.stack([-dx * staerke, vz * dy * staerke, np.ones_like(h)], -1)
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def normal_mischen(a, b, staerke_b=1.0):                                 # F14
    xy = a[..., :2] / a[..., 2:] + staerke_b * b[..., :2] / b[..., 2:]
    n = np.concatenate([xy, np.ones_like(a[..., 2:])], -1)
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def normal_speichern(n):                                                 # F15
    return n / 2 + 0.5


def ao_aus_hoehe(h, radius=5, k=0.15):                                   # F16
    return np.clip(1 - np.maximum(gaussian_filter(h, radius) - h, 0) * k, 0.3, 1)


# --- F17 bis F19: Spiegelung ------------------------------------------------
def f0_aus_brechzahl(n):                                                 # F17
    return ((n - 1) / (n + 1)) ** 2


def spiegelfarbe(lin, metallic, specular=1.0):                           # F18
    """Farbe der Spiegelung und Streufarbe, wie der Shader sie bildet."""
    m = np.asarray(metallic)[..., None]
    return 0.04 * specular * (1 - m) + lin * m, lin * (1 - m)


def roughness_rend2(r):                                                  # F19
    """Nur Jedi Academy rend2 OHNE Umgebungsreflexion (r_cubeMapping 0)."""
    return np.asarray(r) ** 2


# --- F20 bis F27: Schichten, Naesse, Glas, Leuchten -------------------------
def schicht(unten, oben, m):                                             # F20
    """Staub, Schnee, Oel, Russ. Farben linear, Daten-Maps direkt."""
    m = m[..., None] if np.ndim(unten) == 3 else m
    return unten * (1 - m) + oben * m


def maske_von_oben(n_welt, hoehe=None, ab=0.6, breite=0.25):             # F21
    """Staub, Sand, Schnee. n_welt: Normal im Weltraum, z zeigt nach oben."""
    m = np.clip((n_welt[..., 2] - ab) / breite, 0, 1)
    if hoehe is not None:  # sammelt sich zuerst in Vertiefungen
        tief = gaussian_filter(hoehe, 5) - hoehe
        m = np.clip(m * (1 + tief / (np.abs(tief).max() + 1e-6)), 0, 1)
    return m


def maske_kanten(h, radius=3):                                           # F22
    """1 an hohen Kanten (Abrieb). Fuer Schmutz in Fugen: h mit -1 nehmen."""
    k = h - gaussian_filter(h, radius)
    return np.clip(k / (np.percentile(np.abs(k), 99) + 1e-6), 0, 1)


def naesse(lin, rough, n, w, pfuetze=0.0, metallic=0.0):                 # F23
    """Offener Shader nach Lagarde. w: 0 trocken bis 1 vollgesogen. pfuetze: 1 = Wasser steht
    darauf. Wie poroes etwas ist, ergibt sich aus der Roughness."""
    poroes = np.clip((rough - 0.5) / 0.4, 0, 1) * (1 - np.asarray(metallic))
    lin = lin * (1 - 0.8 * poroes * w)[..., None]
    p = np.broadcast_to(np.asarray(pfuetze, float), rough.shape)
    rough = rough * (1 - 0.4 * poroes * w)
    rough = rough * (1 - p) + 0.04 * p
    n = n * (1 - p[..., None]) + np.array([0, 0, 1.0]) * p[..., None]
    return lin, rough, n / np.linalg.norm(n, axis=-1, keepdims=True)


def hoehen_mischung(m, h_oben, h_unten, weich=0.1):                      # F24
    """Sand zwischen Steinen: das Hoehere gewinnt. Hoehen 0 bis 1."""
    a, b = h_oben + m, h_unten + 1 - m
    grenze = np.maximum(a, b) - weich
    a, b = np.maximum(a - grenze, 0), np.maximum(b - grenze, 0)
    return a / (a + b + 1e-6)


def leuchten(original, maske):                                           # F25
    return np.where(maske[..., None], original, 0)


def glas(licht, hintergrund_lin, deckkraft):                             # F26
    """licht: Spiegelung plus Streulicht. Spiegelung bleibt voll erhalten."""
    return licht + hintergrund_lin * (1 - deckkraft)


def hologramm(farbe, ton=(0.35, 0.75, 1.0), zeilen=64, tiefe=0.35):      # F27
    h, hell = farbe.shape[0], luminanz(srgb_zu_linear(farbe))
    y = np.arange(h)[:, None] / h
    linie = 1 - tiefe * (0.5 + 0.5 * np.sin(2 * np.pi * y * zeilen))
    return linear_zu_srgb((hell * linie)[..., None] * np.array(ton))


def platten(farbe_lin, rough, nummer, hell=0.06, rau=0.06, zufall=1):    # F31
    """nummer: ganze Zahl je Platte. Jede Platte bekommt eigene Werte."""
    z = np.random.default_rng(zufall).uniform(-1, 1, (int(nummer.max()) + 1, 2))
    a, b = z[nummer, 0], z[nummer, 1]
    return farbe_lin * (1 + hell * a)[..., None], np.clip(rough + rau * b, 0.04, 1)


def laufstreifen(saat, laenge):                                          # F32
    """Russ, Oel, Rost: zieht von jedem Punkt nach rechts und wird schwaecher.
    Andere Richtung: Bild vorher mit np.rot90 drehen und danach zurueck."""
    s, rest = np.array(saat, float), np.exp(-1 / laenge)
    for x in range(1, s.shape[1]):
        s[:, x] = np.maximum(s[:, x], s[:, x - 1] * rest)
    return s


def roughness_gegen_flimmern(rough, n, radius=1.5):                      # F33
    """Feine Beulen, die in der Ferne verschwinden, als Roughness erhalten."""
    st = n[..., :2] / np.maximum(n[..., 2:], 0.1)
    g = lambda b: gaussian_filter(b, (radius, radius, 0))
    streuung = np.clip((g(st ** 2) - g(st) ** 2).mean(-1), 0, 0.2)
    return np.clip((rough ** 4 + 2 * streuung) ** 0.25, 0.04, 1)


def gespiegelt(uv, dreiecke):                                            # F34
    """True je Dreieck, das die Textur spiegelverkehrt benutzt."""
    a, b, c = (np.asarray(uv)[np.asarray(dreiecke)[:, k]] for k in range(3))
    d, e = b - a, c - a
    return d[:, 0] * e[:, 1] - d[:, 1] * e[:, 0] < 0


def normal_detail(basis, detail):                                        # F35
    """Reoriented Normal Mapping: feine Details auf eine grobe Normal Map."""
    t = basis + np.array([0, 0, 1.0])
    u = detail * np.array([-1, -1, 1.0])
    r = t * (t * u).sum(-1, keepdims=True) / t[..., 2:] - u
    return r / np.linalg.norm(r, axis=-1, keepdims=True)


def spec_zu_metallic(diffuse_lin, spec_lin):                             # F36
    """Specular/Glossiness zu Metallic. Nur fuer echte PBR-Spec-Maps."""
    hell = lambda c: np.sqrt((c ** 2) @ np.array([0.299, 0.587, 0.114]))
    d, s, rest = hell(diffuse_lin), hell(spec_lin), 1 - spec_lin.max(-1)
    b = d * rest / 0.96 + s - 0.08
    m = (-b + np.sqrt(np.maximum(b * b - 0.16 * (0.04 - s), 0))) / 0.08
    m = np.where(s < 0.04, 0, np.clip(m, 0, 1))[..., None]
    aus_d = diffuse_lin * rest[..., None] / (0.96 * np.maximum(1 - m, 1e-6))
    aus_s = (spec_lin - 0.04 * (1 - m)) / np.maximum(m, 1e-6)
    return np.clip(aus_d * (1 - m ** 2) + aus_s * m ** 2, 0, 1), m[..., 0]


def spiegelstaerke(f0):                                                  # F37
    """Gleiche Spiegelung in verschiedenen Programmen."""
    return {"unreal_specular": f0 / 0.08, "filament_reflectance": (f0 / 0.16) ** 0.5,
            "katalog_specular": f0 / 0.04}


def kruemmung(n, staerke=1.0, directx=True):                             # F38
    """Curvature Map: 0.5 = flach, heller = Kante, dunkler = Fuge."""
    dx, dy = np.gradient(n[..., 0], axis=1), np.gradient(n[..., 1], axis=0)
    return np.clip(0.5 + staerke * (dx + (dy if directx else -dy)), 0, 1)


def roughness_schmutz(farbe, maske, start, staerke=0.2):                 # F39
    """Grosse Flecken und Schmutz. Nur auf die vom Licht befreite Farbe anwenden.
    staerke negativ, wenn das Helle rauer ist (Staub, Reif)."""
    h = farbe.mean(-1)
    d = h - np.median(h[maske])
    d = np.clip(d / (2 * d[maske].std() + 1e-6), -1, 1)
    return np.clip(start - d * np.clip(staerke, -0.25, 0.25), 0.04, 1)


def maps_passen(farbe, normal):                                          # F40
    """Liegen Kanten in Farbe und Normal Map an denselben Stellen? Ueber 0.23
    passt es. Darunter ist es nur ein Verdacht: Dunkler Stoff und Haare haben kaum
    Kanten in der Farbe. Dann F42 dazunehmen."""
    groesse = max(farbe.shape[:2]) / 512

    def kanten(b):
        b = gaussian_filter(b, 1.5 * groesse)
        gy, gx = np.gradient(b)
        k = gaussian_filter(np.hypot(gx, gy), 2 * groesse)
        return np.minimum(k, np.percentile(k, 97))
    a = kanten(farbe.mean(-1))
    b = kanten(normal[..., 0]) + kanten(normal[..., 1])
    if a.std() < 1e-6 or b.std() < 1e-6:
        return 0.0
    return float(np.corrcoef(a.ravel(), b.ravel())[0, 1])


def passt_zum_uv(grau, uv_netz):                                         # F42
    """Liegen die Kanten einer Map auf dem UV-Netz des Modells? Vergleicht die
    richtige Lage mit allen verschobenen Lagen. Ueber 3.6 = passt.
    uv_netz: gezeichnete Inselraender (0 oder 1), gleiche Groesse wie grau."""
    s = max(grau.shape) / 512
    gy, gx = np.gradient(gaussian_filter(np.asarray(grau, float), 1.5 * s))
    k = gaussian_filter(np.hypot(gx, gy), 2 * s)
    k, n = np.minimum(k, np.percentile(k, 97)), gaussian_filter(np.asarray(uv_netz, float), 2 * s)
    if k.std() < 1e-6 or n.std() < 1e-6:
        return 0.0
    k, n = (k - k.mean()) / k.std(), (n - n.mean()) / n.std()
    c = np.fft.ifft2(np.fft.fft2(k) * np.conj(np.fft.fft2(n))).real / k.size
    r, w = max(1, round(3 * s)), max(2, round(8 * s))
    mitte = np.roll(c, (r, r), (0, 1))[:2 * r + 1, :2 * r + 1].max()
    fern = np.roll(c, (w, w), (0, 1)).copy()
    fern[:2 * w + 1, :2 * w + 1] = np.nan
    return float((mitte - np.nanmean(fern)) / np.nanstd(fern))


def normal_richtung(normal):                                             # F41
    """Ueber 0.1 = DirectX, unter -0.1 = OpenGL, dazwischen nicht erkennbar.
    Grund: Nur mit der richtigen Richtung ergibt die Map eine echte Oberflaeche."""
    n = gaussian_filter(normal, (1, 1, 0))
    p, q = (n[..., i] / np.maximum(n[..., 2], 0.2) for i in (0, 1))
    a, b = np.gradient(p, axis=0), np.gradient(q, axis=1)
    g = np.percentile(np.abs(a), 99.5) + 1e-3
    a, b = np.clip(a, -g, g).ravel(), np.clip(b, -g, g).ravel()
    return float(np.corrcoef(a, b)[0, 1]) if a.std() * b.std() > 0 else 0.0


# --- F28 bis F30: Pruefen ---------------------------------------------------
def kachel_naht(bild):                                                   # F28
    """Etwa 1 = nahtlos, deutlich ueber 2 = sichtbare Naht."""
    b = bild if bild.ndim == 3 else bild[..., None]
    rand = max(np.abs(b[:, 0] - b[:, -1]).mean(), np.abs(b[0] - b[-1]).mean())
    innen = max(np.abs(np.diff(b, axis=1)).mean(), np.abs(np.diff(b, axis=0)).mean())
    return rand / (innen + 1e-6)


def lichtrest(farbe, maske):                                             # F29
    """0 = keine Lichtrichtung. Steigung der Helligkeit ueber das Teil."""
    y, x = np.nonzero(maske)
    h = luminanz(srgb_zu_linear(farbe))[maske]
    a = np.stack([x / x.max(), y / y.max(), np.ones(len(x))], 1)
    k = np.linalg.lstsq(a, h, rcond=None)[0]
    return float(np.hypot(k[0], k[1]) / h.mean())


def texel_pro_meter(pixel, meter):                                       # F30
    return pixel / meter


# fmt: off
# --- Selbsttest --------------------------------------------------------------
def selbsttest():
    z = np.random.default_rng(1)
    c = z.random((64, 64, 3))
    assert np.allclose(linear_zu_srgb(srgb_zu_linear(c)), c, atol=1e-6)      # F1 F2
    assert abs(srgb_zu_linear(0.5) - 0.2140) < 1e-3
    N = 256
    y, x = np.mgrid[:N, :N] / N
    maske = np.ones((N, N), bool)
    muster = 1 + 0.12 * gaussian_filter(z.standard_normal((N, N)), 1) * 3.5
    wahr = srgb_zu_linear(np.array([0.55, 0.4, 0.3])) * np.clip(muster, .6, 1.4)[..., None]
    gemalt = linear_zu_srgb(wahr * (1.35 - 0.8 * (x + y) / 2)[..., None])
    neu = licht_entfernen(gemalt, maske, 24, 1.0)                           # F5
    vor, nach = lichtrest(gemalt, maske), lichtrest(neu, maske)
    assert nach < vor * 0.25, (vor, nach)                                    # F29
    hoch = lambda b: (lambda l: l - gaussian_filter(l, 6))(luminanz(srgb_zu_linear(b)))
    r = np.corrcoef(hoch(neu)[30:-30, 30:-30].ravel(),
                    hoch(linear_zu_srgb(wahr))[30:-30, 30:-30].ravel())[0, 1]
    assert r > 0.95, r
    halb = x < 0.5                                                          # F4
    e = farbe_einheitlich(gemalt, halb)
    assert e[halb].std(0).max() < 1e-9 and np.array_equal(e[~halb], gemalt[~halb])
    g = grenzen_nichtmetall(np.array([[[0.02, 0.01, 0.0], [1, .5, .25], [.5, .2, .1]]]))
    assert np.allclose(g.max(-1) * 255, [30, 240, 127.5]) and np.allclose(g[0, 1, 1] / g[0, 1, 0], .5)
    m = farbe_metall(gemalt, halb, (198, 198, 200))                         # F7
    assert abs(np.median(m[halb]) * 255 - 198) < 3
    i = material_index([[[1, 1, 0, 0, 0]], [[0, 0, 0, 1, 1]]])              # F8
    assert i.tolist() in ([[0, 0, 0, 1, 1]], [[0, 0, 1, 1, 1]])
    ro = roughness(gemalt, 0.5, 0.3)                                        # F9
    assert abs(ro.mean() - .5) < .02 and ro.min() >= .399 and ro.max() <= .601
    assert np.isclose(exponent_zu_roughness(2), 0.8409, atol=1e-3)          # F11
    kreis = np.hypot(x - .5, y - .5) < .3
    h = relief(kreis, 6, 8)                                                 # F12
    dx_, gl = normal_aus_hoehe(h), normal_aus_hoehe(h, directx=False)       # F13
    u, o = int(.77 * N), int(.23 * N)
    assert dx_[u, N // 2, 1] > .1 > -.1 > dx_[o, N // 2, 1]                 # unten hell = DirectX
    assert np.allclose(gl[..., 1], -dx_[..., 1])
    flach = np.zeros((N, N, 3)); flach[..., 2] = 1
    assert np.allclose(normal_mischen(dx_, flach), dx_)                     # F14
    assert np.allclose(normal_speichern(flach)[0, 0] * 255, [127.5, 127.5, 255])
    assert np.allclose(normal_mischen(dx_, dx_), normal_aus_hoehe(h, 2.0), atol=1e-6)
    ao = ao_aus_hoehe(-h); assert ao.min() < .95 and ao[0, 0] == 1          # F16
    assert np.isclose(f0_aus_brechzahl(1.5), .04) and abs(f0_aus_brechzahl(1.33) - .02) < 1e-3
    s, d = spiegelfarbe(np.array([[.5, .4, .3]]), np.array([1.]))           # F18
    assert np.allclose(s, [[.5, .4, .3]]) and np.allclose(d, 0)
    s, d = spiegelfarbe(np.array([[.5, .4, .3]]), np.array([0.]), 0.5)
    assert np.allclose(s, .02) and np.allclose(d, [[.5, .4, .3]])
    assert np.allclose(schicht(c, c * 0, np.zeros((64, 64))), c)            # F20
    oben = maske_von_oben(np.array([[[0, 0, 1.], [1, 0, 0.]]])); assert oben.tolist() == [[1, 0]]
    ka = maske_kanten(h); assert ka[int(.5 * N), int(.76 * N)] > ka[N // 2, N // 2]
    ne = np.ones((N, N))
    l2, r2, n2 = naesse(wahr, ne * .9, dx_, ne)                              # F23
    assert np.allclose(l2, wahr * .2) and np.allclose(r2, .54) and np.allclose(n2, dx_)
    l3, r3, n3 = naesse(wahr, ne * .05, dx_, ne, pfuetze=1)
    assert np.allclose(l3, wahr) and np.allclose(r3, .04) and np.allclose(n3, flach)
    assert np.allclose(naesse(wahr, ne * .9, dx_, ne, metallic=1)[0], wahr)
    hm = hoehen_mischung(np.array([0., .5, 1.]), np.array([.5] * 3), np.array([.5] * 3))
    assert np.allclose(hm, [0, .5, 1], atol=1e-4)                            # F24
    assert leuchten(gemalt, halb)[~halb].max() == 0                          # F25
    assert np.isclose(glas(0.3, 0.5, 0.2), 0.7)                              # F26
    ho = hologramm(gemalt); assert ho.shape == gemalt.shape and ho.max() <= 1.001
    t = np.sin(2 * np.pi * np.arange(N) / N)                                 # F28
    assert kachel_naht(np.add.outer(t, t)) < 1.7 < 5 < kachel_naht(x + y)
    nr = (x * 4).astype(int) + 4 * (y * 4).astype(int)                       # F31
    pl, pr = platten(np.full((N, N, 3), .5), np.full((N, N), .6), nr)
    assert len(np.unique(pl[..., 0])) == 16 and abs(pl - .5).max() <= .0301
    assert pl[nr == 5].std() < 1e-12 and abs(pr - .6).max() <= .0601
    sa = np.zeros((5, 100)); sa[2, 10] = 1                                   # F32
    st = laufstreifen(sa, 20)
    assert st[2, 9] == 0 and np.isclose(st[2, 30], np.exp(-1)) and st[1].max() == 0
    sl = np.random.default_rng(3).normal(0, .2, (N, N, 2))                   # F33
    nn = np.concatenate([-sl, np.ones((N, N, 1))], -1)
    nn /= np.linalg.norm(nn, axis=-1, keepdims=True)
    f = roughness_gegen_flimmern(np.full((N, N), .3), nn, 8)
    assert abs(np.median(f) - (.3 ** 4 + 2 * .04) ** .25) < .01
    assert np.allclose(roughness_gegen_flimmern(np.full((N, N), .3), flach), .3)
    uv = [[0, 0], [1, 0], [0, 1], [1, 0]]                                    # F34
    assert gespiegelt(uv, [[0, 1, 2], [0, 2, 1]]).tolist() == [False, True]
    assert np.allclose(normal_detail(flach, dx_), dx_)                       # F35
    assert np.allclose(normal_detail(dx_, flach), dx_)
    kipp = z.normal(size=(9, 9, 3)) * .4 + [0, 0, 1.5]; kipp /= np.linalg.norm(kipp, axis=-1, keepdims=True)
    fein = z.normal(size=(9, 9, 3)) * .4 + [0, 0, 1.5]; fein /= np.linalg.norm(fein, axis=-1, keepdims=True)
    # verkuerzt nicht: Winkel des Details zur Basis bleibt gleich
    assert np.allclose((normal_detail(kipp, fein) * kipp).sum(-1), fein[..., 2])
    bc = z.uniform(.05, .9, (500, 3)); me = np.r_[np.zeros(250), np.ones(250)]  # F36
    f0, df = .04 * (1 - me[:, None]) + bc * me[:, None], bc * (1 - me[:, None])
    df = df * .96 / (1 - f0.max(-1, keepdims=True))
    b2, m2 = spec_zu_metallic(df, f0)
    assert np.abs(m2 - me).max() < 1e-3 and np.abs(b2 - bc).max() < .01
    assert np.isclose(spiegelstaerke(.04)["unreal_specular"], .5)            # F37
    assert np.isclose(spiegelstaerke(.04)["filament_reflectance"], .5)
    kr = kruemmung(dx_, 1); kg = kruemmung(gl, 1, directx=False)             # F38
    assert np.allclose(kr, kg) and kr[N // 2, N // 2] == .5
    assert kr[N // 2, :].max() > .6 and kr[N // 2, :].min() < .4
    ri = kr[N // 2, N // 2:]; assert ri.argmax() < ri.argmin()               # Kante innen, Fuge aussen
    fleck = np.full((N, N, 3), .6); fleck[:, :N // 3] = .3                  # F39
    alles = np.ones((N, N), bool); rs = roughness_schmutz(fleck, alles, .5, .2)
    assert rs[0, 0] > .6 and np.isclose(rs[0, -1], .5)
    assert roughness_schmutz(fleck, alles, .5, -.2)[0, 0] < .4
    kf = np.repeat(np.where(kreis, .7, .4)[..., None], 3, -1)                # F40
    assert maps_passen(kf, dx_) > .5 and abs(maps_passen(kf, np.roll(dx_, N // 2, 1))) < .3
    assert normal_richtung(dx_) > .5 and normal_richtung(gl) < -.5           # F41
    v = np.random.default_rng(3); netz = np.zeros((128, 128)); bunt = netz.copy()   # F42
    for _ in range(12):
        a, b = v.integers(4, 90, 2); c, d = v.integers(10, 30, 2)
        netz[a:a + c, [b, b + d]] = 1; netz[[a, a + c], b:b + d] = 1; bunt[a:a + c, b:b + d] = v.random()
    assert passt_zum_uv(bunt, netz) > 3.6 > passt_zum_uv(np.roll(bunt, (40, 55), (0, 1)), netz)
    print(f"Alle 42 Formeln OK. Lichtrest vorher {vor:.2f}, nachher {nach:.2f}, "
          f"Struktur erhalten zu {r:.0%}")


if __name__ == "__main__":
    selbsttest()
