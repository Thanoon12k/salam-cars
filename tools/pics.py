#!/usr/bin/env python3
"""frames of tools/pics.c -> assets/thumb0..4.img, pic_salam.img, pic_ahmad.img (IMG1: magic, width, height, BGRA)"""
import struct, sys
from PIL import Image
D = sys.argv[1]
def put(name, im, w, h):
    im = im.convert("RGB").resize((w, h), Image.LANCZOS); r, g, b = im.split(); open(f"assets/{name}.img", "wb").write(b"IMG1" + struct.pack("<II", w, h) + Image.merge("RGBA", (b, g, r, Image.new("L", (w, h), 255))).tobytes()); print(name, w, h)
for i in range(5): put(f"thumb{i}", Image.open(f"{D}/p_{i + 1:05d}.ppm"), 480, 270)
for i, n in enumerate(("salam", "ahmad")):
    im = Image.open(f"{D}/p_{i + 6:05d}.ppm"); w, h = im.size; put(f"pic_{n}", im.crop(((w - h) // 2, 0, (w + h) // 2, h)), 256, 256)
