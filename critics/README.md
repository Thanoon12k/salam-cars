# لجنة النقّاد

عشر نقّاد، كل واحد يدقق شغلة وحدة. الشغل ما يُعتمد إلا من يوافقون كلهم.

| الرقم | الناقد | الاختصاص | موقع الشغل | التقرير | القرار |
|---|---|---|---|---|---|
| 01 | [الفيزياء](../.claude/agents/critic-01-physics.md) | ثگل السيارة، النوابض، التزحليگ، العزم، الگلبات والتصادم | `hills/sim.c, hills/hills.h, city/ (كود السياقة)` | `reports/01-physics.md` | مرفوض. الملاحظتين تصلّحن وينتظر الجولة الخامسة |
| 02 | [البيئة](../.claude/agents/critic-02-environment.md) | الگاع، الشجر، البنايات، السما، الضباب، وتفاصيل المكان | `hills/draw.c, city/, tools/bake_tex.py, assets/` | `reports/02-environment.md` | قبل التلال ورفض المدينة. تصليحه تركّب وينتظر الجولة الخامسة |
| 03 | [الضلال والإضاءة](../.claude/agents/critic-03-shadows.md) | ضل الشمس، الضل الناعم، الانعكاس، والسطوع | `platform/gpu_gl.c, platform/gpu_rsx.c, common/r3d.c` | `reports/03-shadows.md` | مرفوض من الجولة الرابعة. تصليحه تركّب وينتظر الجولة الخامسة |
| 04 | [الألوان](../.claude/agents/critic-04-colours.md) | تناسق الألوان وراحة العين | `common/mtl.c, tools/bake_tex.py, ألوان الواجهة` | `reports/04-colours.md` | مرفوض من الجولة الرابعة. تصليحه تركّب وينتظر الجولة الخامسة |
| 05 | [السيارات](../.claude/agents/critic-05-vehicles.md) | شكل السيارات وتفاصيلها الصغيرة | `tools/cars.py, tools/carlist.py, assets/*.mdl` | `reports/05-vehicles.md` | مرفوض. تصليحه تركّب وينتظر الجولة الخامسة |
| 06 | [الشخصيات والحركة](../.claude/agents/critic-06-characters.md) | سلام وأحمد والناس: الوجه والملابس والمشي | `tools/people.py, assets/*.anm, assets/face_*.tex` | `reports/06-characters.md` | مرفوض. تصليحه تركّب وينتظر الجولة الخامسة |
| 07 | [الواجهة واللهجة](../.claude/agents/critic-07-interface.md) | القوائم والعدادات والكتابة العراقية | `hills/main.c, city/, common/gfx.c, common/font.h` | `reports/07-interface.md` | مرفوض. تصليحه تركّب وينتظر الجولة الخامسة |
| 08 | [الصوت](../.claude/agents/critic-08-sound.md) | المكاين والمؤثرات والموسيقى | `common/snd.c, common/snd.h` | `reports/08-sound.md` | مرفوض. تصليحه تركّب وينتظر الجولة الخامسة |
| 09 | [الأداء والـPS3](../.claude/agents/critic-09-performance.md) | السرعة، الذاكرة، والتشغيل على الأجهزة | `platform/, ps3/, Makefile, common/r3d.c` | `reports/09-performance.md` | مرفوض. تصليحه تركّب وينتظر الجولة الخامسة |
| 10 | [اللعب والأصالة](../.claude/agents/critic-10-gameplay.md) | متعة اللعب، لعب اثنين، والصعوبة | `hills/, city/` | `reports/10-gameplay.md` | قبل التلال ورفض المدينة. تصليحه تركّب وينتظر الجولة الخامسة |

## طريقة الشغل

1. كل جولة، النقّاد يفحصون نسخة مجمّدة من الشغل.
2. كل ناقد يكتب تقريره بملفه داخل `critics/reports/`.
3. تتصلّح العيوب، وينعاد الفحص عند الناقد اللي رفض.
4. من تصير كل القرارات "موافق"، يُعتمد الشغل.

الباقي بالترتيب مكتوب بـ[`next.md`](next.md). فحوصات اللعب والصور بـ`tests/`.
