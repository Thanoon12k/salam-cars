#!/usr/bin/env python3
"""Plants and place props -> assets/*.mdl.  Own designs, built from code. x/z ground, y up, metres."""
import sys, os, math, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from cars import lathe, cyl, tube, rbox
from mdl import write_mdl
R = np.random.default_rng
class B:
    """collects parts: raw(mat, V, T, smooth, uv, colour, wind)"""
    def __init__(s): s.d = {}
    def add(s, mat, V, T, sm=40, uv=None, col=None, wind=None):
        V = np.asarray(V, float); n = len(V); col = None if col is None else (np.tile(col, (n, 1)) if np.ndim(col) == 1 else np.asarray(col)); s.d.setdefault(mat, []).append((V, np.asarray(T, int), sm, uv, col, wind))
    def box(s, mat, lo, hi, r=.01, col=None, uvs=.5):
        V, T = rbox(lo, hi, r, 1) if r else rbox(lo, hi, .002, 1); V = np.array(V, float); T = np.array(T); V, T, uv = boxuv(V, T, uvs); s.add(mat, V, T, 35, uv, col)
def boxuv(V, T, k):
    """split per triangle and project on the main axis"""
    P = V[T].reshape(-1, 3); n = np.cross(P[1::3] - P[0::3], P[2::3] - P[0::3]); a = np.abs(n).argmax(1).repeat(3); uv = np.where((a == 0)[:, None], P[:, [2, 1]], np.where((a == 1)[:, None], P[:, [0, 2]], P[:, [0, 1]])) * k; return P, np.arange(len(P)).reshape(-1, 3), uv
def trunk(path, rad, seg=10, uvl=1.0, uvr=1):
    P = np.array(path, float); V, T, uv = [], [], []; L = 0
    for i, p in enumerate(P):
        t = P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]; t /= np.linalg.norm(t); a = np.cross(t, [0, 0, 1.]); a /= np.linalg.norm(a) + 1e-9; b = np.cross(a, t); L += np.linalg.norm(p - P[i - 1]) if i else 0
        for j in range(seg + 1): q = 2 * math.pi * j / seg; V.append(p + (a * math.cos(q) + b * math.sin(q)) * rad[i]); uv.append((j / seg * uvr, L * uvl))
    n = seg + 1
    for i in range(len(P) - 1):
        for j in range(seg): a, b, c, d = i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j; T += [(a, b, c), (a, c, d)]
    V = np.array(V); T = np.array(T); c = (V[T[0, 0]] + V[T[0, 1]] + V[T[0, 2]]) / 3; nr = np.cross(V[T[0, 1]] - V[T[0, 0]], V[T[0, 2]] - V[T[0, 0]])
    if nr @ (c - P[0]) < 0: T = T[:, ::-1]
    return V, T, np.array(uv)
def palm(name, h, lean, seed, n=34, dates=True, segs=5):
    r = R(seed); b = B(); k = 9; path = [(lean * (i / k) ** 2 * h * .12, h * i / k, .10 * math.sin(i * 1.3 + seed)) for i in range(k + 1)]; path[0] = (0, -.5, 0); rad = [.30, .235, .21, .20, .195, .19, .185, .185, .20, .23]
    V, T, uv = trunk(path, rad, 11, .8, 2); b.add("palmbark", V, T, 60, uv); top = np.array(path[-1]); V, T = lathe((top[0], top[1] - .1, top[2]), "y", [(.24, 0), (.34, .25), (.30, .55), (.12, .85), (.01, .95)], 12); b.add("palmbark", V, T, 60)
    for i in range(n):
        a = i * 2.39996 + r.uniform(-.2, .2); q = (i + .5) / n; el = math.radians(82 - 118 * q ** .85 + r.uniform(-6, 6)); L = r.uniform(3.1, 3.9) * (1 - .18 * abs(q - .4)); w = .62; d = np.array([math.cos(a), 0, math.sin(a)]); side = np.array([-math.sin(a), 0, math.cos(a)]); p = top + [0, .35, 0] + d * .15; P = []; e = el
        for j in range(segs + 1): P.append(p.copy()); st = L / segs; p = p + (d * math.cos(e) + np.array([0, math.sin(e), 0])) * st; e -= math.radians(17 + 17 * j / segs) * (1.05 - .55 * (q > .75))
        V, T, UV, C, W = [], [], [], [], []; dry = q > .86; col = np.array([.98, .86, .62]) if dry else np.array([.94, 1, .9]) * r.uniform(.86, 1.05)
        for j, p in enumerate(P):
            u = j / segs; t = P[min(j + 1, segs)] - P[max(j - 1, 0)]; t = t / np.linalg.norm(t); up = np.cross(side, t); wd = w * (.55 + .45 * math.sin(min(1, u * 1.25 + .1) * math.pi))
            for s, v in ((-1, 0), (0, .5), (1, 1)): V.append(p + side * s * wd - up * abs(s) * wd * .48 * np.sign(up[1] if abs(up[1]) > .05 else 1)); UV.append((min(.985, u * .97 + .01), v * .96 + .02)); C.append(col * (.72 + .28 * min(1, u * 1.6))); W.append(.10 + u * u * .55)
        for j in range(segs):
            for s in (0, 1): x = j * 3 + s; T += [(x, x + 1, x + 4), (x, x + 4, x + 3)]
        b.add("frond", V, T, 80, UV, C, W)
    if dates:
        for i in range(6): a = i * 1.05 + .3; d = np.array([math.cos(a), 0, math.sin(a)]); V, T = lathe(tuple(top + d * .52 + [0, -.62, 0]), "y", [(.02, -.32), (.11, -.2), (.15, .02), (.10, .22), (.02, .34)], 7); b.add("fabric", V, T, 80, None, (.62, .34, .12)); V, T, uv = trunk([top + [0, .3, 0], top + d * .4 + [0, .25, 0], top + d * .52 + [0, -.3, 0]], [.02, .02, .015], 4); b.add("fabric", V, T, 80, None, (.72, .55, .22))
    write_mdl(name, b.d, aodist=1.0, aorays=18)
def cards(b, mat, c, rx, ry, n, size, r, col=(1, 1, 1), wind=.18, shade=.5):
    """ball of leaf cards; normals come out of the ball so that it lights as one crown"""
    V, T, UV, C, W = [], [], [], [], []
    for i in range(n):
        d = r.normal(size=3); d /= np.linalg.norm(d); k = r.uniform(.55, 1) ** .6; p = np.array(c) + d * [rx * k, ry * k, rx * k]; a = r.normal(size=3); a /= np.linalg.norm(a); nn = d * .6 + a * .5; nn /= np.linalg.norm(nn); x = np.cross(nn, r.normal(size=3)); x /= np.linalg.norm(x); y = np.cross(nn, x); s = size * r.uniform(.75, 1.2); o = len(V); g = r.uniform(.8, 1.1) * (1 - shade + shade * (d[1] * .5 + .5) * k)
        for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1)): V.append(p + (x * u + y * v) * s); UV.append((u * .5 + .5, v * .5 + .5)); C.append(np.array(col) * g); W.append(wind)
        T += [(o, o + 1, o + 2), (o, o + 2, o + 3)]
    b.add(mat, V, T, 5, UV, np.clip(C, 0, 1), W)
def citrus():
    r = R(5); b = B(); V, T, uv = trunk([(0, -.3, 0), (.03, .5, .02), (0, 1.1, 0), (.05, 1.7, .05)], [.17, .13, .11, .07], 9, 1, 1); b.add("bark", V, T, 60, uv)
    for a in (.4, 2.5, 4.4): V, T, uv = trunk([(0, .95, 0), (math.cos(a) * .5, 1.6, math.sin(a) * .5), (math.cos(a) * .9, 2.2, math.sin(a) * .9)], [.09, .06, .03], 6, 1); b.add("bark", V, T, 60, uv)
    cards(b, "leaves", (0, 2.35, 0), 1.45, 1.15, 120, .48, r, (.95, 1, .92), .12)
    for i in range(26): d = r.normal(size=3); d /= np.linalg.norm(d); p = np.array([0, 2.3, 0]) + d * [1.32, 1.02, 1.32]; V, T = lathe(tuple(p), "y", [(.004, -.075), (.055, -.05), (.076, 0), (.055, .05), (.004, .075)], 8); b.add("fabric", V, T, 80, None, (.95, .50, .10))
    write_mdl("citrus", b.d, aodist=1.2, aorays=16)
def tree():
    r = R(8); b = B(); V, T, uv = trunk([(0, -.4, 0), (.05, 1.2, .03), (-.06, 2.6, 0), (.1, 4.0, .1)], [.26, .19, .15, .09], 9, .8, 2); b.add("bark", V, T, 60, uv)
    for a, h in ((.2, 2.3), (1.9, 2.7), (3.4, 2.2), (5.0, 2.9)): c = (math.cos(a) * 1.3, h + 1.3, math.sin(a) * 1.3); V, T, uv = trunk([(0, h - .4, 0), (c[0] * .5, h + .4, c[2] * .5), c], [.10, .07, .03], 6, 1); b.add("bark", V, T, 60, uv); cards(b, "leaves", c, 1.15, .95, 44, .55, r, (.98, 1, .86), .16)
    cards(b, "leaves", (0, 4.7, 0), 1.6, 1.15, 70, .58, r, (1, 1, .88), .2); write_mdl("tree", b.d, aodist=1.4, aorays=16)
def pine(name, snow):
    r = R(11); b = B(); h = 7.4; V, T, uv = trunk([(0, -.5, 0), (0, 2, 0), (.04, 5, 0), (0, h, 0)], [.24, .17, .09, .02], 8, .7, 2); b.add("bark", V, T, 60, uv); V, T, UV, C, W, S = [], [], [], [], [], ([], [], [], [])
    for k in range(13):
        y = 1.2 + k * .47; L = 2.05 * (1 - k / 13.6) ** .85 + .15; m = 9 if k < 8 else 6
        for i in range(m):
            a = i * 2 * math.pi / m + k * .55 + r.uniform(-.12, .12); d = np.array([math.cos(a), 0, math.sin(a)]); s = np.array([-d[2], 0, d[0]]); o = len(V); w = L * .36; g = r.uniform(.75, 1.05)
            pts = [np.array([0, y + .20, 0]), d * L * .55 + [0, y - .02, 0], d * L + [0, y - .42 * L * .5 - .05, 0]]
            for q, (p, wd) in enumerate(zip(pts, (w * .3, w, w * .45))):
                for u in (-1, 1): V.append(p + s * u * wd - [0, .10 * wd, 0]); UV.append((.2 + q * .3, .5 + u * .42)); C.append(np.array([.55, .72, .62]) * g * (.6 + .2 * q)); W.append(.05 + .05 * q)
            for q in (0, 1): x = o + q * 2; T += [(x, x + 1, x + 3), (x, x + 3, x + 2)]
            if snow:
                o = len(S[0])
                for q, (p, wd) in enumerate(zip(pts, (w * .16, w * .72, w * .2))):
                    for u in (-1, 0, 1): S[0].append(p + s * u * wd + [0, .05 - abs(u) * (.05 + .07 * wd), 0]); S[2].append((p[0] + u * wd, p[2]))
                for q in (0, 1):
                    for u in (0, 1): x = o + q * 3 + u; S[1].extend([(x, x + 1, x + 4), (x, x + 4, x + 3)])
    b.add("pine", V, T, 60, UV, C, W)
    if snow:
        P, Q = np.array(S[0]), np.array(S[1]); n = np.cross(P[Q[:, 1]] - P[Q[:, 0]], P[Q[:, 2]] - P[Q[:, 0]])[:, 1] < 0; Q[n] = Q[n][:, ::-1]; b.add("snowcap", P, Q, 80, S[2])
    write_mdl(name, b.d, aodist=.8, aorays=14)
def rocks(name, seed, s, mat="rock", snow=False, flat=.72):
    r = R(seed); b = B(); bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1); o = bpy.context.object; V = np.array([v.co for v in o.data.vertices]); T = np.array([p.vertices for p in o.data.polygons]); bpy.data.objects.remove(o); P = V.copy()
    for k in range(9): d = r.normal(size=3); d /= np.linalg.norm(d); h = r.uniform(.55, .85); m = V @ d; ex = np.maximum(0, P @ d - h); P -= ex[:, None] * d * .92
    for f, a in ((2.3, .10), (5.1, .045), (11, .02)): d = r.normal(size=(3, 3)); P += V * (np.sin(V @ d.T * f + r.uniform(0, 6, 3)).prod(1) * a * 2.2)[:, None]
    P *= np.array([1.15, flat, .9]) * s; P[:, 1] += s * flat * .42; uv = np.stack([np.arctan2(V[:, 2], V[:, 0]) * .5 * s, P[:, 1] * .5], 1); Q, T2, uv = boxuv(P[:, [0, 1, 2]], T if np.cross(P[T[0, 1]] - P[T[0, 0]], P[T[0, 2]] - P[T[0, 0]]) @ V[T[0, 0]] > 0 else T[:, ::-1], .45); b.add(mat, Q, T2, 38, uv)
    if snow: up = [i for i, t in enumerate(T2) if np.cross(Q[t[1]] - Q[t[0]], Q[t[2]] - Q[t[0]])[1] / (np.linalg.norm(np.cross(Q[t[1]] - Q[t[0]], Q[t[2]] - Q[t[0]])) + 1e-9) > .55]; b.add("snowcap", Q + [0, .025 * s, 0], T2[up], 60, uv * .7)
    write_mdl(name, b.d, aodist=.8 * s, aorays=16)
def tufts(name, mat, n, h, rad, seed, wind=.25):
    r = R(seed); b = B(); V, T, UV, C, W = [], [], [], [], []
    for i in range(n):
        a = r.uniform(0, math.pi); q = r.uniform(0, 6.28); k = rad * math.sqrt(r.uniform(0, 1)); c = np.array([math.cos(q) * k, 0, math.sin(q) * k]); H = h * r.uniform(.7, 1.15); w = H * .55; d = np.array([math.cos(a), 0, math.sin(a)]); o = len(V); g = r.uniform(.82, 1.05)
        for u, v in ((-1, 0), (1, 0), (1, 1), (-1, 1)): V.append(c + d * u * w + [0, v * H - .03, 0]); UV.append((u * .5 + .5, 1 - v)); C.append(np.ones(3) * g * (.62 + .38 * v)); W.append(v * wind)
        T += [(o, o + 1, o + 2), (o, o + 2, o + 3)]
    b.add(mat, V, T, 5, UV, C, W); write_mdl(name, b.d, aodist=0)
def tent():
    b = B(); X = np.linspace(-3.4, 3.4, 13); Z = np.linspace(-2.1, 2.1, 9); V, uv, T = [], [], []
    top = lambda x, z: 2.45 - .16 * math.cos(x * math.pi / 1.7) ** 2 * (1 - abs(z) / 2.6) - .52 * abs(z) / 2.1 - .16 * (1 - (z / 2.1) ** 2) * (abs(x) / 3.4) ** 2 - .05 * math.sin(z * 4)
    for x in X:
        for z in Z: V.append((x, top(x, z), z)); uv.append((x * .5, z * .5))
    n = len(Z); T = [t for i in range(len(X) - 1) for j in range(n - 1) for t in ((i * n + j, i * n + j + 1, (i + 1) * n + j + 1), (i * n + j, (i + 1) * n + j + 1, (i + 1) * n + j))]; col = [(.17, .14, .12) if (int((z + 2.1) / .55) % 2) else (.52, .42, .32) for x in X for z in Z]; b.add("fabric", V, T, 60, uv, col)
    V, uv, T = [], [], []      # back wall
    for i, x in enumerate(X): V += [(x, top(x, -2.1), -2.1), (x, 0, -2.35 + .06 * math.sin(i * 2))]; uv += [(x, 0), (x, 1)]
    T = [t for i in range(len(X) - 1) for t in ((i * 2, i * 2 + 1, i * 2 + 3), (i * 2, i * 2 + 3, i * 2 + 2))]; b.add("fabric", V, T, 60, uv, (.34, .26, .20))
    for x in (-3.4, 0, 3.4):
        for z in (-2.1, 0, 2.1): V, T = cyl((x, top(x, z) / 2, z), "y", .035, top(x, z) + .1, 8); b.add("bark", V, T)
    for s in (-1, 1):
        for z in (-1.9, 0, 1.9): V, T = tube([(s * 3.4, top(s * 3.4, z), z), (s * 5.2, 0, z * 1.15)], .012, 5); b.add("fabric", V, T, 60, None, (.7, .62, .5))
    b.box("fabric", (-2.6, 0, -1.6), (2.4, .03, 1.5), .01, (.58, .14, .12)); b.box("fabric", (-2.4, .03, -1.4), (2.2, .034, 1.3), .001, (.78, .62, .36)); [b.box("fabric", (x, .03, -1.95), (x + .95, .32, -1.5), .08, c) for x, c in ((-2.4, (.62, .16, .13)), (-1.2, (.16, .30, .42)), (0, (.62, .16, .13)), (1.2, (.16, .30, .42)))]
    V, T = lathe((1.1, .03, .6), "y", [(.001, 0), (.10, .0), (.12, .08), (.08, .18), (.045, .22), (.05, .29), (.001, .33)], 14); b.add("gold", V, T); write_mdl("tent", b.d, aodist=1.6, aorays=20)
def reedhouse():
    b = B(); L, W, H, n = 7.5, 2.1, 3.0, 15; V, T, uv = [], [], []; f = lambda a: (W * math.copysign(abs(math.cos(a)) ** .75, math.cos(a)), H * math.sin(a) ** .62 if math.sin(a) > 0 else 0)
    for x in (-L / 2, L / 2):
        for i in range(n): a = math.pi * i / (n - 1); z, y = f(a); V.append((x, y, z)); uv.append((i / (n - 1) * 4, (x + L / 2) * .5))
    T = [t for i in range(n - 1) for t in ((i, i + 1, n + i + 1), (i, n + i + 1, n + i))]; b.add("reedwall", V, T, 60, uv); b.add("reedwall", V, np.array(T)[:, ::-1], 60, uv)
    for k in range(7): x = -L / 2 + L * k / 6; V, T = tube([(x, *(lambda q: (q[1], q[0]))(f(math.pi * i / 16))) for i in range(17)], .15, 8); V = np.array(V); b.add("reedwall", V, T, 60, np.stack([V[:, 1] + V[:, 2], V[:, 0] * 2], 1), (1, .92, .74))
    for s in (-1, 1):
        P = [(s * (L / 2 - .05), *(lambda q: (q[1], q[0]))(f(math.pi * i / (n - 1)))) for i in range(n)]; V = P + [(s * (L / 2 - .05), .9, 0)]; T = [(i, i + 1, n) if s < 0 else (i + 1, i, n) for i in range(n - 1)]; b.add("reedwall", V, T, 60, [(p[2] * .5, p[1] * .5) for p in V], (.9, .84, .7)); b.box("black", (s * (L / 2) - .04, 0, -.55), (s * (L / 2) + .04, 1.75, .55), .02)
    write_mdl("reedhouse", b.d, aodist=1.4, aorays=18)
def boat():
    b = B(); X = np.linspace(-3.2, 3.2, 17); V, T, uv = [], [], []; k = 7
    for x in X:
        q = abs(x) / 3.2; w = .48 * (1 - q ** 2.6) + .015; lift = .85 * q ** 3.4
        for j in range(k): a = math.pi * j / (k - 1); V.append((x, .30 + lift - math.sin(a) ** .7 * .34 * (1 - .4 * q), math.cos(a) * w)); uv.append((x * .5, j / (k - 1) * .8))
    T = [t for i in range(len(X) - 1) for j in range(k - 1) for t in ((i * k + j, i * k + j + 1, (i + 1) * k + j + 1), (i * k + j, (i + 1) * k + j + 1, (i + 1) * k + j))]; b.add("planks", V, T, 50, uv, (.42, .36, .32)); b.add("planks", np.array(V) * [1, 1, .93] + [0, .02, 0], np.array(T)[:, ::-1], 50, uv, (.8, .72, .6)); [b.box("planks", (x, .26, -.40), (x + .22, .30, .40), .01) for x in (-1.5, 0, 1.4)]; V, T = tube([(-1.2, .32, .1), (2.9, .95, -.16)], .022, 6); b.add("bark", V, T); write_mdl("boat", b.d, aodist=.7, aorays=20)
def pole():
    b = B(); V, T, uv = trunk([(0, -.5, 0), (0, 4, 0), (0, 8.2, 0)], [.14, .12, .09], 10, .5, 1); b.add("bark", V, T, 60, uv, (.8, .76, .72)); b.box("bark", (-.06, 7.4, -1.05), (.06, 7.55, 1.05), .01)
    for z in (-.95, -.35, .35, .95): V, T = lathe((0, 7.55, z), "y", [(.015, 0), (.05, .03), (.03, .06), (.05, .09), (.02, .15)], 8); b.add("white", V, T)
    write_mdl("pole", b.d, aodist=.5, aorays=12)
def lamp():
    b = B(); V, T = lathe((0, 0, 0), "y", [(.18, 0), (.18, .05), (.10, .12), (.085, 1.2), (.05, 6.2)], 12); b.add("steel", V, T); V, T = tube([(0, 6.1, 0), (0, 6.6, .25), (0, 6.75, 1.1)], .035, 8); b.add("steel", V, T); b.box("steel", (-.12, 6.68, .85), (.12, 6.80, 1.55), .03); b.box("lampglow", (-.09, 6.665, .92), (.09, 6.685, 1.48), .004); write_mdl("lamp", b.d, aodist=.4, aorays=12)
def jerry():
    b = B(); b.box("fuelcan", (-.24, 0, -.11), (.24, .62, .11), .05); [b.box("fuelcan", (-.17, .1 + k * .0, s * .105 - .012), (.17, .5, s * .105 + .012), .02) for k in (0,) for s in (-1, 1)]
    for s in (-1, 1):
        V, T = tube([(-.13, .14, s * .122), (.13, .48, s * .122)], .013, 6); b.add("fuelcan", V, T); V, T = tube([(.13, .14, s * .122), (-.13, .48, s * .122)], .013, 6); b.add("fuelcan", V, T)
    for z in (-.06, 0, .06): V, T = tube([(-.16, .60, z), (-.13, .70, z), (.05, .70, z), (.08, .60, z)], .014, 6); b.add("fuelcan", V, T)
    V, T = cyl((.17, .66, 0), "y", .045, .10, 14); b.add("black", V, T); write_mdl("jerry", b.d, aodist=.3, ground=False)
def coin():
    b = B(); V, T = lathe((0, 0, 0), "z", [(.001, .024), (.21, .024), (.225, .034), (.27, .034), (.285, .02), (.285, -.02), (.27, -.034), (.225, -.034), (.21, -.024), (.001, -.024)], 30); b.add("coin", V, T, 35)
    for s in (-1, 1): P = [(math.sin(a) * r_, math.cos(a) * r_) for i in range(16) for a, r_ in ((i * math.pi / 8, .15 if i % 2 == 0 else .075),)]; V = [(x, y, s * .034) for x, y in P] + [(0, 0, s * .040)]; T = [((i + 1) % 16, i, 16) if s > 0 else (i, (i + 1) % 16, 16) for i in range(16)]; b.add("coin", V, T, 20)
    write_mdl("coin", b.d, aodist=0)
def crate(): b = B(); [b.box("planks", (-.32, .02 + y * .15, z - .012), (.32, .13 + y * .15, z + .012), .004, None, 1.5) for y in range(3) for z in (-.22, .22)]; [b.box("planks", (x - .012, .02 + y * .15, -.22), (x + .012, .13 + y * .15, .22), .004, None, 1.5) for y in range(3) for x in (-.32, .32)]; b.box("planks", (-.3, 0, -.2), (.3, .03, .2), .004); r = R(2); [b.add("fabric", *(lambda VT: (np.array(VT[0]) + [r.uniform(-.24, .24), .36 + r.uniform(0, .09), r.uniform(-.15, .15)], VT[1]))(lathe((0, 0, 0), "y", [(.004, -.06), (.045, -.04), (.062, 0), (.045, .04), (.004, .06)], 8)), 80, None, (.92, .45, .08)) for _ in range(30)]; write_mdl("crate", b.d, aodist=.4)
def crate_rikki():      # the same crate full of watermelons
    b = B(); [b.box("planks", (-.32, .02 + y * .15, z - .012), (.32, .13 + y * .15, z + .012), .004, None, 1.5) for y in range(3) for z in (-.22, .22)]; [b.box("planks", (x - .012, .02 + y * .15, -.22), (x + .012, .13 + y * .15, .22), .004, None, 1.5) for y in range(3) for x in (-.32, .32)]; b.box("planks", (-.3, 0, -.2), (.3, .03, .2), .004)
    r = R(7); N, M = 20, 9
    for x, y, z in [(-.20, .36, -.095), (.0, .37, -.10), (.20, .36, -.095), (-.20, .36, .10), (.0, .36, .095), (.20, .37, .10), (-.09, .51, .0), (.11, .50, .01)]:
        q = r.uniform(.092, .102); V = []; C = []; a = r.uniform(0, 6.28); t = r.uniform(.9, 1.5); ca, sa, ct, st = math.cos(a), math.sin(a), math.cos(t), math.sin(t)
        for j in range(M + 1):
            for i in range(N):
                u = math.pi * j / M; w = 6.2832 * i / N; p = np.array([math.sin(u) * math.cos(w), math.cos(u) * 1.12, math.sin(u) * math.sin(w)]) * q; p = np.array([p[0] * ct - p[1] * st, p[0] * st + p[1] * ct, p[2]]); V.append((x + p[0] * ca - p[2] * sa, y + p[1], z + p[0] * sa + p[2] * ca))
                C.append((.045, .13, .05) if (i + (j % 3 == 1)) % 4 < 2 else (.30, .44, .17))
        T = [k for j in range(M) for i in range(N) for k in ((j * N + i, (j + 1) * N + (i + 1) % N, (j + 1) * N + i), (j * N + i, j * N + (i + 1) % N, (j + 1) * N + (i + 1) % N))]; b.add("fabric", V, T, 80, None, np.array(C))
    write_mdl("crate_rikki", b.d, aodist=.4)
def fence(): b = B(); [b.add("bark", *cyl((x, .55, 0), "y", .05, 1.3, 8), 40, None, (.9, .82, .7)) for x in (-2, 0, 2)]; [b.add("bark", *tube([(-2.05, y, .05), (0, y + .03, .05), (2.05, y - .02, .05)], .032, 6), 40, None, (.95, .88, .75)) for y in (.45, .92)]; write_mdl("fence", b.d, aodist=.4)
def bridge(): b = B(); r = R(4); [b.box("planks", (-2 + i * .25 + .008, -.06, -1.75 + r.uniform(-.06, .06)), (-2 + (i + 1) * .25 - .008, 0, 1.75 + r.uniform(-.06, .06)), .006, (r.uniform(.75, 1),) * 3, .9) for i in range(16)]; [b.box("bark", (-2, -.24, z - .08), (2, -.06, z + .08), .02) for z in (-1.3, 0, 1.3)]; [b.add("bark", *cyl((x, -4.35, z), "y", .085, 10.9, 9)) for x in (0,) for z in (-1.72, 1.72)]; [b.add("bark", *tube([(-2, 1.0, z), (0, 1.02, z), (2, 1.0, z)], .035, 6)) for z in (-1.72, 1.72)]; write_mdl("bridge", b.d, aodist=.8)
def sign(): b = B(); b.add("steel", *cyl((0, 1.0, 0), "y", .035, 2.2, 10)); b.box("plate", (-.42, 1.55, .03), (.42, 2.1, .055), .02); b.box("steel", (-.45, 1.52, .015), (.45, 2.13, .03), .02); write_mdl("milestone", b.d, aodist=.4)
def arch():      # start and finish gate
    b = B()
    for z in (-3.6, 3.6): b.box("steel", (-.12, 0, z - .12), (.12, 5.2, z + .12), .02); b.box("concrete", (-.4, -.3, z - .4), (.4, .35, z + .4), .04)
    for y in (4.3, 5.2): b.box("steel", (-.05, y - .05, -3.6), (.05, y + .05, 3.6), .01)
    n = 16
    for i in range(n):
        for j in range(2): z = -3.5 + i * 7 / n; b.box("fabric", (-.03, 4.35 + j * .4, z), (.03, 4.35 + (j + 1) * .4, z + 7 / n), .001, (.93, .93, .9) if (i + j) % 2 else (.08, .08, .09))
    write_mdl("arch", b.d, aodist=.6)
def mountain(name, seed, snow):      # distant range, 1 unit wide block scaled in game
    n, m = 90, 22; b = B(); H = np.zeros((n, m)); x = np.linspace(0, 1, n)
    for i in range(n):
        for j in range(m): z = j / (m - 1); base = math.sin(z * math.pi) ** .8; q = sum(abs(math.sin(x[i] * f * 6.283 + z * f * 2.2 + p)) * a for f, a, p in ((3, .5, seed), (7, .28, seed * 2.1), (15, .14, seed * 3.7), (31, .07, seed))); H[i, j] = base * (1 - q * .8) * (.55 + .45 * math.sin(x[i] * 2 * 6.283 + seed) ** 2)
    H[-1] = H[0]; V = [(x[i], H[i, j], (j / (m - 1) - .5) * .35) for i in range(n) for j in range(m)]; T = [t for i in range(n - 1) for j in range(m - 1) for t in ((i * m + j, i * m + j + 1, (i + 1) * m + j + 1), (i * m + j, (i + 1) * m + j + 1, (i + 1) * m + j))]; V = np.array(V); C = np.where((V[:, 1:2] > .42 + .12 * np.sin(V[:, :1] * 90)) & snow, 1.0, .62) * np.ones(3) * ([1, 1, 1] if snow else [1, 1, 1]); b.add("mountain", V * [400, 90, 400], T, 70, V[:, [0, 1]] * [40, 9], C); write_mdl(name, b.d, aodist=0)
def cloudlet():
    r = R(21); b = B(); bpy.ops.object.metaball_add(type="BALL", radius=1); mb = bpy.context.object; mb.data.resolution = .16; mb.data.elements[0].radius = 1.3
    for i in range(16): e = mb.data.elements.new(); q = r.uniform(0, 6.28); k = r.uniform(.4, 1.9); e.co = (math.cos(q) * k * 1.25, r.uniform(-.1, .55) * (2.2 - k), math.sin(q) * k * .7); e.radius = r.uniform(.65, 1.15) * (1.25 - k * .25)
    bpy.context.view_layer.update(); me = mb.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); me.calc_loop_triangles(); V = np.array([v.co for v in me.vertices]); T = np.array([t.vertices for t in me.loop_triangles]); V[:, 1] = np.where(V[:, 1] < -.35, -.35 + (V[:, 1] + .35) * .25, V[:, 1]); h = np.clip((V[:, 1] + .5) / 1.8, 0, 1)[:, None]; b.add("cloud", V, T, 180, None, .80 + .20 * h * np.ones(3)); bpy.data.objects.remove(mb); write_mdl("cloudlet", b.d, aodist=.8, aorays=14)
def lantern():
    b = B(); f = lambda r_, y: [(r_ * math.cos(k * math.pi / 3), y, r_ * math.sin(k * math.pi / 3)) for k in range(6)]
    for y0, r0, y1, r1, m in ((0, .16, .06, .20, "gold"), (.62, .22, .70, .24, "gold"), (.70, .24, .92, .07, "gold"), (.92, .07, 1.0, .07, "gold")): V = f(r0, y0) + f(r1, y1); T = [t for k in range(6) for t in ((k, k + 6, (k + 1) % 6 + 6), (k, (k + 1) % 6 + 6, (k + 1) % 6))]; b.add(m, V, T, 20)
    V = f(.185, .06) + f(.21, .62); b.add("lampglow", V, [t for k in range(6) for t in ((k, k + 6, (k + 1) % 6 + 6), (k, (k + 1) % 6 + 6, (k + 1) % 6))], 20, None, np.array([[(.95, .55, .20), (.25, .75, .70), (.95, .80, .35)][k % 3] for k in range(6)] * 2)); [b.add("gold", *tube([V[k], V[k + 6]], .014, 5)) for k in range(6)]; b.add("gold", *tube([(math.cos(a) * .07, 1.07 + math.sin(a) * .07, 0) for a in np.linspace(0, 6.28, 13)], .012, 5)); write_mdl("lantern", b.d, aodist=0)
ALL = dict(crate_rikki=crate_rikki, cloudlet=cloudlet, lantern=lantern, palm1=lambda: palm("palm1", 7.5, .5, 1), palm2=lambda: palm("palm2", 5.4, -.9, 2, 30), palm3=lambda: palm("palm3", 9.6, 1.1, 3, 34), palm_lo=lambda: palm("palm_lo", 7.8, .4, 4, 16, False, 3), citrus=citrus, tree=tree, pine=lambda: pine("pine", 0), pine_snow=lambda: pine("pine_snow", 1), rock1=lambda: rocks("rock1", 3, 1), rock2=lambda: rocks("rock2", 9, 1, flat=1.0), rock_snow=lambda: rocks("rock_snow", 14, 1, snow=True), tuft=lambda: tufts("tuft", "tuft", 9, .42, .38, 1), drytuft=lambda: tufts("drytuft", "drytuft", 8, .45, .32, 2), reeds=lambda: tufts("reeds", "reeds", 18, 2.3, .85, 3, .35), tent=tent, reedhouse=reedhouse, boat=boat, pole=pole, lamp=lamp, jerry=jerry, coin=coin, crate=crate, fence=fence, bridge=bridge, milestone=sign, arch=arch, mount1=lambda: mountain("mount1", 1.3, 0), mount_snow=lambda: mountain("mount_snow", 2.7, 1))
if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n in sys.argv[1:] or ALL:
        try: ALL[n]()
        except Exception as e:
            import traceback; print("Error", n); traceback.print_exc()
