# Settings

In the game: Setup > Rend2 > pages "RendMD" and "RendMD Sabers" (made by `tools/menu.py`). Presets in the console: `exec rmd_fast`, `exec rmd_high` (default), `exec rmd_film`.

"map" = works from the next map load on.

| cvar | default | |
|---|---|---|
| `rmd_enable` | 1 | map. The whole path. 2 = also when the renderer has another name than RendMD |
| `rmd_reflections` | 0.85 | strength of traced reflections, 0 = reflection pictures only |
| `rmd_reflectionSteps` | 24 | 8-48, finer costs frame rate |
| `rmd_reflectionDistance` | 1800 | how far reflections reach |
| `rmd_contactShadows` | 0.75 | small shadows where things touch |
| `rmd_lights` | 9 | brightness of the map's glowing textures |
| `rmd_sabers` | 5 | brightness of blades |
| `rmd_saberLight` | 1 | light of sabers and shots on the room |
| `rmd_filmLight` | 1 | map. Use the map's traced light and room colours |
| `rmd_characterLight` | 1.5 | light on characters over the room they stand in |
| `rmd_characterShadows` | 0.8 | soft shadows of characters |
| `rmd_taa` | 1 | smooth edges over several frames |
| `rmd_bloom` | 0.05 | glow around bright things |
| `rmd_motionBlur` | 0.5 | 1 = the shutter is open the whole frame |
| `rmd_lensBlur` | 0 | for screenshots and filming, 1 = normal |
| `rmd_lensFocus` | 0 | distance in units, 0 = automatic |
| `rmd_fog` | 1 | haze |
| `rmd_scatter` | 1 | sabers and shots light the air |
| `rmd_exposure` | 0 | stops |
| `rmd_contrast` | 1.08 |  |
| `rmd_saturation` | 1.04 |  |
| `rmd_vignette` | 0.25 | darker corners |
| `rmd_grain` | 0.35 | film grain |
| `rmd_debug` | 0 | 1 motion, 2 bloom, 3 no haze, 4 what reflection rays find, 5 direction of the baked light, 6 baked light |
| `rmd_materials` | 1 | map. Material pictures |
| `rmd_msaa` | 0 | map. MSAA as well as rmd_taa |
| `rmd_allMaps` | 1 | map. Maps without own data too |
| `rmd_3dSabers` | 1 | solid blades, 0 = the game's pictures |
| `rmd_saberStyle` | 0 | 0 follows the saber menu, 1-9 the films, 10 BetterSabers, 11 Clone Wars, 12 Shadow Lord, 13 Clone Wars rough, 14 Rebels |
| `rmd_saberWidth` | 1 |  |
| `rmd_saberGlow` | 1 |  |
| `rmd_saberBlur` | 1 | blur along the swing |
| `rmd_saberReach` | 420 | how far a blade lights the room |
| `rmd_saberShadows` | 2 | blades with real shadows, 0-4 |
| `rmd_clash` | 1 | flash where blades meet |
| `rmd_faces` | 1 | map. Skin, eyes and hair |
| `rmd_heat` | 1 | shimmer over lava and hot sand, embers |
| `rmd_dust` | 1 | open worlds: wind, whirlwinds, plumes, 0-2 |
| `rmd_glare` | 1 | open worlds: the suns dazzle, 0-2 |
| `rmd_time` | 0 | open worlds: time of day by number (Tatooine: 0 day, 1 sunset, 2 night) |
| `rmd_lod` | 1 | open worlds: scales the distances where simpler shapes take over, 0.25-4 |
| `rmd_shadowFar` | 13000 | map. Open worlds: reach of sun shadows |
| `rmd_roomLights` | 1 | lamps of a room: 0 out, 1 on, between = dimmed. At once, fades in a third of a second. Only on maps with `light_off.rmd`. Not kept, every map starts with 1. `exec lights_off`, `exec lights_on`, `bind <key> "toggle rmd_roomLights"` |
| `rmd_actors` | 1 | open worlds: how far people and vehicles are seen, 0 none |

RendMD needs `r_hdr 1` and `r_depthPrepass 1` (the defaults). Without them it stays off.

**Slow?** In this order: `exec rmd_fast`, `rmd_reflectionSteps 8`, `rmd_saberShadows 0`, a smaller `r_shadowMapSize`. In open worlds also `rmd_shadowFar 6000`, `rmd_lod 0.7`, `rmd_actors 0.5`.
