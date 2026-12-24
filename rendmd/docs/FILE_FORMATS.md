# Files RendMD reads

All in `rendmd/<map>/` inside a pk3, `<map>` without its folder (`maps/mp/ffa1.bsp` -> `rendmd/ffa1/`).

| file | what | made by |
|---|---|---|
| `scene.cfg` | switches the map on | `scene.py` or by hand |
| `light.rmd` | traced light | `bake` |
| `<texture path>_n.jpg` | normal picture, green up as rend2 has it | `materials.py` or yours |
| `<texture path>_rmo.jpg` | red roughness, green metal, blue cavity | `materials.py` or yours |
| `outdoor.cfg` and others | open worlds | see OPEN_WORLDS.md |

`rendmd/leave_alone.cfg` is for all maps: characters RendMD must not change. `all <word>`: nothing at all, `face <word>`: no new skin, eyes and hair. The word is looked for in the model's folder name. `plagueis`, `bf2` and `vader_kenobi` are always left alone.

`gfx/rendmd/lava.png` (made by `lava.cpp`): red heat, green and blue direction of the flow, alpha ripples.

## scene.cfg
```
zone minx miny minz maxx maxy maxz  r g b [dim]
column x y glassradius coreradius
plasma <shader>   glass <shader>   strip <shader> <min y>   lava <shader>
haze <density> r g b
embers <n> minx miny minz maxx maxy maxz
exposure <stops>
sky r g b
drop <picture>
use <map>
```
Names are parts of names. With `use`, nothing else in the file counts.

## light.rmd (little endian)
| bytes | content |
|---|---|
| 12 int32 | `0x314C4D52`, version 1, pages, S size of a light page, D size of a direction page, lit vertices, volume nx ny nz, 0 0 0 |
| 6 float | corner and step of the volume |
| pages x S x S uint32 | light, shared exponent 9-9-9-5 |
| pages x D x D x 3 bytes | main direction of the light, length = how much it comes from there |
| vertices int32, then uint32 | number of a bsp vertex, its light (9-9-9-5) |
| volume x 8 uint32 | light from +x -x +y -y +z -z, light of the strongest direction, that direction (3 bytes) and 255 when the point is not inside a wall |

It replaces the map's lightmaps and must have the same number of pages: after a new compile of the map, bake again.
