# KI-Auftrag: PBR-Set aus einer Farbtextur

Diese Datei ist die Kurzfassung des PBR-Leitfadens (Version 14) für die KI. Der Leitfaden als PDF ist zum Nachlesen für Menschen.

Dateien dazu: `materialien.json` (alle Werte), `pbr_bauen.py` (baut die Maps), `pbr_formeln.py` (Formeln F1 bis F42 als Funktionen).

## Gesamtauftrag (Reihenfolge einhalten)

Du baust aus einer fertigen Farbtextur ein PBR-Set (Metallic/Roughness).
Arbeite die Schritte in dieser Reihenfolge ab. Überspringe keinen.
 1. Lies Bildgröße, Alpha und UV-Lage. Verändere sie nie. Prüfe mit F34,
    welche Teile gespiegelt sind. Dort keine Schrift, keine Laufstreifen und
    keinen einseitigen Schmutz erzeugen.
 2. Teile das Bild in Bereiche. Ein Bereich = ein Material.
 3. Gib jedem Bereich eine ID aus materialien.json (Anweisung A).
 4. Zeige unsichere Bereiche dem Nutzer und warte auf die Bestätigung.
 5. Base Color:
    einfarbige Teile F4, gemusterte Nichtmetalle F5 und danach F6, Metall F7.
 6. Leuchtendes: Farbe nach Emissive (F25), Base Color dort 32 bis 60 sRGB.
 7. Metallic: Wert aus dem Katalog, nur 0 oder 1 (F8).
 8. Roughness: Startwert aus dem Katalog. Saubere Teile mit F9, höchstens 0.1
    Schwankung. Verwitterte Teile (Außenbau, alter Lack) mit F39, bis 0.2.
 9. Normal: vom Mesh backen. Sonst Formen mit F12 und F13 rechnen, feine
    Struktur schwach dazumischen (F35).
10. AO backen oder mit F16 rechnen. Nie in die Base Color multiplizieren.
11. Staub, Rost, Nässe, Schnee als Schicht darüber (F20 bis F24).
    Kanten und Fugen dafür mit F22 (aus Höhe) oder F38 (aus Normal Map).
    Platten und Laufspuren an Schiffen und Maschinen mit F31 und F32.
12. Packen: R = AO, G = Roughness, B = Metallic.
13. Prüfen: F6, F28, F29, F40 bis F42 und die Prüfliste. Bei Fehlern zurück zu Schritt 5.
Regeln: Rechne Werte, male sie nicht. Erfinde keine Details. Farben mischen
nur linear (F1, F2). Daten-Maps nie als sRGB behandeln. Fehlt dir eine Angabe,
frage nach.

## A. Material pro Bereich erkennen

Du siehst (1) eine Spieltextur und (2) dasselbe Bild mit nummerierten Bereichen.
Ordne jedem Bereich genau eine ID aus der angehängten materialien.json zu.
Regeln:
- Nur IDs aus der Liste. Keine eigenen Namen.
- Frage dich zuerst: Liegt die blanke Metalloberfläche frei? Lack, Rost, Patina
  und Schmutz sind eigene Materialien mit metallic 0.
- Gelbe Farbe allein ist kein Gold, graue Farbe allein kein Stahl. Nutze Form,
  Kanten, Nieten und Nachbarbereiche als Hinweis.
- Prüfe dunkle Flächen: Anderer Farbton oder anderes Gewebe heißt anderes
  Material. Gleicher Farbton, nur dunkler, heißt Schatten.
- Enthält ein Bereich mehrere Materialien, setze "teilen": true.
- Bist du unter 0.7 sicher, nenne eine zweite Möglichkeit.
Antworte nur mit JSON:
[{"bereich": 1, "typ": "stahl_benutzt", "sicherheit": 0.9,
  "alternative": null, "teilen": false, "grund": "Klinge mit Kerben"}]

## B. Licht aus der Farbtextur entfernen

Bearbeite die angehängte Spieltextur zu einer PBR Base Color.
Die zweite Datei zeigt die bestätigten Materialmasken. Arbeite je Maske einzeln.
- Dunkel heißt nicht automatisch Schatten. Dunkler Stoff bleibt dunkel.
- Entferne gemalte Schatten, Glanzlichter, Lichtkanten und Ambient Occlusion.
- Behalte Farbton, Muster, Abnutzung, Schmutz und Schrift.
- Verändere keine Form und keine Position. Gleiche Bildgröße, gleicher Ausschnitt.
- Erfinde keine Details dazu und fülle keine leeren Bereiche.
- Nichtmetalle etwa 30 bis 240 sRGB, blankes Metall 180 bis 255 sRGB.
Gib nur das bearbeitete Bild aus.

## B2. Zusatz für Gesichter und Haut

Zusätzlich gilt für Haut und Gesicht:
- Hautton, Gesichtszüge, Augenfarbe, Alter und Ausdruck bleiben exakt gleich.
- Haut nicht aufhellen, nicht glätten, nicht verschönern.
- Entferne Glanz auf Stirn, Nase, Wangen und Lippen, Lichtpunkte in den Augen
  sowie Schatten unter Nase, Kinn, Lidern und Haaransatz.
- Behalte Sommersprossen, Muttermale, Narben, Falten, Schminke und Bartschatten.
- Behalte die natürlichen Farbunterschiede zwischen den Gesichtszonen.
- Haare: helle Glanzflächen abschwächen, einzelne Strähnen und Haaransatz behalten.

## B3. Zusatz für Cyborgs, Maschinen und Konsolen

Zusätzlich gilt für Technik:
- Trenne jedes Teil einzeln: Gehäuse, Rahmen, Taste, Schrift, Lampe, Fassung,
  Schraube, Schlitz, Kabel, Dichtung.
- Gib für jede Taste zwei Masken aus: "material" ohne Schrift und "form" mit
  der ganzen Taste.
- Rot, Gelb oder Grün allein heißt nicht, dass etwas leuchtet. Setze
  "leuchtet": "ja", "nein" oder "unsicher" und nenne den Hinweis im Bild.
- Schwarze Schlitze und Löcher sind oeffnung, kein Metall.
- Lackierte Flächen sind kein Metall. Blanke Stellen im Lack sind eigene Masken.
- Haut und Metall grenzen hart aneinander. Eine Rötung am Rand ist hautrand.
- Entferne gemalten Lichtschein um Lampen und Bildschirme aus der Base Color.

## B4. Zusatz für Glas, Leuchten und Star Wars

Zusätzlich gilt:
- Melde jede Fläche, die durchsichtig sein könnte: "durchsichtig": "ja", "nein"
  oder "unsicher". Dunkle Visiere und Linsen sind "nein" und bekommen visier.
- Gemalte Spiegelungen auf Glas, Visier und schwarzer Rüstung entfernen.
- Silbern gemalt heißt nicht Metall: weiße Rüstung ist Kunststoff, farbige
  Felder an Droiden sind Lack.
- Tätowierungen und Hautmuster bleiben in der Farbe und bekommen keine eigene
  Maske.
- Schussspuren und Ruß sind russ, auch auf Metall.
- Raumschiffe: heller Rumpf ist Lack (rumpf), nicht Metall. Fenster und
  Triebwerke nach Emissive. Melde die Flugrichtung für die Streifen.
- Eine gemalte Lichtschwertklinge gehört nicht in die Base Color.

## C. Normal Map schätzen (nur ohne Mesh oder High-Poly)

Erzeuge eine Tangent-Space Normal Map zur bereinigten Base Color.
- Nur echte Oberflächenstruktur: Nähte, Kratzer, Fugen, Nieten, Gewebe.
- Farbflecken, Maserung, Marmoradern, Schrift und Schattenreste sind keine Höhe.
- Glatte Flächen bleiben bei RGB 128/128/255.
- Format DirectX (Y-): Bei einer Beule ist die untere Kante hellgrün.
- Gleiche Bildgröße und Lage wie die Vorlage.

## Steuerdatei für pbr_bauen.py

Aufruf: `python pbr_bauen.py set.json ausgabeordner`

```json
{
 "basecolor": "basecolor.png",
 "original": "original.png",
 "normal": null,
 "ao": null,
 "gruen_drehen": false,
 "opengl": false,
 "jka": false,
 "unity": false,
 "relief": [{"maske": "form_tasten.png", "hoehe": 7, "fase": 6}],
 "materialien": [
  {"typ": "stahl_benutzt", "maske": "maske_metall.png", "variation": 0.08},
  {"typ": "haut_hell", "maske": "maske_haut.png", "weich": true},
  {"typ": "glas", "maske": "maske_glas.png", "deckkraft": 0.2}
 ]
}
```

- `original` nur bei leuchtenden Teilen nötig, `relief` nur bei Knöpfen, Platten und Schlitzen.
- Masken sind Graubilder in der Größe der Textur: Weiß gehört zum Material.
- `schmutz` (0.1 bis 0.2) schaltet F39 ein: große Flecken, dunkler = rauer. Für verwitterten Lack, helles Holz und Knochen. Nicht für Rüstung, Droiden und mehrfarbige Teile.
- `roughness` pro Material überschreibt den Katalogwert.
- Meldet das Skript eine WARNUNG, erst die Ursache beheben, dann weiterarbeiten.

## Formeln

c = Farbe sRGB, x = Farbe linear, m = Maske, h = Höhe, R = Roughness, M = Metallic, G(a, r) = Weichzeichner. Werte 0 bis 1, y zeigt nach unten.

**F1 sRGB zu linear**

```
x = c / 12.92,  wenn c ≤ 0.04045
x = ((c + 0.055) / 1.055)^2.4,  sonst
```

**F2 linear zu sRGB**

```
c = 12.92 · x,  wenn x ≤ 0.0031308
c = 1.055 · x^(1/2.4) - 0.055,  sonst
```

**F3 Helligkeit**

```
L = 0.2126·Rot + 0.7152·Grün + 0.0722·Blau,  alle linear
```

**F4 Einfarbige Teile (Lack, Kunststoff)**

```
c_neu = Median(c in der Maske)
bei Aufdrucken je Druckfarbe einzeln
```

**F5 Gemusterte Nichtmetalle (Stoff, Stein, Leder)**

```
tief = G(L·m, r) / G(m, r)
k = (Median(L) / tief)^s,  0.4 ≤ k ≤ 2.5
x_neu = x · k
Startwerte: s = 0.8*, r = 1/10 der Teilbreite*
```

**F6 Grenzen für Nichtmetall**

```
v = max(Rot, Grün, Blau)
c_neu = c · clip(v, 30/255, 240/255) / v
schwarze Rüstung, Stoff, Leder: 20/255 statt 30/255
```

**F7 Metall**

```
d = clip((L - G(L,6)) / (2·σ), -1, 1)
c_neu = Katalogfarbe · (1 + 0.05·d)*
```

**F8 Material je Pixel**

```
i = Nummer der stärksten Maske
Lücken: nächster belegter Nachbar
M = metallic(i), also 0 oder 1
```

**F9 Roughness**

```
d = clip((H - G(H,6)) / (2·σ), -1, 1)
R = clip(Start(i) - d · Schwankung, 0.04, 1)
Schwankung ≤ 0.1*, H = Mittel aus Rot, Grün, Blau
```

**F10 Glossiness umrechnen**

```
R = 1 - Glossiness
Smoothness = 1 - R
```

**F11 Alter Glanzexponent n**

```
R = (2 / (n + 2))^(1/4)
```

**F12 Knopf, Platte, Schlitz**

```
t = clip((Abstand zum Rand - 0.5) / Fase, 0, 1)
h = Höhe · t² · (3 - 2t)
```

**F13 Normal aus Höhe**

```
n = norm(-dh/dx · s, -dh/dy · s, 1),  DirectX
n = norm(-dh/dx · s, +dh/dy · s, 1),  OpenGL
```

**F14 Zwei Normal Maps mischen**

```
n = norm(a.xy/a.z + s · b.xy/b.z, 1)
nie die Farbwerte einfach mitteln
```

**F15 Speichern und lesen**

```
Pixel = n · 0.5 + 0.5
n = Pixel · 2 - 1
```

**F16 Einfache AO**

```
AO = clip(1 - max(G(h,5) - h, 0) · 0.15, 0.3, 1)*
```

**F17 Grundspiegelung aus Brechzahl n**

```
F0 = ((n - 1) / (n + 1))²
Glas 1.5 ergibt 0.04, Wasser 1.33 ergibt 0.02
```

**F18 Spiegelfarbe und Streufarbe**

```
F0 = 0.04 · Specular · (1 - M) + x · M
Streufarbe = x · (1 - M)
```

**F19 Glanzbreite**

```
üblich: α = R²
rend2 bei direktem Licht: α = R   (Kapitel 14)
```

**F20 Staub, Rost, Schnee, Öl, Ruß**

```
X = X_unten · (1 - m) + X_oben · m
gilt für Farbe (linear), R, AO und M
deckende Schicht: m nur 0 oder 1
```

**F21 Maske von oben**

```
m = clip((n_z - 0.6) / 0.25, 0, 1)*
n_z: Normal im Weltraum, 1 = zeigt nach oben
```

**F22 Kanten und Fugen**

```
k = h - G(h, 3)
k groß = Kante (Abrieb), k klein = Fuge (Schmutz)
```

**F23 Nässe w und Pfütze p, beide 0 bis 1**

```
P = clip((R - 0.5) / 0.4, 0, 1) · (1 - M)
x_neu = x · (1 - 0.8 · P · w)
R_nass = R · (1 - 0.4 · P · w)
R_neu = R_nass · (1 - p) + 0.04 · p*
n_neu = norm(n · (1 - p) + (0, 0, 1) · p)
```

**F24 Mischen nach Höhe**

```
a = hA + m,  b = hB + 1 - m
g = max(a, b) - Weichheit
Anteil A = max(a-g,0) / (max(a-g,0) + max(b-g,0))
```

**F25 Emissive**

```
E = Originalfarbe · m, sonst 0
Ausgabe = beleuchtete Farbe + E · Stärke
```

**F26 Glas mit Deckkraft a**

```
Ausgabe = Spiegelung + Streulicht + Hintergrund · (1 - a)
```

**F27 Hologramm**

```
E = L(Original) · Zeilen · Farbton
Zeilen = 1 - 0.35 · (0.5 + 0.5 · sin(2π · y · 64))*
```

**F28 Kachel nahtlos?**

```
q = Unterschied am Rand / Unterschied im Inneren
etwa 1 = gut, deutlich über 2 = Naht
```

**F29 Restliches Licht**

```
Ebene durch L legen: L ≈ a·x + b·y + c
Rest = √(a² + b²) / Mittel(L)
Ziel: unter 0.1*
```

**F30 Schärfe überall gleich**

```
Dichte = Pixel / Meter
alle Teile eines Modells möglichst gleich
```

**F31 Platten verschieden machen**

```
z1, z2 = Zufallszahl je Platte, -1 bis 1
x_neu = x · (1 + 0.06 · z1)*
R_neu = clip(R + 0.06 · z2, 0.04, 1)*
```

**F32 Laufstreifen (Ruß, Öl, Rost)**

```
s(i) = max(Punkt(i), s(i-1) · e^(-1/Länge))
Pixel für Pixel in Laufrichtung
danach als Schicht mit F20
```

**F33 Flimmern in der Ferne verhindern**

```
p = n.xy / n.z
v = Mittel aus x und y von (G(p²) - G(p)²)
R_neu = (R^4 + 2·v)^(1/4)
```

**F34 Teil gespiegelt?**

```
A = (u1-u0)·(v2-v0) - (u2-u0)·(v1-v0)
negativ = Dreieck benutzt die Textur gespiegelt
```

**F35 Feine Details auf grobe Normal Map (RNM)**

```
t = Basis + (0, 0, 1)
u = Detail · (-1, -1, 1)
n = norm(t · Punktprodukt(t, u) / t.z - u)
```

**F36 Diffuse und Specular zu Metallic (nur echte PBR-Spec-Maps)**

```
d, s = √(0.299·Rot² + 0.587·Grün² + 0.114·Blau²)
r = 1 - hellster Kanal von S,  alles linear
b = d · r / 0.96 + s - 0.08
M = clip((-b + √(b² - 0.16 · (0.04 - s))) / 0.08, 0, 1)
M = 0,  wenn s unter 0.04
Nenner nie 0: mindestens 0.000001
A = D · r / (0.96 · (1 - M))
B = (S - 0.04 · (1 - M)) / M
x = A · (1 - M²) + B · M²
```

**F37 Gleiche Spiegelung in anderen Programmen**

```
Unreal: Specular = F0 / 0.08
Filament: Reflectance = √(F0 / 0.16)
F0 0.04 ergibt in beiden 0.5
```

**F38 Kanten und Fugen aus der Normal Map**

```
k = 0.5 + s · (dn.x/dx + dn.y/dy),  DirectX
k = 0.5 + s · (dn.x/dx - dn.y/dy),  OpenGL
0.5 = flach, heller = Kante, dunkler = Fuge
```

**F39 Roughness bei Schmutz und Verwitterung**

```
d = clip((H - Median(H)) / (2·σ), -1, 1),  je Material
R = clip(Start(i) - d · Stärke, 0.04, 1)
Stärke 0.2 bei altem Lack, 0.1 bei Holz und Metall
negativ, wenn das Helle rauer ist (Staub, Reif)
```

**F40 Passen Farbe und Normal zusammen?**

```
K = Kantenstärke, weichgezeichnet, je Map
q = Korrelation(K(Farbe), K(n.x) + K(n.y))
über 0.23 = passt, darunter nur ein Verdacht: F42 nehmen
auch Roughness und AO gegen die Normal Map testen
```

**F41 DirectX oder OpenGL?**

```
p = n.x / n.z,  q = n.y / n.z,  leicht weichgezeichnet
r = Korrelation(dp/dy, dq/dx)
über 0.1 = DirectX, unter -0.1 = OpenGL
```

**F42 Liegt eine Map auf dem UV-Netz?**

```
c(v) = Korrelation(K(Map), UV-Netz um v verschoben)
q = (c(0) - Mittel(c)) / Streuung(c)
über 3.6 = passt, sonst UV-Netz über die Farbe legen
```

## Erlaubte Material-IDs

Volle Angaben mit Hinweisen stehen in `materialien.json`. Farbe ist sRGB.

| ID | Metallic | Roughness (Bereich) | Farbe | Extra |
|---|---|---|---|---|
| **Blankes Metall** | | | | |
| stahl_poliert | 1 | 0.25 (0.2-0.3) | 198/198/200 |  |
| stahl_benutzt | 1 | 0.35 (0.2-0.45) | 198/198/200 |  |
| stahl_gebuerstet | 1 | 0.4 (0.3-0.5) | 198/198/200 | Anisotropie |
| gusseisen | 1 | 0.65 (0.5-0.8) | 198/198/200 |  |
| gold | 1 | 0.25 (0.2-0.3) | 255/226/155 |  |
| silber | 1 | 0.25 (0.2-0.3) | 252/250/245 |  |
| bronze | 1 | 0.3 (0.2-0.4) | 219/174/118 |  |
| messing | 1 | 0.25 (0.2-0.35) | 214/185/123 |  |
| kupfer | 1 | 0.3 (0.2-0.4) | 250/208/192 |  |
| aluminium | 1 | 0.35 (0.2-0.5) | 245/246/246 |  |
| chrom | 1 | 0.05 (0.02-0.1) | 196/197/197 |  |
| titan | 1 | 0.35 (0.25-0.5) | 195/186/177 |  |
| kettenhemd | 1 | 0.4 (0.3-0.5) | 198/198/200 | AO, evtl. Opacity |
| **Beschichtetes und oxidiertes Metall** | | | | |
| lack_verwittert | 0 | 0.5 (0.27-0.8) | 75-230 |  |
| metall_verbrannt | 0 | 0.7 (0.35-0.95) | 57-112 |  |
| metall_lackiert | 0 | 0.3 (0.2-0.5) | 107-158 | evtl. Clearcoat |
| rost | 0 | 0.85 (0.7-0.95) | 70-140 |  |
| patina | 0 | 0.75 (0.6-0.9) | 110-170 |  |
| zunder | 0 | 0.65 (0.5-0.8) | 50-70 |  |
| **Holz** | | | | |
| holz_frisch | 0 | 0.7 (0.6-0.85) | 158-172 |  |
| holz_aussen | 0 | 0.55 (0.36-0.8) | 68-205 |  |
| holz_alt | 0 | 0.8 (0.7-0.9) | 97-110 |  |
| holz_lackiert | 0 | 0.25 (0.2-0.3) | 90-110 | evtl. Clearcoat |
| rinde | 0 | 0.9 (0.8-0.95) | 70-120 | Height |
| holzkohle | 0 | 0.9 (0.8-1.0) | 50-65 | evtl. Emissive |
| **Stein, Keramik und Bau** | | | | |
| fels | 0 | 0.85 (0.7-0.95) | 147-168 | Height |
| sandstein | 0 | 0.88 (0.75-0.96) | 93-150 |  |
| granit_poliert | 0 | 0.2 (0.1-0.35) | 147-168 |  |
| marmor | 0 | 0.38 (0.2-0.45) | 180-235 | evtl. SSS |
| ziegel | 0 | 0.85 (0.75-0.95) | 122-168 | Height |
| terrakotta | 0 | 0.8 (0.7-0.9) | 89-158 |  |
| keramik | 0 | 0.12 (0.05-0.25) | 100-235 |  |
| putz | 0 | 0.9 (0.8-0.95) | 168-177 |  |
| beton | 0 | 0.8 (0.65-0.95) | 122-186 |  |
| asphalt | 0 | 0.88 (0.75-0.95) | 59-116 |  |
| **Boden und Natur** | | | | |
| erde | 0 | 0.92 (0.85-1.0) | 107-147 | Height |
| schlamm | 0 | 0.35 (0.15-0.6) | 60-97 | Height |
| lehm | 0 | 0.88 (0.8-0.95) | 107-158 |  |
| sand | 0 | 0.92 (0.85-1.0) | 135-177 |  |
| kies | 0 | 0.85 (0.75-0.95) | 90-110 | Height |
| schnee | 0 | 0.8 (0.6-0.95) | 216-243 | evtl. SSS |
| eis | 0 | 0.15 (0.05-0.35) | 186-216 | SSS, Transmission |
| laub | 0 | 0.55 (0.4-0.75) | 85-147 | Opacity, Transluzenz |
| gras | 0 | 0.75 (0.6-0.9) | 110-136 | Opacity, Transluzenz |
| moos | 0 | 0.95 (0.85-1.0) | 80-125 |  |
| **Stoff** | | | | |
| baumwolle | 0 | 0.85 (0.8-0.9) | 50-230 |  |
| stoff_overall | 0 | 0.71 (0.68-0.78) | 95-172 |  |
| stoff_schwarz | 0 | 0.87 (0.75-0.97) | 20-56 |  |
| jeans | 0 | 0.85 (0.8-0.9) | 40-160 | evtl. Sheen |
| krepp | 0 | 0.87 (0.8-0.95) | 50-230 | evtl. Sheen |
| jersey | 0 | 0.85 (0.75-0.92) | 50-230 | evtl. Sheen |
| leinen | 0 | 0.92 (0.9-0.96) | 90-220 |  |
| wolle | 0 | 0.93 (0.9-0.96) | 40-220 | evtl. Sheen |
| filz | 0 | 0.95 (0.92-1.0) | 40-220 | evtl. Sheen |
| cord | 0 | 0.88 (0.8-0.95) | 40-180 | Sheen |
| gaze | 0 | 0.8 (0.7-0.9) | 80-235 | Opacity, Transluzenz |
| kunstfaser | 0 | 0.7 (0.6-0.8) | 50-230 |  |
| seide | 0 | 0.5 (0.4-0.6) | 158-194 | Sheen, Anisotropie |
| samt | 0 | 0.75 (0.6-0.85) | 40-120 | Sheen |
| teppich | 0 | 0.93 (0.86-1.0) | 50-200 | Height |
| metallfaden | 1 | 0.5 (0.4-0.65) | 255/226/155 |  |
| **Leder** | | | | |
| leder_schwarz | 0 | 0.49 (0.41-0.65) | 30-47 |  |
| leder_glatt | 0 | 0.3 (0.2-0.4) | 40-160 |  |
| leder_abgenutzt | 0 | 0.6 (0.5-0.7) | 40-160 |  |
| **Körper und Tier** | | | | |
| haut_hell | 0 | 0.58 (0.4-0.8) | 135-206 | SSS |
| haut_dunkel | 0 | 0.58 (0.4-0.8) | 80-115 | SSS |
| haut_hals | 0 | 0.66 (0.55-0.88) | 80-190 | SSS |
| haut_tzone | 0 | 0.5 (0.35-0.7) | 80-206 | SSS |
| lippen | 0 | 0.55 (0.35-0.78) | 70-181 | SSS |
| naegel | 0 | 0.3 (0.2-0.45) | 130-180 | evtl. SSS |
| narbe | 0 | 0.4 (0.25-0.55) | 90-175 | SSS |
| bart | 0 | 0.8 (0.6-0.95) | 30-160 |  |
| haare | 0 | 0.45 (0.3-0.6) | 40-170 | Opacity, Anisotropie |
| haare_flaeche | 0 | 0.77 (0.6-0.95) | 40-190 |  |
| fell | 0 | 0.7 (0.65-0.75) | 50-200 | Opacity |
| federn | 0 | 0.6 (0.45-0.75) | 50-220 | Opacity |
| schuppen | 0 | 0.55 (0.5-0.6) | 60-160 |  |
| knochen_alt | 0 | 0.89 (0.8-0.97) | 137-205 |  |
| horn_hell | 0 | 0.78 (0.7-0.85) | 125-183 |  |
| knochen | 0 | 0.5 (0.4-0.65) | 170-225 | evtl. SSS |
| auge | 0 | 0.05 (0.02-0.1) | 40-215 | Clearcoat |
| augenweiss | 0 | 0.12 (0.05-0.25) | 170-215 | evtl. SSS |
| iris | 0 | 0.5 (0.3-0.7) | 30-150 | Hornhaut als eigene Schicht |
| zaehne | 0 | 0.2 (0.1-0.35) | 192/176/148 | SSS |
| mundraum | 0 | 0.25 (0.15-0.4) | 70-140 | SSS |
| fleisch | 0 | 0.25 (0.1-0.4) | 60-140 | SSS |
| **Kunststoff und Gummi** | | | | |
| plastik_glanz | 0 | 0.1 (0.05-0.2) | 50-240 |  |
| plastik_matt | 0 | 0.4 (0.35-0.55) | 50-240 |  |
| gummi | 0 | 0.55 (0.5-0.6) | 50-60 |  |
| **Transparent, Wachs und Sonderfälle** | | | | |
| glas | 0 | 0.05 (0.0-0.15) | 32-240 | Transmission oder Alpha |
| wasser | 0 | 0.03 (0.0-0.1) | 50-70 | Transmission |
| edelstein | 0 | 0.08 (0.02-0.2) | 60-220 | Transmission, evtl. Emissive |
| jade | 0 | 0.15 (0.1-0.25) | 90-170 | SSS |
| wachs | 0 | 0.38 (0.3-0.5) | 170-230 | SSS |
| papier | 0 | 0.9 (0.8-0.95) | 150-216 |  |
| leuchtend | 0 | 0.6 (0.4-0.9) | 30-120 | Emissive |
| **Cyborg und Technik** | | | | |
| implantat | 1 | 0.4 (0.25-0.55) | 195/186/177 |  |
| waffenlack_schwarz | 0 | 0.55 (0.35-0.9) | 50-78 |  |
| blaster_metall | 1 | 0.57 (0.3-0.63) | 160-218 |  |
| waffenstahl | 1 | 0.42 (0.3-0.55) | 150/153/160 |  |
| eloxiert | 1 | 0.4 (0.3-0.5) | 150-230 |  |
| anlassfarben | 1 | 0.35 (0.25-0.5) | 150-230 |  |
| panzerplatte | 0 | 0.5 (0.35-0.65) | 40-230 | evtl. Clearcoat |
| keramikplatte | 0 | 0.5 (0.35-0.7) | 140-225 |  |
| carbon | 0 | 0.15 (0.08-0.3) | 40-65 | Clearcoat, Anisotropie |
| kunsthaut | 0 | 0.45 (0.35-0.55) | 90-190 | evtl. SSS |
| hautrand | 0 | 0.42 (0.3-0.55) | 100-190 | SSS |
| kabel | 0 | 0.55 (0.45-0.7) | 38-90 |  |
| silikondichtung | 0 | 0.6 (0.5-0.7) | 38-80 |  |
| hydraulik | 1 | 0.1 (0.05-0.2) | 196/197/197 |  |
| oel | 0 | 0.15 (0.05-0.3) | 32-60 |  |
| russ | 0 | 0.95 (0.85-1.0) | 32-55 |  |
| platine | 0 | 0.4 (0.3-0.55) | 50-110 |  |
| visier | 0 | 0.05 (0.02-0.12) | 32-55 | evtl. Transmission |
| led | 0 | 0.3 (0.15-0.5) | 32-60 | Emissive |
| **Knöpfe, Konsolen und Maschinen** | | | | |
| pulverlack | 0 | 0.5 (0.3-0.7) | 40-235 |  |
| strukturlack | 0 | 0.75 (0.65-0.85) | 40-220 |  |
| maschinenstahl | 1 | 0.35 (0.25-0.5) | 198/198/200 |  |
| schweissnaht | 1 | 0.5 (0.35-0.65) | 160-200 |  |
| knopf | 0 | 0.5 (0.4-0.6) | 45-235 |  |
| knopf_abgegriffen | 0 | 0.25 (0.15-0.35) | 45-235 |  |
| taste_silikon | 0 | 0.65 (0.55-0.8) | 45-225 |  |
| taste_lackiert | 0 | 0.12 (0.05-0.25) | 45-235 | evtl. Clearcoat |
| drehknopf | 0 | 0.35 (0.25-0.5) | 40-80 |  |
| symbol_an | 0 | 0.35 (0.2-0.5) | 32-90 | Emissive |
| lampe_aus | 0 | 0.12 (0.05-0.25) | 60-190 | evtl. Transmission |
| bildschirm_an | 0 | 0.12 (0.05-0.3) | 32-45 | Emissive |
| bildschirm_aus | 0 | 0.12 (0.05-0.3) | 32-50 |  |
| folie | 0 | 0.45 (0.3-0.6) | 45-235 |  |
| aufkleber | 0 | 0.4 (0.25-0.6) | 38-235 |  |
| oeffnung | 0 | 0.95 (0.85-1.0) | 32-45 | AO |
| **Glas, Licht und Energie** | | | | |
| glas_getoent | 0 | 0.05 (0.0-0.15) | 32-90 | Transmission oder Alpha |
| milchglas | 0 | 0.5 (0.35-0.7) | 140-225 | Transmission oder Alpha |
| tankfluessigkeit | 0 | 0.05 (0.0-0.15) | 60-180 | Transmission oder Alpha, evtl. Emissive |
| hologramm | 0 | 0.9 (0.8-1.0) | 32-40 | Emissive |
| energieschild | 0 | 0.9 (0.8-1.0) | 32-40 | Emissive |
| glut | 0 | 0.7 (0.5-0.9) | 32-60 | Emissive |
| **Star Wars: Rüstung, Droiden, Raumschiffe** | | | | |
| trooper_weiss | 0 | 0.22 (0.12-0.4) | 205-235 | evtl. Clearcoat |
| ruestung_schwarz | 0 | 0.17 (0.09-0.4) | 20-50 | evtl. Clearcoat |
| beskar | 1 | 0.3 (0.2-0.45) | 185-215 |  |
| droide_gold | 1 | 0.2 (0.1-0.35) | 255/226/155 |  |
| droide_stahl | 1 | 0.5 (0.26-0.9) | 120-176 |  |
| panzer_elfenbein | 0 | 0.4 (0.17-0.76) | 155-190 |  |
| droide_bronze | 1 | 0.38 (0.27-0.51) | 107/64/50 |  |
| droide_lack | 0 | 0.35 (0.2-0.5) | 40-225 |  |
| rumpf | 0 | 0.65 (0.5-0.8) | 100-205 |  |
| rumpf_glanz | 0 | 0.18 (0.08-0.3) | 40-235 | evtl. Clearcoat |
| rumpf_blank | 1 | 0.38 (0.25-0.55) | 185-235 |  |
| solarpaneel | 0 | 0.35 (0.2-0.5) | 32-60 |  |
| triebwerk | 0 | 0.6 (0.4-0.9) | 32-60 | Emissive |
| karbonit | 1 | 0.48 (0.35-0.6) | 150-175 |  |
| imperium_boden | 0 | 0.08 (0.03-0.2) | 32-45 | Umgebungsreflexion |
| imperium_wand | 0 | 0.5 (0.35-0.65) | 90-170 |  |
| **Aliens** | | | | |
| haut_alien | 0 | 0.48 (0.35-0.6) | 45-200 | SSS |
| haut_feucht | 0 | 0.28 (0.15-0.45) | 50-170 | SSS, evtl. Clearcoat |
| haut_ledrig | 0 | 0.72 (0.54-0.88) | 50-170 |  |
| chitin | 0 | 0.3 (0.15-0.45) | 38-130 | evtl. Clearcoat |
| horn_dunkel | 0 | 0.38 (0.25-0.5) | 40-110 |  |
| haut_gekoernt | 0 | 0.55 (0.42-0.7) | 50-180 |  |
| haut_schleimig | 0 | 0.2 (0.08-0.4) | 60-180 | SSS, evtl. Clearcoat |
| auge_dunkel | 0 | 0.05 (0.02-0.15) | 32-50 | evtl. Clearcoat |
| **Orte und Planeten** | | | | |
| lehmputz | 0 | 0.9 (0.8-1.0) | 145-225 |  |
| sand_nass | 0 | 0.4 (0.3-0.5) | 85-140 |  |
| salzkruste | 0 | 0.72 (0.55-0.9) | 195-235 | evtl. SSS |
| basalt | 0 | 0.8 (0.65-0.95) | 38-75 |  |
| lava_kruste | 0 | 0.85 (0.7-0.95) | 32-60 |  |
| obsidian | 0 | 0.1 (0.03-0.25) | 32-45 |  |
| reif | 0 | 0.65 (0.5-0.8) | 190-235 | evtl. SSS |
| sumpfwasser | 0 | 0.08 (0.02-0.2) | 32-65 | evtl. Alpha |
| durastahl | 1 | 0.42 (0.3-0.55) | 165-200 |  |
| weiss_paneel | 0 | 0.25 (0.12-0.4) | 205-235 |  |
| neonroehre | 0 | 0.2 (0.1-0.4) | 32-60 | Emissive |
| plane | 0 | 0.85 (0.75-0.95) | 55-215 | evtl. Alpha |

## Selbstkontrolle vor der Abgabe

- Alle Maps haben dieselbe Größe und liegen deckungsgleich übereinander. Mit F40 prüfen.
- Metallic enthält nur 0 und 255, außer bei bewusst dünnem Schmutz.
- Kein Nichtmetall unter 30 oder über 240 sRGB, nur schwarze Rüstung, Stoffe und Leder dürfen bis 20. Blankes Metall ab 180, benutztes ab etwa 130, eloxiertes oder brüniertes ab etwa 120.
- In der Base Color ist keine Lichtrichtung mehr erkennbar.
- Roughness unterscheidet sich sichtbar zwischen den Materialien.
- Beulen stehen heraus und Ritzen liegen tief, auch wenn das Licht wandert.
- An UV-Kanten sind keine hellen oder dunklen Linien zu sehen.
- Daten-Maps sind linear beziehungsweise mit Gamma 1.0 geladen.
- Glas, Leuchten, Haut, Haare und Blätter haben die nötigen Extra-Maps oder Shader.
- Hautton und Gesichtszüge sind nach dem Entfernen des Lichts unverändert.
- Dunkle Kleidungsstücke sind dunkel geblieben, Farben nicht ausgebleicht.
- Emissive ist außerhalb der Lampen und Bildschirme reinschwarz.
- Schrift und Aufdrucke sind in der Normal Map nicht zu sehen.
