# تقرير ناقد السيارات، الجولة الثانية

Checked the frozen snapshot `snap2`: six views and close-ups of all 17 vehicles, loose-part and hole scans on every mesh, and all 10 hill cars run in the real simulation (stages 1 and 2, 25 s each). Pictures are in `/tmp/claude-0/s/815335916042/scratchpad/c05r2/`. Line numbers are those of the snapshot.

| Condition | Result |
|---|---|
| No flipped face, loose part or hole | **Fails**: items 1, 2, 4, 5, 7, 8 |
| Sizes match the class | Passes |
| Tyres inside the arches and on the ground | On the ground: passes. Inside the arches: **fails**, items 3 and 6 |
| Original design, no logo, no copy | Passes |

I tried every `cars.py` and `carlist.py` change below in a private copy, rebuilt all the vehicles and measured again. The tested changes are in `c05r2/vehicles_r2.patch` (`patch -p1`, dry run clean on the live repo). Item 3 is in `hills/draw.c` and is not in the patch.

## The 21 points of round 1

| # | Point | State | Evidence |
|---|---|---|---|
| 1 | salam badge disc | Fixed | Disc gone, body-colour bar off centre, clipped lamps |
| 2 | muscle nose | Fixed | One upright lamp a side, short grille, one offset stripe |
| 3 | tractor rims | Fixed | White |
| 4 | Bumper corners | Fixed | One continuous strip on all six |
| 5 | Torn lamps | **Partly** | Tails, lower panels and boot seam clean. Front lamps still torn, item 4 |
| 6 | Lamp discs through the lens | Fixed | 0% of disc vertices in front of the lens on every car |
| 7 | Wheel arch liners | **Partly** | Radius right; ends still show, item 6 |
| 8 | Tyres hit the body | **Partly** | Clear standing still on all but super; cross the flank when driving, item 3 |
| 9 | Door lines and arches | Fixed | Lines go round the arch |
| 10 | Windows against doors | Fixed | Pillars line up with the shut lines |
| 11 | Loose parts, every car | **Partly** | Headrests, seats, mirror arms joined. Plates and wipers not, item 5 |
| 12 | Dark fans on the ends | Fixed | Longest end edge .30 m, was .70; only a faint smear beside some plates |
| 13 | Window rubbers | Fixed | Continuous |
| 14 | Floor slab under the nose | Fixed | Ends .45 m in from the nose |
| 15 | ev and muscle exhaust | Fixed | ev none, muscle two |
| 16 | minibus seats | Fixed | Three rows |
| 17 | moto and dirt | **Partly** | Forks, bars, plate joined; the rest in item 5 |
| 18 | stuta | Fixed | One connected body (the lamp glass sits 9 mm inside its bowl, not visible) |
| 19 | truck | Fixed | Bed, rails, guards and lamps are one body |
| 20 | tractor | **Partly** | Axle, engine and hitch joined; canopy, stays, louvres not, item 5 |
| 21 | buggy | Fixed | Dampers in, lamps held, tyres .84 m |

## What still stops approval, most important first

1. **Window glass is missing.** Share of the opening that has glass: super windscreen 7%, coupe rear 42%, sedan 79% front and 81% rear, ev 83% and 80%, super rear 82%, coupe front 92%. The cause is the `2.5 * step` filter I asked for in round 1: it also drops the long triangles of sloping glass.
   `cars.py`, `Surf.patch` (94, 114): add a parameter `lim=2.5` and use `> lim * step`. `road_car` (244, 247, 248): pass `lim=99` in the three glass calls. After: 97 to 100% on every car.

2. **super has open holes and a folded nose.** All in `cars.py`, `road_car`.
   - An open slot under both side windows; the passenger's leg and the dashboard show through it. The cockpit cut is up to 63 mm wider than the cabin. Line 239: use `zt = min(W * .80, min(w_at(x) for x in np.linspace(rb + .1, rf - .1, 20)) * cw - .035)` for the `tub` prism, `-zt` to `zt`. Line 222: `+ .012` becomes `+ c.get("winlift", .012)`, with `winlift=.045` for super.
   - A spike-shaped hole in the rear pillar. Line 230: `w_at(xb)` becomes `min(w_at(xb), w_at(xt))`.
   - Inside-out paint at y .34-.39 across the nose, and a crumpled corner. Lines 198-199: add `q = min(1, (yb - s) / .42)` and multiply the seven offsets (.04, .16, .03, .04, .14, .075, .025) by `q`. This also removes the crease on the sedan and compact noses.

3. **Tyres come out through the body side while driving.** The springs lift the wheel 8 cm or more for 36% of the driving time on the minibus and 16% on ahmad (stage 1), and the tread then shows over the panel (`hunt.png`). Tyres stand up to 60 mm outside the flank (minibus .920 against .860).
   `hills/draw.c`, `vis[]`, `zr, zf`: salam .67, .67; ahmad .72, .72; wanit .74, .74; minibus .72, .72; coupe .79, .78; super .82, .78. For the other cars: half track = .985 `hw` - .025 - half the tyre width. After: the tyre goes up behind the panel (`hunt4.png`).

4. **Front lamps and dark trims are torn.** Body paint shows through the chrome on sedan, compact, coupe and muscle; small shards on wanit, suv and minibus. The patch grid is too coarse for curved noses.
   - `lamp` (320, 322, 334, 335): `step` .02 and `lim=5` in all four calls; offsets .003, .008, .024 and .010. Disc offsets (325): .017, .016, .013, .010.
   - `grille` (337): offset .005, step .025, `lim=5`. Sill strip (276): offset .008, step .04, `lim=6`.
   - `Surf.seam` (128): `off=.0025, step=.015`; door lines now break near the top on every car.
   - `carlist.py`, `d_sedan` fog-lamp panel (49): offset .008, step .02, `lim=6`.

5. **Loose parts.**
   - `carlist.py`, `moto` (118-130): dirt tail lamp floats 62 mm behind the mudguard; shift it by .13 instead of .18, lower it .05, and end it at `-.77`. Dirt side panels z .15 to .128. Mudguard stays start at `(.605, r + .30, z * .09)`. Add a cross tube at (-.46, .765 + up), .24 long, for the rear springs.
   - `tractor` (134-139): canopy posts end in the air. Rear posts start at `(-1.01, 1.32)`, front posts at `(.06, 1.24, z * .21)`, fender brackets at `(-1.02, .92, z * .24)`. Fender stays run `(-1.02, 1.32, z * .48)` to `(-1.47, 1.24, z * .66)`. Louvres z .262-.278, now 18 mm off the bonnet. Exhaust starts at y 1.27, indicators at y 1.33, seat back at y 1.14.
   - `cars.py`, `plate` (317): the backing starts at `x - s * .045`; plates now hang 5-20 mm off the bumper on salam, ahmad, wanit, coupe, minibus and truck. Wipers (253): `nn * .008` to `nn * .001`.

6. **Wheel liners show as black flags.** They stand 21-80 mm outside the sill on every car, and hang 20 mm below it (truck 120). `cars.py` 288: `zo = w_at(x) * .895`, and `a0 = math.asin(max(-.95, min(.95, (sill - wr) / R)))`. Line 237: arch angle .45 to .62, 32 points; super keeps a strip of floor that cuts through its tyres.

7. **coupe rear bench goes through the rear window** once the glass is back. `carlist.py` 161: add `rows=(-1.10,)`. Its fuel flap line is torn at the shoulder: `cars.py` 305, `+ .02` to `- .02`.

8. **super nose trims** (`carlist.py`, `super_d`).
   - Splitter hangs up to 60 mm under the nose (90): box from `(x1 - .30, .20, -.62)` to `(x1 + .01, .265, .62)`.
   - Intakes have body paint inside (87): y .295-.365, offset .010, step .02, `lim=6`.
   - Lamp slits are broken (86): offset .010, step .02, `lim=6`.
   - Side intake runs into the arch (88): its two rear points become (-.80, .46) and (-.96, .70).

## Outside my remit
The passenger's shoes hang below the floor of salam and coupe. This comes from the `sit` pose in `tools/people.py`, not from the cars.

القرار: مرفوض
