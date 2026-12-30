#!/usr/bin/env python3
"""Characters: CC0 MakeHuman base body + own clothes, hair, faces and animation -> assets/<name>.anm and assets/face_<name>.tex"""
import sys, os, json, struct, math, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils.kdtree import KDTree
from PIL import Image, ImageDraw, ImageFilter
from scipy.ndimage import gaussian_filter
from mdl import ao_bake, OUT
from bake_tex import write as write_tex
M = "third_party/src/mh/"
def load_base():
    V, VT, F, g = [], [], {}, None
    for l in open(M + "base.obj"):
        if l[:2] == "v ": V.append([float(x) for x in l.split()[1:4]])
        elif l[:3] == "vt ": VT.append([float(x) for x in l.split()[1:3]])
        elif l[:2] == "g ": g = l.split()[1]
        elif l[:2] == "f ": F.setdefault(g, []).append([tuple(int(q) - 1 for q in t.split("/")[:2]) for t in l.split()[1:]])
    return np.array(V), np.array(VT), F
BV, BT, BF = load_base()
W = json.load(open(M + "default_weights.mhw"))["weights"]; SK = json.load(open(M + "default.mhskel"))
def simp(b):
    s = b[-2:] if b[-2:] in (".L", ".R") else ""
    for k, v in (("pelvis", "root"), ("breast", "spine02"), ("metacarpal", "wrist" + s), ("toe", "toe" + s), ("neck03", "neck02")):
        if b.startswith(k): return v
    if b.startswith(("eye", "special", "oris", "levator", "risorius", "temporalis", "oculi", "orbicularis", "tongue", "jaw", "head")): return "head"
    return b
PAR = {}
for b, d in SK["bones"].items():
    if simp(b) == b or b.startswith("toe1-1") or b in ("root", "head"): p = d["parent"]; PAR[simp(b)] = simp(p) if p else None
BONES = []
def add(b):
    if b in BONES: return
    if PAR[b]: add(PAR[b])
    BONES.append(b)
for b in PAR: add(b)
BI = {b: i for i, b in enumerate(BONES)}
WM = np.zeros((len(BV), len(BONES)), np.float32)
for b, L in W.items():
    for i, w in L: WM[int(i), BI[simp(b)]] += w
WM /= WM.sum(1, keepdims=True) + 1e-9
def jhead(V, b): return V[SK["joints"][SK["bones"][b]["head"]]].mean(0)
def target(V, n, k):
    for l in open(M + n + ".target"):
        if l[0] != "#" and len(l) > 4: i, x, y, z = l.split(); V[int(i)] += np.array([float(x), float(y), float(z)]) * k
def tri(faces): return [(f[0], f[k], f[k + 1]) for f in faces for k in range(1, len(f) - 1)]
def rx(a): c, s = math.cos(a), math.sin(a); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def ry(a): c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def rz(a): c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
def align(a, b):
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b); v = np.cross(a, b); c = a @ b
    if c < -.9999: return -np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + K + K @ K / (1 + c)
D = math.pi / 180
class Rig:
    def __init__(s, V): s.h = {b: jhead(V, "toe1-1" + b[3:] if b.startswith("toe") else b) for b in BONES}
    def fk(s, loc, root=np.zeros(3), ik=()):
        """loc: bone -> rotation in rest axes; ik: (upper, lower, end, target, pole)"""
        G, T = {}, {}
        def go(b):
            p = PAR[b]; l = loc.get(b, np.eye(3))
            if p is None: G[b] = l; T[b] = s.h[b] + root
            else: G[b] = G[p] @ l; T[b] = T[p] + G[p] @ (s.h[b] - s.h[p])
        for b in BONES: go(b)
        for up, lo, end, tgt, pole in ik:
            A = T[up]; l1 = np.linalg.norm(s.h[lo] - s.h[up]); l2 = np.linalg.norm(s.h[end] - s.h[lo]); d = tgt - A; L = min(np.linalg.norm(d), (l1 + l2) * .995); d = d / np.linalg.norm(d); a = (l1 * l1 - l2 * l2 + L * L) / (2 * L); h = math.sqrt(max(0, l1 * l1 - a * a)); pn = pole - d * (pole @ d); pn /= np.linalg.norm(pn); E = A + d * a + pn * h; H = A + d * L
            g1 = align(G[up] @ (s.h[lo] - s.h[up]), E - A) @ G[up]; loc[up] = np.linalg.inv(G[PAR[up]]) @ g1
            for b in BONES: go(b)
            g2 = align(G[lo] @ (s.h[end] - s.h[lo]), H - T[lo]) @ G[lo]; loc[lo] = np.linalg.inv(G[PAR[lo]]) @ g2
            for b in BONES: go(b)
        s.T = T; return np.stack([G[b] for b in BONES]), np.stack([T[b] - G[b] @ s.h[b] for b in BONES])
def skin(V, w, G, t): return np.einsum("vb,bij,vj->vi", w, G, V, optimize=True) + w @ t
def cyc(keys, p):
    p %= 1; k = sorted(keys); X = [a for a, _ in k]; Y = [b for _, b in k]; n = len(k) - 1; i = max(0, min(n - 1, int(np.searchsorted(X, p, "right")) - 1)); sl = lambda j: (Y[(j % n) + 1] - Y[(j - 1) % n]) / ((X[(j % n) + 1] - X[j % n]) + (X[((j - 1) % n) + 1] - X[(j - 1) % n])); h = X[i + 1] - X[i]; t = (p - X[i]) / h; m0, m1 = sl(i) * h, sl(i + 1) * h
    return (2 * t ** 3 - 3 * t * t + 1) * Y[i] + (t ** 3 - 2 * t * t + t) * m0 + (3 * t * t - 2 * t ** 3) * Y[i + 1] + (t ** 3 - t * t) * m1
WALK = dict(hip=[(0, 25), (.1, 22), (.25, 7), (.4, -8), (.5, -13), (.6, -6), (.72, 13), (.86, 27), (1, 25)], knee=[(0, 5), (.12, 17), (.27, 8), (.4, 7), (.5, 20), (.6, 42), (.72, 60), (.86, 27), (.95, 5), (1, 5)], ank=[(0, 2), (.1, -7), (.25, 3), (.42, 10), (.56, -15), (.7, -2), (.88, 3), (1, 2)])
RUN = dict(hip=[(0, 34), (.15, 18), (.32, -10), (.44, -20), (.6, 6), (.78, 46), (.9, 46), (1, 34)], knee=[(0, 22), (.14, 40), (.32, 17), (.44, 26), (.58, 82), (.7, 105), (.86, 62), (1, 22)], ank=[(0, 6), (.15, 16), (.34, -10), (.44, -24), (.6, -10), (.8, 4), (1, 6)])
def fingers(loc, c):
    for s, z in ((".L", -1), (".R", 1)):
        for f in range(2, 6):
            for j in range(1, 4): loc[f"finger{f}-{j}{s}"] = rz(z * c * (.8 if j == 1 else 1) * D)
        loc["finger1-2" + s] = rz(z * c * .4 * D)
def arms_down(loc, sw=(0, 0), el=(12, 12), out=6):
    for s, z, a, e in ((".L", -1, sw[0], el[0]), (".R", 1, sw[1], el[1])): loc["upperarm01" + s] = rx(-a * D) @ rz(z * (42 - out) * D); loc["lowerarm01" + s] = rx(-e * D) @ rz(z * 6 * D); loc["clavicle" + s] = rz(z * 3 * D)
def frames(kind, rig, n, wide=0.0):
    """yields (rotations, translations, ground_mode)"""
    H = rig.h; hipw = 0
    for i in range(n):
        p = i / n; loc = {}; root = np.zeros(3); ik = []; gm = "feet"
        if kind in ("walk", "run"):
            K = WALK if kind == "walk" else RUN; r = kind == "run"
            for s, o, z in ((".L", 0, 1), (".R", .5, -1)): loc["upperleg01" + s] = rx(-cyc(K["hip"], p + o) * D) @ rz(-z * 5.5 * D); loc["lowerleg01" + s] = rx(cyc(K["knee"], p + o) * D); loc["foot" + s] = rz(z * 4 * D) @ rx(-cyc(K["ank"], p + o) * D)
            c = math.cos(2 * math.pi * p); a = 40 if r else 20; arms_down(loc, (-c * a + (0 if r else -14), c * a + (0 if r else -14)), (74, 74) if r else (5 - 8 * c, 5 + 8 * c), 9 + wide if r else 6 + wide); tw = (9 if r else 5) * c * D
            loc["root"] = ry(-tw * .7) @ rx((7 if r else 2) * D); loc["spine03"] = ry(tw * .9) @ rx((5 if r else 1) * D); loc["spine01"] = ry(tw * .6); loc["neck01"] = ry(-tw * .7) @ rx((-8 if r else -2) * D); fingers(loc, 38 if r else 16); gm = "run" if r else "feet"
        elif kind == "idle":
            b = math.sin(2 * math.pi * p); arms_down(loc, (-14 + b, -13 - b), (4, 6), 7 + wide); loc["spine02"] = rx(-b * .9 * D); loc["neck01"] = rx(b * .6 * D) @ ry(4 * math.sin(2 * math.pi * p) * D); fingers(loc, 16)
            for s, z in ((".L", 1), (".R", -1)): loc["upperleg01" + s] = rz(-z * 3.5 * D) @ rx(-2 * D); loc["lowerleg01" + s] = rx(3 * D); loc["foot" + s] = rz(z * 3.5 * D) @ rx(-1 * D)
        elif kind in ("talk", "cheer"):
            q = 2 * math.pi * p; ch = kind == "cheer"; arms_down(loc, (-13, -12), (5, 7), 8); fingers(loc, 14)
            for s, z in ((".L", 1), (".R", -1)): loc["upperleg01" + s] = rz(-z * 3.5 * D) @ rx((-2 - (9 * abs(math.sin(q)) if ch else 0)) * D); loc["lowerleg01" + s] = rx((3 + (18 * abs(math.sin(q)) if ch else 0)) * D); loc["foot" + s] = rz(z * 3.5 * D) @ rx((-1 - (9 * abs(math.sin(q)) if ch else 0)) * D)
            if ch:
                for s, z in ((".L", 1), (".R", -1)): loc["upperarm01" + s] = rx(-12 * D) @ rz(z * (82 + 9 * math.sin(q + (z > 0))) * D); loc["lowerarm01" + s] = rz(z * (36 + 16 * math.sin(q * 2 + z)) * D)
                loc["neck01"] = rx(-8 * D); fingers(loc, 70)
            else: ik = [("upperarm01.R", "lowerarm01.R", "wrist.R", np.array([-1.7 + .5 * math.sin(q), 3.7 + .5 * math.sin(q * 2), 3.3 + .3 * math.cos(q)]), np.array([-.8, -1, -.6]))]; loc["neck01"] = ry(5 * math.sin(q) * D) @ rx(2 * math.sin(2 * q) * D); loc["spine02"] = ry(3 * math.sin(q) * D)
        elif kind in ("drive", "ride", "sit"):
            st = 0 if n == 1 else (i / (n - 1) * 2 - 1); gm = "seat"; bike = kind == "ride"; lean = 14 if bike else -12; loc["root"] = rx(lean * .5 * D); loc["spine04"] = rx(lean * .25 * D); loc["spine02"] = rx(lean * .3 * D); loc["neck01"] = rx(-lean * .7 * D); R0 = H["upperleg01.L"]
            for s, z in ((".L", 1), (".R", -1)):
                hx = H["upperleg01" + s]; ft = np.array([z * (1.6 if bike else 1.35), hx[1] - (4.9 if bike else 2.75), (1.0 if bike else 6.6) + hx[2]]); ik.append(("upperleg01" + s, "lowerleg01" + s, "foot" + s, ft, np.array([z * (.55 if bike else .18), .8, 1.0]))); loc["foot" + s] = rx((-6 if bike else -30) * D)
            if kind == "sit":
                for s, z in ((".L", 1), (".R", -1)): ik.append(("upperarm01" + s, "lowerarm01" + s, "wrist" + s, np.array([z * 1.25, H["upperleg01.L"][1] + 1.15, 2.7]), np.array([z * 1.0, -.6, -.5])))
                fingers(loc, 22)
            else:
                a = st * (24 if bike else 58) * D
                for s, z in ((".L", 1), (".R", -1)):
                    if bike: t = np.array([z * 3.5 * math.cos(a), H["upperleg01.L"][1] + 2.75, 4.9 + z * 3.0 * math.sin(a)]); pole = np.array([z * 1.0, .1, -.6])
                    else: an = (0 if z > 0 else math.pi) + z * .25 - a; t = np.array([1.75 * math.cos(an), H["upperleg01.L"][1] + 3.0 + 1.65 * math.sin(an) , 4.15 - .5 * math.sin(an)]); pole = np.array([z * 1.0, -1.0, -.2])
                    ik.append(("upperarm01" + s, "lowerarm01" + s, "wrist" + s, t, pole))
                fingers(loc, 62)
        elif kind == "lie": loc["root"] = rx(-88 * D); arms_down(loc, (0, 20), (20, 60), -30); fingers(loc, 25); loc["upperleg01.L"] = rx(-25 * D) @ rz(9 * D); loc["lowerleg01.L"] = rx(50 * D); gm = "feet"
        yield rig.fk(loc, root, ik) + (gm,)
CLIPS_H = [("idle", 10), ("walk", 20), ("run", 16), ("drive", 5), ("ride", 5), ("sit", 1), ("cheer", 12), ("talk", 12), ("lie", 1)]
CLIPS_P = [("idle", 6), ("walk", 16), ("run", 14), ("drive", 1), ("talk", 10), ("lie", 1)]
def noise3(P, f, seed=0):
    r = np.random.default_rng(seed); o = np.zeros(len(P))
    for k in range(6): d = r.normal(size=3); d /= np.linalg.norm(d); o += np.sin(P @ d * f * r.uniform(.7, 1.5) + r.uniform(0, 6.28))
    return o / 6
def vnorm(V, T):
    _, w = np.unique(np.round(V, 4), axis=0, return_inverse=True); w = w.reshape(-1); fn = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); N = np.zeros((w.max() + 1, 3))
    for k in range(3): np.add.at(N, w[T[:, k]], fn)
    N /= np.linalg.norm(N, axis=1)[:, None] + 1e-12; return N[w]
def lathe(c, prof, seg=20, sx=1, sz=1):
    V, T = [], []; n = len(prof)
    for i in range(seg):
        a = 2 * math.pi * i / seg; V += [(c[0] + math.cos(a) * r * sx, c[1] + y, c[2] + math.sin(a) * r * sz) for r, y in prof]
    for i in range(seg):
        for j in range(n - 1): a, b, d, e = i * n + j, ((i + 1) % seg) * n + j, ((i + 1) % seg) * n + j + 1, i * n + j + 1; T += [(a, d, b), (a, e, d)]
    return np.array(V), np.array(T)
def hx(c): return np.array([(c >> 16) & 255, (c >> 8) & 255, c & 255]) / 255
def face_tex(name, c, V, eyeL, eyeR):
    """front projection of the head: u = (x + 1.15) / 2.3, v = (8.75 - y) / 3.0 * .75 ; plain skin below .78"""
    S = 1024; sk = hx(c["skin"]); r = np.random.default_rng(3); im = np.ones((S, S, 3)) * sk; n1 = gaussian_filter(r.normal(size=(S, S)), 2, mode="wrap"); n1 /= n1.std(); n2 = gaussian_filter(r.normal(size=(S, S)), 26, mode="wrap"); n2 /= n2.std(); im *= (1 + .018 * n1 + .03 * n2)[..., None]; im[..., 0] *= 1 + .014 * n2
    X = (np.arange(S) + .5) / S * 2.3 - 1.15; Y = 8.75 - (np.arange(S) + .5) / S / .75 * 3.0; X, Y = np.meshgrid(X, Y); ey = (eyeL[1] + eyeR[1]) / 2; ex = abs(eyeL[0]); mouth = c.get("mouth", ey - .62); up = Y > 5.7
    def blob(x, y, sx, sy, col, a, both=True): g = np.exp(-(((np.abs(X) if both else X) - x) / sx) ** 2 - ((Y - y) / sy) ** 2) * a * up; im[:] = im * (1 - g[..., None]) + im * np.array(col) * g[..., None]
    blob(.52, ey - .33, .22, .18, (1.10, .84, .80), .55); blob(0, ey - .36, .16, .13, (1.08, .86, .82), .5, False); blob(ex, ey + .02, .24, .12, (.80, .72, .70), .55); blob(ex, ey - .12, .2, .06, (.86, .78, .76), .5)
    lip = np.exp(-(np.abs(X) / .27) ** 4 - ((Y - mouth) / .085) ** 4) * up; im[:] = im * (1 - lip[..., None] * .62) + np.array([.64, .36, .33]) * (sk.mean() + .28) * lip[..., None] * .62; ln = np.exp(-(np.abs(X) / .27) ** 6 - ((Y - mouth) / .011) ** 2) * .6 * up; im *= 1 - ln[..., None]
    hc = hx(c["hair"]) * .8; st = gaussian_filter(r.random((S, S)), (1.5, .55)); st = np.clip((st - st.mean()) / st.std() * .5 + .5, 0, 1)
    t = np.clip((np.abs(X) - .10) / .52, 0, 1); by = ey + .245 + .085 * np.sin(np.clip(t * 1.15, 0, 1) * np.pi * .75) - .06 * t; bh = .052 * (1 - t) ** .5 + .012; brow = np.exp(-((Y - by) / bh) ** 4) * ((np.abs(X) > .10) & (np.abs(X) < .62)) * up * c.get("brow", 1); a = np.clip(brow * (.62 + .6 * st), 0, .94)[..., None]; im = im * (1 - a) + hc * a
    lid = np.exp(-(((np.abs(X) - ex) / .155) ** 4) - ((Y - (ey + .062 - ((np.abs(X) - ex) / .3) ** 2 * .3)) / .02) ** 2) * up * .85; im = im * (1 - lid[..., None]) + np.array([.07, .05, .05]) * lid[..., None]
    b = c.get("beard", 0); jaw = np.clip((mouth + .22 - Y + np.clip(np.abs(X) - .38, 0, 1) * 1.55) / .16, 0, 1) * np.clip((Y - (mouth - .62 + .70 * np.clip(np.abs(X) - .30, 0, 1))) / .16, 0, 1); must = np.exp(-(np.abs(X) / .30) ** 6 - ((Y - (mouth + .155)) / .06) ** 4); keep = 1 - np.exp(-(np.abs(X) / .30) ** 6 - ((Y - mouth) / .085) ** 6); cheek = np.clip((ey - .30 - Y + np.clip(np.abs(X) - .55, 0, 1) * 1.6) / .14, 0, 1)
    d = np.clip(jaw * cheek * keep * b + must * max(b, c.get("must", 0)), 0, 1) * up; s2 = gaussian_filter(r.random((S, S)), (1.1, .5)); s2 = np.clip((s2 - s2.mean()) / s2.std() * .28 + .5, 0, 1); a = np.clip(d * (.74 + .34 * s2 if b > .4 else .5 + .55 * s2), 0, .93)[..., None]; im = im * (1 - a) + hc * (1.05 + .5 * s2[..., None]) * a
    # eyes: sclera with iris in the strip below
    px = int(S * .9); q = np.hypot(np.arange(100) - 50, (np.arange(100) - 50)[:, None]) / 50; e = np.ones((100, 100, 3)) * np.array([.86, .84, .82]); e *= (1 - .25 * np.clip(q - .5, 0, 1))[..., None]; ir = np.clip((.47 - q) / .04, 0, 1)[..., None]; an = np.arctan2(np.arange(100) - 50, (np.arange(100) - 50)[:, None] + .01); e = e * (1 - ir) + (hx(c.get("eye", 0x4A2C18)) * (.75 + .3 * np.sin(an * 23)[..., None] * .5 + .5 * q[..., None])) * ir; pu = np.clip((.2 - q) / .04, 0, 1)[..., None]; e *= 1 - pu; rim = np.exp(-((q - .46) / .05) ** 2)[..., None] * .55; e *= 1 - rim; hl = np.clip((.09 - np.hypot(np.arange(100) - 60, (np.arange(100) - 38)[:, None]) / 50) / .04, 0, 1)[..., None]; e = e * (1 - hl) + hl; im[px - 0:px + 100, 20:120] = e
    write_tex("face_" + name, np.clip(im, 0, 1), "DXT1")
def make(name, c, clips, ratio=1.0):
    V = BV.copy(); fem = c.get("female", 0); target(V, "caucasian-female-young" if fem else "caucasian-male-young", 1 - c.get("old", 0)); 
    if c.get("old"): target(V, "caucasian-male-old", c["old"])
    for t, k in c.get("morph", {}).items(): target(V, t, k)
    ec = np.mean([(V[q].min(0) + V[q].max(0)) / 2 for q in (np.array(sorted({a[0] for f in BF[g] for a in f})) for g in ('helper-l-eye', 'helper-r-eye'))], 0); V += np.array([0, 7.285, 1.245]) - np.array([0, ec[1], ec[2]])      # head at a known place for every body
    rig = Rig(V); S = []      # surfaces: (material, verts, tris, uv, weights, colour)
    dom = np.array(BONES)[WM.argmax(1)]; ys = V[:, 1]; body = tri(BF["body"]); tights = tri(BF["helper-tights"]); skirt = tri(BF["helper-skirt"]); arm = np.array([d.startswith(("upperarm", "lowerarm", "wrist", "finger")) for d in dom]); up_arm = np.array([d.startswith("upperarm") for d in dom]); lowa = np.array([d.startswith("lowerarm") for d in dom]); hand = np.array([d.startswith(("wrist", "finger")) for d in dom]); headm = np.array([d in ("head", "neck01", "neck02") for d in dom]); foot = np.array([d.startswith(("foot", "toe")) for d in dom]); neckY = rig.h["neck01"][1]
    ANK = rig.h["foot.L"][1]; elbow = rig.h["lowerarm01.L"]; sh = rig.h["upperarm01.L"]; ax = (elbow - sh) / np.linalg.norm(elbow - sh); wr = rig.h["wrist.L"]; ax2 = (wr - elbow) / np.linalg.norm(wr - elbow); along = lambda P: np.where((np.abs(P) * 0 + 1)[:, 0] > 0, (np.stack([np.abs(P[:, 0]), P[:, 1], P[:, 2]], 1) - sh) @ ax / np.linalg.norm(elbow - sh), 0)
    AL = along(V); AL2 = (np.stack([np.abs(V[:, 0]), V[:, 1], V[:, 2]], 1) - elbow) @ ax2 / np.linalg.norm(wr - elbow); robe = c.get("robe"); slv = c.get("sleeve", .62); longs = slv > 1; NB = vnorm(V, np.array([[a[0] for a in t] for t in body + tights + skirt]))
    def surf(mat, tris, fn=None, uvf=None, col=(1, 1, 1), sub=0, smooth=0):
        if not tris: return
        key = {}; vi, uv, T = [], [], []
        for t in tris:
            r = []
            for v, vt in t:
                if (v, vt) not in key: key[(v, vt)] = len(vi); vi.append(v); uv.append(BT[vt])
                r.append(key[(v, vt)])
            T.append(r)
        vi = np.array(vi); P = V[vi].copy(); w = WM[vi].copy(); T = np.array(T); uv = np.array(uv)
        for _ in range(sub):
            E = {}; PV, UV, WW, NI = [P], [uv], [w], [vi]; n = len(P); ex, NT = [], []
            def mid(a, b):
                k = (min(a, b), max(a, b))
                if k not in E: E[k] = n + len(ex); ex.append(k)
                return E[k]
            for a, b, d in T: ab, bd, da = mid(a, b), mid(b, d), mid(d, a); NT += [(a, ab, da), (ab, b, bd), (da, bd, d), (ab, bd, da)]
            ex = np.array(ex); P = np.concatenate([P, (P[ex[:, 0]] + P[ex[:, 1]]) / 2]); uv = np.concatenate([uv, (uv[ex[:, 0]] + uv[ex[:, 1]]) / 2]); w = np.concatenate([w, (w[ex[:, 0]] + w[ex[:, 1]]) / 2]); vi = np.concatenate([vi, vi[ex[:, 0]]]); T = np.array(NT)
        if smooth:      # even out the cut line of collars, cuffs and hems
            _, wd = np.unique(np.round(P, 4), axis=0, return_inverse=True); wd = wd.reshape(-1); cnt = {}
            for t in wd[T]:
                for a, b in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])): k = (min(a, b), max(a, b)); cnt[k] = cnt.get(k, 0) + 1
            nb = {}
            for (a, b), k in cnt.items():
                if k == 1: nb.setdefault(a, []).append(b); nb.setdefault(b, []).append(a)
            X = np.zeros((wd.max() + 1, 3)); X[wd] = P
            for _ in range(smooth):
                Y = X.copy()
                for a, l in nb.items(): Y[a] = .5 * X[a] + .5 * X[l].mean(0)
                X = Y
            P = X[wd]
        N = vnorm(P, T); C = np.ones((len(P), 3)) * np.array(col)
        if fn is not None: P, C = fn(P, N, vi, C)
        if uvf is not None: uv = uvf(P, vi, uv)
        S.append([mat, P, T, uv, w, C])
    def sel(tris, m, mode="all"): f = all if mode == "all" else any; return [t for t in tris if f(m[a[0]] for a in t)]
    # ---- skin: head and neck, bare part of the arms, hands
    bare = headm | hand | (arm & ((AL > slv - .12) if not longs else (AL2 > slv - 1 - .1))) | ((ys > neckY - .75) & ~arm & (np.abs(V[:, 0]) < .95)); isface = headm & (ys > 5.8)
    def uvskin(P, vi, uv):
        k = np.clip((P[:, 1] - 5.95) / .25, 0, 1) * headm[vi]; face = k > 0; u = np.where(face, np.clip((P[:, 0] + 1.15) / 2.3, .01, .99), .42 + .05 * np.sin(P[:, 1])); v = np.where(face, np.clip((8.75 - P[:, 1]) / 3.0 * .75, .005, .70), .80 + .02 * np.sin(P[:, 2] * 2)); return np.stack([u, v], 1)
    # hairline
    hz = np.array([-1.3, -.9, -.3, .1, .45, .62, .9, 1.15, 1.45]); hy = np.array([6.62, 6.62, 6.75, 7.05, 7.12, 7.42, 7.78, 7.98, 8.02]) + c.get("hairline", 0); ear = (np.abs(V[:, 0]) > .74) & (V[:, 2] > -.12) & (V[:, 2] < .66) & (ys > 6.8) & (ys < 7.62); line = np.interp(V[:, 2], hz, hy); scalp = headm & (ys > line) & ~ear; hc = hx(c["hair"])
    def skinfn(P, N, vi, C): d = np.clip((P[:, 1] - np.interp(P[:, 2], hz, hy)) / .12, 0, 1) * (~ear[vi]) * headm[vi] * (0 if c.get("bald") else 1); return P, C * (1 - d[:, None]) + hc * 1.3 * d[:, None]
    surf("face_" + name, sel(body, bare), skinfn, uvskin)
    for g, e in (("helper-l-eye", 0), ("helper-r-eye", 1)):
        t = tri(BF[g]); vs = np.array(sorted({a[0] for f in t for a in f})); cen = (V[vs].min(0) + V[vs].max(0)) / 2; rad = (V[vs].max(0) - V[vs].min(0)).max() / 2
        surf("face_" + name, t, None, lambda P, vi, uv: np.stack([(70 + np.clip((P[:, 0] - cen[0]) / rad * 72, -48, 48)) / 1024, (int(1024 * .9) + 50 - np.clip((P[:, 1] - cen[1]) / rad * 72, -48, 48)) / 1024], 1)); 
        if e == 0: eL = cen
        else: eR = cen
    face_tex(name, c, V, eL, eR)
    # ---- clothes from the fitted helper shell
    hem = rig.h["upperleg01.L"][1] - .55; sc, pc, so = hx(c["shirt"]), hx(c["trousers"]), hx(c["shoes"]); loose = c.get("loose", 1.0); belly = c.get("belly", 0)
    def shirt(P, N, vi, C):
        a = arm[vi]; k = np.where(a, .055 + .13 * np.clip(AL[vi], 0, 1) ** 1.5, .075 + .11 * np.clip((sh[1] - P[:, 1]) / 3, 0, 1)) * loose; cr = 1 - np.abs(noise3(P * [.7, 1.5, .7] + P[:, [1, 1, 1]] * [.35, 0, .2], 2.6, 2)); k = k + .03 * noise3(P, 2.3, 1) * loose + .045 * (cr - .6) * np.where(a, .6, 1); Q = P + N * k[:, None]; f = np.clip((1.0 - np.abs(P[:, 1] - 1.6) / 2.4), 0, 1) * (N[:, 2] > 0) * belly * ~a; Q[:, 2] += f * .5
        C = C * (1 + .05 * noise3(P, 3, 5))[:, None]
        if c.get("trim"): C[(np.abs(AL[vi] - slv) < .07) & a] = hx(c["trim"])
        return Q, C
    cloth = lambda P, vi, uv: np.stack([P[:, 0] * .55 + P[:, 2] * .55, P[:, 1] * .55], 1)
    tors = ~foot & ~headm & (ys > hem) & (~arm | (AL < slv) if not longs else ~arm | (AL2 < slv - 1)) & ~hand
    surf(c.get("smat", "fabric"), sel(tights, tors), shirt, cloth, sc, c.get("sub", 1), 14)
    if c.get("vest"):      # a separate sleeveless layer, open at the neck, with one reflective strip
        def vest(P, N, vi, C): k = .24 + .10 * np.clip((sh[1] - P[:, 1]) / 3, 0, 1) + .03 * noise3(P, 2.3, 1); return P + N * k[:, None], C * (1 + .05 * noise3(P, 3, 5))[:, None]
        surf("fabric", sel(tights, tors & ~arm & (ys > hem + .9) & (ys < sh[1] + .35)), vest, cloth, hx(c["vest"]), 1, 12)
        surf("fabric", sel(tights, tors & ~arm & (np.abs(ys - (hem + 2.2)) < .34)), lambda P, N, vi, C: (P + N * .37, C), cloth, (.84, .86, .82), 1, 12)
    if not robe:
        top = hem + 1.3
        def pants(P, N, vi, C): d = np.clip((hem - P[:, 1]) / 5, 0, 1); k = (.07 + .16 * d) * c.get("wide", 1) + .03 * noise3(P * [1, .6, 1], 3.2, 3) + .05 * (.4 - np.abs(noise3(P * [.6, 1.8, .6], 2.8, 7))); return P + N * k[:, None], C * (1 + .06 * noise3(P, 2.6, 6))[:, None] * (1 - .25 * np.clip((ANK + 1.2 - P[:, 1]) / 2, 0, 1))[:, None]
        surf("fabric", sel(tights, ~arm & (ys < top) & (ys > ANK - .18) & ~foot | (foot & (ys > ANK - .05))), pants, cloth, pc, 0, 10)
    else:
        def gown(P, N, vi, C): k = .16 + .12 * np.clip((1.8 - P[:, 1]) / 8, 0, 1) + .05 * noise3(P * [1.6, .15, 1.6], 3.4, 4); N2 = N.copy(); N2[:, 1] *= .2; return P + N2 * k[:, None], C * (1 + .05 * noise3(P * [1, .3, 1], 3, 5))[:, None]
        surf(c.get("smat", "fabric"), skirt, gown, cloth, sc, 1)
    def shoe(P, N, vi, C):
        Q = P + N * .085; base = P[:, 1].min() - .10; sole = P[:, 1] < base + .34; Q[sole, 1] = np.minimum(Q[sole, 1], base + .30); lo = Q[:, 1] < base + .20; Q[lo, 1] = base; C2 = np.where((Q[:, 1] < base + .24)[:, None], hx(c.get("sole", 0xD8D4CA)), C); return Q, C2
    surf("shoe", sel(tights, foot & (ys < ANK + .25)), shoe, None, so)
    # ---- hair or head cover
    if c.get("hijab") is not None:
        fz = .82; cov = headm & ~((V[:, 2] > fz) & (ys < 7.95) & (ys > 6.0) & (np.abs(V[:, 0]) < .74)); nk = cov | ((ys > neckY - .9) & ~arm & ~headm)
        def scarf(P, N, vi, C): k = .16 + .12 * np.clip((7.2 - P[:, 1]) / 1.5, 0, 1) + .03 * noise3(P * [1, 2.2, 1], 3.4, 9); Q = P + N * k[:, None]; e = ear[vi]; Q[e, 0] = np.sign(Q[e, 0]) * .90; return Q, C * (1 + .06 * noise3(P, 4, 3))[:, None]
        surf(c.get("smat", "fabric"), sel(body, nk), scarf, cloth, hx(c["hijab"]), 0, 12)
    elif not c.get("bald"):
        hl = c.get("hairlen", .12); cu = c.get("curl", 0)
        def hairf(P, N, vi, C): e = np.clip((P[:, 1] - np.interp(P[:, 2], hz, hy)) / .30, 0, 1); topk = np.clip((P[:, 1] - 7.3) / .9, 0, 1); k = .015 + hl * (.35 + .65 * topk) * e ** .7; k = k * (1 + cu * (.30 * noise3(P, 19, 11) + .34 * noise3(P, 37, 12))); return P + N * k[:, None], C * (1 + .35 * noise3(P, 17, 13) * (.4 + cu))[:, None]
        surf("hair", sel(body, scalp), hairf, lambda P, vi, uv: np.stack([np.arctan2(P[:, 0], P[:, 2] - .3) * .8, P[:, 1] * .7], 1), hc, 1 if cu else 0, 10)
    if c.get("cap") is not None:
        cc = hx(c["cap"]); hw = np.zeros(len(BONES)); hw[BI["head"]] = 1; q = V[headm & (ys > 7.66)]; zc = (q[:, 2].min() + q[:, 2].max()) / 2; r0 = np.abs(q[:, 0]).max() + .13; rz_ = (q[:, 2].max() - q[:, 2].min()) / 2 + .13; tall = c.get("tall", 0)
        P, T = lathe((0, 7.66, zc), [(r0 - .05, .02), (r0, 0), (r0 * 1.01, .28 + tall), (r0 * (1.14 if c.get("peak") == 2 or tall else .97), .55 + tall), (r0 * .84, .86 + tall), (r0 * .4, .99 + tall), (.001, 1.02 + tall)], 26, 1, rz_ / r0); S.append(["cap", P, T, P[:, :2] * .5, np.tile(hw, (len(P), 1)), np.ones((len(P), 3)) * cc])
        if c.get("peak"): a = np.linspace(-1.0, 1.0, 13); P = np.array([[math.sin(t) * r0 * (.98 + (q - 1) * .55), 7.70 - (q - 1) * .30, zc + math.cos(t) * rz_ * (1 + (q - 1) * 1.7 * math.cos(t * .9))] for t in a for q in (.98, 1.16, 1.32)]); T = np.array([x for i in range(12) for j in range(2) for x in ((i * 3 + j, i * 3 + j + 1, (i + 1) * 3 + j + 1), (i * 3 + j, (i + 1) * 3 + j + 1, (i + 1) * 3 + j))]); S.append(["cap", P, T, P[:, :2], np.tile(hw, (len(P), 1)), np.ones((len(P), 3)) * cc * .7])
        for s_ in S:
            if s_[0] == "hair": hi = s_[1][:, 1] > 7.6; s_[1][hi] = np.array([0, 7.6, zc]) + (s_[1][hi] - np.array([0, 7.6, zc])) * .86      # keep the hair inside the cap
    # ---- reduce
    if ratio < 1:
        for s in S:
            if len(s[1]) < 90 or s[0] == "cap": continue
            k = min(1, ratio * (1.5 if s[0].startswith("face") else 1)); me = bpy.data.meshes.new("m"); me.from_pydata(s[1].tolist(), [], s[2].tolist()); o = bpy.data.objects.new("m", me); bpy.context.collection.objects.link(o); u = me.uv_layers.new(name="u"); u.data.foreach_set("uv", s[3][s[2].reshape(-1)].reshape(-1)); m = o.modifiers.new("d", "DECIMATE"); m.ratio = k; e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); d = e.to_mesh(); d.calc_loop_triangles()
            P = np.array([v.co for v in d.vertices]).reshape(-1, 3); T = np.array([t.vertices for t in d.loop_triangles]); L = np.array([t.loops for t in d.loop_triangles]); uv = np.zeros(len(d.loops) * 2); d.uv_layers[0].data.foreach_get("uv", uv); uv = uv.reshape(-1, 2); kd = KDTree(len(s[1])); [kd.insert(p, i) for i, p in enumerate(s[1])]; kd.balance(); near = np.array([kd.find(p)[1] for p in P]); e.to_mesh_clear(); bpy.data.objects.remove(o)
            key = {}; ix, uu, T2 = [], [], []
            for t, l in zip(T, L):
                r = []
                for v, q in zip(t, l):
                    kk = (v, round(uv[q][0], 3), round(uv[q][1], 3))
                    if kk not in key: key[kk] = len(ix); ix.append(v); uu.append(uv[q])
                    r.append(key[kk])
                T2.append(r)
            ix = np.array(ix); s[1], s[2], s[3], s[4], s[5] = P[ix], np.array(T2), np.array(uu), s[4][near[ix]], s[5][near[ix]]
    for s in S:
        if s[0] == "cap": s[0] = "fabric"
    order = []; [order.append(s[0]) for s in S if s[0] not in order]; P, T, UV, WW, C, parts = [], [], [], [], [], []; nv = ni = 0
    for m in order:
        f = ni
        for s in S:
            if s[0] == m: P.append(s[1]); T.append(s[2] + nv); UV.append(s[3]); WW.append(s[4]); C.append(s[5]); nv += len(s[1]); ni += len(s[2]) * 3
        parts.append((m, f, ni - f))
    P, T, UV, WW, C = map(np.concatenate, (P, T, UV, WW, C)); conv = lambda A: np.stack([A[:, 2], A[:, 1], -A[:, 0]], 1); sz = c.get("height", 1.76) / ((P[:, 1].max() - P[:, 1].min())); fr, cl = [], []; seatY = rig.h["upperleg01.L"][1] - 1.05
    for kind, n in clips:
        cl.append((kind, len(fr), n))
        for G, t, gm in frames(kind, rig, n, c.get("armout", 0)):
            Q = skin(P, WW, G, t); 
            if gm == "seat": Q[:, 1] -= seatY; Q[:, 2] -= rig.h["upperleg01.L"][2] - .9
            else: Q[:, 1] -= Q[:, 1].min(); Q[:, 2] -= .3
            Q = conv(Q) * sz; fr.append((Q, vnorm(Q, T)))
    a = ao_bake(fr[0][0], fr[0][1], [(fr[0][0], T)], .5, True, 20); lo, hi = np.min([f[0].min() for f in fr]), np.max([f[0].max() for f in fr]); sc_ = max(-lo, hi) / 32000
    with open(f"{OUT}/{name}.anm", "wb") as f:
        f.write(b"ANM1" + struct.pack("<IIIIIf", nv, ni, len(parts), len(fr), len(cl), sc_))
        for m, s, k in parts: f.write(m.encode().ljust(24, b"\0") + struct.pack("<II", s, k))
        for m, s, k in cl: f.write(m.encode().ljust(8, b"\0") + struct.pack("<II", s, k))
        r = np.zeros(nv, np.dtype([("uv", "<f4", 2), ("c", "u1", 4)])); r["uv"] = UV; r["c"][:, :3] = np.clip(C, 0, 1) * 255; r["c"][:, 3] = np.clip(a, .2, 1) * 255; f.write(r.tobytes()); f.write(T.reshape(-1).astype("<u2").tobytes()); f.write(b"\0\0" * (len(T) * 3 & 1))
        for Q, N in fr: r = np.zeros(nv, np.dtype([("p", "<i2", 3), ("n", "i1", 3), ("z", "i1")])); r["p"] = np.round(Q / sc_); r["n"] = np.round(N * 127); f.write(r.tobytes()[: nv * 10] if r.itemsize == 10 else r.tobytes())
    print(name, nv, "verts", ni // 3, "tris", len(fr), "frames", os.path.getsize(f"{OUT}/{name}.anm") // 1024, "KB", [p[0] for p in parts])
SKIN = 0xC08A66
PEOPLE = {
 "salam": (dict(skin=0xC48F6A, hair=0x17110E, hairlen=.15, curl=.45, beard=.16, shirt=0x226E69, trousers=0x7C6E5A, shoes=0xCFC8BA, height=1.80, morph={"head-oval": .5}), CLIPS_H, .42),
 "ahmad": (dict(skin=0xB9825C, hair=0x120E0C, hairlen=.09, beard=.95, shirt=0xA2572B, trousers=0x2B3A55, shoes=0x4A3324, sole=0x2A2420, height=1.77, belly=.35, armout=2, morph={"universal-male-young-averagemuscle-maxweight": .38, "head-square": .5, "chin-width-incr": .4}), CLIPS_H, .42),
 "man1": (dict(skin=SKIN, hair=0x1A1412, hairlen=.10, must=.9, beard=.12, shirt=0xD9DCDD, sleeve=1.92, trousers=0x3C4048, shoes=0x1E1A18, sole=0x141210, height=1.74, morph={"universal-male-young-averagemuscle-maxweight": .3}), CLIPS_P, .15),
 "man2": (dict(skin=0xB07C58, hair=0x8E8A84, hairlen=.07, beard=.8, robe=1, shirt=0xE4DFD2, sleeve=1.95, trousers=0xE4DFD2, shoes=0x5A3E2A, sole=0x2A2018, old=.8, height=1.70, morph={"universal-male-young-averagemuscle-maxweight": .35}), CLIPS_P, .15),
 "woman1": (dict(female=1, skin=0xCB9A78, hair=0x1A1210, robe=1, hijab=0x1B1B1F, shirt=0x202025, sleeve=1.95, trousers=0x202025, shoes=0x1C1A1A, sole=0x141212, brow=.7, height=1.64), CLIPS_P, .15),
 "woman2": (dict(female=1, skin=0xC99672, hair=0x1A1210, robe=1, hijab=0xC9B49A, shirt=0x5C6E8C, sleeve=1.95, trousers=0x5C6E8C, shoes=0x6A5240, brow=.7, height=1.66), CLIPS_P, .15),
 "worker": (dict(skin=0xA8734F, hair=0x15100E, hairlen=.10, beard=.35, shirt=0x4C5A6B, vest=0xD8A21C, sleeve=1.9, trousers=0x4A4438, shoes=0x3A2C20, cap=0xD8A21C, peak=1, height=1.75), CLIPS_P, .15),
 "police": (dict(skin=0xB98560, hair=0x15100E, hairlen=.07, must=.8, shirt=0x8FA9C4, sleeve=.66, trousers=0x1E2A40, shoes=0x121214, sole=0x0C0C0E, cap=0x1E2A40, peak=2, height=1.79), CLIPS_P, .15),
 "cook": (dict(skin=0xBC8864, hair=0x2A2422, hairlen=.07, must=1, shirt=0xEDEBE4, sleeve=.7, trousers=0x3A3A40, shoes=0x2A2420, cap=0xF0EEE8, tall=.45, belly=.7, height=1.72, morph={"universal-male-young-averagemuscle-maxweight": .7}), CLIPS_P, .15),
}
if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n in sys.argv[1:] or PEOPLE:
        c, cl, r = PEOPLE[n]; make(n, c, cl, r)
        if n in ("salam", "ahmad"): make(n + "_lo", c, cl, .15)
