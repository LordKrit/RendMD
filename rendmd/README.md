# RendMD for Movie Duels

RendMD is the film-look renderer of Movie Duels: traced light, natural materials, 3D sabers, air and dust, and open worlds with times of day. Since Update 9 of 25 December 2026 it is a normal part of the game: "RendMD" in the launcher and in Setup, `MovieDuels-rdsp-RendMD9` in single player and `MovieDuels-rdmp-RendMD9` in multiplayer.

This repository is Build 18 of 30 December 2026 (`39837b5` of `MovieDuels-SJE-MP-Rend2-master`). The renderer of that build has everything that was newer here: `shared/rd-rend2` is the same in both, but for the solid blades of the animated series (see `docs/SETTINGS.md`, `rmd_saberStyle`). What this repository has on top is what the renderer needs from exe, game and sound for large maps, and the tools. All in all RendMD brings:

- lamps of a room that go out (`rmd_roomLights`, `light_off.rmd`)
- several places with fine light in one map (`light_vol.rmd`), ships and figures on every map
- saber light without a bright square on the floor
- large maps in RendMD, plain rend2 and the classic renderer, their collision and sound
- ground mist in drifting wisps, and thunderstorms: lightning that lights sky, picture and shaders at the same moment (`mist`, `dry`, `storm`, `bolt` in `scene.cfg`)
- normal maps with millions of corners, and levels of detail on every map with its own `scene.cfg`
- hover cars, calm sentries, door keys
- beams of light through windows and openings (`shaft` in `scene.cfg`), and people who do not sink into the dark (`rmd_characterFill`); menu figures as bright as in rend2
- 13 to 16 percent less time per frame on maps with baked light, measured with software OpenGL (`docs/HOW_IT_WORKS.md`, "What makes it fast")
- a GI mode for filming: the lamps of the map light people one by one and cast their shadows on the floor, beams in the air, a film lens, ray tracing on graphics cards that have it, and pictures and videos made of many samples ([GI mode](docs/FILM.md))
- force lightning that can be caught: drawn in with bare hands and thrown back as a shockwave ([Catching lightning](docs/LIGHTNING_CATCH.md))
- characters that do not look like plastic: threads, pores, leather grain, uneven gloss (`rmd_characterDetail`)
- two film sets: `rmd_studio` with grey ball, chrome ball and colour chart, `rmd_stage`, a dark temple hall
- materials after a catalogue ([PBR guide](tools/pbr/README.md))
- a baker that traces twice and goes on where the two do not agree: no ragged patches or single bright pixels
- twenty-five more rows for the Graphics page of the settings (`menu.py`)
- the tools that give a map its light

## Where things are
| Folder | What |
|---|---|
| `shared/rd-rend2` | the renderer. RendMD's own files: `tr_aaa.*`, `tr_aaa_saber.inl`, `tr_film*`, `rt/`, `tr_outdoor.cpp`, `rmd_rides.h`; its parts in other files are inside `#ifdef REND2_RENDMD`. `rend_name.h` holds its name. `tr_abi_msvc.cpp` is for MinGW builds |
| `shared/rd-vanilla`, `code/rd-vanilla` | the classic renderer, able to show large maps: `code/rd-vanilla/tr_bigworld.*` |
| `shared/qcommon`, `shared/server`, `code/qcommon` | larger world limits and `cm_big.cpp` (collision for open worlds, `maps/<map>.hit`) |
| `code/client`, `shared/client` | `snd_world.cpp`: music, ambience and engines by place. While it plays a map, the sound sets for the air of that map stay silent (`snd_ambient.cpp`), so a map can bring both |
| `shared/game` | inside `#ifdef SP_GAME`: `func_door` keys `radius` and `soundSet` as a path; `npc_post`: sentries that stay calm until hurt; `hoverCar` vehicles |
| `code/game` | `md_catch.cpp`: catching lightning (single player) |
| `rendmd/gamedata` | settings files, scene settings of the maps, lava picture, `RendMD.bat` |
| `rendmd/gamedata/MD` | ready packs with the baked light and materials: `RendMD_duel_dotf.pk3` (Duel of the Fates) and `RendMD_mustafar.pk3` (seven Mustafar maps), `RendMD_md_jt.pk3`, `RendMD_md_jt2.pk3`, `RendMD_md_jt_prologue.pk3`, `RendMD_palpatine_office.pk3` (md_po_jedi, md_po_sith and their prologues), `RendMD_md_jt_intro.pk3` (Knightfall) and `RendMD_duel_jeditemple.pk3`, `RendMD_duel_jt_library.pk3`, `RendMD_duel_jt_training.pk3`, `RendMD_duel_jt_tfu.pk3`, `RendMD_duel_jt_outside.pk3`, `RendMD_md_ladder_jt.pk3` (temple duels), `RendMD_tradefed.pk3` (Trade Federation ship, duel_tradefed). All ten temple maps need `RendMD_jedi_temple.pk3` with the surfaces. Copy them to `GameData/MD` |
| `rendmd/tools` | `process_map.py` does a whole map; its steps `prep.py`, `lamps.py` (lamps for the GI mode), `bake`, `stats.py`, `scene.py`, `materials.py`; `bake_wide.cpp` (baker for maps with a landscape kilometres wide); `bake_city.cpp` (baker for a city with several places to visit; leaves can let a part of the light through); `bake_vis.cpp` (what is behind walls, for maps without vis); `stonework.py` (real stone for painted walls); `lava.cpp`; `menu.py` (more RendMD rows in the settings); `pbr` (catalogue and formulas for materials); `studio` (makes the two film sets); `lightning_catch` (the clips for catching lightning) |

Not in this repository: the Tatooine map (only its light, haze and wind settings are here as an example), the rebuilt map of Qui-Gon's funeral (only its profile, scene, lamps and look are here; its land follows heights that are not ours), and the blade pictures by Zinney. Without his pictures the Clone Wars and Shadow Lord blades have no painted stroke behind a swing.

## Documentation
| | |
|---|---|
| **[Processing a map](docs/PROCESS_A_MAP.md)** | give a map its own traced light and materials, step by step |
| [The profile of a map](docs/PROFILE.md) | every key you can set |
| [Building and installing](docs/BUILD_AND_INSTALL.md) | |
| **[Film mode](docs/FILM.md)** | lamps, haze, lens, ray tracing, stills and videos |
| [Settings](docs/SETTINGS.md) | all `rmd_` cvars |
| [Catching lightning](docs/LIGHTNING_CATCH.md) | how to do it, its cvars and clips |
| [Open worlds](docs/OPEN_WORLDS.md) | landscapes, times of day, wind, figures, sound by place |
| [Hover cars](docs/HOVER_CARS.md) | taxis and airspeeders that stop in the air: one line in a `.veh` file |
| [File formats](docs/FILE_FORMATS.md) | |
| [How it works](docs/HOW_IT_WORKS.md) | for programmers, with the traps |
| [Troubleshooting](docs/TROUBLESHOOTING.md) | |

![Pit room of Duel of the Fates](docs/img/dotf_pit.jpg)
*Duel of the Fates in RendMD. Left with the light the map came with, right processed.*

![Generator room](docs/img/dotf_generator.jpg)

![Knightfall: the Jedi Temple at night](docs/img/knightfall.jpg)

![Council chamber and entrance](docs/img/temple_dec29.jpg)

## Tested, and not tested
Tested: `process_map.py` from a real game folder on a map nobody had touched (`duel_theed`). Rendered offline through software OpenGL (duel maps, Tatooine, sabers, faces, switching renderers). Builds up to 15 run in the real game with Visual Studio builds of the exe and game. This source (Build 18) with our single player additions was built with MinGW and ran as a whole game under Wine: start, the new settings page with our rows, a map in RendMD and in the classic renderer, characters, saving and loading. After the move to the build of 25 December: Mustafar, a Coruscant map with ships and Cato Neimoidia with its room lights look the same offline as before, and plain rend2 still shows the large map.
Not tested: a Visual Studio build of the source as it is in this repository, the multiplayer renderer built from it (our additions are single player), AMD and Intel cards, long sessions.

## Credits
- Based on OpenJK and Movie Duels SJE, licence as in `LICENSE.txt`.
- **Jacesolaris** and **DennisHerrm** took RendMD into Movie Duels: faster defaults, the looks Fast and High, multiplayer, map fog, natural floors, flat sabers as in rend2, protection against crashes, the settings page and the launcher choice.
- The Clone Wars and Shadow Lord swing strokes come from the saber pack by **Zinney**; the pictures are not included.
- `minimp3.h` is public domain (CC0), by lieff.
