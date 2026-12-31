# The PBR guide

Krit's guide for materials (version 14, German). It holds for every map pass and every new texture of RendMD.

| | |
|---|---|
| `materialien.json` | about 200 materials: metal 0 or 1, roughness from-start-to, colour, notes. Star Wars surfaces, planets, droids, skin and cloth are in it |
| `pbr_formeln.py` | the formulas F1 to F42 as functions; `python pbr_formeln.py` tests them |
| `maps_pruefen.py` | checks finished models (GLB): maps that do not fit, wrong normal direction, placeholders |
| `KI-Auftrag.md` | the steps in order, and how to tell materials apart |

What `materials.py` takes from it, since 31 December 2026:

- a catalogue material can be named in a map's profile (`"gate": "durastahl"`), and names in textures pick one by themselves
- metal is 0 or 1. A texture darker than bare metal can be is painted or dirty: no metal
- roughness starts at the catalogue's value and moves at most 0.1 around it, 0.2 on weathered surfaces
- the house rules go first: no floor looks wet and no wall mirrors unless the profile names a material for it. Existing maps get no new colour pictures, only `_n` and `_rmo`

**Which way is green up?** The guide says: rend2 reads normal maps the DirectX way (green down). That is right, a test map proved it (31 December 2026). `materials.py` had always written green up, so joints and stones of every processed map were lit from below. The files stay as they are, RendMD now turns the pictures of `rendmd/<map>/` around when it loads them. Normal maps next to a model or texture (`models/...`, `textures/...`) are read as they are: green down.
