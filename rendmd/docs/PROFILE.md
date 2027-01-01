# The profile of a map

`profile.json` tells the tools how a map is lit. Units are map units, colours are linear light (not 0-255). `tools/maps/duel_dotf.json` uses nearly everything.

## Light (needs `prep` and `bake` after a change)
| key | meaning |
|---|---|
| `zones` | rooms, at most 12, the first that holds a point counts. `min`, `max` box. `lamp` colour of all lamps in it. `fill` faint light from nowhere, seen in the distance `fill_dist`: keeps corners from going black, stands for bounce the map cannot give. `dim` strength of the room's baked light in the renderer. `name` for the statistics |
| `lamp_radiance` | how bright glowing textures are for the light, 7-9 |
| `sky` | `shader`: part of the sky shader's name. `radiance`: light of the sky. Overcast 1, blue day 1-1.5, film daylight through a hangar door 3.6 4.1 4.9 |
| `sun` | `yaw`, `pitch` towards the sun in degrees, `color`, `soft` width of the disc in degrees (soft edges of shadows). Leave out for none |
| `emit` | surfaces that shine without a glow picture: `"part of shader name": [r,g,b]` or `{"rgb":[..],"min_y":5200}` to use it only north of a line |
| `skip_shaders` | parts of names of surfaces that neither block nor give light: energy fields, glass, helpers |
| `leaves` | parts of names of leaf cards (trees, ivy, grass): lit in their corners, but they do not block light |
| `movers_open` | `targetname` of doors that count as open |
| `area_lights` | lamps without a surface. Grid: `grid_min`, `grid_max`, `nx`, `ny`, `size`, `radiance`, shining down (`"up": 1`: up, for light that a shiny floor throws at the ceiling; the GI mode leaves those out). Ring: `ring` [x,y], `radius`, `z`, `count`, `size`, `yaw0`, `down` 0-1, `radiance` |
| `spots` | single lamps without a surface, for statues lit from below or a beam through a door: `[x, y, z, dirx, diry, dirz, edge length, r, g, b]` each |
| `volume` | box and `step` of the light points for characters and haze. Cover where people walk, 64 units is fine, below 250,000 points |
| `volumes` | further boxes like `volume`, for rooms far apart or that need finer steps. They end up in `light_vol.rmd` |
| `shafts` | `[middle, half side, other half side, way of the light, colour, roundness]` as 16 numbers in a row: a beam of light in the air, goes into `scene.cfg` (see `shaft` in FILE_FORMATS.md). `maps/jedi_temple.py` has helpers for windows and ceiling openings (`beams`, `council`) |
| `retex` | `[shader, new shader or "none", texture size in units, optional box]`: another picture on the map's own surfaces, or none at all (`none` hides an old painted light or fog sheet). Goes into `scene.cfg` too. Meant for repairs: give a map surfaces with `_n` and `_rmo`, not with new pictures |

## Look (needs only `scene`)
| key | meaning |
|---|---|
| `haze` | `[density, r, g, b]`. Open air 0.00001-0.00003, rooms leave it out (0.00006 and the room's own light). Lava maps need very thin haze |
| `exposure` | stops, 1 is twice as bright |
| `sky_tint` | colour the sky picture is multiplied with |
| `embers` | `[number, minx, miny, minz, maxx, maxy, maxz]` |
| `plasma`, `columns` | shader name and `[x, y, glass radius, core radius]` of glowing columns, at most 16 |
| `glass` | shader of glass drawn as real glass |
| `strip` | `"shader min_y"`: a white shader that is a light strip |
| `drop` | parts of picture names of painted reflections to leave out, at most 8 |

## Materials (needs `materials`)
`materials`: `"part of texture path": "kind"` or an object with `kind` and own values. Kinds: `polished lacquer marble brick stone ground plaster panel satin metal pipe wood glass cloth other`. `materials_from`: name of a folder in `rendmd/` where the renderer looks when the map's own folder has no picture. Maps that share textures then need them once (the Jedi Temple maps use `jedi_temple`).

Values: `rough` and `metal` as [dark parts, light parts], `bump`, `groove`, `wear`, `detail`, `smooth` (pixels at 1024: painted grain finer than this is not read as relief or gloss; 3-5 for smooth sheet metal and polished floors).

## Other
`comment`, `stats_z` [low, high]: heights that count for the statistics.
`root` is set by `process_map.py`; for running `prep.py` by hand it is the unpacked game folder.
