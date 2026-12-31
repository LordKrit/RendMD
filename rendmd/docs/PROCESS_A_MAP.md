# Processing a map for RendMD

Every map already runs in RendMD with the light it came with (`rmd_allMaps 1`). Processing gives a map its own traced light, colours for its rooms, thinner or thicker air, and materials. The result is one file, `RendMD_<map>.pk3`. The map itself is not changed.

## What you need
- Python 3.10 or newer with `pip install numpy pillow scipy`
- This folder (`rendmd/tools`). `bake.exe` is included for 64 bit Windows. On Linux the script builds `bake` with g++.
- The game folder (`GameData` with `base` and `MD`)

## The short way
Open a command window in `rendmd/tools`:

```
python process_map.py duel_theed --game "D:\Steam\steamapps\common\Jedi Academy\GameData" --materials --install
```

This unpacks what the map needs, writes a first profile, traces a **draft** of the light, makes material pictures, packs `work/duel_theed/RendMD_duel_theed.pk3` and copies it to `GameData/MD`. Start the game with `RendMD.bat` and load the map: `map duel_theed`.

Maps in a folder are written with it: `mp/ffa1`. The names of your maps are the `.bsp` files in the pk3s.

When you like the look, trace it in full quality. Close the game first:

```
python process_map.py duel_theed --game "..." --materials --install --final
```

The draft is noisy, with blotchy walls. **Judge colours and brightness by it, never the quality.**

Times on a slow computer with 2 cores: Theed (300,000 triangles, 104 light pages) took 5.5 minutes as a draft with materials. Full quality uses five times the rays, on four times the points. More cores shorten it accordingly.

## The careful way: work on the profile
The first profile is a guess: one lamp colour for the whole map, sky and sun from the map's sky shader. The film look comes from your changes to `work/<map>/profile.json`. The script never overwrites it. All keys are in [PROFILE.md](PROFILE.md); `tools/maps/` has the finished ones for Duel of the Fates and Mustafar.

1. **Look at the list that step 3 (prep) prints.** Each line `emits <shader>` is something that gives light. Is a lamp missing? Its shader has no glow stage: give it light in `emit`. Does something shine that should not? Put a part of its name in `skip_shaders`.
2. **Split the map into rooms** (`zones`, at most 12) and give each its lamp colour and fill light. Use film stills. `viewpos` in the console tells you where you stand.
3. **Set sun and sky.** `yaw` and `pitch` point to the sun. It must agree with the sun painted on the sky picture.
4. **Doors that are open during play** go in `movers_open` (their `targetname`), or they block the light.
5. **Area lights** help where a film set had soft light from above and the map has no lamp.
6. Run the draft again and read **mean light** (step 5). Good middles (the second number after p10/90):

   | | floor | wall |
   |---|---|---|
   | bright room | 0.20-0.35 | 0.25-0.30 |
   | dark technical room | 0.10-0.20 | 0.10-0.20 |
   | open air in the sun | 1-2 | 0.4-1 |

7. Repeat until it is right, then `--final`.

Single steps save time. After a change of haze or exposure no new light is needed:

```
python process_map.py <map> --game "..." --only scene
python process_map.py <map> --game "..." --only pack --install
```

| step | makes | needed again after a change of |
|---|---|---|
| `unpack` | `root/`: bsp, shaders, pictures | the map |
| `profile` | `profile.json`, only if there is none | |
| `prep` | `scene.bin`, list of pictures | zones, lights, sky, sun, skips, doors, volume |
| `bake` | `light.rmd` | the same (after `prep`) |
| `stats` | mean light per room | |
| `scene` | `scene.cfg` | haze, embers, exposure, columns, drops, lamp colours |
| `materials` | `_n.jpg`, `_rmo.jpg` | the `materials` part |
| `pack` | the pk3 | always at the end |

## Materials
`--materials` reads each texture, decides by its name what it is (`marble`, `brick`, `polished` floor, `panel`, `pipe`...) and makes a normal picture and a gloss picture. The list it prints shows the decisions. Correct them in the profile:

```json
"materials": {
  "textures/cot1/decay2_1024": "plaster",
  "cot1/nab2_bldg_roof": "stone",
  "hall/floor3": { "kind": "polished", "rough": [0.30, 0.38] }
}
```

What we learned from Duel of the Fates:
- Floors should be polished, not wet. Stone: roughness 0.36-0.44. Only black mirror floors go down to 0.13.
- Walls are painted panels: roughness above 0.55, hardly any metal, small bumps. Strong bumps with gloss look like hammered tin.
- Old painted reflection stages look like ripples on top of real ones. Leave them out with `drop`.

Every pass follows the PBR guide in `tools/pbr`: the name of a texture picks a material of its catalogue (second column of the list), and the profile can name one: `"gate": "durastahl"`. Metal is 0 or 1, roughness comes from the catalogue. See [tools/pbr/README.md](../tools/pbr/README.md).

`materials_duel_dotf.py` is the hand-tuned table for Duel of the Fates, as an example for a map that deserves the work.

## Special things
- **Lava:** every shader with `lava` in its name is drawn as flowing lava, gives light, and heats the air. The first profile sets this up. Add `embers`.
- **Glowing columns, light strips, glass:** `columns`, `plasma`, `strip`, `glass`, see PROFILE.md.
- **Two maps in the same place** (a mission in two halves): process one. For the other write `rendmd/<other map>/scene.cfg` with the single line `use <first map>`. Both must be made from the same light pages. For shared material pictures use `materials <folder>` (`materials_from` in the profile).
- **Many maps of one building:** `tools/maps/jedi_temple.py` writes the profiles of the ten Jedi Temple maps from shared parts (hall, archive, corridors) and one set of surfaces for all.
- **Two surfaces on the same spot of a light page** (common in old maps): `bake` averages them, so none turns black. On wide maps thin edges (steps) can get the light of a lit neighbour that way: bake with size 2 instead of 1.
- **A room looks too dark although `stats` shows enough light:** a bright sky in the window closes the automatic exposure. Set `exposure` (0.4 to 1.1) and a darker `sky_tint`, no new bake needed.
- **Maps lit by vertices only** work, prep and bake handle them.
- **Whole landscapes** are another path: [OPEN_WORLDS.md](OPEN_WORLDS.md).

## Problems
See [TROUBLESHOOTING.md](TROUBLESHOOTING.md).
