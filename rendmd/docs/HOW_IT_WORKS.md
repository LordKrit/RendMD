# How it works, for programmers

Everything new sits behind `R_AAA()` (map runs in RendMD) and `R_OUT()` (open world). When both are false, stock rend2 code runs. `R_OUT_Map()` is true for an open world in any look and covers what has nothing to do with the look: ranges, small vertices, shadow distances, figures.

| file | what |
|---|---|
| `tr_aaa.cpp` | settings, `scene.cfg`, materials, loading `light.rmd`, characters, haze, temporal smoothing, bloom, blur, film curve |
| `tr_aaa_saber.inl` | blades as rods drawn per pixel, styles, clashes, sparks, cooling cuts |
| `tr_aaa_bolt.inl` | lightning: takes start and end of every `RT_ELECTRICITY` line, grows strands, forks and arcs there as rods drawn per pixel, and lights the room through free blade slots (`bladeB.w` below 0) |
| `tr_aaa_burn.inl` | what lightning leaves: soot with branches and embers where a bolt touches the world (cut to the surfaces, `R_MarkFragments`), burns on whoever is hit (`G2API_AddSkinGore`). The pictures are made at start |
| `tr_aaa_holo.inl` | holograms (the add-on's console command `holo`) as a picture over the finished shot |
| `tr_outdoor.cpp` | open worlds: sun and sky, ranges and levels of detail, rooms, wind, places, actors, rides, dust |
| `glsl/lightall.glsl`, `generic.glsl` | light and materials (`u_AAA0`), open worlds (`u_Out`), lava |
| `tr_bsp.cpp` | larger maps, 48 byte vertices for open worlds |
| `tr_abi_msvc.cpp` | lets a MinGW DLL work with a Visual Studio exe |
| `cm_big.cpp`, `snd_world.cpp` | collision and sound of open worlds (exe) |

## A frame
Shadow maps, depth, the world in linear light with reflections traced against the last frame's picture, characters lit from the light volume, sabers as rods with light and shadows, haze and lit air, temporal smoothing with motion vectors, motion and lens blur, bloom, film curve and grain.

## The baker (`bake.cpp`)
Path tracer on the bsp's own light pages: direct light, four bounces, final gather at 256, shadow edges alone at full size, then the light volume. Important lamps get rays of their own at every spot. Everything is traced twice with different rays: where the two do not agree the light is not settled yet, these spots get more rays (`ROUNDS`, 3 if left out) and only they are smoothed. The baker prints how many are left (`% of the spots not settled`). This replaced a plain smoothing that left ragged patches and single bright pixels. `LZ=lo,hi` leaves lamps outside these heights out, `QZ=lo,hi` spends a quarter of the rays outside (Duel of the Fates: `LZ=-900,2600 QZ=350,1900`). `LIST=1` prints the power of each light.

## What makes it fast
Measured with `r_speeds 100` (time of each pass) and `r_speeds 1` (draws), before and after each step, and the pictures compared pixel by pixel.
- **Maps with baked light draw no sun shadow maps.** Walls and floors ignored them already; three passes over the whole map were drawn for nothing. They only made people and models in rooms half as bright.
- **Darksaber:** its glow goes behind the blade and stays out of the bloom, the blade covers it and writes depth. Where the blade is black is kept in the alpha of `tr.bladeImage`; the last picture step takes haze, bloom and the lift of the film curve off there. The solid one (`rmd_3dSabers 1`, `fsDark`) has the outline of the game's own picture.
- **Drawn saber styles** (Clone Wars, Shadow Lord, Rebels): a swing is one white crescent along the path the blade really took (`DrawSwings`, `fsSwing`: 16 places in 84 ms, a smooth curve through them), the same for solid blades and the game's pictures. The game's own `saberBlur` is hidden for them.
- **The edge of a solid Darksaber** follows its hilt: `EdgeSide` looks for the shorter side of the emitter on the hilt's mesh, the point of the blade is on that side.
- **Holograms:** of the add-on's ten drawings only the character's own skin is kept. It goes to attachment 6 of the scene (light on it, how bright the thing is, which hologram and how it faces the camera, how far away) and writes depth. `DrawHolos` blurs that small for edge and glow and lays it over the finished picture in two draws: what comes through him, then his light. Colours and edge widths are measured on the films. Solid and flat blades in front of him are left out. Not with MSAA: there the add-on's own shells are drawn.
- **Saber shadows:** a side of a blade's shadow cube that has no part in what the camera sees is not drawn. Off on maps with mirrors or portals.
- **Haze:** the half size light in the air carries its distance in alpha, so the way up to full size reads one picture instead of two, 25 times per pixel.
- **Smoothing and the copy for the reflections are one pass** with two targets.
- Every render target has a framebuffer of its own, and uniform names are looked up once: both made the driver stop and check in every frame.
- **What is behind walls is not drawn** (`vis.rmd`, 31 Dec). A map built out of triangles is one single cluster: from the castle gate of Sojourn 2.9 million triangles were drawn, in two passes, and 0.5 million of the whole map can be seen from there in all directions together. `tools/bake_vis.cpp` finds out once what each 3 m cube of the map can see, by lines through the open space (adaptive global visibility sampling, Bittner et al. 2009); the renderer only looks up a bit per surface. Figures of `actors.cfg` that stand still have a bit as well.
- **Corners are used again:** the triangles of large maps are put in an order in which the card finds most corners still in its cache (Sander et al. 2007), 1.27 corners to work out for a triangle of Sojourn in place of 1.98. Done while the map loads, only for surfaces whose order cannot be seen.
- **Mist and fog in rooms** look at the noise up to 108 times along a ray. Now at half size, with the way up to full size by depth; dots without a neighbour at their depth are still worked out in full, and nothing is looked up under the mist. The noise is a small 3D picture with the same numbers the shader worked out before.
- **GI mode** (31 Dec, measured step by step with `rmd_filmTimes 1`, in software OpenGL: its own share of a frame about half of what it was):
  - *Blur behind the figure* stops at the radius from which nothing can reach a point any more. In sharp places that is at once, not after 72 looks. Same picture.
  - *Beams*: 12 steps a ray instead of 32 (the smoothing over time sees all of them within a few frames), lamps a ray sees nothing of are left out, smoothing at half size and then four looks by depth instead of 25 at full size.
  - *Lamps on walls and floors*: first the question whether a point lies in anybody's shadow picture, only then the sums. Lamps that bring less than 8 % to a person get fewer samples, under 0.3 % none.
  - *Shadow pictures of the room* are drawn again only while doors or things move (`FilmMoved`), one lamp a frame, and now and then to be sure. Those of the people: lamps under 10 % every other frame, under 1.5 % none.
  - Recordings (`film_still`, `film_render`) keep every sample and every shadow picture.
- The room loop in the shader runs only on maps with a dimmed room (`dim` other than 1). Rays for reflections stop at roughness 0.545 (they faded out at 0.56).

## Traps we fell into
- Stock rend2, `R_FindLightmaps`: unused lightmap slots (-3) read in front of `tr.lightmaps`; if that memory is zero the whole map falls back to vertex light. Fixed here.
- `R_CreateImage` makes textures with fixed storage. Delete and create the GL texture again for other formats.
- `vid_restart` hands the ghoul2 list from one renderer DLL to the next. Renderers may have another number of slots, `G2_API.cpp` translates.
- libstdc++ keeps a DLL loaded once a `thread_local` with a destructor was used. `tr_abi_msvc.cpp` prevents it, or a renderer change loads the old one again.
- The game knows the renderer by its name: it must contain `rend2` or `REND_LOOK_NAME` (`rend_name.h`, now `RendMD9`).
- Files in `shared/` compile twice: as C++ for single player (`SP_GAME`, `REND2_SP`) and as C for multiplayer. What only single player has goes inside `#ifdef SP_GAME`; what plain rend2 must not get goes inside `#ifdef REND2_RENDMD`.
- A light direction of a vertex must never be zero: it is packed in 10 bits a part, which have no zero, so it comes back as light out of one fixed corner of the world (white trees, slopes black in one half). Large maps give the normal, bent upwards.
- The plastic look of characters came from bumps made of painted shading (`r_genNormalMaps`), one shine for all materials, and old environment stages.
- A map whose light is all in its corners (no light pages) came with pictures that were not linear: `R_LoadLightmaps` leaves early there. Such maps looked washed out until 31 December 2026.
- `Q_max` and `Q_min` are macros: `Q_max(1.0f, VectorNormalize(v))` normalizes twice and always gives 1.
- Software Vulkan (lavapipe) crashes when `GALLIUM_OVERRIDE_CPU_CAPS` or `LP_NATIVE_VECTOR_WIDTH=128` limits it. With 256 it traces rays under Wine, slowly, and the whole film mode can be tested without a graphics card.

## Faces and hands whose picture has another name
The material of a character's picture is guessed from its file name. "sidious3" or "chance7" say nothing, and such faces were given the threads of cloth. Now the surface counts as well: a picture that is only on heads or hands (`R_AAA_BareSurface`, by the .skin file or the model) is skin.
