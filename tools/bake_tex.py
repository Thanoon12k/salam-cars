#!/usr/bin/env python3
"""third_party/src -> assets/*.tex (DXT1/DXT5 + mips) and assets/sky_*.txt (sun direction, colour, SH9 irradiance)."""
import io, os, struct, sys, numpy as np, concurrent.futures as cf
from PIL import Image
from scipy.ndimage import gaussian_filter
SRC, OUT = "third_party/src", "assets"
HD = {"brick": 0, "redbrick": 0, "plaster": 0, "grass": 0, "dustroad": 0, "trail": 0, "road": "asphalt", "sidewalk": "asphalt"}      # 2k on the computer; the 1k ones go to assets/ps3
def dxt(img, fmt):
    b = io.BytesIO(); Image.fromarray(img, "RGBA" if img.shape[2] == 4 else "RGB").convert("RGBA").save(b, "DDS", pixel_format=fmt); return b.getvalue()[128:]
def write(name, a, fmt, srgb=True, minsize=4, cutout=False, mipf=None):
    """a: float array 0..1 (h,w,c)"""
    h, w = a.shape[:2]; mips = []; cur = a.astype(np.float32).copy()
    if srgb: cur[..., :3] = cur[..., :3] ** 2.2
    cov = (cur[..., 3] > .5).mean() if cutout else 0
    lvl = 0
    while True:
        o = cur.copy()
        if mipf: o = mipf(lvl, o)
        if srgb: o[..., :3] = np.clip(o[..., :3], 0, 1) ** (1 / 2.2)
        if cutout and lvl:
            lo, hi = .2, 6.
            for _ in range(14):
                m = (lo + hi) / 2
                if (o[..., 3] * m > .5).mean() < cov: lo = m
                else: hi = m
            o[..., 3] = np.clip(o[..., 3] * hi, 0, 1)
        mips.append(dxt((np.clip(o, 0, 1) * 255 + .5).astype(np.uint8), fmt))
        if min(cur.shape[:2]) <= minsize: break
        cur = (cur[0::2, 0::2] + cur[1::2, 0::2] + cur[0::2, 1::2] + cur[1::2, 1::2]) / 4; lvl += 1
    with open(f"{OUT}/{name}.tex", "wb") as f:
        f.write(b"TEX1" + struct.pack("<IIII", 0 if fmt == "DXT1" else 1, w, h, len(mips)) + b"".join(mips))
def load(p, size, mode="RGB"): return np.asarray(Image.open(p).convert(mode).resize((size, size), Image.LANCZOS), np.float32) / 255
# optional grading: (saturation, gain rgb)
GRADE = {"adobe": (.75, (.98, .93, .86)), "btile": (.80, (.62, .80, .92)), "tin": (.6, (.86, .87, .88)), "clay": (.72, (1.0, .97, .92)), "lime": (.8, (.90, .88, .83)), "sidewalk": (.8, (1.02, 1.0, .95)), "road": (.5, (.80, .80, .81)), "trail": (.80, (1.02, .98, .92)), "dustroad": (.75, (1.10, 1.06, 1.0)), "marshroad": (.85, (1.05, 1.0, .92)), "sandroad": (.75, (1.05, 1.02, .96)), "brick": (1.0, (1.06, 1.0, .88)), "plaster": (1, (1.32, 1.22, 1.05)), "sand": (1.05, (1.12, 1.1, 1.02)), "dune": (1.0, (1.12, 1.08, 1.0)), "snow": (.5, (1.36, 1.38, 1.42)), "plaster2": (1, (1.15, 1.12, 1.05)), "grass": (.95, (1.0, 1.18, 1.0)), "asphalt": (.6, (.92, .92, .94)), "pavers": (.8, (1.2, 1.17, 1.1)), "concrete": (.8, (1.1, 1.08, 1.05))}
def hd(n):
    """2k colour and 1k relief. road and sidewalk have small sources: their fine grain comes from the 2k picture of a like surface"""
    k = HD[n] or n; N = 2048; big = load(f"{SRC}/tex2/{k}_d.jpg", N); hp = lambda a, s: a - gaussian_filter(a, (s, s) + (0,) * (a.ndim - 2), mode="wrap")
    if HD[n]:
        l = big.mean(-1); w = .55 if n == "road" else .30; d = np.clip(load(f"{SRC}/tex/{n}_d.jpg", N) * (1 + w * hp(l, 5) / l.mean())[..., None], 0, 1)
    else: d = big
    if n in GRADE:
        s, g = GRADE[n]; l = d.mean(-1, keepdims=True); d = np.clip((l + (d - l) * s) * np.array(g), 0, 1)
    write(n, d, "DXT1"); M = 1024; f = lambda q, a, m: load(f"{SRC}/{q}/{a}.jpg", M, m)
    nn = f("tex", n + "_n", "RGB") + .5 * hp(f("tex2", k + "_n", "RGB"), 3) if HD[n] else f("tex2", k + "_n", "RGB")
    a = f("tex", n + "_a", "L") if HD[n] or not os.path.exists(f"{SRC}/tex2/{k}_a.jpg") else f("tex2", k + "_a", "L"); rr = f("tex", n + "_r", "L")
    write(n + "_n", np.dstack([rr, np.clip(nn[..., 1], 0, 1), a, np.clip(nn[..., 0], 0, 1)]), "DXT5", srgb=False); return n
def tex(n):
    N = min(1024, Image.open(f"{SRC}/tex/{n}_d.jpg").size[0]); d = load(f"{SRC}/tex/{n}_d.jpg", N)
    if n in GRADE:
        s, g = GRADE[n]; l = d.mean(-1, keepdims=True); d = np.clip((l + (d - l) * s) * np.array(g), 0, 1)
    write(n, d, "DXT1")
    q = lambda s, m, dflt: load(f"{SRC}/tex/{n}_{s}.jpg", 512, m) if os.path.exists(f"{SRC}/tex/{n}_{s}.jpg") else np.full((512, 512) + ((3,) if m == "RGB" else ()), dflt, np.float32)
    nn, r, a = q("n", "RGB", .5), q("r", "L", .8), q("a", "L", 1.)
    write(n + "_n", np.dstack([r, nn[..., 1], a, nn[..., 0]]), "DXT5", srgb=False)
    return n
def rgbe(p):
    b = open(p, "rb").read(); i = b.index(b"\n\n") + 2; j = b.index(b"\n", i); t = b[i:j].split(); h, w = int(t[1]), int(t[3]); p = j + 1; out = np.zeros((h, w, 4), np.uint8)
    for y in range(h):
        assert b[p] == 2 and b[p + 1] == 2; p += 4
        for c in range(4):
            x = 0; row = bytearray()
            while x < w:
                n = b[p]; p += 1
                if n > 128: row += bytes([b[p]]) * (n - 128); p += 1; x += n - 128
                else: row += b[p:p + n]; p += n; x += n
            out[y, :, c] = np.frombuffer(bytes(row), np.uint8)
    e = out[..., 3].astype(np.float32); return out[..., :3].astype(np.float32) * np.where(e > 0, 2.0 ** (e - 136), 0)[..., None]
def sky(n):
    im = rgbe(f"{SRC}/hdr/{n}.hdr"); h, w = im.shape[:2]; lum = im @ np.array([.2126, .7152, .0722])
    th = (np.arange(h) + .5) / h * np.pi; ph = (np.arange(w) + .5) / w * 2 * np.pi
    d = np.stack([np.sin(th)[:, None] * np.cos(ph)[None], np.repeat(np.cos(th)[:, None], w, 1), np.sin(th)[:, None] * np.sin(ph)[None]], -1); dw = (np.sin(th) * (np.pi / h) * (2 * np.pi / w))[:, None]
    mask = lum > max(np.percentile(lum[:h // 2], 99.97), lum.max() * .2); wt = (lum * dw)[..., None] * mask[..., None]
    sd = (d * wt).sum((0, 1)); sd /= np.linalg.norm(sd); near = (d @ sd) > np.cos(np.radians(4))
    ring = ((d @ sd) > np.cos(np.radians(9))) & ~near; bg = im[ring].mean(0) if ring.any() else 0
    sunE = ((im - bg) * near[..., None] * dw[..., None]).sum((0, 1)); amb = im.copy(); amb[near] = bg
    up = amb[:h // 2]; g = (up * dw[:h // 2, :, None] * d[:h // 2, :, 1:2]).sum((0, 1)) / np.pi      # ground bounce from sky
    amb[h // 2:] = np.maximum(0, (g + sunE * max(sd[1], 0) / np.pi) * .22)
    x, y, z = d[..., 0], d[..., 1], d[..., 2]; B = [.282095 + 0 * x, .488603 * y, .488603 * z, .488603 * x, 1.092548 * x * y, 1.092548 * y * z, .315392 * (3 * y * y - 1), 1.092548 * x * z, .546274 * (x * x - z * z)]
    A = [np.pi] + [2 * np.pi / 3] * 3 + [np.pi / 4] * 5; sh = [(amb * (b[..., None] * dw[..., None])).sum((0, 1)) * a / np.pi for b, a in zip(B, A)]
    hor = up[int(h * .46):h // 2].mean((0, 1)); Lw = np.array([.2126, .7152, .0722]); skyE = (up * dw[:h // 2, :, None] * d[:h // 2, :, 1:2]).sum((0, 1)) @ Lw / np.pi; sunY = sunE @ Lw / np.pi; key = up.reshape(-1, 3).mean(0) @ Lw
    ex = .62 / key; k = 2.3 / max(sunY * ex, 1e-6)        # visible sky mid-bright; sun limited so that whites do not clip
    if k < 1 or n in ("pink", "golden"): sunE = sunE * min(k, 40 if n == "pink" else 1)
    if n == "pink": sunE = np.array([1.0, .62, .5]) * np.pi / ex * 1.1; sd = np.array([-.59410, .20791, -.77705]); sd /= np.linalg.norm(sd)
    if n == "golden": sd = np.array([-.63785, .20791, -.74157]); sd /= np.linalg.norm(sd)
    with open(f"{OUT}/sky_{n}.txt", "w") as f:
        f.write("sun %.5f %.5f %.5f\n" % tuple(sd)); f.write("suncol %.5f %.5f %.5f\n" % tuple(sunE * ex / np.pi)); f.write("horizon %.5f %.5f %.5f\n" % tuple(hor * ex)); f.write("ground %.5f %.5f %.5f\n" % tuple(amb[-1, 0] * ex))
        for s in sh: f.write("sh %.5f %.5f %.5f\n" % tuple(s * ex))
    s = np.minimum(im[:h // 2] * ex, 14); s = s / (1 + s)              # decoded in the shader as x/(1-x)
    def mf(l, o): return np.stack([gaussian_filter(o[..., c], .9 if l < 3 else 1.6, mode=("nearest", "wrap")) for c in range(3)], -1) if l else o
    write("sky_" + n, np.clip(s, 0, .985), "DXT1", srgb=True, minsize=4, mipf=mf)
    return f"{n} sun {np.round(sd, 2)} col {np.round(sunE * ex / np.pi, 2)}"
def frond():
    """palm frond, grass tuft and leaf cards, drawn procedurally at 4x"""
    from PIL import ImageDraw
    rng = np.random.default_rng(5); W, H = 1024, 256; k = 4
    im = Image.new("RGBA", (W * k, H * k), (70, 84, 34, 0)); dr = ImageDraw.Draw(im)
    for i in range(210):
        t = i / 210; x = (.03 + .95 * t) * W * k; L = (np.sin(min(1, t * 1.7 + .16) * np.pi * .5) * (1 - t ** 5)) * H * k * .5
        for s in (-1, 1):
            a = rng.uniform(.75, 1.0) * L; lean = rng.uniform(.5, .8) * a * (1 - .2 * t); g = rng.uniform(.72, 1.2); c = (int(88 * g), int(108 * g), int(44 * g), 255) if rng.random() > .08 else (150, 126, 66, 255); wd = 9 + 8 * (1 - t)
            dr.polygon([(x - wd, H * k / 2), (x + wd, H * k / 2), (x + lean * .55 + wd * .8, H * k / 2 + s * a * .62), (x + lean, H * k / 2 + s * a), (x + lean * .55 - wd * .8, H * k / 2 + s * a * .58)], fill=c)
    dr.polygon([(0, H * k / 2 - 26), (W * k * .97, H * k / 2 - 4), (W * k * .97, H * k / 2 + 4), (0, H * k / 2 + 26)], fill=(150, 142, 84, 255))
    a = np.asarray(im.resize((W, H), Image.LANCZOS), np.float32) / 255; bgc = np.array([80, 96, 40]) / 255; al = a[..., 3:]; a = np.dstack([a[..., :3] * al + bgc * (1 - al), al]); write("frond", a, "DXT5", cutout=True)
    for name, pal, n in (("tuft", [(74, 98, 34), (104, 124, 50), (58, 82, 28), (138, 134, 74)], 150), ("drytuft", [(168, 142, 84), (186, 162, 104), (140, 116, 66), (120, 118, 62)], 110), ("reeds", [(112, 118, 56), (150, 138, 78), (92, 104, 46), (172, 150, 96)], 90)):
        S = 512; im = Image.new("RGBA", (S * 3, S * 3), (0, 0, 0, 0)); dr = ImageDraw.Draw(im)
        for i in range(n):
            x0 = rng.normal(.5, .14) * S * 3; hgt = rng.uniform(.45, .98) * S * 3 * (1 - abs(x0 / (S * 3) - .5) * .7); bend = rng.normal((x0 / (S * 3) - .5) * 1.1, .2) * hgt * .55; c = pal[rng.integers(len(pal))]; g = rng.uniform(.75, 1.2); wd = rng.uniform(5, 11) * (.8 if name == "reeds" else 1); L, R = [], []
            for j in range(9):
                t = j / 8; x = x0 + bend * t * t; y = S * 3 - hgt * t; q = wd * (1 - t) ** .7; L.append((x - q, y)); R.append((x + q, y))
            dr.polygon(L + R[::-1], fill=tuple(int(min(255, v * g)) for v in c) + (255,))
            if name == "reeds" and rng.random() < .5: x, y = L[-1]; dr.ellipse([x - 13, y - 70, x + 13, y + 60], fill=(128, 98, 62, 255))
        a = np.asarray(im.resize((S, S), Image.LANCZOS), np.float32) / 255; al = a[..., 3:]; bgc = np.array(pal[0]) / 255; write(name, np.dstack([np.where(al > .02, a[..., :3], bgc), al]), "DXT5", cutout=True)
    # leaf cluster for trees and citrus
    S = 512; im = Image.new("RGBA", (S * 3, S * 3), (0, 0, 0, 0)); dr = ImageDraw.Draw(im)
    for i in range(420):
        r = S * 3 * .44 * np.sqrt(rng.random()); t = rng.uniform(0, 6.283); x, y = S * 1.5 + r * np.cos(t), S * 1.5 + r * np.sin(t); L = rng.uniform(60, 105); th = t + rng.normal(0, .8); g = rng.uniform(.55, 1.25) * (.7 + .5 * i / 420); c = np.array([62, 92, 36]) * g; ux, uy = np.cos(th), np.sin(th); wd = L * .27
        dr.polygon([(x, y), (x + ux * L * .4 - uy * wd, y + uy * L * .4 + ux * wd), (x + ux * L, y + uy * L), (x + ux * L * .4 + uy * wd, y + uy * L * .4 - ux * wd)], fill=tuple(int(min(255, v)) for v in c) + (255,)); dr.line([(x, y), (x + ux * L * .9, y + uy * L * .9)], fill=tuple(int(min(255, v * 1.3)) for v in c) + (255,), width=4)
    a = np.asarray(im.resize((S, S), Image.LANCZOS), np.float32) / 255; al = a[..., 3:]; write("leaves", np.dstack([np.where(al > .02, a[..., :3], np.array([.2, .3, .12])), al]), "DXT5", cutout=True)
    # neutral maps
    write("white", np.ones((16, 16, 3)), "DXT1"); f = np.ones((16, 16, 4)) * .5; f[..., 2] = 1; f[..., 0] = .5; write("flat_n", f, "DXT5", srgb=False)
    return "foliage"
def fabric():
    """woven cotton with soft creases, near white so that the vertex colour decides"""
    S = 512; r = np.random.default_rng(12); x = np.arange(S); X, Y = np.meshgrid(x, x); k = 2 * np.pi * 64 / S
    weave = np.sin(X * k) * (np.sin(Y * k * .5) > 0) + np.sin(Y * k) * (np.sin(X * k * .5) <= 0); n = lambda s, sy=None: (lambda q: q / q.std())(gaussian_filter(r.normal(size=(S, S)), (s, sy or s), mode="wrap"))
    w = X + 26 * n(34); ridge = 1 - np.abs(np.sin((w * .7 + Y * .35) * 2 * np.pi / S * 3 + 1.4 * n(40))); mask = np.clip(n(48) * .6 + .45, 0, 1); h = gaussian_filter(ridge ** 1.5 * mask, 5, mode="wrap") * 1.2
    h = gaussian_filter(h, 2, mode="wrap"); gx, gy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / 2; wx, wy = np.roll(weave, -1, 1) - np.roll(weave, 1, 1), np.roll(weave, -1, 0) - np.roll(weave, 1, 0)
    nx, ny = -gx * .62 - wx * .22, gy * .62 + wy * .22; l = np.sqrt(nx * nx + ny * ny + 1); d = np.clip(.93 + .035 * weave + .02 * n(3) + .012 * n(20), 0, 1); a = np.clip(1 - .55 * np.clip(-(h - gaussian_filter(h, 14, mode="wrap")) / 3, 0, 1), 0, 1)
    write("fabric", np.repeat((d * (.8 + .2 * a))[..., None], 3, 2), "DXT1"); write("fabric_n", np.dstack([np.full((S, S), .86), ny / l * .5 + .5, a, nx / l * .5 + .5]), "DXT5", srgb=False); return "fabric"
def hairs():
    """fine strands with normals, near white so that the vertex colour decides"""
    r = np.random.default_rng(5); S = 512; a = gaussian_filter(r.random((S, S)), (26, .8), mode="wrap"); a = (a - a.mean()) / a.std(); b = gaussian_filter(r.random((S, S)), (60, 5), mode="wrap"); b = (b - b.mean()) / b.std(); g = np.gradient(a, axis=1)
    write("hairs", np.repeat(np.clip(.62 + .20 * a + .16 * b, .12, 1.15)[..., None], 3, 2), "DXT1"); write("hairs_n", np.dstack([np.clip(.72 - .12 * a, .5, 1), np.full((S, S), .5), np.clip(.82 + .16 * a, .4, 1), np.clip(.5 - g * .55, 0, 1)]), "DXT5", srgb=False); return "hairs"
def halo():
    """round soft glow of a lamp"""
    S = 128; x = (np.arange(S) + .5) / S * 2 - 1; X, Y = np.meshgrid(x, x); d = np.hypot(X, Y); a = np.clip(1 - d, 0, 1); a = (.55 * a ** 3 + .45 * np.exp(-(d / .16) ** 2)) * (d < 1); write("halo", np.dstack([np.ones((S, S, 3)), a]), "DXT5"); return "halo"
def puff():
    r = np.random.default_rng(4); S = 128; x = (np.arange(S) + .5) / S * 2 - 1; X, Y = np.meshgrid(x, x); d = np.hypot(X, Y); n = sum(gaussian_filter(r.normal(size=(S, S)), k, mode="wrap") * k * w for k, w in ((3, .5), (8, 1), (16, 1.2))); n /= np.abs(n).max(); a = np.clip(1 - d * (1.05 + n * .35), 0, 1) ** 1.3; write("puff", np.dstack([np.ones((S, S, 3)) * (.92 + .08 * n[..., None]), a]), "DXT5")
if __name__ == "__main__" and "hd" in sys.argv:      # after the normal run: moves the 1k files to assets/ps3 and writes the 2k ones
    for n in HD:
        for e in ("", "_n"):
            if not os.path.exists(f"assets/ps3/{n}{e}.tex"): os.replace(f"assets/{n}{e}.tex", f"assets/ps3/{n}{e}.tex")
    with cf.ProcessPoolExecutor(3) as ex: print(*ex.map(hd, HD))
    sys.exit()
if __name__ == "__main__" and "puff" in sys.argv: puff(); sys.exit()
if __name__ == "__main__" and "fabric" in sys.argv: fabric(); sys.exit()
if __name__ == "__main__" and "hairs" in sys.argv: hairs(); sys.exit()
if __name__ == "__main__" and "halo" in sys.argv: halo(); sys.exit()
if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True); names = sorted({f[:-6] for f in os.listdir(f"{SRC}/tex")}); only = sys.argv[1:]
    with cf.ProcessPoolExecutor(4) as ex:
        fs = [ex.submit(tex, n) for n in names if not only or n in only] + [ex.submit(sky, f[:-4]) for f in os.listdir(f"{SRC}/hdr") if not only or "sky" in only] + ([ex.submit(frond), ex.submit(fabric), ex.submit(hairs), ex.submit(halo), ex.submit(puff)] if not only or "frond" in only else [])
        for f in fs: print(f.result())
