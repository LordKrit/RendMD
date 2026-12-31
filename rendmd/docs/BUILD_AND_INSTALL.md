# Building and installing

## Build (Windows, Visual Studio)
Use CMake and a Visual Studio with C++. `MovieDuels-SJE-SP+MP-Master.bat` makes the projects for Visual Studio 2026; for another version run CMake yourself:

```
cmake -S . -B build -A x64
cmake --build build --config Release --target MovieDuels-rdsp-RendMD9_x86_64 MovieDuels-SP.x86_64 MovieDuels-gamex86_64
```

| target | why |
|---|---|
| `MovieDuels-rdsp-RendMD9_x86_64` | the renderer. Enough for sabers, faces, processed maps |
| `MovieDuels-SP.x86_64` | large maps, `.hit` collision, `sound.cfg`, engines of rides |
| `MovieDuels-gamex86_64` | door keys, `npc_post` |
| `MovieDuels-rdsp_x86_64` | the classic renderer with large maps, single player. Optional |

The renderer also builds with MinGW-w64 (the DLLs we tested were built that way). `tr_abi_msvc.cpp` and the `__MINGW32__` parts make such a DLL fit an exe from Visual Studio, and do nothing otherwise. The exe and the game are built with Visual Studio.

MinGW: link the renderer DLL with `-static`. Without it the DLL asks for `libwinpthread-1.dll` and the game cannot load it (check with `objdump -p <dll> | grep "DLL Name"`: only KERNEL32, msvcrt and OPENGL32).

`bake.exe` for the tools: `g++ -O3 -ffast-math -std=c++17 -static -o bake.exe bake.cpp -lpthread`

## Install
Keep copies of the files you replace.

Start from a game with Update 9 of 30 December 2026 (Build 18): its `Update9.pk3` has the lava picture, the looks and the settings page. The project is C++20 since then: delete an old build folder and run CMake again.

1. Copy `MovieDuels-rdsp-RendMD9_x86_64.dll` to `GameData`, over the one that came with the update.
   - **Plain rend2 with the larger map limits:** copy the same DLL a second time as `MovieDuels-rdsp-rend2_x86_64.dll` (keep the old one). The look follows the name: with `RendMD` in the name of the renderer it is RendMD, under any other name it is rend2 without the RendMD look, and open worlds such as Tatooine load in it. `rmd_enable 2` forces the RendMD look under any name.
   - **Classic renderer with large maps:** build `MovieDuels-rdsp_x86_64` with Visual Studio and replace the file of that name.
2. Large maps, room sounds, door keys, sentries and hover cars need `MovieDuels-SP.x86_64.exe` and `MovieDuels-gamex86_64.dll` from this source as well.
3. Optional, more RendMD rows in the settings: `python menu.py <ui/settings/graphics.menu from Update9.pk3> <new folder>/ui/settings/graphics.menu`. Pack the result with the `.cfg` files `lights_*` and `tatooine_*` from `rendmd/gamedata` as `z_RendMD.pk3` (a zip with another ending) and put it in `GameData/MD`.
4. Copy `rendmd/gamedata/MD/*.pk3` to `GameData/MD`: baked light and materials for Duel of the Fates and Mustafar.
5. Start the launcher with Renderer: RendMD, or `rendmd/gamedata/RendMD.bat`.

An older `MovieDuels-RendMD-rend2_x86_64.dll` can go. It does not fit the new game.

In the console `RendMD9: on for <map>, with its own light` means that everything was found.

The renderer, exe and game share structures (`refimport_t`, `refexport_t`, `refEntity_t`, `CGhoul2Info`). Build all three from the same source, or test well: this source is Update 9, Build 18 of 30 December 2026.
