# Critic 10: gameplay and originality, round 1

Scope: the hill game only. The city game does not exist yet, so nothing here covers it.

**How it was measured.** Bots drove the frozen `hills/sim.c` over 10 cars, 5 stages and upgrade levels 0, 4 and 8 (L0, L4, L8). The careful bot has a 0.13 s reaction delay, eases off when the nose lifts, reverses for a run-up and levels the car in the air. The throttle-only bot stands in for a careless beginner. No person has played it, so fun and "understands in a minute" are judged from numbers and screens.

Tests and pictures: `/tmp/claude-0/s/815335916042/scratchpad/crit/10/` (pictures in `keep/`).
All `sim.c` changes below are in `gameplay-fixes.diff` there. "After" numbers come from the whole diff applied together. The `main.c` changes are not in it and are untested.

| Condition | Result |
|---|---|
| Two players on one map | **Pass.** Split and shared screens both work (`race_start.png`, `shared.png`). Neither can hinder the other: player 1's path differs by 0.0000 m with and without player 2, and each has their own coins and cans |
| Playable with and without a race | **Fail** (1, 3) |
| New player understands in a minute | **Fail** (9). Four presses from title to driving is good |
| Difficulty rises gradually and is fair | **Fail** (2, 4, 5, 6) |
| Original | **Pass for the hill game's names, characters, stages and drawings.** No brand or other game's name in the code. Look of the cars: critic 05. Two hijaz tunes still need a musician's ear: critic 08 |

What already works: skill matters (L8, careful 2614 m against throttle-only 263 m). Slopes grow smoothly (orchard 28 degrees in the first 500 m, 46 at 4 km). The first run lasts about 3 minutes and pays for the second stage.

## What stops approval, most important first

1. **Races that never end.** `sim.c:211` only ends a race after someone finishes. With stock cars, 102 of 550 pairings (every pair, 5 stages, 1000 and 2000 m) end with nobody at the line and run forever. In the real game: 303 s, both buses wedged, race still running (`stale.png`).
   Fix in the race branch: `if (game_time > 30 + race_len * .15f) return 1;`.
   Then `main.c:50` must pick a winner when nobody finished, because today it would name Ahmad: `P[0].finished != P[1].finished ? P[1].finished : P[0].finished ? P[1].finish < P[0].finish : P[1].dist > P[0].dist`.

2. **V-shaped dips trap long cars at any upgrade level.** `sim.c:45`. At L8, 12 of 50 car and stage pairs stop for good with fuel left; 20 random pedal programs of 25 s each did not free them. Stage 1 at L8: bus 603 m, coupe 868, Ahmad 1240, sports car 1597. Stage 3 at L8: coupe 1390, pickup 1775. At L0 the bus already stops at 251 m (stage 1) and 670 m (stage 3). In the real game the 150,000 bus ends at 251 m on the first paid stage (`lock.png`).
   Fix: 12 passes to **80**, and both `.05f` to **`.016f`**. After: 1 of 50.

3. **Race hills too steep for the starter cars.** `sim.c:43`. Salam and Ahmad's own cars cannot both finish in 5 of 10 stage and length choices.
   Fix: `(1 + (i * STEP) / 5000)` becomes `(mode == MODE_RACE ? .80f : 1 + (i * STEP) / 5000)`. After, with 2: the starter cars finish all 10, and 1 of 550 pairings has no finisher (item 1's limit ends it).

4. **Runs that never end after the fuel is gone.** `sim.c:182` needs the rear wheel on the ground. A car resting on its belly never satisfies that: 28 of 300 solo runs and 3 of 10 together runs hang.
   Fix: `p->ground[0] > 0` becomes `(p->ground[0] > 0 || p->ground[1] > 0 || p->chassis_ground)`. After: 0 of 300 and 0 of 10.

5. **Fuel cans are jumped over.** On "فوگ الغيم" cars fly over 15 of 44 cans at L0 and 47 of 82 at L8. The starter car misses the 540 m can and dies at 629 m.
   Fix `sim.c:187`: `ly > -1.4f` becomes `ly > (items[k].kind ? -4.f : -1.4f)`. Fix `sim.c:52`: put each can on the steepest climb within the next **26 m**, where wheels are on the ground. After: 6 of 46 and 28 of 101; other stages 0 at L0.

6. **Dearer cars and stages give less.** Mean distance over L0, L4 and L8: buggy (80,000) 3933 m, but coupe (110,000) 1290, bus (150,000) 1942, sports car (220,000) 1661, and the motorbike (45,000) 1304 against 2413 for the free car. The free stage also pays most: 9595 a minute at L0 against 3264 to 6357 on the paid ones.
   Fix, after 2: buggy `sim.c:9` **130000**, motorbike `sim.c:12` **20000**, coupe `sim.c:13` **80000**. Fix `sim.c:190`: multiply the coin by `{10, 16, 18, 14, 22}[stage] / 10`. After, at L4: 13661 on the free stage, 15437 to 20803 on the paid ones. All stages open by minute 40 and all cars by minute 92 (before: 82 and 163).

7. **The default race favours Salam.** Ahmad's car is 3.3% slower on average, up to 8%, where both finish. Ahmad also starts 1.5 m ahead.
   Fix: `sim.c:6` torque 4.75 to **5.7**; `sim.c:74` `i ? 1.5f : 0` becomes `i && md != MODE_RACE ? 1.5f : 0`. After: mean gap 0.4%, and equal cars tie exactly.

8. **Leaving from pause throws the money away.** `main.c:100`: 340 m and 385 coins, back to the menu, purse 0 (`pqm.png`). "من الأول" skips the payout too. Pay out and save before both, as `finish()` does.
   Also `main.c:101`: holding gas on the keyboard flips the result menu between its two choices, because gas is also "up". Use only `LF_ || RT_`, and ignore OK for the first **0.6 s**.

9. **The help disappears too soon.** `main.c:141` shows it for 5 s, even if nothing is pressed. The air-tilt line is gone before any jump, and nothing explains the red can or the head.
   Fix: while `best[0] == 0`, keep it for **15 s**. Add one line each, once: at the first can "الجلكان الأحمر يفوّلك"; on the first hop over 0.5 s, the tilt line again; after the first crash "دير بالك على راسك من تنگلب". In split view draw one line only: two rows cover the cars (`race_start.png`).

10. **"گلبات" is in the name, but the first stage never allows one.** With the starter cars the longest hop is 0.55 s; a flip needs about 1.36 s. None of the 83 take-offs could become a flip.
    Fix `sim.c:34`: a ramp every **240 m**, from 150 to 174 m at **.36** per metre, dropping over 4 m. Fix `sim.c:119`: `7.2f` to **`9.f`**, `5.2f` to **`6.2f`**. When tuned: first flip possible at 415 m with stock cars and at 175 m at level 2. After: 0 of 50 careful L0 runs end on the head.

## Up to five details

1. Coins and cans sit at the same distances on all five stages (`sim.c:53-55`). Use `hash2(g + stage * 977, ...)`. Included in the diff.
2. After 4 s wedged with the gas held, show "علگت! ارجع ليورا وخذ دفعة".
3. The best race time is saved but never shown (`main.c:49`). Show it on the stage card.
4. A "سباق متعادل" choice that ignores upgrades, so a new player can race an old one: full upgrades take Salam's car from 88.5 to 62.4 s over 1000 m.
5. Show the distance to the next can under the fuel bar when fuel is below 22%.

## Still open after the diff

- Three stock cars still stop on the snow stage (pickup 1476 m, bus 1252, coupe 760). These are climbs that need upgrades, not dips.
- The motorbike crashes on its head in 5 of 5 careful runs at L8.
- Throttle-only driving at L8 lasts 14 s. That is fair, but upgrades punish a beginner.

القرار: مرفوض
