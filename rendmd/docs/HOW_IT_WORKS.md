# How it works, for programmers

Everything new sits behind `R_AAA()` (map runs in RendMD) and `R_OUT()` (open world). When both are false, stock rend2 code runs. `R_OUT_Map()` is true for an open world in any look and covers what has nothing to do with the look: ranges, small vertices, shadow distances, figures.

| file | what |
|---|---|
| `tr_aaa.cpp` | settings, `scene.cfg`, materials, loading `light.rmd`, characters, haze, temporal smoothing, bloom, blur, film curve |
| `tr_aaa_saber.inl` | blades as rods drawn per pixel, styles, clashes, sparks, cooling cuts |
| `tr_outdoor.cpp` | open worlds: sun and sky, ranges and levels of detail, rooms, wind, places, actors, rides, dust |
| `glsl/lightall.glsl`, `generic.glsl` | light and materials (`u_AAA0`), open worlds (`u_Out`), lava |
| `tr_bsp.cpp` | larger maps, 48 byte vertices for open worlds |
| `tr_abi_msvc.cpp` | lets a MinGW DLL work with a Visual Studio exe |
| `cm_big.cpp`, `snd_world.cpp` | collision and sound of open worlds (exe) |

## A frame
Shadow maps, depth, the world in linear light with reflections traced against the last frame's picture, characters lit from the light volume, sabers as rods with light and shadows, haze and lit air, temporal smoothing with motion vectors, motion and lens blur, bloom, film curve and grain.

## The baker (`bake.cpp`)
Path tracer on the bsp's own light pages: direct light, four bounces, final gather at 256, shadow edges alone at full size, smoothing within a plane, then the light volume. `LZ=lo,hi` leaves lamps outside these heights out, `QZ=lo,hi` spends a quarter of the rays outside (Duel of the Fates: `LZ=-900,2600 QZ=350,1900`). `LIST=1` prints the power of each light.

## Traps we fell into
- Stock rend2, `R_FindLightmaps`: unused lightmap slots (-3) read in front of `tr.lightmaps`; if that memory is zero the whole map falls back to vertex light. Fixed here.
- `R_CreateImage` makes textures with fixed storage. Delete and create the GL texture again for other formats.
- `vid_restart` hands the ghoul2 list from one renderer DLL to the next. Renderers may have another number of slots, `G2_API.cpp` translates.
- libstdc++ keeps a DLL loaded once a `thread_local` with a destructor was used. `tr_abi_msvc.cpp` prevents it, or a renderer change loads the old one again.
- The game knows the renderer by its name: it must contain `rend2` or `REND_LOOK_NAME` (`rend_name.h`, now `RendMD9`).
- Files in `shared/` compile twice: as C++ for single player (`SP_GAME`, `REND2_SP`) and as C for multiplayer. What only single player has goes inside `#ifdef SP_GAME`; what plain rend2 must not get goes inside `#ifdef REND2_RENDMD`.
- A light direction of a vertex must never be zero: it is packed in 10 bits a part, which have no zero, so it comes back as light out of one fixed corner of the world (white trees, slopes black in one half). Large maps give the normal, bent upwards.
- The plastic look of characters came from bumps made of painted shading (`r_genNormalMaps`), one shine for all materials, and old environment stages.
