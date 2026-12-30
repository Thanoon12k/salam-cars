# Critic 01: vehicle physics, round 2 (hill game and city game)

Tested: the frozen copy `snap3`. Folder for all tests: `/tmp/claude-0/s/815335916042/scratchpad/c01r2/` (hill tests in `h/`, city tests in `c/`, pictures in `shots/`).
All fixes are in one file, `c01r2/01-physics-r2.patch` (`patch -p1` from the project root). It applies cleanly to snap3 and both games compile with it. "After" numbers are measured with the whole patch. L0/L8 = upgrade level.

| Condition | Hill game | City game |
|---|---|---|
| Parked car still | Flat: pass, 0.00000 m. **Slopes: fail** (4) | Flat: pass, 0.0000 m for all 17. **Slopes: fail** (3) |
| Springs settle within 1.5 s | **Fail:** tractor, bike, trike (5) | **Fail** after a 2 m drop (1) |
| Weight moves with gas and brake | Pass: rear 51 / 65 / 27% (Salam: rest / gas / brake) | Pass: rear 46 / 51 / 27% |
| Surfaces differ | Pass: 0-10 m/s 2.00 / 2.93 / 2.10 s on orchard / sand / snow; locked grip 1.01 / 1.02 / .65 | Pass: cornering .93 / .86 / .65 / .50 g on asphalt / pavement / dirt / grass. There is no sand or snow in the city |
| Every vehicle differs | Pass: springs 1.35-2.43 Hz, 0-10 m/s 1.17-2.00 s | Pass on speed and grip, but 16 of 17 share one suspension (7) |
| Nothing passes ground or wall | Wheels and ends of the body pass at 45 m/s. **Belly: fail** (6) | **Fail:** road (1), poles and cars (2) |

## Round 1 points in the hill game

| Point | Now |
|---|---|
| 1 Leaving the world | Fixed: 0 teleports, both ends hold |
| 2 Sand, snow, orchard alike | Fixed |
| 3 One suspension for all | Fixed |
| 4 Upgrades cause flips | Mostly: no flips on the flat, but the bike still gets worse with upgrades (9) |
| 5 Notch at x=1043 | Fixed: no car wedges |
| 6 Bus weight | Fixed: 0-10 m/s 2.00 s, braking 11.4 m/s² (Salam 12.1) |
| 7 Rolls when parked on a slope | Partly: slower, but it never stops (4) |
| 8 Unequal wheels | Fixed: buggy .5°, tractor 2.3° |

## Faults, most important first

1. **City: hard landings sink into the road and throw the car end over end** (`city/cars.c` 42, 55, 72).
   At full gas over the bridge (z=128), 10 of 17 vehicles pitch to 89-90° on the first run, with body corners 1.1-2.5 m under the road. Picture: `shots/seq2.png`, top row is snap3 at 120 km/h, bottom row is the patch. Dropped level from 2 m, five vehicles (wanit, suv, minibus, truck, police) are still moving after 9 s. On fair lines through the hills, 4-7 of 24 roll over at 70 km/h and 14-17 at 90.
   Cause: the spring may close by only 3.2 m/s, so it lags behind the fall and then gives back more than it took; the body itself never touches the ground.
   Fix: line 42 `c = fminf(c, v->cx_[i] + (3.2f + fmaxf(0, -vdot(vp[i], n[i]))) * dt)` (after `vp`); line 55 `N += (x - trav) * k * (xd > 0 ? 10 : 2)`; line 72 clamp at `.20f` with `v.y = 0`; before it, eight ground contacts on sills, bumpers and roof (patch).
   After: every vehicle lands upright at up to 223 km/h, pitch 16° at most, lowest corner -.20 m. Worst settling 1.08 s, from drops of up to 3 m. Hills: 0-1 of 24 over at 70 km/h, 2-6 at 90.

2. **City: cars pass through poles and each other at speed** (134, 136; collisions are checked once per tick).
   Lamp pole .6 m off centre: Salam at 40 m/s passes and keeps 39; the super car at 74 keeps 71. Two super cars closing at 148 m/s passed through each other in 1 of 4 tries. Long walls hold.
   Fix: move the wall check into `walls(v)` and call it after every substep, with `n = 2 + (int)(v->speed * dt * 5)` substeps, 8 at most; sweep car pairs back along `v * dt` (patch).
   After: the same pole stops all of them, 0 of 4 pass through. The bike still passes at .6 m, which is outside its width.

3. **City: a parked car creeps, then runs away** (54, 48).
   Driver in, no pedals, 30 s: .41 m on 10%, .69-.80 m on 20%; on 30% five vehicles roll 97 m; on 40% all of them roll 98-150 m. Empty parked cars slide about 27 m on 40%: the parking brake is read as the reverse pedal, so the driven wheels turn backwards (line 48).
   Fix: line 48 add `&& !v->hb`; line 54 `brk = spd < .5f ? .7f : .25f`; new `still` flag that removes sideways and forward speed when all four tyres hold (patch); `veh_place` sets the car on the slope it stands on.
   After: 0.00 m on every slope to 40% with a driver, .02 m at most empty on 60% (bike across 60%: 3.85 m). The 16 parked places on the real map: 0.0000 m, before 4.17 m (EV).

4. **Hill: a parked car never stops creeping** (`hills/sim.c` 115, 121).
   In 30 s: .19-.30 m on 5%, 1.4-2.1 m on 20%, 2.8-4.1 m on 40%.
   Fix: with no pedal, `|vx| < .15` and `|w| < 1`, lock the wheel (`w = 0; ii = 0`) while contacts are solved, then restore `ii` (patch).
   After: 0.00 m on all of them, for all ten vehicles.

5. **Hill: three vehicles settle too slowly** (lines 8, 11, 12).
   At L0 in the clouds: tractor 1.60 s after 4 m and 2.27 s after 6 m, bike 1.93 s, trike 1.62 s.
   Fix, damping `c`: trike `4.6f` to `5.4f`, tractor `8.4f` to `13.0f`, bike `1.9f` to `2.7f`.
   After: worst of all vehicles, levels and heights 1.48 s (pickup, 6 m, unchanged).

6. **Hill: the ground comes through the belly** (121).
   There is no contact point between the bumpers. Depth: Ahmad .41 m (L8, stage 1, x=2263), coupe .31 m (x=151, clouds), sport .30 m.
   Fix: three more points between hull points 0 and 1, friction `.03f` (patch). After: .04 m at most.
   Side effect: from a standstill exactly on the crest at x=150 in the clouds at L0, Ahmad, bus, coupe and sport now sit on their belly. Driving over it is fine. Blocked standing starts at L0 in all stages: 76 before, 78 after (the bike lost its 7 in the clouds, others gained).

7. **City: 16 of 17 vehicles have one suspension** (37, 38, 140).
   All sag .10 m, 1.58 Hz, and settle in .57-.58 s: the truck rides like the super car.
   Fix: new fields `sag, damp` at the end of `VDef`, a value per vehicle (patch; from .055/1.2 super to .140/.95 suv).
   After: settling .20-.93 s from .6 m, roll in bends .9° (super) to 3.6° (minibus).

8. **City: the dirt loop cannot be driven** (`city/map.c` 46).
   The track slopes up to 54% sideways. All six vehicles tried stop at corner 3 of 12 and stand there. Picture: `shots/seq3.png`.
   Fix: `trk_h()` gives the loop an even grade, level from side to side (patch). After: all six finish in 72-75 s; steepest 15%.

9. **Hill: upgrades make the bike worse** (116).
   Steepest orchard climb falls from .95 (L0) to .65 (L8); 0-10 m/s in the clouds goes from 2.17 to 2.78 s.
   Fix: `- .15f; if (q > 0) mx *= q > .3f ? 0 : 1 - q / .3f` becomes `- .02f; if (q > 0) mx *= q > .15f ? 0 : 1 - q / .15f`.
   After: climb 1.00-1.05 at every level; clouds 2.13 s (L0), 1.87 s (L8).

10. **City: braking hard kills the steering** (59).
    Full brake and full steering for 1 s from 14 m/s: the body turns 19-50° but the car moves sideways only .1-.2 m.
    Fix: release the brake before the wheel locks, `else if (fabsf(vl) > 3 && v->slip[i] > 1.1f) tb *= CLAMP(1.8f - v->slip[i] * .73f, .08f, 1);`.
    After: 1.9-2.5 m sideways, and the stop from 50 km/h is shorter (Salam 10.1 to 9.7 m, truck 12.3 to 10.6 m).

11. **City: the EV stops pulling at 98 km/h** although its limit is 180 (52: the engine speed cut applies to it, and it has one gear).
    Fix: `if (rpm > 6600 && !elec) T = 0;`. After: 180 km/h, 0-100 in 6.0 s.

12. **City: other drivers get stuck** (`ai()` in `cars.c` 120, `jobs.c` 42, 51-52).
    Traffic cars meet nose to nose and never reverse, so my test pilot could not leave home for jobs 3 and 9. In the race the rivals pass 1 and 3 of 10 gates in 150 s: they start facing away from the first gate and cut the corner into a fence.
    Fix: a two-second back-off in `ai()`, and in `race_ai` a correct start direction, driving round the block corner, avoiding poles and overtaking (patch).
    After: job 3 is done; job 9's start is still blocked for the pilot; both rivals finish in 79 s.

## Five details

- City tractor: on dirt and grass it climbed only 22% and 14%, less than the suv (40 / 38). The patch gives it `.92f` grip there: 28% and 28%.
- Hill: holding reverse in the clouds at high levels pays flip money again and again (26000 in one minute, summed over ten vehicles at L4 and L8 with fuel kept full). The patch pays only near the furthest point reached: 9000. The sport car still gets 8000, so this needs a better rule.
- City bike: on grass with half steering it now climbs only 2% (16% before), and it slides more at full gas and full steering (52°, before 39°). Tune its grip after the patch.
- City reverse speed is 32 km/h for every vehicle except the tractor. Give the truck and stuta a lower one.
- City hills at 90 km/h still turn over 2-6 of 24 runs. Acceptable for a jump at that speed, but worth a look.

## Merging into the live code

The live files have changed since snap3. In a trial on a copy, `city.h`, `map.c` and `hills/sim.c` take the patch as it is. Two places need merging by hand:
- `city/cars.c` 136, the car-pair loop: the live version has new damage code there. Keep it and add only the sweep (fault 2).
- `city/jobs.c`, `race_ai`: already rewritten in the live code. Leave the patch's version out and measure the new one.

## Not checked

The live code itself, two players, the Windows and PS3 builds, frame rate with the patch, how the new ride heights look on every vehicle, and hitting people (`people.c`). The new dirt loop was seen in two pictures only.

Rejected because in snap3 three of the six conditions fail in each game: still when parked, settling within 1.5 s, and nothing passing through ground or wall.

القرار: مرفوض
