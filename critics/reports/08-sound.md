# 08 Sound, round 1

**This is measurement, not listening.** I rendered every effect, engine and track loop from the frozen `common/snd.c`, and ran `hills/sim.c` with its AI at full throttle for 60 s in four car pairs.

A tested patch for defects 1 to 9 is at `/tmp/claude-0/s/815335916042/scratchpad/c08/fix.diff` (scratch: copy it to keep it). "After" values come from it.

| Condition | Result |
|---|---|
| Music original | **Fail**: one phrase is a known tune |
| No noise, click or cut | **Fail** |
| Engine follows revs, differs per car | Revs pass, **per car fails** |
| Music does not cover effects | Pass, except the menu click |

## Defects, worst first

1. **Three of six cars have the same engine.** Salam's car, Ahmad's car and the buggy all use kind 0: sample difference is 0. The pickup and bus share kind 2, which is the car's waveform lowered (harmonics 1 to 6 within 1 dB). Lines 138-141. *Change:* use the model below, one table row per car. The patch adds the model, not the six rows.
2. **Engines vanish on small speakers.** 87-100% of car and diesel energy is under 150 Hz. Through a 200 Hz high-pass, idle is -52 LUFS against music at -26 to -30. *After:* car idle -43; full throttle -24 becomes -21.
3. **Track 3 "طريق الجبل" contains a known tune.** Lines 79-80, bars 1-2 and 7-8, play 4 7 9 7 4 2 4 2 (semitones), eight notes in a row (one repeat ignored) of [Camptown Races](https://www.carvedculture.com/en-no/blogs/articles/stephen-foster-camptown-races-kalimba-tab). *Change:* bar 1 to `0,R,4,R,7,R,9,R,5,R,7,R,R,4,5,R`; bar 7 to `0,R,2,R,4,R,5,R,9,R,7,R,5,R,2,R`. The match drops to five notes.
4. **Siren freezes after about 8 minutes of play.** Line 146: past 512 a float cannot add 1/48000. The siren sticks at 506 Hz; the skid tone drifts from 608 to 1216 Hz, then disappears. *Change:* `siren_t += .55f / SR; siren_t -= (int)siren_t;` and use `fsin(siren_t)`; give the skid its own phase.
5. **Crash clips.** Line 28 plus the ouch: 2.25 before the limiter, 40 samples flat; two in one tick reach 4.2, 14 ms flat in total. Lines 125 and 150. *Change:* replace `soft` with a peak limiter at 0.9 (instant attack, 140 ms release). *After:* 0.90, no flat run.
6. **Oud is out of tune.** Line 94 truncates the string length: +5 cents low, +31 cents at the top note, against an exact bass. *Change:* add an allpass fractional delay. *After:* within 0.2 cents.
7. **Clicks in the music.**
   - Kick starts at a random phase (line 106): steps up to 0.21 of full scale. *Change:* `dumT = dumP = 0`.
   - Bass jumps on each beat (line 110). *Change:* 4 ms attack.
   - Five strings are too few: track 1 cuts 46 ringing notes per loop. *Change:* 8 strings.
8. **Skid is a test tone.** Line 144: a fixed 832 Hz sine holds 52% of the energy. *Change:* wander the pitch with filtered noise and cut the hiss from .35 to .10.
9. **Smaller faults.**
   - `SFX_HORN2` and `SFX_WARN` (lines 36, 43) end at full level: add a 20 ms release.
   - The trike has DC of 0.04.
   - Volume changes jump: smooth them.
   - Denormals make silence cost 35 ms per second of audio. Snap values below 1e-5 to 0. *After:* 1.8 ms.
10. **Menu click is weak.** Line 30: median 6 dB over music in its best band, sometimes -2. Raise `.3f` to `.5f` (not in the patch).

**Passed:** loop seams match ordinary beats, driving peaks at 0.73, at most 9 of 14 voices were used. Every other effect clears music plus engine by 18 dB (median).

**CPU on a 2.3 GHz Xeon:** 4.9 ms per second for music plus two engines, 21 ms worst case. Not measured on a PS3.

## Engine model and new kinds

`fire` has 24 slots per 720 degrees. Each digit fires a decaying pulse into two fixed resonators. Full throttle measures -14.5 to -19 LUFS.

| Kind | fire | rpm | decay | f1 / q1 | f2 / q2 | a2 | noise | level |
|---|---|---|---|---|---|---|---|---|
| 3 motorbike | `9........8..............` | 1200-10500 | .975 | 330 / .35 | 1700 / .35 | 1.2 | .5 | .96 |
| 4 tractor | `9.......7.......8.......` | 450-2300 | .975 | 95 / .40 | 520 / .45 | 1.1 | 1.2 | 1.82 |
| 6 big V8 | `9..6..9..9..6..9..6..6..` | 600-5800 | .988 | 105 / .35 | 380 / .40 | .9 | .4 | .91 |
| 7 sports | `9...8...9...8...9...8...` | 1000-9500 | .960 | 480 / .40 | 2300 / .40 | 1.3 | .35 | .58 |

Kind 5, electric: no pulses. Whine at 90 + 2100 x rpm Hz, partials .35 and .2, level .21, plus tyre noise by speed.

## City ambience (prototype: `c08/amb.c`, 6.7 ms per second)

- **Traffic hum:** noise low-passed at 220 Hz plus a 95 Hz resonance, swelling every 4-9 s. Play at -30 LUFS.
- **Birds:** 3-7 chirps of 45-90 ms, 2.8-4.6 kHz, falling 24%, 2-6 s apart, random pan. -36 LUFS.
- **Market:** six buzz voices, 105-225 Hz. Two drifting vowels (330-780 and 900-2000 Hz), 3-5.5 syllables per second, no consonants, so no words. -35 LUFS.

## Details to add

1. The city needs per-engine pan and 8 slots; `snd_engine` has 4 and no pan.
2. `hills` never calls `snd_wind` or `snd_skid`; connect speed and wheel slip.
3. Revs stay above .9 for 64-86% of driving, a drone. Add four gears.
4. Add an engine start and a stall when fuel ends.

**Not checked:** tracks 0 and 4 (hijaz) against Iraqi songs such as "فوگ النخل"; I found no notation. A musician must hear them.

القرار: مرفوض
