# Critic 02: environment, round 1

Scope: the hill game (`snap2`); the city game does not exist yet. I measured prop, road and water heights over the first 2-3 km of each stage. I also rendered 5-9 places per stage through the game's own `draw_world`, mostly at play distance (40-56 px per metre).

Files are in `/tmp/claude-0/s/815335916042/scratchpad/crit/02/`:
- `environment.patch` holds every `draw.c` change below. It dry-runs cleanly on the repo's current `hills/draw.c` (`patch -p1`). "After" results come from my private copy with it applied.
- `evidence/` holds the before and after pictures named below.

| Condition | Result |
|---|---|
| Each stage recognised at first look | **Fail.** Diyala, Samawa and the mountain pass. The marsh start is a dark pit (1). The clouds look like a snowy hill under a brown sky (5) |
| No visible texture repeat at play distance | **Fail on snow only** (7). No repeat found on grass, sand or mud |
| Trees and buildings sit on the ground | **Fail** (2, 3, 4) |
| Fog gives depth, road stays clear | **Fail in the clouds only** (6). Elsewhere fog on the road 45 m away is at most 24% |
| Small details near the player | **Fail in the clouds only** (5): several views have nothing small near the car but coins |

## What stops approval

Line numbers are for `hills/draw.c` in `snap2`.

1. **The marsh road is under water (line 41).** 36.5% of the first 3 km is submerged, 21.5% by more than 1 m, up to 6.2 m. At 20, 130 and 1150 m the vehicle is partly or fully hidden. At the start the water plane is above the player, because the average includes the wall behind the start. Pictures: `02`, `04`.
   - Fix: replace `water_y` with a table built once per stage. For each road sample take the lowest road height within ±30 m, ignoring samples before index 30. Average that over ±30 m, then subtract `.35`.
   - After: 0% submerged, and the steepest water tilt drops from .29 to .135. Pictures: `03`, `05`.

2. **Bridge posts hang in the air (line 106, `tools/props.py` 146).** 74 of 175 post pairs end above the water, by up to 3.7 m. Posts also lean with the deck, and the rails break at each joint.
   - Fix in `draw.c`: replace `m_rotz(sl)` and its scale with `k = m_scale(1, 1, 1.75f); k.m[1] = (b - a) / 4;` so the deck slopes and the posts stay upright.
   - Fix in `props.py`: post `cyl((x, -1.9 + .55, z), "y", .085, 4.9, 9)` becomes `cyl((x, -4.35, z), "y", .085, 10.9, 9)`, then rebake `bridge`.
   - `bpy` is not installed here, so I tested by moving the vertices. That model is `fix/assets/bridge.mdl`.
   - Apply together with 1: the lower water needs the longer posts.

3. **Trees float or sink (lines 77, 99, 122).** Props use the exact height formula, but the drawn ground is a coarse mesh (up to 55 m between rows).

   | Prop | More than .3 m in the air | Worst |
   |---|---|---|
   | Snow pines, far | 42% | 20.5 m |
   | Snow pines, near | 16% | 7.1 m |
   | Samawa palms, far | 45% | 1.9 m |
   | Diyala palms, far | 14% | 1.6 m |

   - Pines hang against the sky at 900 and 1100 m on the mountain. Picture: `01`.
   - Fix: add `my(x, z)`, which interpolates the same triangle that is drawn, and use it instead of `gy` on those three lines. It costs about three `gy` calls per prop, so store the height in the chunk if critic 09 objects.

4. **Tents float on slopes (lines 22, 98-99).** 88% have a corner more than .3 m in the air, up to 2 m. Rocks and sheep also stand inside them. Large rocks (`rock2`) float in 29% of cases.
   - Fix: try 8 places, 4 m apart along the chunk, and keep the flattest. Drop the tent if its corners still differ by more than 1.1 m. Sink `rock2` by half its height difference.
   - List `tent` first on line 22, and skip any other prop within 5.5 m (x) and 4.5 m (z) of it. The patch does not move animals.

5. **The cloud stage does not read as clouds (lines 25, 163).** The sky is grey-brown (`B59E9C` to `B8A29F`). The road uses the snow texture, with its dirt marks and cracks.
   - Line 25: fog `D6B4B1`→`F0A4C6`, exposure `1.45`→`1.30`, saturation `1.0`→`1.12`.
   - Line 25: sun `{1.45f, .98f, .88f}`, ground light `{.30f, .16f, .24f}`, both textures `"white"`, tint `F6CFE0`.
   - Line 25: lanterns `14`→`24`. Add small clouds on both road edges: `{"cloudlet", 90, -4.0f, -5.4f, .35f, .70f, -2.4f}` and `{"cloudlet", 80, 4.4f, 6.0f, .30f, .55f, -2.6f}`.
   - Line 163, after the loop: `mg[4]->normal = mg[4]->blendn = r_tex("flat_n");`. Without it the ground renders black.
   - After: sky `C489AA` to `C88FB1`. Pictures: `06`, `07`.

6. **Fog covers the car in deep cloud valleys (line 177).** Fog thickens with absolute depth. In the lowest valley (about 2700 m) it reaches 57% on the car and 72% on the road 45 m away.
   - Fix, before `off = ...`: `{ float e = expf(smooth_h(tx, 60) / r_env.fog_height); if (e < 1) r_env.fog_density *= e; }`
   - Picture: `08`, top before, bottom after.

7. **The snow texture repeats, and brown wedges show on slopes (lines 23, 66).** The same dark crack appears about five times across the foreground, every 4.5 m. Far slopes show regular columns. Steep slopes show a hard-edged brown triangle.
   - Line 23: snow scale `.22f`→`.105f`. The repeat strength falls from .20 to .13, and one large crack remains in the same view.
   - Line 66: `/ .4f) * .9f`→`/ .9f) * .35f`.
   - Picture: `09`.

## Not checked

- Split screen, the PS3 build and speed.
- Stages 2-5 were posed, not driven. Only Diyala was also checked in a live drive.
- The pink is my choice from renders; critic 04 should confirm it.

القرار: مرفوض
