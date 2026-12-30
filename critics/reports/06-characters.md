# Critic 06: characters, round 1

Checked on the frozen copy `snap2`: portraits, title, driving pictures, a viewer line-up of all nine people, and every frame of the `.anm` files measured by script. I also rebuilt all nine people in the scratchpad with the changes below, so "after" numbers are measured, not guessed. Nothing in the game was edited.

Folder D = `/tmp/claude-0/s/815335916042/scratchpad/crit06/`. Pictures: `D/evidence_before.png`, `D/evidence_after.png`, `D/seat.png`. Working code: `D/people_proposal.diff` (applies cleanly to today's `tools/people.py`), `D/bake_tex_proposal.diff`, `D/hair_texture_proposal.py`.

## Conditions

| Condition | Result | Evidence |
|---|---|---|
| Salam and Ahmad known from afar | No | Shirt colour and beard only. Their outlines overlap 95% from the front and the side; same dark hair cap. Inside the car only the hair shows |
| Feet do not slide | No | Walk: 22 to 38 cm of slide per step. Run: 16 to 30 cm |
| Hands and legs stay out of the clothes | No | Walking hands go 4 to 11 cm into the shirt, trousers or robe on all eight people measured. Passenger hands 10 cm into the thighs |
| Driver on the seat, hands on the wheel | No | Sunk 8 to 28 cm into the cushion. Hands 11 to 12 cm from the wheel in the two main cars, 16 and 18 cm from the grips on stuta and dirt |
| People respectful and realistic | No | Women's robes cling to bust and seat; the scarf is open at the nape; shoes are empty inside; the worker's vest is torn |

## What stops approval, most important first

1. **Feet slide (`frames` 90-94, `Rig.fk` 57, `make` 281).** Legs use fixed angles, then the lowest vertex is pinned to the ground, so at heel strike the front heel hangs 8 cm up. Place the ankles by IK: a planted foot moves back at constant speed, rolls over the heel (first 10%), lies flat, then rolls over the ball. New function `step()` is in the diff.
   - Walk: stride 1.62 x leg, stance .60, hip drop .052 x leg, foot pitch keys (0,-20) (.10,0) (.32,0) (.48,22) (.60,52) (.70,58) (.86,0) (.95,-20).
   - Run: stride 2.70 x leg, stance .36, hip drop .085, heel kick .30 x leg. Do not pin the lowest vertex during flight.
   - After: walk 4.3 to 4.9 cm, run 2.4 to 2.9 cm.
   - The game must advance the clip by `speed * dt / stride`. New walk strides in metres: salam 1.36, ahmad 1.27, man1 1.30, man2 1.27, women 1.17, worker 1.30, police 1.33, cook 1.25. Run: 2.22, 2.13, 2.09, 2.08, 1.91, 2.08, 2.13, 2.00.
   - `city/people.c`: line 36 uses 1.35 for everybody, line 67 uses 1.45 and 2.7 (today's run clip is 2.40), and line 30 flees at 4.6 m/s with 1.6 cycles a second, which is 2.9 m a stride against a clip of 2.2 to 2.5. Use the table; for fleeing, `p->ph += dt * 4.6 / stride`.

2. **Driver buried in the seat, hands in the dashboard (`frames` 105-118; `Vis` in `hills/draw.c` 5-16 and the same seats in `city/cars.c`; `tools/cars.py` 187, 297, 300).** The wheel sits in a different place in each car but there is one pose.
   - Pose: wheel centre .56 forward and .52 up from the seat point, radius .18, palms on the rim; handlebar grips at .55, .42, +/-.37. Function `grab()` in the diff. Hands then come within 0.5 cm of that rim in all five steering frames. On screen: dirt with these numbers, buggy with the pose set to its present wheel.
   - Cars: `steering(P, sx + .56*sc, sy + .52*sc, -.37, .18*sc)`, and `sx = drv - .22` for every road car (wanit -.04, minibus .83, coupe -.40, super -.08).
   - Seat height `sy`: salam .41, ahmad .43, wanit .64, minibus .78, coupe .39, super .23. Cushion .16 to .08 thick and `seath` .06 to .01 in salam, ahmad and coupe; super also needs its floor at sill + .05. Head room today is only 6 to 15 cm in these cars except minibus, so lower the cushion rather than lift the man.
   - Dashboard box: start at `rf - .38`, not `rf - .55`; it now swallows the wheel.
   - These car numbers are calculated, not yet rendered.

3. **Bent arms, hands in the body (`arms_down` 83, calls 92, 96, 99, `sit` 110).** The base mesh already has 47 degrees of elbow bend, so everybody walks as if carrying a tray. Elbow: idle and talk (-30,-28), walk -24 -/+ 10c. `out` 13. Forearm `rz(z*6)` to `rz(-z*12)`. Shoulder offset -14 to -6. Passenger hands: y + 2.75, x 1.55. After: clear in idle, walk, talk and sit for the men and both heroes; women need `armout=3`, with `+ wide` added to the talk line too (tested, clear).

4. **Fingers spread like claws (`fingers` 78).** They turn about the world z axis. Turn them about the knuckle line (`finger2-1` to `finger5-1`). Fixes the open hands in every clip and lets them close on the wheel.

5. **Robes and scarf (`gown` 232, `shirt` 215, `scarf` 239-241).** Hang the cloth from the widest point above: per angle, a profile from shoulder to hem with no hollow, 12% wider at the hem (`drape()` in the diff). Also used for man2. Add trousers up to ankle + 1.6 inside the robe so shoes are not empty. Scarf: cover down to `neckY - 1.9`, `sub` 1. Still open in my version: the scarf's lower edge is ragged. Cut it on a plane as in item 6, and do the same round the face.

6. **Neck opening and sleeves (`tors` 221, `shirt` 216).** The cut follows bone weights: a boat neck with a hole in front and a spike up the nape. Cut on a curve `y = 6.02 - .75*clip(z + .1, 0, 1)^1.6`, pull the border onto it, add a ribbed band of 32 segments. Sleeve thickness `.055 + .13*AL^1.5` to `.040 + .06*AL`; short sleeve .62 to .74.

7. **The two heroes share one body (`PEOPLE` 293-294).** Salam: height 1.84, maxweight -.22, `hairlen` .34, `curl` .55. Ahmad: height 1.72, maxweight .85, `belly` .8, `hairlen` .05, `sleeve` 1.45, `armout` 4. After: overlap falls from 95% to 83%.

8. **Hair is a shiny plastic cap (`hairf` 244, `common/mtl.c` 10).** Replace `flat("hair", ...)` with `r_mtl_def("hair", "hairs", 1, 1, MF_TWOSIDED, 1, 1, 1)` and add the strand texture with normals. Thickness `.004 + hl*(.22 + .78*topk)*e`, ramp .30 to .55, so the edge lies on the skin and the side flaps go.

9. **Face paint in the wrong places (`uvskin` 201-206, `face_tex` 147-150, eyes 209).** The front view is also projected on the back: lips and a moustache show on the nape, and Ahmad's ears are black. Give head triangles with mean z below -.12 plain skin. Fade the beard out by |x| .72. End the eyebrow at .54, not .62; in profile it reads as glasses. Lower the iris by .12 of the eye radius; everyone looks upward now.

10. **Cloth and vest (`tools/bake_tex.py` `fabric` 109, `vest` 223-226).** The large bumps look like felt or bark on every shirt. Crease height 5 to 1.2, drop the `n(18, 9)` term, weave .10 to .22. Vest: run it over the shoulders up to the collar curve, strip offset .37 to .43, and leave the strip out of the triangle reduction that tears it.

## Five details

- Shoe soles fade into the uppers; split the vertices at the sole line.
- `face_salam_lo.tex` and `face_ahmad_lo.tex` are exact copies of the full ones, 0.7 MB each. Reuse one file.
- Trouser hems are jagged at the shoe: straighten them as in item 6.
- man1 and police share one face; give each a different nose and jaw target.
- Stagger the idle clip per person so a group does not breathe together.

## Not checked

PS3; the new seat and wheel positions on screen. The city game was committed while I was working: I read how it advances the walk but did not run it. `tools/people.py`, the seats and the steering wheels are unchanged in that commit, so every item still applies. `build/vw` is older than the current fabric texture, so its pictures hide item 10. My version adds about 30% more vertices to the women.

القرار: مرفوض
