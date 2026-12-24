# RendMD for Movie Duels

RendMD is a film-look path of the SP rend2 renderer: traced light, natural materials, 3D sabers, air and dust, and open worlds with times of day. It is built as its own renderer DLL, so the official renderers stay as they are. This branch starts at `9d04227` (23 Dec 2026) of `MovieDuels-SJE-MP-Rend2-master`.

## Where things are
| Folder | What |
|---|---|
| `shared/rd-rend2`, `code/rd-rend2` | the renderer. New: `tr_aaa.*`, `tr_aaa_saber.inl`, `tr_outdoor.cpp`, `rmd_rides.h`, `tr_abi_msvc.cpp` |
| `code/qcommon`, `code/server`, `shared/qcommon` | larger world limits and `cm_big.cpp` (collision for open worlds, `maps/<map>.hit`) |
| `code/client` | `snd_world.cpp`: music, ambience and engines by place |
| `code/game` | `func_door` keys `radius` and `soundSet` as a path; `npc_post`: sentries that stay calm until hurt |
| `rendmd/gamedata` | settings files, scene settings of the maps, lava picture, `RendMD.bat` |
| `rendmd/gamedata/MD` | ready packs with the baked light and materials: `RendMD_duel_dotf.pk3` (Duel of the Fates) and `RendMD_mustafar.pk3` (seven Mustafar maps). Copy them to `GameData/MD` |
| `rendmd/tools` | light baker (`prep.py`, `bake.cpp`, `scene.py`), lava picture, `menu.py` (adds the settings pages to the game's menus) |

Not in this repository: the Tatooine map (only its light, haze and wind settings are here as an example), and the blade pictures by Zinney. Without his pictures the Clone Wars and Shadow Lord saber styles are drawn by RendMD's own code.

## Build
Same CMake project, target `MovieDuels-rdsp-rend2_x86_64`. Rename the DLL to `MovieDuels-RendMD-rend2_x86_64.dll` and start with
`+set cl_renderer MovieDuels-RendMD-rend2 +set com_rend2 1` (RendMD.bat does that).
MinGW-w64 builds the renderer too. `tr_abi_msvc.cpp` and the `__MINGW32__` parts are only there for that and do nothing in Visual Studio.
Large maps, map sound and collision need a new `MovieDuels-SP.x86_64`, doors and sentries a new `MovieDuels-gamex86_64`.

## Data of a map: `rendmd/<map>/`
`scene.cfg` colours and air, `light.rmd` traced light, `outdoor.cfg` suns and times, `places.cfg` room lights, `actors.cfg` people, `rides.cfg` ships and vehicles, `sound.cfg` music and ambience.
A map without a folder runs with the light it came with (`rmd_allMaps`). `rendmd/leave_alone.cfg` lists characters whose skin is never touched.

## Settings
`rmd_enable`, `rmd_exposure`, `rmd_reflections`, `rmd_bloom`, `rmd_fog`, `rmd_taa`, `rmd_motionBlur`, `rmd_lensBlur`, `rmd_grain`, `rmd_faces`, `rmd_3dSabers`, `rmd_saberStyle`, `rmd_saberShadows`, `rmd_clash`, `rmd_heat`, `rmd_time` (0 day, 1 sunset, 2 night), `rmd_actors`, `rmd_dust`, `rmd_glare`.
Presets: `exec rmd_fast`, `exec rmd_high`, `exec rmd_film`. All of them are in Setup > Rend2 > RendMD.

## Interfaces that must match
The exe, game and renderer share `refimport_t`, `refexport_t`, `refEntity_t`, `CGhoul2Info`. `tr_abi_msvc.cpp` checks their sizes for Update 9 at compile time in MinGW builds.
The Ghoul2 list is handed over at `vid_restart` even when both renderers have a different number of slots (`G2_API.cpp`).

## Open worlds (`outdoor.cfg`)
- `time` lines: suns, sky, haze and exposure for day, sunset and night (`rmd_time`).
- `wind` and `windzone`: what moves mesh cloth out of doors, with gusts.
- Levels of detail: each surface carries its range, class and two boxes (`lightmapOrigin`, `lightmapVecs`, mark 52301), read in `R_OUT_Surface`, used in `R_OUT_Far`. `rmd_lod` scales all distances.
- The widest sun shadow map lies round the camera and is drawn anew every fifth frame.
- Faces of a house's shell that stick into its rooms are hidden while the camera is inside (`rooms.bin`).

## Tested, and not tested
Tested: rendered offline through software OpenGL (duel maps, Tatooine, sabers, faces, switching renderers). An earlier state runs in the real game with Visual Studio builds of the exe and game. This branch: renderer and changed game files compile with MinGW.
Not tested: the newest changes (levels of detail, wind, `npc_post`) inside a running game, the MP renderer (nothing is wired up there), AMD and Intel cards, long sessions.

## Credits
- Based on OpenJK and Movie Duels SJE, licence as in `LICENSE.txt`.
- The Clone Wars and Shadow Lord saber styles follow the saber pack by **Zinney**; the pictures are not included.
- `minimp3.h` is public domain (CC0), by lieff.
