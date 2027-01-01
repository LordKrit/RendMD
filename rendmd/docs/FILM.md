# GI mode (film mode)

`rmd_film 1` (settings: **GI mode**) films a map with the light it already has. No lamp is hung up in front of the camera: every lamp is one of the map, at the place where you see it. It is made for filming and for pictures, it costs frame rate, and with 0 nothing of it runs.

- **People are lit by the lamps of the room.** The baked light of a map knows for people only how bright it is round them. Here the eight lamps that matter most at this spot shine on them one by one: a bright side, a dark side, highlights, light in the eyes, soft shadows on themselves. What a lamp gives is taken out of the old light, so nobody is brighter than the room.
- **Their shadows fall on the floor and the walls**, away from the lamp that makes them, sharp at the feet and soft further away. The map keeps its baked light, only this lamp's share is taken away.
- **Beams** of these lamps in the air, with the shadows of the people in them.
- **Rays** (`rmd_filmRays`) on graphics cards with ray tracing (NVIDIA RTX, AMD RX 6000 and later, Intel Arc): the light that comes back from walls, carpets and other people, darker floor where somebody stands close, mirrors that show the real room. OpenGL cannot do that, so a Vulkan device works beside it. Without such a card everything else works all the same.
- **Lens and film**: depth of field with the oval blur of film lenses behind the figure (`rmd_filmBlurFar`) and, if you want it, in front of it (`rmd_filmBlurNear`), glow, halation, grain, colour of shadows and lights. Black bars only if you want them (`rmd_filmBars`).
- **Renders** (`film_still`, `film_render`): every picture is the mean of many samples with real motion blur and a real lens.

![The entrance of the Jedi Temple, without and with GI mode](img/gi_temple.jpg)

![Duel of the Fates in GI mode: hangar and generator](img/gi_dotf.jpg)

## Quick start
```
rmd_film 1
film_look next          auto, cinema, dust, cold, warm, dark, clean
film_still obiwan       one picture, 128 samples: films/obiwan.png
film_render scene1 10   ten seconds: films/scene1/00001.png ...
```
The pictures are in `Documents\My Games\MovieDuels-UD9\MD\films`. `film_to_video.bat scene1` makes a video of them (needs ffmpeg), with a sound file if you name one: `film_to_video.bat scene1 24 scene1.wav`. The renderer cannot record sound.

## The lamps of a map: lamps.cfg
`rendmd/<map>/lamps.cfg`, made from what the light of the map was baked with:
```
python prep.py <map> <profile> scene.bin
python lamps.py scene.bin rendmd/<map>/lamps.cfg
```
| line | |
|---|---|
| `lamp x y z  nx ny nz  size  r g b  [1]` | a square of that edge length that shines along n, brightness as in the baker's profile. 1 at the end: there is no lamp to see at this place, so the air round it does not glow |
| `sun <yaw> <pitch>  r g b  [soft]` | the sun or the moon |

`windows` in the profile (`[x,y,z, nx,ny,nz, size]`) are openings the sky shines through: people get a soft bright side towards them.

A map without that file works too: its glowing surfaces are the lamps, as bright as the light grid says it is in front of them.

## Film sets
`rmd_studio` (grey studio with grey ball, chrome ball and colour chart: softbox, three_point, dark, fire, hologram, sun) and `rmd_stage` (dark temple hall with columns, rubble, fire bowls and a hole in the ceiling: `temple`, `rim`, `siege`) are built round lamps of their own. These stand in the set's `film.cfg` as `light` lines.

![Studio with ray tracing](img/film_studio.jpg)

![The dark stage](img/film_stage.jpg)

`rmd_characterDetail` 0 and 1:

![Without and with character detail](img/character_detail.jpg)

## film.cfg
`rendmd/<map>/film.cfg`, then `rendmd/film.cfg` for every map. The same lines work in the console after `film`.

| line | |
|---|---|
| `look <name>` | begins a look. Without `light` lines it is lit by the lamps of the map |
| `map <people> <shadows> <beams>` | how strong the lamps of the map are on people, in their shadows, in the air. 1 = as they are |
| `house <rooms> [sky]` | how much of the map's own light stays, 0-1 |
| `light <name> x y z  tx ty tz  r g b  power` | (sets) a lamp at x y z that shines at t. Power 1 lights a white wall at t white, however far away the lamp is |
| ... `angle 50` `soft 0.35` | width of its cone in degrees, and how much of that fades out |
| ... `size 8` `square` | half its width in units (a figure is 64 high). Big lamps make soft shadows |
| ... `haze 1` `flicker 0` `noshadow` `off` | its share in the haze, fire |
| `haze <density> <floor z> <fall-off> <forward> <r g b> <clouds> [wind]` | density 0.0002 thin, 0.0006 thick; forward 0-0.9: brighter against the light; r g b: glow of its own |
| `lens <f-stop> <focus> <oval> <glow> <halation> <streaks> <fringe>` | f-stop 0 = everything sharp, 1.8 shallow; focus 0 = the figure; oval 1.5 like film lenses |
| `rays <bounce> <mirrors>` | how much of the traced light is used, 1 = as in nature |
| `grade <stops> <auto> <contrast> <saturation> <shadow r g b> <light r g b> <grain> <vignette> <bars>` | auto 1 = the brightness follows the picture; lit by the map it is always as bright as the map was made, stops go on top; bars 2.39, 0 = none, only with `rmd_filmBars 1` |

## Settings
| cvar | default | |
|---|---|---|
| `rmd_film` | 0 | on, off. Works at once |
| `rmd_filmLook` | | the look picked in the menu |
| `rmd_filmBars` | 0 | black bars: 0 none, 1 as wide as the look says, or a number like 1.85 |
| `rmd_filmBlurNear` | 0 | depth of field in front of the figure: 0 sharp, 1 as the look says, 2 twice as much |
| `rmd_filmBlurFar` | 1 | the same behind it. Both 0: everything is sharp. Renders use a real lens when both are 1 |
| `rmd_filmRays` | 1 | 0 never, 1 only for `film_still` and `film_render`, 2 always |
| `rmd_filmQuality` | 2 | 1 fast, 3 best: steps through the haze, samples of soft shadows, rays for each point |
| `rmd_filmTimes` | 0 | 1 prints every two seconds what each step costs the graphics card, in milliseconds (shadows, picture, lamps, beams, blur...). Works with `rmd_film 0` too, to compare |
| `rmd_filmShadows` | 8 | how many lamps throw shadows |
| `rmd_filmShadowSize` | 2048 | width of their shadow maps; map load |
| `rmd_filmTune` | 0 | for work on the shaders: reads `glsl/aaa_film*.glsl`, `film_look reload` reads them again |

`film_render <name> [seconds] [pictures a second, 24] [shutter in degrees, 180]`: without seconds it runs until `film_stop`. The game takes steps of a thousandth of a second, so 24 pictures a second with a 180 degree shutter are 21 samples each. Every sample looks through another spot of the lens. `film_still <name> [samples]` stops the game while the picture gets better. `rmd_msaa` must be 0.

## For programmers
`tr_film.inl` looks, console, lamps of sets and their shadow views; `tr_film_map.inl` the lamps of the map: which eight, their shadow maps (the room once, the people every frame), and what of the light grid they replace; `tr_film_glsl.inl` shaders; `tr_film_draw.inl` the passes and the recording; `tr_film_scene.inl` the scene for the rays; `tr_film_rays.cpp` Vulkan, knows nothing of the renderer; `rt/film_rays.comp` the ray shader (after a change: `glslangValidator -V --target-env vulkan1.2 --vn film_rays_spv -o film_rays_spv.h film_rays.comp`). `lib/vulkan` holds the Khronos headers; no Vulkan SDK is needed, `vulkan-1.dll` is loaded when the rays start.

The lit pass (`lightall.glsl`) writes two more pictures while the film mode is on: colour + roughness, and normal + metal + kind (1 skin, 2 hair, 3 eye, 4 cloth, 5 lacquered armour). The lamps are added on the whole picture after that; on the room only what the people keep from it is taken away (blend one, source alpha). `rmd_debug 7` shows the colour, 8 roughness, metal and cavities, 9 normals, 10 kinds.

For the rays the characters are skinned on the processor, with their cloth where it is, and copied through main memory together with the buffers.

`rendmd/tools/studio` makes both sets with all their pictures: `python sets.py <folder>`. `bsp.py` in it writes maps without Radiant.
