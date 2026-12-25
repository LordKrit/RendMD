# Building and installing

## Build (Windows, Visual Studio)
Use CMake and a Visual Studio with C++. `MovieDuels-SJE-SP+MP-Master.bat` makes the projects for Visual Studio 2026; for another version run CMake yourself:

```
cmake -S . -B build -A x64
cmake --build build --config Release --target MovieDuels-rdsp-rend2_x86_64 MovieDuels-SP.x86_64 MovieDuels-gamex86_64
```

| target | why |
|---|---|
| `MovieDuels-rdsp-rend2_x86_64` | the renderer. Enough for sabers, faces, processed maps |
| `MovieDuels-SP.x86_64` | large maps, `.hit` collision, `sound.cfg`, engines of rides |
| `MovieDuels-gamex86_64` | door keys, `npc_post` |
| `MovieDuels-rdsp_x86_64` | the classic renderer with large maps, single player. Optional |

The renderer also builds with MinGW-w64 (the DLLs we tested were built that way). `tr_abi_msvc.cpp` and the `__MINGW32__` parts make such a DLL fit an exe from Visual Studio, and do nothing otherwise. The exe and the game are built with Visual Studio.

MinGW: link the renderer DLL with `-static`. Without it the DLL asks for `libwinpthread-1.dll` and the game cannot load it (check with `objdump -p <dll> | grep "DLL Name"`: only KERNEL32, msvcrt and OPENGL32).

`bake.exe` for the tools: `g++ -O3 -ffast-math -std=c++17 -static -o bake.exe bake.cpp -lpthread`

## Install
Keep copies of the files you replace.

1. Copy the renderer to `GameData/MovieDuels-RendMD-rend2_x86_64.dll`. **The name must contain `rend2`**, the game checks it. The normal renderers stay as they are.
   - **Plain rend2 with the larger map limits:** copy the same DLL a second time as `MovieDuels-rdsp-rend2_x86_64.dll` (keep the old one). The look follows the name: with `RendMD` in the name of the renderer it is RendMD, under any other name it is rend2 without the RendMD look, and open worlds such as Tatooine load in it. `rmd_enable 2` forces the RendMD look under any name.
   - **Classic renderer with large maps:** build `MovieDuels-rdsp_x86_64` with Visual Studio and replace the file of that name.
2. Copy `rendmd/gamedata/RendMD.bat` to `GameData`.
3. Make a pk3 (a zip with another ending) from `gfx`, `rendmd/leave_alone.cfg` and the `.cfg` files in `rendmd/gamedata`, name it `z_RendMD.pk3`, and put it in `GameData/MD`. For the settings pages run `python menu.py <folder with setup.menu and ingamesetup.menu from the MD pk3> <pk3 folder>/ui` and add the result.
4. Copy `rendmd/gamedata/MD/*.pk3` to `GameData/MD`: baked light and materials for Duel of the Fates and Mustafar.
5. Start with `RendMD.bat`. The normal launcher always starts the normal renderer.

In the console `RendMD: on for <map>, with its own light` means that everything was found.

The renderer, exe and game share structures (`refimport_t`, `refexport_t`, `refEntity_t`, `CGhoul2Info`). Build all three from the same source, or test well: this source is Update 9, 23 December 2026.
