# Catching lightning

Somebody takes force lightning in his bare hands, draws its energy in and throws it back as a shockwave, as Yoda does on Geonosis and in the Senate. Single player. The game does the move (`code/game/md_catch.cpp`), RendMD draws the light: bolts that end in both palms, the ball between the hands, the wave. Other renderers show a light and sparks.

## In the game
1. Put the saber away, have Force Absorb 3, face the one who throws it (within 60 degrees).
2. **Hold Block:** both palms go up, it shoves him back, the bolts end in his hands.
3. **Keep holding:** the energy grows, then he pulls it together into one ball.
4. **Let go of Block:** the shockwave goes back at the caster and pushes him back as well.

More lightning makes a stronger wave. Too much for too long and it goes off by itself, too little just fades. NPCs who could stop lightning with their hands before do it too, and Yoda puts his saber away for it.

Yoda's Force Repulse has a move of its own: he stays on his feet, gathers it before his chest, throws it forward and is pushed back. Everybody else keeps the repulse as it was.

| Cvar | | |
|---|---|---|
| `md_catch` | 1 | 0 = lightning is blocked as before |
| `md_catchPush` | 1 | how hard it shoves him back, 0-4 |
| `md_catchPower` | 1 | how hard the wave hits, 0-4 |
| `md_catchTime` | 2.6 | seconds of lightning until the energy is full |
| `md_yodaRepulse` | 1 | 0 = Yoda's repulse as before |
| `md_catchDebug` | 0 | 1 prints every phase |

To try it: `devmap rmd_stage`, `setforceall 3`, saber away, `npc spawn md_sidious`.

## The clips
The code is part of this source. It needs 210 frames in the skeleton as well; **without them nothing changes**, lightning is blocked as before. They go behind the last frame, every frame that is there keeps its number:

```
cd rendmd/tools/lightning_catch
python add_clips.py _humanoid.gla out/_humanoid.gla animation.cfg out/animation.cfg
```

Do it for every skeleton of that folder (`_humanoid.gla`, and `pal_f9.gla` / `plag_face9.gla` of [Face9](https://github.com/LordKrit/Face9)); they must all have the same number of frames before. `clipsc.py <pack.pk3> <out.pk3>` does it for a pack that holds all three and `animation.cfg`. With the [weight mode](https://github.com/LordKrit/JKLocoWeight), put its clips in first, these after them.

The names are ones the game had and never used: `BOTH_FORCEABSORBSTART`, `BOTH_FORCEABSORBIDLE`, `BOTH_FORCEBARRIER`, `BOTH_FORCEBARRIERIDLE`, `BOTH_FORCEBARRIERRELEASE`, `BOTH_FORCEREPULSE`. Models with a skeleton of their own do not have them and block as before.

`clips/` is where they come from: `absorb.cpp` poses them, `catchpack.cpp` packs them, `skin.cpp` draws them on a model.

## For programmers
- Hooks: `wp_saber.c` (`MD_Catch_Hit` at the top of the three `ForceLightningDamage`, `MD_Catch_Lightning` where bare hands block, Yoda's repulse), `g_active.c` (`MD_Catch_Think` before every move), `bg_pmove.c` (Block does not light the saber meanwhile, no hovering), `g_main.c`, `cg_players.c` (`MD_Catch_Draw`).
- What the renderer is told: an `RT_ELECTRICITY` entity with `saberLength` -7000 - energy is a ball, -8000 - energy the wave (`docs/SETTINGS.md`, drawn by `Orb` in `tr_aaa_bolt.inl`).
- Tested in the real game with LordKrit's own Build 18: player, NPCs and Yoda catch it, save and load in the middle, classic renderer and RendMD. In this source tree the changed files were compiled, not played.
