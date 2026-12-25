# RendMD for Movie Duels

RendMD is a film-look path of the SP rend2 renderer: traced light, natural materials, 3D sabers, air and dust, and open worlds with times of day. It is built as its own renderer DLL, so the official renderers stay as they are. The source follows `1f49843` (Update 9, 24 Dec 2026) of `MovieDuels-SJE-MP-Rend2-master`.

## Where things are
| Folder | What |
|---|---|
| `shared/rd-rend2`, `code/rd-rend2` | the renderer. New: `tr_aaa.*`, `tr_aaa_saber.inl`, `tr_outdoor.cpp`, `rmd_rides.h`, `tr_abi_msvc.cpp` |
| `code/rd-vanilla` | the classic renderer, able to show large maps: `tr_bigworld.*` |
| `code/qcommon`, `code/server`, `shared/qcommon` | larger world limits and `cm_big.cpp` (collision for open worlds, `maps/<map>.hit`) |
| `code/client` | `snd_world.cpp`: music, ambience and engines by place |
| `code/game` | `func_door` keys `radius` and `soundSet` as a path; `npc_post`: sentries that stay calm until hurt; `hoverCar` vehicles |
| `rendmd/gamedata` | settings files, scene settings of the maps, lava picture, `RendMD.bat` |
| `rendmd/gamedata/MD` | ready packs with the baked light and materials: `RendMD_duel_dotf.pk3` (Duel of the Fates) and `RendMD_mustafar.pk3` (seven Mustafar maps). Copy them to `GameData/MD` |
| `rendmd/tools` | `process_map.py` does a whole map; its steps `prep.py`, `bake`, `stats.py`, `scene.py`, `materials.py`; `bake_wide.cpp` (baker for maps with a landscape kilometres wide); `bake_city.cpp` (baker for a city with several places to visit); `lava.cpp`; `menu.py` (settings pages) |

Not in this repository: the Tatooine map (only its light, haze and wind settings are here as an example), and the blade pictures by Zinney. Without his pictures the Clone Wars and Shadow Lord saber styles are drawn by RendMD's own code.

## Documentation
| | |
|---|---|
| **[Processing a map](docs/PROCESS_A_MAP.md)** | give a map its own traced light and materials, step by step |
| [The profile of a map](docs/PROFILE.md) | every key you can set |
| [Building and installing](docs/BUILD_AND_INSTALL.md) | |
| [Settings](docs/SETTINGS.md) | all `rmd_` cvars |
| [Open worlds](docs/OPEN_WORLDS.md) | landscapes, times of day, wind, figures, sound by place |
| [Hover cars](docs/HOVER_CARS.md) | taxis and airspeeders that stop in the air: one line in a `.veh` file |
| [File formats](docs/FILE_FORMATS.md) | |
| [How it works](docs/HOW_IT_WORKS.md) | for programmers, with the traps |
| [Troubleshooting](docs/TROUBLESHOOTING.md) | |

![Pit room of Duel of the Fates](docs/img/dotf_pit.jpg)
*Duel of the Fates in RendMD. Left with the light the map came with, right processed.*

![Generator room](docs/img/dotf_generator.jpg)

## Tested, and not tested
Tested: `process_map.py` from a real game folder on a map nobody had touched (`duel_theed`). Rendered offline through software OpenGL (duel maps, Tatooine, sabers, faces, switching renderers). An earlier state runs in the real game with Visual Studio builds of the exe and game. This source: the renderers and changed game files compile with MinGW. Tatooine loads offline in RendMD, plain rend2 and the classic renderer.
Not tested: the newest changes (levels of detail, wind, `npc_post`, large maps in plain rend2 and in the classic renderer) inside a running game, the MP renderer (nothing is wired up there), AMD and Intel cards, long sessions.

## Credits
- Based on OpenJK and Movie Duels SJE, licence as in `LICENSE.txt`.
- The Clone Wars and Shadow Lord saber styles follow the saber pack by **Zinney**; the pictures are not included.
- `minimp3.h` is public domain (CC0), by lieff.
