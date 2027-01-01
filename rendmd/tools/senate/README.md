# The Galactic Senate of Episode I, built by script
A hall for 1,024 pods, made without Radiant and without q3map2. The map itself is not here: the senators and the egg on the podium are the work of others (see below). These scripts show how such a map is made.

| script | what |
|---|---|
| `tex.py` | pictures, normals, roughness: all drawn by numbers |
| `geo.py` | the pod in three grades of detail (5,300, 1,100 and 450 triangles), the housing behind it |
| `hall.py` | tiers, floor, shaft, saucer, roof, camera droid, and where each pod stands |
| `kit.py`, `egg.py` | reads 3mf files of a printing kit, sorts its faces into materials, smooths it, cuts it fine enough for light in its corners |
| `pbase.py`, `who.py`, `people.py` | characters of the game (glm + gla) posed and turned into light figures for the bsp and into moving md3 |
| `build.py` | bsp with a real tree, brushes for every pod (one can stand in each), brush models for lifts |
| `things.py` | pods on their way (`rides.cfg`), pods one rides (`func_train`), camera droids, people, shaders, lamps, scene for `bake_city.cpp` |
| `evenlight.py` | takes the grain out of light that is stored in corners |

Order: `tex people things`, then `SITES=sites.txt bake_city scene.bin light.rmd 1.1`, `evenlight`, `facekey` (soft key light from the front for whoever stands at the Chancellor's place, strength .36), pack. Work folder is `/tmp/sen`.

**Pods one can ride.** A `func_train` without surfaces of its own: collision is a brush model, the picture is its `model2`. Its way is cut into pieces of even speed, each a whole number of 50 ms long, so it starts and stops softly without a jolt. A climb must gain speed in very fine steps (about 2 units a second at once), or the engine loses the feet of whoever rides. A train that waits for its first use is not solid at its place, so let it begin (START_ON) at a waiting stop. A stop is a `path_corner` with a very long `wait`; the next corner lies half a unit *lower* (higher would catch the feet of whoever stands in it). `trigger_multiple` with USE_BUTTON at each stop sends it on.

**Things that looked right and were not.** Triangles of a glm run clockwise: computed normals point inwards and the baked light is black. Collapsing triangles on a mesh split at its picture's seams tears it, so weld by place first. Rows that are offset by half a step have no pod at angle 0.
