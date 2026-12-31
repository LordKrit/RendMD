# Film mode

`rmd_film 1` (settings: Film mode) turns the game into a film set. It is made for filming, not for playing: it costs frame rate, and with 0 nothing of it runs.

- **Lamps** like on a set, up to 8: key, rim, fill. Each has a size, so shadows are sharp where things touch and soft further away. They light the room, the figures and the air.
- **Haze** that carries their light: beams with the shadows of the figures in them, drifting clouds of dust, thicker near the ground. Sabers, shots and flames glow in it.
- **Materials**: skin with a soft warm edge to the shadow, cloth that catches light at its rim, lacquer over black armour, hair, wet eyes.
- **Lens and film**: depth of field with the oval blur of film lenses, glow, halation (the red seam around bright light on film), blue streaks, grain, colour of shadows and lights, 2.39 bars.
- **Rays** (`rmd_filmRays`): on graphics cards with ray tracing (NVIDIA RTX, AMD RX 6000 and later, Intel Arc) the light bounces, mirrors show the real room, and shadows are traced. OpenGL cannot do that, so a Vulkan device works beside it. Without such a card everything else works all the same.
- **Renders** (`film_still`, `film_render`): every picture is the mean of many samples with real motion blur and a real lens.

![Studio with ray tracing](img/film_studio.jpg)

![The dark stage](img/film_stage.jpg)

![Haze with the shadow of the figure](img/film_haze.jpg)

`rmd_characterDetail` 0 and 1:

![Without and with character detail](img/character_detail.jpg)

## Quick start
```
map rmd_studio          grey studio with grey ball, chrome ball and colour chart
rmd_film 1
film_look next          softbox, three_point, dark, fire, hologram, sun, then the looks for every map
film_still vader        one picture, 128 samples: films/vader.png
film_render scene1 10   ten seconds: films/scene1/00001.png ...
```
The pictures are in `Documents\My Games\MovieDuels-UD9\MD\films`. `film_to_video.bat scene1` makes a video of them (needs ffmpeg), with a sound file if you name one: `film_to_video.bat scene1 24 scene1.wav`. The renderer cannot record sound.

`rmd_stage` is a dark temple hall with columns, rubble, fire bowls and a hole in the ceiling. Its looks: `temple`, `rim`, `siege`. On every other map: `auto`, `vader`, `fire`, `moon`, `duel`, `hologram`, `sunset`, `portrait`, `clean`; their lamps go along with the figure the camera looks at.

## Lamps in the game
```
film                                   lists the lamps of this look
film light key here power 3            a lamp where the camera is, shining where it looks
film light rim 150 -80 120 0 0 30 0.7 0.86 1 5 camera angle 40 size 8
film light key power 2.5               changes one thing
film light key off      film light key del
film_save                              keeps this look for this map: rendmd/<map>/film.cfg
```

## film.cfg
`rendmd/<map>/film.cfg`, then `rendmd/film.cfg` for every map. The same lines work in the console after `film`.

| line | |
|---|---|
| `look <name>` | begins a look |
| `house <rooms> [sky]` | how much of the map's own light stays, 0-1 |
| `light <name> x y z  tx ty tz  r g b  power` | a lamp at x y z that shines at t. Power 1 lights a white wall at t white, however far away the lamp is |
| ... `angle 50` `soft 0.35` | width of its cone in degrees, and how much of that fades out |
| ... `size 8` `square` | half its width in units (a figure is 64 high). Big lamps make soft shadows |
| ... `haze 1` `flicker 0` `noshadow` `off` | its share in the haze, fire |
| ... `target` / `camera` | both points are counted from the figure the camera looks at. `camera` turns with the camera: x is away from it, y to its left. In small rooms the lamp moves in front of the wall |
| `haze <density> <floor z> <fall-off> <forward> <r g b> <clouds> [wind]` | density 0.0002 thin, 0.0006 thick; forward 0-0.9: brighter against the light; r g b: glow of its own |
| `lens <f-stop> <focus> <oval> <glow> <halation> <streaks> <fringe>` | f-stop 0 = everything sharp, 1.8 shallow; focus 0 = the figure; oval 1.5 like film lenses |
| `rays <bounce> <mirrors>` | how much of the traced light is used, 1 = as in nature |
| `grade <stops> <auto> <contrast> <saturation> <shadow r g b> <light r g b> <grain> <vignette> <bars>` | auto 1 = the brightness follows the picture; bars 2.39, 0 = none |

## Settings
| cvar | default | |
|---|---|---|
| `rmd_film` | 0 | on, off. Works at once |
| `rmd_filmLook` | | the look picked in the menu |
| `rmd_filmRays` | 1 | 0 never, 1 only for `film_still` and `film_render`, 2 always |
| `rmd_filmQuality` | 2 | 1 fast, 3 best: steps through the haze, samples of soft shadows, rays for each point |
| `rmd_filmShadows` | 8 | how many lamps throw shadows |
| `rmd_filmShadowSize` | 2048 | width of their shadow maps; map load |
| `rmd_filmTune` | 0 | for work on the shaders: reads `glsl/aaa_film*.glsl`, `film_look reload` reads them again |

`film_render <name> [seconds] [pictures a second, 24] [shutter in degrees, 180]`: without seconds it runs until `film_stop`. The game takes steps of a thousandth of a second, so 24 pictures a second with a 180 degree shutter are 21 samples each. Every sample looks through another spot of the lens. `film_still <name> [samples]` stops the game while the picture gets better. `rmd_msaa` must be 0.

## For programmers
`tr_film.inl` looks, console, lamps and their shadow views; `tr_film_glsl.inl` shaders; `tr_film_draw.inl` the passes and the recording; `tr_film_scene.inl` the scene for the rays; `tr_film_rays.cpp` Vulkan, knows nothing of the renderer; `rt/film_rays.comp` the ray shader (after a change: `glslangValidator -V --target-env vulkan1.2 --vn film_rays_spv -o film_rays_spv.h film_rays.comp`). `lib/vulkan` holds the Khronos headers; no Vulkan SDK is needed, `vulkan-1.dll` is loaded when the rays start.

The lit pass (`lightall.glsl`) writes two more pictures while the film mode is on: colour + roughness, and normal + metal + kind (1 skin, 2 hair, 3 eye, 4 cloth, 5 lacquered armour). The lamps are added on the whole picture after that. `rmd_debug 7` shows the colour, 8 roughness, metal and cavities, 9 normals, 10 kinds.

For the rays the characters are skinned on the processor, with their cloth where it is, and copied through main memory together with the buffers.

`rendmd/tools/studio` makes both sets with all their pictures: `python sets.py <folder>`. `bsp.py` in it writes maps without Radiant.
