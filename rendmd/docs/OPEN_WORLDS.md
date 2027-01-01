# Open worlds

For maps of many square kilometres (made for Tatooine, 16 x 16 km). `rendmd/<map>/outdoor.cfg` switches it on. It needs the exe of this repository, and the geometry must come from your own converter: q3map2 does not write these files. `rendmd/gamedata/rendmd/tatooine` has the settings as an example, without the map.

**In plain rend2** (see BUILD_AND_INSTALL.md) an open world loads as well, with ranges, levels of detail, wide sun shadows, people and wind for cloth. It uses the map's own textures and the finished colours of colour slot 0. Times of day, air, dust and ground materials belong to RendMD.

**In the classic renderer** (`code/rd-vanilla/tr_bigworld.cpp`, single player) the same map loads too. Triangle soups of a large map stay on the graphics card (28 bytes a corner) and are drawn in one call for each shader; surfaces with a blaster's or saber's light on them still take the old way. Ranges, finer and simpler shapes, and outer walls hidden from inside work as in RendMD.
- `rmd_time` 0 day, 1 sunset, 2 night: corner colours are put together from the parts below, and the sky shader `<name>_sunset` or `<name>_night` is used if the map has one.
- `r_bigWorldRange` scales all distances, `r_bigWorld 0` draws the old way (slow, for comparison).
- Maps without the mark `52301` use it as well above a million corners. A triangle surface may now have any number of corners. Limits: 2048 lightmaps (256), 8192 models (1024), 262144 surfaces in view.
- Not in the classic renderer: figures, ships, live room lights, haze, dust.

## Settings by hand
**outdoor.cfg**
```
prefix <textures/map/>      shaders lit this way
ground <name>  boulder <name>
map <x> <y> <size>          corner and width the ground pictures cover
town <x> <y> <size> <radius>
bare <x> <y> <radius>       flat horizon here
badlands <x> <y> <reach> <x of the river>
wind <x> <y> <units a second> <gusts 0-1>
windzone <x> <y> <full> <reach> <times>
time <name> yaw pitch  sun rgb  sky rgb  zenith rgb  horizon rgb  haze rgb  density height  disc exposure  lamps stars moon pano
```
Up to four `time` lines, chosen by `rmd_time`. Wind moves mesh cloth, only out of doors.

**places.cfg** live lights in rooms: `place <name> <reach> [stops]`, `at x y z yaw`, then in the room's own directions `light`, `beam`, `steam`, `haze`; `when <time names>`.
**actors.cfg** figures: `model`, `actor`, `walk`, `speed`, `glm`. Pictures only, the game knows nothing of them.
**rides.cfg** ships and vehicles on a fixed way: `ride`, `glow`, `dust`, `noise`, `k`.
**sound.cfg** music and air by place: `layer`, `file`, `all`, `near`, `zone`, `roof`, `time`, `duck`. Long mp3 files.
`rmd_rideView <name of a ride>` shows the world through its eyes: camera droids, a seat in a ship. See SETTINGS.md.
`actors.cfg` and `rides.cfg` work on **every** map, also without `outdoor.cfg`. On such a map ships and figures take their light from `light.rmd` and `light_vol.rmd`.
The full wording of each line is at the top of the code that reads it: `tr_outdoor.cpp` (outdoor, places, actors), `rmd_rides.h`, `code/client/snd_world.cpp`.

## Entities
- `func_door`: `radius` opens it when somebody comes that near, `soundSet` may be a path.
- `npc_post`: somebody stands guard and stays calm until he or a comrade near him is hurt. `NPC_type`, `angle`, `radius` (there only while the player is that near, 4500), `wait` seconds until a fallen one is replaced (240). Hundreds are fine.

## Files a converter writes
**Ground pictures** in `rendmd/<map>/`: `sand clay gravel rock plaster` each `_a.png` (colour, height in alpha) and `_n.png` (normal xy, roughness, cavity), 1024 x 1024. `macro.png` (sky seen, horizon towards the sunset, normal xy), `splat.png` (sand, rock, salt, trodden), `wash.raw` (grey, where water ran), `town.png` (sky, distance to a wall, lamps). Sky: `stars.png`, `moon.png`, `sky_<time name>.png`.

**The bsp** (RBSP): surfaces of type 3 with light in their corners.
- colour 1: light of lamps, 9-9-9-5. colour 2: sky seen (0-255), class, lamp light at night (half float). colour 3: height over the ground in cm + 2048.
- `lightmapOrigin`: range (0 = always), class, `52301` as the mark. Classes: 0 house, 1 room, 2 thing, 3 thing in a room, 4 plant, 5 rock, 7 ground.
- `lightmapVecs`: two boxes (x, y, half width, distance), then a house number. The surface shows from the first distance to its box on, up to the second distance to its box: that is how a fine and a simple shape take turns. With a house number it is hidden while the camera is inside that house.

**rooms.bin**: `RMRO`, number n, n x 16 floats (middle, three axes divided by half their length, light, sky), n int32 house numbers, n x 4 uint32 (cells x y z, first byte), number of bytes, a bit for each half metre that is really inside.
**lamps.bin**: `RMLP`, number, 8 floats each (place, 1 when outdoors, colour, 0).
**maps/<map>.hit**: collision, described at the top of `code/qcommon/cm_big.cpp`.

## What makes it fast
Ground in three sizes, houses in two, rooms only up to 80 m, small things 24-70 m. Shadows: near ones each frame, the widest map lies round the camera and is drawn every fifth frame, without rooms and small things. A bsp must stay under 2 GB.
