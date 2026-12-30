# Critic 10: gameplay and originality, round 2

Scope: the frozen copy `snap3`, hill game and city game. This is the first look at the city.

**How it was measured.** Bots drove the real game code of both games: more than 200 job runs, 60 races and 160 random drives in the city, and the round 1 test set in the hills. Pictures come from the real programs, some with a bot at the wheel. No person has played it, so fun and "understands in a minute" are judged from numbers and screens.

All changes below are in one patch that applies to `snap3` and builds without warnings: `/tmp/claude-0/s/815335916042/scratchpad/c10r2/gameplay-round2.patch` (apply inside the project with `patch -p1`). "After" numbers come from the patched code. Pictures: `/tmp/claude-0/s/815335916042/scratchpad/c10r2/keep/`; names starting with `F_` show the patched game.

| Condition | Hill game | City game |
|---|---|---|
| Two players on one map | Pass | Pass: split view, one shared car and separate cars all work. Weak points in 5 |
| Playable with and without a race | Pass | **Fail** (1): the race has no working opponents |
| New player understands in a minute | Pass, one small fix (H1) | **Fail** (2, 3) |
| Difficulty rises gradually and is fair | Pass | **Fail** (4, 6, 7) |
| Original | Pass | Pass: no brand or other game's name in code, signs or credits. The tunes belong to critic 08 |

## Hill game: the ten round 1 points

Nine are fixed and one (9) is fixed in part. All tests were run again:

| Point | Round 1 | Now |
|---|---|---|
| 1, 3. Races nobody finishes | 102 of 550 | 1 of 550, and the time limit ends it |
| 2. Cars trapped for good at full upgrades | 12 of 50 | 1 of 50 |
| 4. Runs that never end | 28 of 300 | 0 of 100 |
| 5. Cans jumped over on the cloud stage (stock) | 15 of 44 | 6 of 46 |
| 6. All stages open / all cars bought | minute 82 / 163 | minute 40 / 92 |
| 7. Default race gap | 3.3% | 0.4%; equal cars tie exactly |
| 8. Leaving from pause | money lost | paid and saved |
| 9. Help | 5 s | 15 s, still too short (H1) |
| 10. First possible flip (stock) | never | at 415 m |

**H1. The air help leaves just before the first jump.** `hills/main.c:142` hides it at 15 s; the first real hop comes at 17.4 to 17.6 s. Fix: `15` to **22**.

**H2. A race can trap a beginner.** A fully upgraded motorbike on the cloud stage crashed 68 times at 329 m, because `hills/sim.c:199` always restarts it 3 m back. Fix: each repeat crash at one spot starts 5 m further back, up to 28 m. After: it finishes the 1000 m race.

## City game: what stops approval, most important first

1. **The race has no opponents.** `jobs.c:50`, `map.c:269`. In 28 races neither rival ever finished; the best passed 3 of 10 arches. They start facing away from the first arch and then jam on the kerb and river rail. A player at 28 km/h leads after a minute (`race_00700.png`, `race_04200.png`). The race panel shows neither place nor time.
   Fix: new `race_ai()` that follows the lanes and slows for bends; turn `corn` round (`PI / 2` to `-PI / 2`); show place, arch and time. After, a player at 65 km/h in 6 races per level wins 6 at level 0, 3 at level 1, 5 at level 2 and none at level 3 (second place in 4).

2. **Nothing tells a new player where to go or how to drive.** `main.c:80, 82`. After "سيارتك باب البيت" the screen has no goal. The nearest lantern is 185 m away and the small map covers about 100 m, so it is empty (`s1_00200.png`). The driving keys appear only in a help page.
   Fix: "الشغلة الجاية" with name and distance, its route on the small map, and the keys on screen for the first 16 s. After: `F_free_00400.png`.

3. **A job hides that it needs its own vehicle.** `jobs.c:63, 75`. Take the taxi job in Salam's car and it says "روح للزبون". You cross the river for about 45 s, and only there does it say "هاي الشغلة تريد تكسي" (`taxi2_03300.png`).
   Fix: until the player is in it, the panel says "بالأول اصعد: تكسي" and the lantern and route point to that vehicle. The same applies to a loaded vehicle left behind. After: `F_taxi_00300.png`.

4. **Difficulty never rises.** `jobs.c:8`. All ten jobs are open from the start and a repeat is identical. A bot at 29 km/h finished 87 of 90 runs. The hurried student has 95 s for a trip of 31 to 40 s.
   Fix: three jobs open at first, the rest after 1 to 6 finished jobs; each good finish raises that job a level, up to 3, with less time, faster rivals and 15% more pay. Student limit 95 to **56 s**, less 6 s a level. After: the slow bot starts failing the student job at level 2.

5. **Two players: the race winner is never announced.** `jobs.c:60, 49`. "سلام طلع الأول!" is replaced in the same frame by "خلصت الشغلة", and the race stops for the other player at once. Ahmad's half also has no job panel (`twolunch_00450.png`), and the help page never lists his keys.
   Fix: announce the winner with the prize, give the second player 15 s to finish, draw the panel in both halves, and add a help page for each player. After: `F_twojob_01500.png`, `F_help_00300.png`.

6. **Money and the good name have no use.** Money is only paid in and fined out. The good name matters only below 15, and the game starts at 40.
   Fix: `people.c:69`. Each neighbour's car needs a good name to borrow (10 to 75) and has a price to keep (12,000 to 120,000). Bought cars wait at the house and are saved. After: `F_buy0_00190.png`, `F_suv_00200.png`.

7. **The victim is blamed.** `cars.c:136`. A player standing still and hit from behind at 50 km/h loses 5 points of good name and collects a third of a fine. Touching a race rival counts too, and the fine comes with no warning.
   Fix: blame only the faster of the two along the line of impact, never in a race, and warn once at half the limit. After: 0 points lost at every speed tested.

8. **Three jobs cannot pay what they promise.** `jobs.c:57`. Food and ice lose value from the first second, so a clean lunch trip at 50 km/h pays about 3,000 of 4,000. Pay is also uneven: 15,559 a minute for the furniture job against 2,287 for the taxi.
   Fix: no loss for the first 45, 53 and 40 s, and new pay figures. After, at 50 km/h: a clean lunch trip pays in full, and all jobs give 5,000 to 9,000 a minute.

9. **"لعبة جديدة" wipes the saved game without asking.** `main.c:61`. A 90,500 dinar save became 5,000 after two presses. Sound settings are also lost on leaving (`main.c:67`).
   Fix: a yes/no question first, and save when leaving the settings.

10. **Failing a job sends you back across the town.** `jobs.c:49` asks "نعيدها؟" but offers no button.
    Fix: for 9 s, "نعيد" (circle, or Q) restarts it from its first lantern, and the message says why it failed.

11. **Wedged cars and wrong-way parking.** 4 of 160 random drives ended with a car that 25 s of rocking did not free. Five parking spots face oncoming traffic (`map.c:267-270`).
    Fix: after about 4 s of pushing without moving, the car returns to the road; turn the five spots round. After: 0 of 160.

## Up to five details

1. Damage shows "السيارة تعبانة هواية" but changes nothing. Let it cost some engine power and offer a paid repair at the fuel station.
2. A second player riding as passenger has nothing to do. Give him the horn and calls such as "يمين" and "يسار".
3. Player two's full map draws player one's route (`main.c`, `S_MAP`).
4. Several race jobs would be worth more than one: a hill track race on the existing dirt loop needs only new arch positions.
5. "استعير صغيرة" and "صغيرة صارت مالتنا" read oddly; use "السيارة الصغيرة".

## Not checked

- Real people, real gamepads, and the PS3 build.
- Sound and music by ear.
- Long sessions: how it feels once all jobs reach level 3.
- The patched city at night, and its speed on a weak machine.

القرار: مرفوض
