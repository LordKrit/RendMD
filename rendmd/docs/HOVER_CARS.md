# Hover cars: taxis and airspeeders you can fly

A ship of the game must keep flying and has to land. A hover car stops in the air, rises, sinks, and floats when nobody drives it.
Any `.veh` file with `type VH_FIGHTER` becomes one with a single line:

```
hoverCar	1
```

Ships without that line fly exactly as before. The code is in `code/game/FighterNPC.cpp` (section "hover cars").

| Key | What it does |
|---|---|
| forward | faster; without a key it rolls out and stands in the air |
| back | brake, then slowly backwards |
| jump / crouch | up / down |
| left / right | sideways |
| mouse | turns; looking up or down climbs or dives while it moves |
| alt attack, held with forward | boost |
| use | get in and out; the car stays where it is |

## Lines of the .veh file that matter
| Line | Meaning here |
|---|---|
| `speedMax`, `turboSpeed` | units a second (36 units are one metre on the RendMD maps) |
| `speedMin` | below 0: how fast it goes backwards |
| `acceleration`, `braking`, `decelIdle` | units a second, 60 times a second |
| `turningSpeed` | times 12 = degrees a second |
| `rollLimit`, `pitchLimit` | how far it leans, climbs and dives |
| `landingHeight` | from this height over a floor it settles gently; it never touches it |
| `friction 0` | needed: friction would swallow the slow rise and fall |
| `hideRider 0`, `riderAnim BOTH_GUNSIT1` | the driver is seen, both hands at the wheel |

The driver sits at the tag `*driver`. The model stands in the middle of its box: `height` in the `.npc` file is centred on the origin.
It scrapes along walls and takes no damage from them; weapons still do damage.
Try it: `helpusobi 1`, then `npc spawn vehicle skytaxi` (needs the sky taxi pack).
