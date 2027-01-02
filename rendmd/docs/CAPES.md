# Capes that behave in the game

Cloth lines live in `ext_data/meshcloth/<pack>.dat`. What a cape from the shoulders (`free 1`) needs, learned on Darth Vader (Episode II look), 1 Jan 2027:

- **`start 200`** belongs on every heavy cape. A figure of the game is at full speed in a tenth of a second and a crouch pulls it down faster than gravity. Without the word the cape stays behind in the air and folds up over the head. With it the cape gets what the body gains above that limit (units/s^2), and is pulled back down when it is thrown over its edge. 200 is soft and wide, 400 follows more tightly.
- **`thickness`** is also the distance at which the cape meets itself. Points about 5 units apart with thickness 2.4 let the front panel pass through the back in a run; 3.6 does not.
- 25 x 16 points, two halves sewn at the back, folds cut into the bind pose (they stay while it moves).
- **`shoulder G`** (2 Jan 2027) belongs on every cape that lies over both shoulders. Without it such a cape knows no shoulders at all and only thin arms: a raised arm comes up through the attached edge, the rows below it are thrown from one side of the arm to the other (10 units to and fro in every step) and the shoulder plates' push (`r_meshClothShoulders`) moves single points from one picture to the next. With it
  - the top of the sheet is lifted over the shoulders and upper arms before anything is simulated (`CapeShoulders` in `tr_meshcloth_cape.inl`), quickly up, slowly down, the collar left at the neck; G is the gap in units (0.5 on Darth Vader),
  - an arm is always on the inner side of the top rows, whatever happened a step ago,
  - the cloth goes with the shoulders' own motion, most at the top, not at all at the hem,
  - when he is turned faster than 900 degrees/s (a flick of the mouse, a script) the cape turns with him: he turned through it, and it hung inside out from then on.
  Measured on a recorded game of 11.5 s at 143 pictures a second: sudden jumps in the shoulder rows 4.5 % -> 1.2 % of all readings, suit showing through at the shoulders to about a fifth, cape thrown up to the shoulders 3.9 % -> 1.0 %, a quarter less time per picture. Capes without the word are the same to the last bit.
- **Weights of the attached rows:** chest, neck base and collar bones, as the suit under them. Vader's collar hung on the pelvis by mistake (pass five and six): it slid off the neck up to 6 units whenever he bent or turned the upper body, and the shoulders came through.
- **A cape that starts anew** (spawn, teleport, another player model) is laid over the arms first (`capeDress` in `tr_meshcloth.cpp`, `dress` in `tr_meshcloth_cape.inl`). Before, an arm that stuck through the sheet in the first pose stayed outside for good. Needs no word in the line, works for all capes.
- Testing: a game at `fixedtime 16` has the cloth's own rhythm and hides what goes on between two steps; use `fixedtime 7` as well. `fixedtime 16` gives the cloth even steps however slow the machine is. Do not turn him with `setviewpos` by a large angle: a turn within one frame carries him through his own cape.
