# Files RendMD reads

All in `rendmd/<map>/` inside a pk3, `<map>` without its folder (`maps/mp/ffa1.bsp` -> `rendmd/ffa1/`).

| file | what | made by |
|---|---|---|
| `scene.cfg` | switches the map on | `scene.py` or by hand |
| `light.rmd` | traced light | `bake` |
| `light_vol.rmd` | more light volumes, for maps with places far apart, optional | `bake` (`volumes` in the profile), `bake_city` |
| `moved.rmd` | corners of the map in another place, optional | by script |
| `vis.rmd` | what can be seen from where, for maps without a vis of their own, optional | `bake_vis` |
| `light_off.rmd` | the same with the lamps of one room out, optional | `room_lights.py` |
| `<texture path>_n.jpg` | normal picture, green up (OpenGL). Only the pictures in this folder: rend2 reads all others green down (DirectX), see tools/pbr/README.md | `materials.py` or yours |
| `<texture path>_rmo.jpg` | red roughness, green metal, blue cavity | `materials.py` or yours |
| `lamps.cfg` | the lamps of the map for the GI mode, optional: without it glowing surfaces are taken | `lamps.py`, see FILM.md |
| `film.cfg` | looks of the film mode, optional. `rendmd/film.cfg` is for every map | `film_save` or by hand, see FILM.md |
| `outdoor.cfg` and others | open worlds | see OPEN_WORLDS.md |

`rendmd/leave_alone.cfg` is for all maps: characters RendMD must not change. `all <word>`: nothing at all, `face <word>`: no new skin, eyes and hair, `cloth <word>`: everything stays as it is but pictures named cape, robe, hood, cloak or cloth. The word is looked for in the model's folder name. `bf2` and `vader_kenobi` are always left alone.

`gfx/rendmd/lava.png` (made by `lava.cpp`): red heat, green and blue direction of the flow, alpha ripples.

## scene.cfg
```
zone minx miny minz maxx maxy maxz  r g b [dim]
column x y glassradius coreradius
plasma <shader>   glass <shader>   strip <shader> <min y>   lava <shader>
haze <density> r g b
embers <n> minx miny minz maxx maxy maxz
exposure <stops>
sky r g b
drop <picture>
mist <z> <height> <density> r g b [wind x y]
dry minx miny minz maxx maxy maxz
vapor minx miny minz maxx maxy maxz  <floor> <height> <density> r g b [light]
wind <strength>
modellight <part of a model's file name> x y z <radius> r g b [flicker]
storm <sky> <stops> r g b
bolt <seconds> <seconds ahead>
shaft <middle x y z> <half side x y z> <other half side x y z> <way x y z> r g b [round]
retex <shader> <new shader|none> [units] [minx miny minz maxx maxy maxz]
materials <folder>
use <map>
```
Names are parts of names, except for `retex`, which wants the whole shader name. `materials` is a second folder in `rendmd/` for `_n` and `_rmo` pictures, used by maps that share them. With `use`, nothing else in the file counts.

**mist** lies on the ground at height z and thins out over `height` units, in wisps that drift with the wind (units a second). Density per unit, 0.0002 thin to 0.002 thick; colour is the light in it. `dry` boxes (up to 8) keep it out of rooms. `rmd_haze` scales it together with the haze.

**vapor** is fog inside a room, up to 6 boxes in a map: it lies on `floor`, thins out over `height`, drifts slowly in wisps and has soft edges at the walls of its box. It takes its colour from the lamps around it (the light volume of the place, times `light`, 1 if left out) and has a little of its own (r g b), so that it does not turn black where no lamp stands. Density per unit, 0.001 thin to 0.0025 thick.

**wind** is how hard it blows for plants, 1 if left out, 0 = still. A plant moves when its shader has
```
deformVertexes wind <sway> <flutter> <seconds>
```
`sway` = how far the top leans (units), `flutter` = how far leaves tremble, `seconds` = how long one swing takes. How freely each corner moves is its vertex alpha: 0 at the foot, 255 at the top of a tall tree. Give the stage `alphaGen const 1` when it has an `alphaFunc`, otherwise the alpha would also cut holes into the leaves. Gusts travel over the land, so trees do not swing in step, and shadows move with them. Everything happens on the graphics card. Other renderers leave the plants standing still.

**modellight** is a live light that burns as long as a model with that name is in the picture, up to 16. Colour is light in the same measure as the baked one (0.05 to 0.2 lights a corner of a dark room), `flicker` 0.1 = ten percent. It fades in and out over a quarter of a second. With it a switch needs no script: a `misc_model_breakable` with spawnflags 227 (solid, animated, USE_MODEL, USE_NOT_BREAK, PLAYER_USE) changes between `name.md3` and `name_u1.md3` when the player presses the use key, and each of the two brings its own lights.

**shaft** is a beam of light in the air, up to 24 in a map, the nearest twelve are drawn: the middle of the opening it comes through, the two half sides of that opening, where the light goes (as long as the beam is), its colour. `round` 2 = round opening, 4 = with corners. Dust drifts in it, and it is brighter when you look towards the light. It shows without `haze`.

**storm** is lightning: `sky` = how many times brighter the sky gets (in colour r g b), `stops` = how much brighter the picture gets for somebody out of doors. Each `bolt` line (up to 6) gives one flash every so many seconds; `ahead` shifts it. Two or three lines with periods like 11, 17 and 29 never seem to repeat. A shader (a bolt picture, light through a window) flashes at the same moment with `rgbGen wave inversesawtooth -19 20 <ahead / seconds> <1 / seconds>`, and thunder comes from a `target_speaker` with the same round.

## light.rmd (little endian)
| bytes | content |
|---|---|
| 12 int32 | `0x314C4D52`, version 1, pages, S size of a light page, D size of a direction page, lit vertices, volume nx ny nz, 0 0 0 |
| 6 float | corner and step of the volume |
| pages x S x S uint32 | light, shared exponent 9-9-9-5 |
| pages x D x D x 3 bytes | main direction of the light, length = how much it comes from there |
| vertices int32, then uint32 | number of a bsp vertex, its light (9-9-9-5) |
| volume x 8 uint32 | light from +x -x +y -y +z -z, light of the strongest direction, that direction (3 bytes) and 255 when the point is not inside a wall |

It replaces the map's lightmaps and must have the same number of pages: after a new compile of the map, bake again.

## light_vol.rmd: more light volumes
The volume in `light.rmd` lights characters and ships. A map with several places far from each other needs one for each: a single volume would be too coarse or too large. Little endian.

| Bytes | Content |
|---|---|
| 2 int32 | `0x564C4D52`, number of volumes (up to 256) |
| for each: 3 float, 3 float, 3 int32 | corner, step, cells nx ny nz |
| nx x ny x nz x 8 uint32 | cells as in `light.rmd`, x fastest |

A character takes the volume it stands in, the finer one where two overlap, and the nearest one between them. `bake_city.cpp` makes them: `SITES=<file>` names the places (`count`, then `x y z radius`) and the further volumes (`count`, then `corner step cells`); all in map units.

## vis.rmd: what is behind walls
Little endian. Belongs to one bsp: a map with another number of surfaces ignores it, and a new order of surfaces makes it wrong, so bake it last. Versions of a map that differ in light and sky only can share it.

| bytes | content |
|---|---|
| 4 char, int32 | `RVIS`, version 2 |
| 2 int32 | surfaces of the bsp, figures in `actors.cfg` |
| 3 int32, int32 | coarse cubes in x, y, z; fine cubes along the side of a coarse one |
| 4 float | side of a fine cube, lowest corner of the whole |
| int32 | sets, the first (0) means "everything" and is not in the file |
| for each coarse cube: int32 n, n int32 | n = 1: one set for all of it, or one for each fine cube, x first |
| for each set from 1: int32 length, bytes | a bit for each surface, then for each figure. A zero byte is followed by how many there are |

Or the file is only text, `use <map>`: the one of another version of the same map.

`bake_vis <game folder> <map> vis.rmd 108 4 45 4 <lowest corner> <highest corner>` (unpacked `maps`, `shaders`, `rendmd`; 45 = minutes). The box should hold every place a camera gets to; outside of it everything is drawn. Closed surfaces hide what is behind them, seen from their front; leaves, glass, water, blended and moving things hide nothing. Half an hour of lines and an hour of aimed rays on two cores for 41,000 fine cubes and 4 million triangles; the log shows how many new things a line still finds. `rmd_vis 0` in the game shows whether something is missing.

## moved.rmd: small repairs without a new bsp
Little endian: `RMOV`, int32 version 2, int32 count, then for each corner 40 bytes: int32 number of the bsp vertex, float place x y z, float normal x y z, float place on the picture s t, uint32 light as in `light.rmd` (0 = as it is). The map is changed in memory before its surfaces are made, so a wall can be moved, closed or built out of stones nobody sees. What one walks on is not changed: that is in `maps/<map>.hit` or the brushes.

## light_off.rmd: a room that can go dark (`rmd_roomLights`)
Only what differs from `light.rmd`. Little endian.

| bytes | content |
|---|---|
| 8 int32 | `0x4F4C4D52`, version 1, S, D (as in `light.rmd`), blocks, vertices, volume cells, 0 |
| 6 float | the room, corner to corner. `misc_cubemap` probes in it are drawn a second time in the dark at map load |
| 64 char | part of the names of the shaders whose `glow` stages belong to the lamps |
| blocks x 3 int32 | light page, column, row in blocks of 32 x 32 |
| blocks x 32 x 32 uint32 | light without the lamps |
| blocks x (32 D/S)^2 x 3 bytes | its direction |
| vertices int32, then uint32 | number of a bsp vertex, its light |
| cells int32, then cells x 8 uint32 | number of a cell of the volume, its light |

How to make one:
1. Give the lamps of the room shaders of their own (`textures/<map>/suite_lamp`), so lamps elsewhere stay on.
2. Bake the same scene twice: as usual, and without those lamps (leave their glow pictures, lamps and fill light of the room out). Lights that should stay on, such as a hologram, stay in.
3. `python room_lights.py scene.bin light.rmd dark.rmd light_off.rmd <map>/suite_ x0 y0 z0 x1 y1 z1`, and put `light_off.rmd` next to `light.rmd`.

## Large maps that are not open worlds
- **Ranges and levels of detail** work on every map with a `scene.cfg` of its own since 28 December 2026, not only with an `outdoor.cfg`. They stand in the surface itself (`lightmapOrigin`, `lightmapVecs`, mark `52301`), see OPEN_WORLDS.md, "What the bsp holds".
- **Above 1.2 million corners** (own `scene.cfg`, no HDR vertex file) RendMD keeps a corner in 56 bytes, makes tangents from the pictures' direction, keeps only what decals and shadows need in memory, and joins no leaf surfaces. A map with 3.6 million corners needs about 0.6 GB.
