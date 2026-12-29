# Critic 05: vehicles, round 1

Rendered all 15 vehicles (6 views each plus close-ups) and measured all 27 meshes for loose parts, flipped shells and clearances. Images: `/tmp/claude-0/s/815335916042/scratchpad/c05/`. No closed part is inside out. The other three conditions fail.

## Originality: three redesigns
1. **salam** (carlist 8): square lamps, slim grille and a round chrome disc in the centre read as a VW saloon badge. Delete the `lathe` disc; replace with a body-colour bar, z -.33 to -.12.
2. **muscle** (53-59): black full-width nose with four round lamps, bonnet scoop and twin stripes is a Dodge Challenger. Use one upright rectangular lamp per side (z .60-.76), a body-colour gap to a shorter grille (+/-.36), and one offset stripe.
3. **tractor** (110): yellow rims are hardcoded; in green paint it is a John Deere. Change `"yellow"` to `"white"`.

The rest are generic enough.

## Shared faults (cars.py)
4. **Bumper corners torn** (307-317) on salam, ahmad, wanit, suv, minibus, truck: bar and side return overlap with a step; wanit, suv and minibus show shards. Delete the returns; sweep one strip along a single path: across the nose, round the corner, back `wrap` along the flank (`S.hit("z")`), offset by the normal.
5. **Lamps torn at corners** because `patch` runs past the flat end face. In `patch` (102) drop triangles with an edge over 2.5 x `step`, and keep outlines inside the measured face:
   - minibus tail (46): only slivers visible. z .78-.89 to .62-.76
   - suv tail (41): z .68-.80, y .78-1.06
   - wanit tail (25): z .66-.78, y .66-.94
   - salam indicator (7) has a hole: z .61-.66, and end the headlamp at .59. Tail lamp z .40-.64; its indicator (11) is buried: z .52-.62, `off` .02
   - muscle nose panel: +/-.77
   - lower panels: ev front y .36-.48, ev rear .38-.50, compact rear .42-.52, sedan rear .40-.49
   - sedan boot seam (38): +/-.66, now dashed on the flank
6. **Headlamp discs stick through the lens**: compact 67 mm, sedan 66, ev 15 (294-296). Project every disc vertex with `S.hit("x")` and offset 3-10 mm; use `r = h*.28` on swept lamps.
7. **Wheel arches show body paint inside**: liner radius 1.20 wr is larger than the opening, 1.17 wr (270). Use 1.15. Its ends hang below the sill as black flags (truck 169 mm, suv 77, minibus 66): start the arc at `asin((sill-wr)/(1.15*wr))`.
8. **Tyres hit the body.** With wheels scaled to `wr` and my assumed half tracks (none is in the list; .78 here), suv and ev tyres cut the inner wall by 23 and 13 mm. At 30 degrees of steer every front tyre cuts it. Line 221: `W-.27` to `W-.30` rear, `W-.48` front; liner to match. Cabin floor (276) and rear bench (278) to `W*.62`. Add `track` and `wheel` to `CARS`. No wheel fits suv: w_van is .345 against wr .40, 55 mm off the ground unscaled.
9. **Door lines run into the arch** (240): salam doors to (-.02,.78) and (-.76,-.05); suv x1 .93; route truck and minibus lines round the arch.
10. **Windows miss the doors**: minibus front window starts 31 cm behind its door, salam 16, sedan 12. Set u = (shut line +/- .045 - base0)/(base1 - base0). Minibus: (.49,.745), (.785,.93). End every front window at .93; the ev A-pillar is 52 cm at its base.
11. **Loose parts, every car:** headrests 22 mm above the seat (173; add two posts); seats 20 mm above the floor, minibus 180, truck 120 (add a base); wipers 10-15 mm off the glass (236); mirror arms 16 mm short on sedan, ev, muscle (274: `zz-.1` to `zz-.15`).
12. **Dark fans on flat tails and noses**: one end polygon with 70 cm triangles, occlusion .14 behind the plate. Grid the ends at .10 m, or bake with `occl` excluding plates and lamps.
13. **Window rubbers vanish between corners** (228-229): split edges to .05 m before `SC.hit`.
14. **Black floor slab hangs under the nose** (271): `sill-.06` to `sill-.01`, ends in by .45.

## Per vehicle (carlist.py)
15. **ev has an exhaust and silencer** (cars 271). Add `exhaust=0`. Same for muscle, which has three pipes.
16. **minibus** has one rear bench and an empty floor: add rows at x -.75 and .15.
17. **moto/dirt** (79-94): forks 31 mm from the frame, bars 44, indicators 38, swing-arm 19-26, plate 24 and 112. Add yoke, risers, stalks, pivot tube and plate bracket. Dirt mudguards (89) are flat planks: use a `lathe` arc at r+.17.
18. **stuta** (140-166): forks 40 mm off the frame, bars 113, springs 62, axle 5, rear lamps 6, plate 81. Join each.
19. **truck** (64-78): bed sits 100 mm above its rails; rear lamps, mudguards, flaps and left side guard touch nothing. Raise the rails to .76, add cross-members, stays and a lamp bar.
20. **tractor** (95-101): front axle 90 mm below the chassis, bonnet 70 mm above it, tow bar 71 mm off. Add axle pivot, engine block and hitch.
21. **buggy**: rear springs have no damper; lamps, air filter and headrests float. Tyres are 1.01 m across on a 3.05 m car: use .84.

Other sizes match their class.

## Five details to add
Tailgate shut lines (salam, suv, minibus); reversing lamps and rear indicators (wanit, suv, minibus, sedan, compact, ev); hollow exhaust tips; dashboard dials; the roof rack line 12 promises for ahmad.

القرار: مرفوض
