# Critic 07: interface and Iraqi dialect, round 1

**Tested:** snapshot `build/hills` at 1280x720 (solo, two-player, race, every menu, about 500 frames), plus a small test program that forced crash, no-fuel, pause and garage screens and measured text. Images are in `scratchpad/c07/` (`k/`, `h/`, `m8.png`).
**Not tested:** a real pad, a real TV, a PS3, or text over the new 3D scenes.

| Condition | Result |
|---|---|
| Dialect, no mistakes | Fail: 12 strings to change |
| Joined letters, right to left | Pass: 110 strings, no missing glyph |
| Nothing leaves its box | Fail: no string is too wide (widest 521 of 640 px), but text covers other text in 3 places |
| Every action shows its key and button | Fail |
| Readable on a TV | Fail |

## Faults, worst first

1. **Player 2 never sees his keys.** `main.c:143` sets `g_btn_player = 0`, so Ahmad's screen shows W, Space, S, F (`k/2p_hint.png`). Draw it twice with `g_btn_player` 0 and 1: on a shared screen centred at x=960 for Salam and x=320 for Ahmad, on a split screen at the bottom of each half.
2. **A race never shows controls.** The same line excludes `MODE_RACE`. Remove that test and show the hint from the countdown.
3. **Horn, pause, upgrade and up/down keys are written nowhere.** Lines are under Replacements.
4. **Wrong labels.** When `two_players` is set, arrows belong to player 2, so `pc.c:22` must return W, S, A, D for player 1's directions. Player 2's "Up" and "Dn" should be drawn arrows. `open_pads` (`pc.c:32`) should set `used_pad` when a pad is connected; now the title says Space until the pad is touched.
5. **Text too small.** "بانزين" is 13 px in two-player: its letters are 6.5 px, about 5.5 arcminutes on a 42-inch TV at 3 m, the edge of normal sight. Name tags are 17 px, descriptions 20, upgrades 21, hints 22. Minimum 24 px at 720p (`main.c:113,123,126,156,161,175`, `draw.c:204`).
6. **Contrast, computed from the colours in the code.** White "بانزين" is 1.76:1 on green and 1.59:1 on yellow. Use `g_texto` with an `INK` outline. White "اشتريها" on green is 2.39:1; use `INK`. Target 4.5:1.
7. **Overlaps.** The toast (`main.c:188`, y=336) hides the car name (`k/toast.png`); move it over the hint bar. The crash message shows through the pause title (`h/h_pause.png`); draw it only in `S_PLAY`. "سلام" and "أحمد" tags collide when the cars are close; raise one 22 px when they are under 40 px apart.
8. **Shadda is never drawn.** `gfx.c:167` drops it in 10 strings, so "بدّل البطل" reads "instead of the hero". Bake U+0651 into the font, or use the wording below.
9. **The race total does not add up.** The screen shows 1055 + 1500 = 3068 because distance is hidden (`k/res.png`). Add a "المسافة" row at `main.c:183`.
10. **TV edges.** The HUD starts at 14,12 and hints end at y=710. Keep 64 px at the sides and 36 px top and bottom.

## Replacements

| Line | Now | Replace with |
|---|---|---|
| sim.c:2 | خزان البانزين | تانكي البانزين |
| sim.c:5 | وما تعصي عليها طلعة | وما تعصى عليها طلعة |
| sim.c:9 | نوابضه تاكل الكثبان أكل | دبلاته تاكل تلول الرمل أكل |
| sim.c:10 | نازل يمّ! | نازل هنا! |
| sim.c:14 | كثبان عالية ورمل ناعم | تلول رمل عالية وناعمة |
| sim.c:167 | گلبة لي ورة! / گلبة لي گدام! | گلبة ليورا! / گلبة لگدام! |
| main.c:75 | هذي واصلة الحد | هاي وصلت حدها |
| main.c:164 | كل لاعب يختار سيارته بيده، ومن يجهزون الاثنين نطلع | كل واحد يختار سيارته، ومن تجهزون نطلع |
| main.c:172 | طلوع (also means "climb") | اطلع من اللعبة |
| main.c:178 | كمّل | نكمل |
| main.c:183 | انتصارات اليوم (counts since launch) | مرات الفوز |

Hint lines, all measured to fit at 24 px:

- 143: `\x08 بانزين   \x07 بريك ورجوع   \x04 هورن   \x09 استراحة`, then `بالهوا: \x08 و \x07 يميلون السيارة`
- 164 solo: `\x0f \x10 السيارة   \x0d \x0e التطوير   \x04 تبديل البطل   \x01 اختيار   \x02 رجوع`. Two-player: the same without `\x04`, inside each panel.
- 172 and 178: `\x0d \x0e فوگ وجوه      \x01 اختيار      \x02 رجوع`. 186: the same with `تغيير`.
- 176 race: `\x0f \x10 الخارطة      \x0d \x0e طول السباق      \x01 اختيار      \x02 رجوع`. Otherwise `تبديل الخارطة`.

The remaining strings are good Iraqi; keep them.

## Draft text for the city game

Every string was checked against the game font: no missing letters. Button codes are suggestions.

**Menu:** نكمل اللعبة، لعبة جديدة، نفتر بالمدينة سوية (لاعبين)، الكراج، شلون تلعب، الإعدادات، اطلع من اللعبة
**Pause:** نكمل، الخارطة، الشغلات، احفظ اللعبة، ارجع للقائمة
**Messages:** متأكد تريد تطلع؟ إي / لا، دا نجهز الشوارع...، انحفظت اللعبة
**HUD:** الوقت الباقي، كم بالساعة، الأجرة: %d دينار، الحمل: %d من %d، باقي %d م، الأكل بعده حار، الأكل برد، البانزين دا يخلص، روح للعلامة الصفرا، خلصت الشغلة! +%d دينار، ما ضبطت. نعيدها؟

**Controls**
- On foot: `\x04 اصعد`، `\x01 اركض`، `\x02 احچي وياه`
- Driving: `\x08 بانزين`، `\x07 بريك ورجوع`، `\x06 هاند بريك`، `\x03 هورن`، `\x05 باوع لورا`، `\x04 انزل`
- Jobs: `\x01 آخذ الشغلة`، `\x02 مو هسه`، `\x01 تحميل`، `\x01 تنزيل`
- Always: `\x0a الخارطة`، `\x09 استراحة`. Never pass `\x0a` to `g_text_wrap`; it becomes a new line.

**Missions**
1. **الغدا قبل لا يبرد:** اخذ التمن والمرگ من المطعم لبيت أم نور وهو حار.
2. **عشر نفرات كباب:** الخطار وصلوا والكباب بعده بالمطعم، لحگ عليهم.
3. **أول كروة:** شوف زبون ووصله لباب بيته، وعلى كيفك بالسياقة.
4. **الطالب المستعجل:** عنده امتحان وتأخر، وصله بالوقت وبلا دگ.
5. **عبرية الصبح:** اخذ أربع ركاب من الكراج ونزل كل واحد بمكانه.
6. **ستوتة الركي:** انقل الركي من العلوة للسوگ، ولا توگع وحدة.
7. **بيت جديد:** انقل غراض الجيران بالستوتة، ودير بالك على الثلاجة.
8. **الثلج دا يموع:** اخذ قوالب الثلج لأبو الشربت قبل لا تصير مي.
9. **جليكان بانزين:** صاحبنا انگطع بنص الشارع، اخذله بانزين.
10. **سباق الكورنيش (optional):** سباق للونسة، يعجبك ادخله وما يعجبك عوفه.

**Passers-by**
1. شلونك عيني؟
2. هلا بيك، وين رايح؟
3. على كيفك، أكو جهال بالشارع!
4. الله يساعدك.
5. تكسي! وگف يمعود!
6. حر اليوم يسوي البيض مگلي.
7. هورنك گعد المحلة كلها!
8. تشرب چاي؟
9. ريحة الكباب واصلة لهنا.
10. شكو ماكو؟
11. السوگ اليوم زحمة.
12. خوش سيارة، مبروك عليك!
13. دير بالك من الطسة!
14. وين أقرب بانزينخانة؟
15. إجت الكهرباء!
16. انطينا درب، نريد نعبر.
17. الصمون حار، لحگ عليه!
18. عندك خردة؟
19. لا تستعجل، الدنيا ما تطير.
20. باچر نطلع سوية للنهر؟

## Small improvements

- Draw "كم بالساعة" under the speed (`main.c:127`).
- Hide the demo cars' name tags behind menus.
- Keep Latin words away from numbers: "OpenGL 3.3" renders as "3.3 OpenGL".

القرار: مرفوض
