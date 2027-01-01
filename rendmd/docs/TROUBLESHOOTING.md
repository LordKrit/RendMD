# Troubleshooting

| what you see | why, and what helps |
|---|---|
| The map looks as before | Start with `RendMD.bat`, not the launcher. Console: `RendMD: on for <map>, with its own light`? If it says "with the light the map came with", the pk3 is missing or its folder name is not the map's name |
| `light.rmd does not fit this map` | The bsp in the game is another one than the baked one. Unpack again (delete `work/<map>/root`) and bake |
| Blotchy or speckled walls | It is a draft. `--final` |
| Black surfaces | They lie inside something for the baker: energy fields, helpers. Add their names to `skip_shaders`. Or a closed door blocks a room: `movers_open` |
| A room is too dark | No lamp found there: see the `emits` list of prep. `emit`, `area_lights`, or more `fill` |
| Everything is milky | `haze` density down, `--only scene` and `--only pack` |
| Light in a colour nobody ordered | A glowing texture. Look for it in the `emits` list, skip it or change the zone's `lamp` |
| Floors look wet | Roughness up: `materials`, kind `polished` in place of `lacquer`, or own `rough` |
| Ripples on floors and metal | A painted reflection stage: `drop` |
| The Darksaber is white or grey | A DLL from before 30 Dec 2026. Its glow was drawn over the blade and spread over it again with the glow of the whole picture. `BlackSaber` (`tr_shader.cpp`) finds its shaders by name (`black_glow`, `black_line`, `ot_saberBlackCore`, `saber_blade_black`), whatever blend their file asks for. Own blade pictures need `black` and one of `line`, `core`, `blade` in the name |
| A dashed line in front of a swinging solid blade | A DLL from before the evening of 31 Dec 2026: a view ray nearly parallel to the blade gave false crossings in `fsSaber` and `fsDark` |
| "R_LoadMDXM: ... has more than 4000 verts on a surface" | A DLL from before the evening of 31 Dec 2026. Now a Ghoul2 surface may have 65535 points; surfaces over 4000 get no cloth simulation and no saber marks. The classic renderer still stops at its old limit |
| A face is dark or lit from the wrong side, in a hologram nearly black | The normals of its surface point inwards. In a .glm the triangles run the other way round than the normals: `cross(b-a, c-a)` times the normal is negative on a good surface |
| A bright square on the floor under a saber | A DLL from before 25 Dec 2026, afternoon: the floor shaded itself in the side faces of the blade's shadow map. Fixed in `AAABladeShadow` (`lightall.glsl`) |
| A surface stays without its material | The name is too long: the game cuts names at 63 letters, `rendmd/<folder>/textures/..._rmo` included. `materials.py` says so; use a shorter folder with `materials` |
| Characters too dark or bright | `rmd_characterLight`. The `volume` box must reach where they stand |
| A character's face looks wrong | Add it to `rendmd/leave_alone.cfg` |
| `there is no maps/...bsp in base or MD` | Wrong name, or the map lies in another mod's folder: `--root` with an unpacked folder |
| Textures "no picture" in the materials list | The texture is in no pk3 of base or MD, or smaller than 16 pixels |
| A bright glare in a part of the sky without a sun | The sky shader names no sun, so the renderer uses its built-in direction for the light rays (`r_godRays`). Give the sky shader `sun r g b 1 <angle> <height>`, or `sun 1 1 1 1 0 -90` (below the ground) when the sky picture has its own sun or none |
| People of `actors.cfg` (`glm`) stand there grey, in single player | A DLL from before 30 Dec 2026: the skin of the line was not handed to the single player renderer. Fixed in `tr_outdoor.cpp` |
| Triangles of light and dark on old maps that are lit in their corners only | The triangles are too large for lamp light, or face away from the room. Turn them to the side that is seen, halve long edges (by their length alone, then no cracks), and keep corners that stick into another wall out of any smoothing |
| A hard, jagged edge across a ceiling although the baked light is even | Each surface takes its own reflection. Do not cut one smooth ceiling into several surfaces |
| White specks along the top of a wall | One looks at the back of a thin strip, which is not drawn, and sees the sky behind it. Give it a second face |
| Low frame rate | [SETTINGS.md](SETTINGS.md), at the end |

The crash log of the game is `Documents\My Games\MovieDuels-UD9\crash-*.txt`.
