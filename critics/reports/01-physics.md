# Critic 01: vehicle physics, round 1

Scope: `hills/sim.c`; the city game does not exist yet. Tests are in `/tmp/claude-0/s/815335916042/scratchpad/c01/`. All fixes are in `c01/physics-fixes.diff` (against the snapshot); "after" numbers come from it. L0/L8 = upgrade level.

| Condition | Result |
|---|---|
| Parked car still | Pass on flat: 0.00000 m in 10 s. Rolls on slopes (7) |
| Settles < 1.5 s | Pass: 1.15 s worst, 4 m drop |
| Weight transfer | Pass: rear/front 50/50, gas 69/31, brake 20/80 |
| Surfaces differ | **Fail** (2) |
| Vehicles differ | **Fail** (3, 6) |
| No tunnelling | **Fail** (1). Ground and walls hold at the 45 m/s cap |

## Defects

1. **Cars leave the world (42, 140).** Holding reverse from the start at L8 climbs the 1.3 slope and falls past x=-20 in 4-8 s (five of six cars; the bus also at L0 in the clouds), then teleports forever (108 times in 20 s). The far end, x>8171, does the same.
   Fix, after `q->x += ...`: `if (q->x < -15) { q->x = -15; if (q->vx < 0) q->vx = 0; }`, and the mirror at `(NH - 60) * STEP`. After: 0 teleports.

2. **Orchard, sand and snow feel the same (12-18, 130, 132).** Salam: 0-10 m/s takes 1.97 s and 5 s of coasting covers 49 m on all three. Only locked grip changes (1.16 / 0.98 / 0.77).
   Fix: add `roll, visc, kin` to `Stage`: orchard .015,0,.85; sand .06,.010,.90; snow .02,.002,.80; marsh .04,.006,.85; clouds .02,0,.85. Multiply wheel `m` by `kin` when pre-solve slip >1.5 m/s. After line 132, take `jn*(roll+visc*|v|)` off each grounded wheel. After: 2.03 / 3.02 / 2.13 s, 47 / 29 / 43 m. Side effect: at L0 on snow, Salam stalls from rest at 5 of 59 points, not 3.

3. **All six suspensions are one suspension (5-10, 103).** 1.72-1.92 Hz, damping .44-.47, same travel.
   Fix: new `trav` field replaces `.26f`; `k, c, trav`: Salam 71,5.3,.26; Ahmad 57,4.9,.30; pickup 123,7.3,.20; trike 84,4.6,.17; buggy 34,4.2,.38; bus 79,10.4,.24. After: 1.35-2.31 Hz, settling within 1.38 s.

4. **Upgrading causes flips on flat ground (110).** L8 buggy braking from 29 m/s rotates 249°. L8 trike and buggy flip at full gas in the clouds. The trike climbs 0.65 at L8, 1.05 at L0.
   Fix: when wheel `i` is grounded and the other is not, `q = (i ? -lean - .3f*b->w : lean + .3f*b->w) - .15f; if (q > 0) mx *= q > .3f ? 0 : 1 - q/.3f;` (`lean` = body angle minus ground angle). After: no flips, 26° worst.

5. **Notch traps cars (40).** Stage 1, x=1043: Salam, pickup and bus wedge at L0 under full gas.
   Fix after smoothing, 12 passes: `q = (H[i-1]+H[i+1])*.5f - H[i]; if (q > .05f) H[i] += q - .05f;`. After: all six pass at L0.

6. **The bus has no weight (10).** It beats Salam to 10 m/s (1.65 against 1.97 s) and brakes harder.
   Fix: torque 11.2, topw 38, grip 1.0. After: 2.02 s, braking 10.9 instead of 12.5 m/s².

7. **No parking hold (109).** Cars roll 4-7 m in 5 s on a 10% slope.
   Fix: `T = (fabsf(b->vx) < .4f ? 2.2f : .22f) * d->mass;`. After: 0.2 m or less.

8. **Shared `wy` tilts cars with unequal wheels (57, 59, 101, 123).** Buggy -0.85°, tractor -6.6°.
   Fix: `#define WY(d,i) ((d)->wy - (i)*((d)->r[0]-(d)->r[1]))`, scale `topw` by `r[0]/r[i]`. `draw.c` 125 needs it too (not patched).

## New rows (last value is `trav`; set `NCARS` 9; draw.c needs bodies)

```c
{"تركتور الفلاح","بطيء بس يطلع الجبل",60000,1.7f,.30f,{-1.10f,1.25f},-.28f,{.74f,.46f},{.8f,.2f},21.0f,16,96,8.4f,1.15f,40,-.45f,1.15f,2,7,{-1.35f,-.10f,1.65f,-.10f,1.7f,.35f,.35f,.5f,.1f,1.35f,-1.05f,1.35f,-1.35f,.35f},.16f},
{"ماطور البر","خفيف وواگف على تاير واحد",45000,.45f,.06f,{-.70f,.80f},-.40f,{.36f,.36f},{1,0},2.9f,53,21,1.9f,1.2f,26,-.12f,1.05f,1,6,{-.45f,-.22f,.40f,-.22f,.80f,.45f,.1f,.55f,-.95f,.42f,-.6f,.1f},.34f},
{"كوبيه الليل","عريضة ودفعها ورة، تحب التبليط",110000,1.15f,.13f,{-1.14f,1.38f},-.30f,{.40f,.40f},{1,0},7.4f,56,105,6.6f,1.16f,32,-.25f,.74f,0,8,{-1.9f,-.24f,1.95f,-.24f,2.0f,.06f,.9f,.2f,.25f,.56f,-.75f,.56f,-1.75f,.24f,-1.95f,0},.20f},
```

L0 top speed / orchard climb / snow climb: tractor 9.9 / .95 / .65; bike 16.0 / 1.05 / .45; coupe 18.8 / .70 / .35. The bike needs fix 4.

## City car model

Prototype: `c01/city.c` (120 Hz, SI, flat ground).

- **Body:** M 1250, wheelbase L 2.6, track 1.55, CoM h .52, r .32, wheel I 1.3.
- **Suspension:** ray per wheel; N = kx + cẋ + .35k(xₗ-xᵣ), N≥0; k = Mg/(4·.10); c = 2√(kM/4)·(.35 bump, .55 rebound); 10k beyond .22 m. Tyre forces act .35h above ground, giving load transfer.
- **Tyre:** v' = max(|vl|,2); κ = (ωr-vl)/v', α = vs/v'; S = √((κ/.10)²+(α/.14)²); f = S(2-S) below 1, else 1-(1-kin)·min((S-1)/3,1). F = μNf/S·(κ/.10, -α/.14), clamped to μN. μ = 1.05·surface·(1-.08(N/N₀-1)).
- **Surface μ, kin, roll:** asphalt 1,.82,.012; wet .72,.70,.012; dirt .68,.85,.035; sand .55,.90,.10; grass .50,.80,.05.
- **Wheel spin (implicit):** ω = (ω+dt·T/I+A·vl/r)/(1+A), A = dt·C·r²/(I·v'), C = μNf/(.10S).
- **Engine:** 230(1-.8((rpm-4200)/4200)²) Nm; gears 3.4/2.1/1.45/1.12/.9, final 3.7, efficiency .88. Up at 5900; down if the lower gear stays under 4300; .22 s cut.
- **Brakes:** 1.15μMgr, 62/38. **Handbrake:** rear lock, rear μ×.72, assists off.
- **Steering:** min(.61, atan(.95μgL/(v²+1))+.07).
- **Assists:** torque×clamp(1-.6(S-1.3),.25,1); yaw torque -2.5·Iy·(ωy-target).
- **Motorbike (untested):** two rays; lean target atan(v·yawrate/g), limit 48°, approach 8/s; falls at impact >7 m/s.
- **Collisions (untested):** boxes, 16 m grid; J = -(1+e)vn/(Σ1/M+Σ(r×n)²/Iy); e .15 wall, .25 car; friction .35J; push out 60% per step; sweep above .5 m/step.

Measured (rear drive): 0-100 km/h 7.9 s, top 203, 100-0 43 m, .97 g asphalt, .50 g sand, handbrake 121° in 1.25 s, no rest drift. Cost .35 µs per car-step on this PC; my PS3 estimate for 14 cars is under 0.5 ms.

القرار: مرفوض
