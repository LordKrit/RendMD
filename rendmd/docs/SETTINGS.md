# Settings

In the game: Settings > Graphics, with RendMD as the renderer. The rows under "RendMD: more settings" at the end of the list come from `tools/menu.py`, the others are the game's own. Looks in the console: `exec rmd_fast` (default), `exec rmd_high`.

Both looks leave solid 3D blades and saber shadows off, because those cost the most. The rest of the table shows what a new player starts with. When the looks get a new version (`rmd_looks` in their files), the next start sets the look's values over saved ones once.

"map" = works from the next map load on.

| cvar | default | |
|---|---|---|
| `rmd_enable` | 1 | map. The whole path. 2 = also when the renderer has another name than RendMD |
| `rmd_reflections` | 0.85 | strength of traced reflections, 0 = reflection pictures only |
| `rmd_reflectionSteps` | 8 | 8-48, finer costs frame rate |
| `rmd_reflectionDistance` | 1800 | how far reflections reach |
| `rmd_contactShadows` | 0 | small shadows where things touch |
| `rmd_lights` | 9 | brightness of the map's glowing textures |
| `rmd_sabers` | 5 | brightness of blades |
| `rmd_saberLight` | 1 | light of sabers and shots on the room |
| `rmd_filmLight` | 1 | map. Use the map's traced light and room colours |
| `rmd_characterLight` | 1.5 | light on characters over the room they stand in |
| `rmd_characterFill` | 1 | the least light on people: in a dark room they keep a soft key light, as on a film set. 0 = none, 2 = a lot |
| `rmd_characterShadows` | 0.8 | soft shadows of characters |
| `rmd_characterDetail` | 1 | threads in cloth, pores in skin, grain in leather and uneven gloss, so that characters do not look like plastic. A mirror finish stays one: where the roughness picture is under about 0.1, no uneven gloss is added. 0 = off |
| `rmd_wrinkles` | 1 | wrinkles that come and go with the expression on heads with Face9 bones: lines on the forehead where a brow lifts, between the brows when they knit, beside the eyes and from nose to mouth with a smile; and the shadow of the lid on the eye. Up to 2. 0 = none |
| `rmd_taa` | 0 | smooth edges over several frames |
| `rmd_bloom` | 0.05 | glow around bright things |
| `rmd_motionBlur` | 0 | 1 = the shutter is open the whole frame |
| `rmd_lensBlur` | 0 | for screenshots and filming, 1 = normal |
| `rmd_lensFocus` | 0 | distance in units, 0 = automatic |
| `rmd_fog` | 0.4 | haze |
| `rmd_scatter` | 0.5 | sabers and shots light the air |
| `rmd_exposure` | 0 | stops |
| `rmd_contrast` | 1.08 |  |
| `rmd_saturation` | 1.04 |  |
| `rmd_vignette` | 0.25 | darker corners |
| `rmd_grain` | 0 | film grain |
| `rmd_debug` | 0 | 1 motion, 2 bloom, 3 no haze, 4 what reflection rays find, 5 direction of the baked light, 6 baked light |
| `rmd_materials` | 1 | map. Material pictures |
| `rmd_msaa` | 0 | map. MSAA as well as rmd_taa |
| `rmd_allMaps` | 1 | map. Maps without own data too |
| `rmd_3dSabers` | 0 | solid blades, 0 = the game's pictures |
| `rmd_saberStyle` | 0 | 0 follows the saber menu, 1-9 the films, 10 BetterSabers, 11 Clone Wars, 12 Shadow Lord, 13 Clone Wars rough, 14 Rebels. 11 to 14 are animated series: slim, a needle point, a tight halo laid over the finished picture, as the game's flat blades look. They look the same in dark and bright rooms, do not fog the air and light the room less than the film styles |
| `rmd_saberWidth` | 1 |  |
| `rmd_saberGlow` | 1 |  |
| `rmd_saberBlur` | 1 | the white shape of a swing: everything the blade passed while the shutter was open (1/48 s), 2 = twice as long, 0 = a stiff blade. Only solid blades have it, and the Darksaber in every version (black with a white glow) |
| `rmd_saberTrail` | 0 | a coloured streak behind the white fan, 0-2. The films have none |
| `rmd_saberStroke` | 0 | 0 the blade blurs like film (Clone Wars and Shadow Lord blades have Zinney's strokes), 1 Zinney's Clone Wars stroke behind every blade, 2 his Shadow Lord stroke |
| `rmd_saberReach` | 260 | how far a blade lights the room |
| `rmd_saberShadows` | 0 | blades with real shadows, 0-4 |
| `rmd_mapFog` | 2.2 | how thin the map's own fog is over dark things |
| `rmd_mapFogColor` | 1.6 | colour of that fog, 2.2 = exact, lower = paler |
| `rmd_clash` | 1 | flash where blades meet |
| `rmd_lightning` | 1 | force lightning and sparks as real 3D bolts that fork, hit and light the room. 0 = the game's flat lines |
| `rmd_lightningStyle` | 1 | 1 Revenge of the Sith: a few violet blue bolts. 2 Return of the Jedi: fewer and thicker, cyan. 3 Battlefront II: a bundle of many, blue |
| `rmd_lightningSize` | 1 | how thick the bolts are |
| `rmd_lightningGlow` | 1 | the coloured glow around them |
| `rmd_lightningLight` | 1 | the light they throw on the room. 0 = none |
| `rmd_lightningSparks` | 1 | sparks where it hits. 0 = none |
| `rmd_lightningMarks` | 1 | what it burns into walls, floors and people, how dark (up to 2). 0 = the small random marks of the game |
| `rmd_lightningMarksTime` | 45 | seconds the marks stay on walls and floors |
| `rmd_faces` | 0 | map. Skin, eyes and hair |
| `rmd_heat` | 0.6 | shimmer over lava and hot sand, embers |
| `rmd_dust` | 1 | open worlds: wind, whirlwinds, plumes, 0-2 |
| `rmd_glare` | 1 | open worlds: the suns dazzle, 0-2 |
| `rmd_time` | 0 | open worlds: time of day by number (Tatooine: 0 day, 1 sunset, 2 night) |
| `rmd_vis` | 1 | maps with `vis.rmd`: 0 draws what is behind walls as well, to compare. Not saved |
| `rmd_lod` | 1 | open worlds: scales the distances where simpler shapes take over, 0.25-4 |
| `rmd_shadowFar` | 13000 | map. Open worlds: reach of sun shadows |
| `rmd_roomLights` | 1 | lamps of a room: 0 out, 1 on, between = dimmed. At once, fades in a third of a second. Only on maps with `light_off.rmd`. Not kept, every map starts with 1. `exec lights_off`, `exec lights_on`, `bind <key> "toggle rmd_roomLights"` |
| `rmd_actors` | 1 | open worlds: how far people and vehicles are seen, 0 none |
| `rmd_rideView` | off | the picture of something on its way in `rides.cfg`, by its name (the camera droids of the Senate: `cam1` to `cam4`). Any other word: your own view |
| `rmd_rideAim` | 0 | 1: it follows what your own camera looks at, `rmd_rideFocus` (80) units ahead of it. 0: it looks where its nose points |
| `rmd_rideFov`, `rmd_rideEye` | 45, 14 | width of that picture in degrees, how far the lens sits in front of the middle |

The bolts end at whoever stands in the way. A game can also show lightning that somebody catches ([Catching lightning](LIGHTNING_CATCH.md)): an `RT_ELECTRICITY` entity with `saberLength` -7000 - energy (0 to 1) is a ball of it in his hands, -8000 - energy the shockwave he throws back. `shaderTime` is the radius, for the wave `shaderTexCoord[0]` how much of its time is over and `axis[0]` where it goes.

RendMD needs `r_hdr 1` and `r_depthPrepass 1` (the defaults). Without them it stays off.

**Slow?** In this order: `exec rmd_fast`, `rmd_reflectionSteps 8`, `rmd_saberShadows 0`, a smaller `r_shadowMapSize`. In open worlds also `rmd_shadowFar 6000`, `rmd_lod 0.7`, `rmd_actors 0.5`.

## Film mode
`rmd_film` and everything that belongs to it: [FILM.md](FILM.md).
