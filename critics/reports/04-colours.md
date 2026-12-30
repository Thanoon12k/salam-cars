# Critic 04: colour and picture quality, round 1

**Verdict:** the renderer is good. Cars still look toy-like because of torn lamps, milky glass, blue shadows and overexposure.

**Status**
- I changed nothing in the repo. Others were editing it, so line numbers are from about 13:50.
- Lighting values are tested in a private copy. Vehicle fixes come from measurements and renders; I did not rebuild any models.
- Not reviewed: people, props, dirt bike up close, PS3.

Files are in `/tmp/claude-0/s/815335916042/scratchpad/critic/`:
- `lighting.patch` holds all of section 2. It applied and rendered on the 13:55 files: `patch -p1` from the repo root.
- Pictures: `ab_current.png` (before/after), `stages.png`, `heroes.png`, `traffic.png`, `defects_a.png`, `defects_b.png`.

## 1. Vehicles
`carlist.py`:
1. **Rebake everything except muscle, coupe and super.** The other models predate the new `loft()` caps and still show dark star streaks on their tails.
2. **Lamps wrap past the flat face and tear:**
   - minibus tail (46): z .64–.78, y .76–1.06
   - suv tail (41): z .68–.82, y .78–1.04
   - wanit tail (25): z .66–.79, y .64–.93
   - salam (7): headlamp z .40–.60, indicator .612–.672
   - ev: lamp (51) .80→.70, tail bar (52) ±.73
   - muscle: headlamp (56) .88/.90→.80, tail bars (57) `.62/.67`→`.58/.63`
   - coupe (65): headlamp .84→.74, tail .86→.80
3. **Originality risk:** the muscle's three vertical tail bars plus three fender gills suggest a real car. Use one horizontal lamp and no gills. Never pair a green tractor body with yellow rims.
4. The muscle bonnet scoop hovers; sink it .03. The super has a shredded patch below its headlamps.
5. The minibus has no passenger seats. Add benches at x .1 and −.7.
6. Adjoining doors show a double shut line. Give both the same x (salam −.035, ahmad −.055, sedan −.015).

`cars.py`:
- 303: reflector bowls poke through the lens: `q.x+s*.012`→`q.x-s*.006`. Lens (304) `.016`→`.022`.
- 305: stacked lamps are buried: indicator offset `.006`→`.018`.
- 323: bumper side returns gap at the corners. Sweep one continuous strip.
- 243: wipers cross mid-glass: `+.05/+.14`→`-.04/+.00`.
- 221: pillars too thick: `.075`→`.045`, `.085`→`.05`.
- 280: mirrors float: `+.1`→`+.05`.
- 277: wheel liner `wr*1.2`→`wr*1.14`.
- 156: steel wheels clip to white: `"white"`→`"alloy"`.
- 265: `sill+.03`→`sill+.004`. 278: exhaust `L0+.12`→`L0+.20`.

## 2. Lighting (`gpu_gl.c`, `mtl.c`)
- **Shadows too blue:** desaturate ambient 40%, then ×1.12. Shadowed asphalt goes from 242934 to 2A2D35.
- **Shadow softness:** cascade 0 `.0011`→`.0024`, cascade 1 `.0009`→`.0014`.
- **Glass:** alpha was fading its reflections; fixed. Lens `FFFFFF`→`20262A`, alpha .55→.15.
- **Paint:** flake lobe `.16+.06*fl`→`.26+.08*fl`; extra sky reflection ×.35.
- **Chrome:** `E8E8EA,.16`→`D6D4D0,.20`, with 70% desaturated reflections.
- **Tail lens:** `B01010`→`7A0A0E`.
- **Fog and horizon:** blend fog 50% with the sky near the horizon. This removes the flat beige band.
- **SSAO:** faint bands on flat ground: `.012*-p.z*.12-.004`→`.006*-p.z-.010`.
- **Vignette:** .38→.22.
- **Skies:** `night` is lit like day, and `clear` makes undersides glow. The patch adds `r_sky_light(gain, sun, ground)`; call it after `r_sky_load`.

## 3. Palette
Paint renders about a stop brighter than its hex, so keep hexes dark.

**Heroes**
- Salam `10545C`.
- Ahmad `98501A`; redder oranges swallow the tail lamps. Give his lamps a chrome frame and black recess.
- Lit tail lamps need emission around (3, .18, .12); unlit they go black at night.

**Traffic** (white and taxi rendered; the rest darkened from tests that came out too bright)

| Colour | Hex | Share |
|---|---|---|
| white | C9C7BF | 34% |
| silver | 7E8285 | 18% |
| grey | 484C50 | 12% |
| taxi yellow | C4820C | 11% |
| black | 26282C | 7% |
| beige | 7A6C52 | 6% |
| navy | 1B3147 | 5% |
| dark red | 571816 | 4% |
| green | 3C4A3E | 3% |

**Others** (not rendered): wanit C9C5B6, ev 5A7078, muscle and moto 571816, stuta 1E4468, tractor 6E2A1C with cream rims, buggy 5B5A34. Keep the super off taxi yellow.

**Grading** (all rendered with the patch, sky gain 1 except night)

| Scene | Sky | Exp | Sat | Fog density/height | Fog | Sun | Ground |
|---|---|---|---|---|---|---|---|
| Orchards | clear | .85 | .95 | .0022/22 | DFE8DF | 2.55,2.30,1.90 | .10,.13,.05 |
| Dunes | clear | .66 | .92 | .0026/35 | F0D9B4 | 2.60,2.20,1.65 | .42,.33,.20 |
| Snow | snow | .62 | .92 | .0030/45 | D2E1F2 | 2.45,2.30,2.10 | .75,.78,.82 |
| Marshes | sunset | 1.30 | 1.0 | .0050/9 | E3BD87 | 2.42,1.41,.60 | .12,.10,.07 |
| Dreamy | pink | 1.45 | 1.0 | .0060/14 | D6B4B1 | 1.36,.93,.75 | .10,.13,.06 |
| City day | day | .82 | .95 | .0022/60 | D3D2CA | 2.25,2.10,1.75 | .16,.155,.15 |
| City sunset | sunset | .95 | 1.0 | .0035/40 | E0AE82 | 2.60,1.25,.45 | same |
| City night | night, gain .09 | 1.0 | .90 | .0030/40 | 2A3550 | .09,.13,.22 | same |

- Marshes use `sunset` because `golden` looks blue-white.
- Tint grass ×(.80,1,.70) and dunes ×(1.05,.94,.90).
- Street lamps: (8,6,3.8).

**HUD:** panel `0E1A20` at 80% (88% over snow). Text F4F1E8, secondary B9C4C6, coins F0B94C, Salam 5CC4C9, Ahmad F0913E, good 8FD08A, danger FF7A68. Over white, Ahmad's orange and danger fall to about 3.8:1, so use them only for icons or large text.

## 4. Ten cheap details
1. Dark contact blob under each tyre; sink wheels .015.
2. Real plate text: Arabic digits, invented city. Truck, stuta and moto plates are blank.
3. Dust on lower paint: `r_env.dust` = .48,.32,.23, amount .35.
4. Fuel flap and aerial.
5. Ribbed tail lenses.
6. Oil stains, patches and tyre marks; these also hide the 2 m asphalt repeat.
7. Driver silhouettes.
8. Dashboard cloth, prayer beads, tissue box.
9. Mismatched door or missing hubcap on 1 traffic car in 8.
10. Sagging overhead wires, roof water tanks, painted kerbs.

**Order:** apply the patch, set grading, fix lamps, rebake, then send me new renders.

القرار: مرفوض
