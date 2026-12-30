# notes 01 round 3 (snap5)
- hills/sim.c, city/cars.c identical snap4/snap5/live. Tests h/ and c/ copied from c01r2, rebuilt on snap5. fx/ = copy of snap5 for fixes.
- hill rest flat 0.00000 all 10 x 5 stages; bounce drop 0.5-4 m worst 1.25 s (pickup clouds L0). ok
- blocked starts L0 stage4 (clouds) x=150: ahmad bus coupe sport; L2 ahmad bus; L4 bus
- city t1,t3: parked 0.00 on all slopes to 40% (17 vehicles), bridge jumps up to 223 km/h land upright, corner max -.20. ok
- hill L4/L8 head crashes: h/pil.c: pilot that slows to 14 m/s and lands on the slope dies 1/50 (L4), 2/50 (L8) in 4 min; careless full gas 10/50. FAIR (12 m drops, 18-21 m/s down).
- belly (h/belly.c): st0 crest x=173.5-174: ahmad, bus truly trapped (gas, reverse, rocking all fail) one or two .5 m spots; salam/coupe leave by rocking. st4 to check.
- city hills t5: over 0-1/24 at 70, 2-6/24 at 90, corner up to -.77 m in the slope (duration to measure)
- city start: Salam's car parked 4.4 m behind Ahmad's; holding W hits it at 3 s; after 4 s "رجّعنا السيارة للشارع" puts the car back in the SAME place (nearest_road ignores other cars) and repeats 3x in 20 s (c/home.c). FIX: people.c:59 look for a free spot.
- clouds crest: 0 of 10917 cautious stops trapped (h/edgehang.c) => not felt
- city turned-over car rights itself after 1.4 s, so 90 km/h flips are ok
- clouds flip money: honest driving 17-21k/min at L8, flips 8-18k and die in seconds (h/money.c) => no exploit
- job 0,3,9 done; traffic 0 crash 0 stuck; dirt loop 12/12
- city corner with W+A held (c/corner.c): moto and stuta spin round (133/129 deg at 14 m/s asphalt) -> candidate fix
## STOPPED HERE (user wants to stop for today). fx/ is still a clean copy of snap5; there is NO fix.patch, nothing was changed or tested.
- city/cars.c = last round's tested patch except the car-pair line (damage); hills/sim.c the same except the race respawn line.
Next, in this order:
1. moto/stuta overspin (c/corner.c, c/spin.c). Idea, never run: cars.c yaw line `2.5f * Iy` bigger for kind 2 (6-20) and kind 1 (4-8); power cut line `sm > 1.3f ... .6f, .25f` earlier and stronger for kind 1 and 2 (from .7-1.0, slope 1.2, floor .1). Check with corner.c, spin.c, t7 (grass climb with half steer, moto 2%), t8.
2. people.c:59 stuck branch: after nearest_road, step 6 m along ry until no other car is within 5 m (as spawn_keep in jobs.c:43 does). Check with c/home.c.
3. Measure: city drops of 2-3 m settling on snap5 (not run this round); how long the body corner stays in the slope on the D hills (max -.77 m, t5); moto kerb at 30 m/s 5.28 s (t13), cause unknown.
