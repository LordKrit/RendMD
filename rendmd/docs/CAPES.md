# Capes that behave in the game

Cloth lines live in `ext_data/meshcloth/<pack>.dat`. What a cape from the shoulders (`free 1`) needs, learned on Darth Vader (Episode II look), 1 Jan 2027:

- **`start 200`** belongs on every heavy cape. A figure of the game is at full speed in a tenth of a second and a crouch pulls it down faster than gravity. Without the word the cape stays behind in the air and folds up over the head. With it the cape gets what the body gains above that limit (units/s^2), and is pulled back down when it is thrown over its edge. 200 is soft and wide, 400 follows more tightly.
- **`thickness`** is also the distance at which the cape meets itself. Points about 5 units apart with thickness 2.4 let the front panel pass through the back in a run; 3.6 does not.
- 25 x 16 points, two halves sewn at the back, folds cut into the bind pose (they stay while it moves).
- **A cape that starts anew** (spawn, teleport, another player model) is laid over the arms first (`capeDress` in `tr_meshcloth.cpp`, `dress` in `tr_meshcloth_cape.inl`). Before, an arm that stuck through the sheet in the first pose stayed outside for good. Needs no word in the line, works for all capes.
- Testing: `fixedtime 16` gives the cloth even steps however slow the machine is. Do not turn him with `setviewpos` by a large angle: a turn within one frame carries him through his own cape.
