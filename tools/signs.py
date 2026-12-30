#!/usr/bin/env python3
"""Shop signs of the city, lettered in Lalezar -> assets/signs.tex (2 columns, 32 rows, 512 x 64 each). All names are invented."""
import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw, ImageFont
from bake_tex import write
T = ["مطعم أم النخيل", "كباب الجسر", "فلافل العصر", "صمون حار", "گهوة الشط", "چاي أبو الهيل", "عصير رمان", "شربت زبيب", "حلاق الشباب", "صيدلية الشفاء", "أقمشة دجلة", "خياط الأناقة", "خضروات البستان", "فواكه ديالى", "تمر وتمور", "گصابة الأمانة",
     "سمچ مسگوف", "بهارات العطار", "طرشي ومخلل", "ألبان وگيمر", "مكتبة القلم", "قرطاسية المدرسة", "موبايلات ٢٠٠٠", "تصليح ساعات", "كهربائيات النور", "أحذية الخطوة", "ملابس الطفل", "ذهب وفضة", "سجاد وبسط", "أواني الصفّار", "لعب أطفال", "ورد الجوري",
     "تصليح تايرات", "تبديل دهن", "غسل سيارات", "أدوات احتياطية", "بانزينخانة", "كراج أم النخيل", "علوة الركي", "سوگ أم النخيل", "مدرسة النخيل الابتدائية", "المركز الصحي", "دائرة البريد", "ملعب المحلة", "مخبز التنور", "باقلاء بالدهن", "دجاج عالفحم", "حلويات وبقلاوة",
     "نجارة الخشب", "حدادة الشبابيك", "صبغ ومواد بناء", "تصوير فوري", "معجنات الصباح", "ثلج صافي", "محل الجيران", "أبو البايسكلات", "طيور وأعلاف", "مشتل الزهور", "كراج تصليح", "پنچرچي", "جسر الجمهور", "إلى التلال", "إلى السوگ", "إلى الكورنيش"]
P = [(150, 34, 28), (20, 84, 74), (26, 58, 104), (188, 118, 22), (92, 40, 74), (60, 72, 34), (238, 230, 210), (34, 38, 46)]
W, H, K = 512, 64, 3
im = Image.new("RGB", (W * 2 * K, H * 32 * K)); d = ImageDraw.Draw(im); assert len(T) == 64
for i, t in enumerate(T):
    x, y = (i % 2) * W * K, (i // 2) * H * K; c = P[(i * 5 + i // 8) % len(P)] if i < 60 else (18, 70, 116); dark = sum(c) < 500; fg = (250, 240, 214) if dark else (120, 28, 24); d.rectangle([x, y, x + W * K - 1, y + H * K - 1], fill=c); d.rectangle([x + 5 * K, y + 5 * K, x + W * K - 5 * K, y + H * K - 5 * K], outline=tuple(int(v * .8 + 40) for v in fg), width=2 * K)
    s = 50 * K
    while True:
        f = ImageFont.truetype("common/font/Lalezar-Regular.ttf", s, layout_engine=ImageFont.Layout.RAQM); b = d.textbbox((0, 0), t, font=f, direction="rtl", language="ar")
        if b[2] - b[0] < W * K * .84 and b[3] - b[1] < H * K * .80: break
        s -= K
    X, Y = x + W * K / 2 - (b[0] + b[2]) / 2, y + H * K / 2 - (b[1] + b[3]) / 2; d.text((X + 2 * K, Y + 2 * K), t, font=f, fill=tuple(int(v * .5) for v in c), direction="rtl", language="ar"); d.text((X, Y), t, font=f, fill=fg, direction="rtl", language="ar")
a = np.asarray(im.resize((W * 2, H * 32), Image.LANCZOS), np.float32) / 255; r = np.random.default_rng(2); n = np.kron(r.normal(size=(H * 4, W // 4)), np.ones((8, 8))) * .018; write("signs", np.clip(a * (.92 + n[..., None]), 0, 1), "DXT1")
if len(sys.argv) > 1: im.resize((W, H * 16)).save(sys.argv[1])
