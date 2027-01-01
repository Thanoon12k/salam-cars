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
    def fk(s, loc, root=np.zeros(3), ik=(), world=()):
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
        for b, R in world: loc[b] = np.linalg.inv(G[PAR[b]]) @ R; go(b); [go(q) for q in BONES if PAR[q] == b]
        s.T = T; return np.stack([G[b] for b in BONES]), np.stack([T[b] - G[b] @ s.h[b] for b in BONES])
def skin(V, w, G, t): return np.einsum("vb,bij,vj->vi", w, G, V, optimize=True) + w @ t
def cyc(keys, p):
    p %= 1; k = sorted(keys); X = [a for a, _ in k]; Y = [b for _, b in k]; n = len(k) - 1; i = max(0, min(n - 1, int(np.searchsorted(X, p, "right")) - 1)); sl = lambda j: (Y[(j % n) + 1] - Y[(j - 1) % n]) / ((X[(j % n) + 1] - X[j % n]) + (X[((j - 1) % n) + 1] - X[(j - 1) % n])); h = X[i + 1] - X[i]; t = (p - X[i]) / h; m0, m1 = sl(i) * h, sl(i + 1) * h
    return (2 * t ** 3 - 3 * t * t + 1) * Y[i] + (t ** 3 - 2 * t * t + t) * m0 + (3 * t * t - 2 * t ** 3) * Y[i + 1] + (t ** 3 - t * t) * m1
WALK = dict(hip=[(0, 25), (.1, 22), (.25, 7), (.4, -8), (.5, -13), (.6, -6), (.72, 13), (.86, 27), (1, 25)], knee=[(0, 5), (.12, 17), (.27, 8), (.4, 7), (.5, 20), (.6, 42), (.72, 60), (.86, 27), (.95, 5), (1, 5)], ank=[(0, 2), (.1, -7), (.25, 3), (.42, 10), (.56, -15), (.7, -2), (.88, 3), (1, 2)])
RUN = dict(hip=[(0, 34), (.15, 18), (.32, -10), (.44, -20), (.6, 6), (.78, 46), (.9, 46), (1, 34)], knee=[(0, 22), (.14, 40), (.32, 17), (.44, 26), (.58, 82), (.7, 105), (.86, 62), (1, 22)], ank=[(0, 6), (.15, 16), (.34, -10), (.44, -24), (.6, -10), (.8, 4), (1, 6)])
def rot(ax, a): ax = ax / np.linalg.norm(ax); K = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
HR = {}
def fingers(loc, c):
    for s, z in ((".L", -1), (".R", 1)):      # curl about the line of the knuckles
        for f in range(2, 6):
            for j in range(1, 4): loc[f"finger{f}-{j}{s}"] = rot(HR["finger2-1" + s] - HR["finger5-1" + s], -z * c * FS * (.8 if j == 1 else 1) * D)
        loc["finger1-2" + s] = rot(HR["finger2-1" + s] - HR["finger5-1" + s], -z * c * FS * .4 * D)
def arms_down(loc, sw=(0, 0), el=(12, 12), out=6):
    for s, z, a, e in ((".L", -1, sw[0], el[0]), (".R", 1, sw[1], el[1])): loc["upperarm01" + s] = rx(-a * D) @ rz(z * (42 - out) * D); loc["lowerarm01" + s] = rx(-e * D) @ rz(z * (-12 if e < 0 else 6) * D); loc["clavicle" + s] = rz(z * 3 * D)
def step(rig, q, S, lift, st, pitch, kick=0):
    """ankle target, foot pitch and toe pitch at phase q (0 heel strike). S stride per cycle, st stance share, in model units and degrees"""
    q %= 1; a = rig.h["foot.L"]; b = rig.h["toe.L"]; g = rig.sole; heel = np.array([0, g, a[2] - .55]); ball = np.array([0, g, b[2]]); A = np.array([0, a[1], a[2]]); x0 = st / 2 * S + .15 * S * 0
    def pose(q):      # planted: the pivot moves back at walking speed
        th = cyc(pitch, q); piv = heel if th < 0 else ball; P = piv + rx(th * D) @ (A - piv); P[2] += S * (st / 2 - q); return P, th
    if q <= st: P, th = pose(q); return P, th, (-th if th > 0 else 0)
    P0, t0 = pose(st); P1, t1 = pose(0); u = (q - st) / (1 - st); h = 1e-3; v0 = (pose(st)[0] - pose(st - h)[0]) / h * (1 - st); v1 = (pose(h)[0] - pose(0)[0]) / h * (1 - st); H0, H1, H2, H3 = 2 * u ** 3 - 3 * u * u + 1, u ** 3 - 2 * u * u + u, 3 * u * u - 2 * u ** 3, u ** 3 - u * u
    P = H0 * P0 + H1 * v0 + H2 * P1 + H3 * v1; th = cyc(pitch, q); tt = -max(th, 0) * max(0, 1 - 3 * u); tip = np.array([0, g, b[2] + .85]); f = lambda w, k: (rx(k * D) @ (w - b) if k != th else rx(th * D) @ (w - b)); low = min((P + rx(th * D) @ (heel - A))[1], (P + rx(th * D) @ (ball - A))[1], (P + rx(th * D) @ (b - A) + rx((th + tt) * D) @ (tip - b))[1]) - g
    P[1] += max(0, lift * math.sin(math.pi * u) - low) + kick * math.sin(math.pi * u ** .8) ** 2; return P, th, tt
def frames(kind, rig, n, wide=0.0):
    """yields (rotations, translations, ground_mode)"""
    H = rig.h; HR.update(H); hipw = 0
    for i in range(n):
        p = i / n; loc = {}; root = np.zeros(3); ik = []; world = []; gm = "feet"
        if kind in ("walk", "run"):
            K = WALK if kind == "walk" else RUN; r = kind == "run"
            for s, o, z in ((".L", 0, 1), (".R", .5, -1)): loc["upperleg01" + s] = rx(-cyc(K["hip"], p + o) * D) @ rz(-z * 5.5 * D); loc["lowerleg01" + s] = rx(cyc(K["knee"], p + o) * D); loc["foot" + s] = rz(z * 4 * D) @ rx(-cyc(K["ank"], p + o) * D)
            if 1:
                leg = H["upperleg01.L"][1] - H["foot.L"][1]; S = (2.70 if r else STRIDE) * leg; root = np.array([0, -.085 * leg - .035 * leg * math.cos(4 * math.pi * (p - .17)), 0]) if r else np.array([0, -DROP * leg - .018 * leg * math.cos(4 * math.pi * p), 0])
                for s, o, z in ((".L", 0, 1), (".R", .5, -1)):
                    P, th, tt = step(rig, p + o, S, .022 * leg, .36 if r else STANCE, RPITCH if r else PITCH, .30 * leg if r else 0); P[0] = z * (abs(H["foot.L"][0]) * .62); ik.append(("upperleg01" + s, "lowerleg01" + s, "foot" + s, P, np.array([z * .10, 0, 1.0]))); world += [("foot" + s, rx(th * D) @ ry(z * 5 * D)), ("toe" + s, rx((th + tt) * D) @ ry(z * 5 * D))]
            c = math.cos(2 * math.pi * p); a = 40 if r else 20; arms_down(loc, (-c * a + (0 if r else -6.0), c * a + (0 if r else -6.0)), (74, 74) if r else (-24.0 - 10 * c, -24.0 + 10 * c), 9 + wide if r else 13.0 + wide); tw = (9 if r else 5) * c * D
            loc["root"] = ry(-tw * .7) @ rx((7 if r else 2) * D); loc["spine03"] = ry(tw * .9) @ rx((5 if r else 1) * D); loc["spine01"] = ry(tw * .6); loc["neck01"] = ry(-tw * .7) @ rx((-8 if r else -2) * D); fingers(loc, 38 if r else 16); gm = "run" if r else "feet"
        elif kind == "idle":
            b = math.sin(2 * math.pi * p); arms_down(loc, (-2 + b, -1 - b), (-30.0, -28.0), 13.0 + wide); loc["spine02"] = rx(-b * .9 * D); loc["neck01"] = rx(b * .6 * D) @ ry(4 * math.sin(2 * math.pi * p) * D); fingers(loc, 16)
            for s, z in ((".L", 1), (".R", -1)): loc["upperleg01" + s] = rz(-z * 3.5 * D) @ rx(-2 * D); loc["lowerleg01" + s] = rx(3 * D); loc["foot" + s] = rz(z * 3.5 * D) @ rx(-1 * D)
        elif kind in ("talk", "cheer"):
            q = 2 * math.pi * p; ch = kind == "cheer"; arms_down(loc, (-2, -1), (-30.0, -28.0), 13.0 + wide); fingers(loc, 14)
            for s, z in ((".L", 1), (".R", -1)): loc["upperleg01" + s] = rz(-z * 3.5 * D) @ rx((-2 - (9 * abs(math.sin(q)) if ch else 0)) * D); loc["lowerleg01" + s] = rx((3 + (18 * abs(math.sin(q)) if ch else 0)) * D); loc["foot" + s] = rz(z * 3.5 * D) @ rx((-1 - (9 * abs(math.sin(q)) if ch else 0)) * D)
            if ch:
                for s, z in ((".L", 1), (".R", -1)): loc["upperarm01" + s] = rx(-12 * D) @ rz(z * (82 + 9 * math.sin(q + (z > 0))) * D); loc["lowerarm01" + s] = rz(z * (36 + 16 * math.sin(q * 2 + z)) * D)
                loc["neck01"] = rx(-8 * D); fingers(loc, 70)
            else: ik = [("upperarm01.R", "lowerarm01.R", "wrist.R", np.array([-1.7 + .5 * math.sin(q), 3.7 + .5 * math.sin(q * 2), 3.3 + .3 * math.cos(q)]), np.array([-.8, -1, -.6]))]; loc["neck01"] = ry(5 * math.sin(q) * D) @ rx(2 * math.sin(2 * q) * D); loc["spine02"] = ry(3 * math.sin(q) * D)
        elif kind in ("drive", "ride", "sit", "high"):
            st = 0 if n == 1 else (i / (n - 1) * 2 - 1); gm = "seat"; bike = kind == "ride"; lean = 14 if bike else -12; loc["root"] = rx(lean * .5 * D); loc["spine04"] = rx(lean * .25 * D); loc["spine02"] = rx(lean * .3 * D); loc["neck01"] = rx(-lean * .7 * D); R0 = H["upperleg01.L"]
            for s, z in ((".L", 1), (".R", -1)):
                hx = H["upperleg01" + s]; ft = np.array([z * (1.6 if bike else 1.35), hx[1] - (4.9 if bike else 2.75 if kind == "high" else LOW), (1.0 if bike else 6.6 if kind == "high" else 7.25) + hx[2]]); ik.append(("upperleg01" + s, "lowerleg01" + s, "foot" + s, ft, np.array([z * (.55 if bike else .18), .8, 1.0]))); loc["foot" + s] = rx((-6 if bike else -30) * D)
            if kind == "sit":
                for s, z in ((".L", 1), (".R", -1)): ik.append(("upperarm01" + s, "lowerarm01" + s, "wrist" + s, np.array([z * 1.55, H["upperleg01.L"][1] + SIT, 2.6]), np.array([z * 1.0, -.6, -.5])))
                fingers(loc, 22)
            else:
                a = st * (24 if bike else 58) * D; SY = rig.h["upperleg01.L"][1] - 1.05; SZ = rig.h["upperleg01.L"][2] - .9; BY, BZ, WY_, WZ_ = SY + GB[1], SZ + GB[0], SY + GW[1], SZ + GW[0]
                def grab(s, f, nrm, g):      # palm closed on point g, fingers along f, palm facing nrm
                    w = H["wrist" + s]; fr = H["finger3-1" + s] - w; fr = fr / np.linalg.norm(fr); wd = H["finger2-1" + s] - H["finger5-1" + s]; nr = np.cross(fr, wd) * (1 if s == ".L" else -1); nr /= np.linalg.norm(nr); f = f / np.linalg.norm(f); nrm = nrm - f * (nrm @ f); nrm /= np.linalg.norm(nrm); nr = nr - fr * (nr @ fr); nr /= np.linalg.norm(nr)
                    R = np.stack([f, nrm, np.cross(f, nrm)], 1) @ np.stack([fr, nr, np.cross(fr, nr)], 1).T; world.append(("wrist" + s, R)); return g - f * 1.05 - nrm * .30
                for s, z in ((".L", 1), (".R", -1)):
                    if bike: g = np.array([z * 3.55 * math.cos(a), BY, BZ + z * 3.55 * math.sin(a)]); pole = np.array([z * 1.0, .1, -.6]); t = grab(s, ry(-a) @ np.array([0, -.25, .97]), np.array([0, -1, -.25]), g)
                    else: an = (0 if z > 0 else math.pi) + z * .20 - a * .5; ax = np.array([math.cos(an), math.sin(an) * .90, math.sin(an) * .435]); g = np.array([0, WY_, WZ_]) + ax * 1.72; pole = np.array([z * 1.0, -1.0, -.2]); t = grab(s, np.array([0, -.10, 1.0]) - ax * .25, -ax, g)
                    ik.append(("upperarm01" + s, "lowerarm01" + s, "wrist" + s, t, pole))
                fingers(loc, 62)
        elif kind == "lie": loc["root"] = rx(-88 * D); arms_down(loc, (0, 20), (20, 60), -30); fingers(loc, 25); loc["upperleg01.L"] = rx(-25 * D) @ rz(9 * D); loc["lowerleg01.L"] = rx(50 * D); gm = "feet"
        yield rig.fk(loc, root, ik, world) + (gm,)
STRIDE, DROP, STANCE = 1.62, .052, .60; PITCH = [(0, -20), (.10, 0), (.32, 0), (.48, 22), (.60, 52), (.70, 58), (.86, 0), (.95, -20), (1, -20)]
SIT = 3.25; LOW = .75; EYE = .12; CY = 6.02; FS = -1; GB = (5.1, 4.05); GW = (5.7, 5.1)
RPITCH = [(0, -8), (.06, 0), (.18, 0), (.28, 26), (.36, 52), (.55, 88), (.78, 45), (.93, -4), (1, -8)]
CLIPS_H = [("idle", 10), ("walk", 20), ("run", 16), ("drive", 5), ("high", 5), ("ride", 5), ("sit", 1), ("cheer", 12), ("talk", 12), ("lie", 1)]
CLIPS_P = [("idle", 6), ("walk", 16), ("run", 14), ("drive", 1), ("sit", 1), ("talk", 10), ("lie", 1)]
CLIPS_D = CLIPS_P + [("high", 1), ("ride", 1)]      # the men who also drive lorries, three-wheelers and motorbikes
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
    X = (np.arange(S) + .5) / S * 2.3 - 1.15; Y = 8.75 - (np.arange(S) + .5) / S / .75 * 3.0; X, Y = np.meshgrid(X, Y); ey = (eyeL[1] + eyeR[1]) / 2; ex = abs(eyeL[0]); mouth = c["mouth"]; up = Y > 5.7
    def blob(x, y, sx, sy, col, a, both=True): g = np.exp(-(((np.abs(X) if both else X) - x) / sx) ** 2 - ((Y - y) / sy) ** 2) * a * up; im[:] = im * (1 - g[..., None]) + im * np.array(col) * g[..., None]
    blob(.52, ey - .33, .22, .18, (1.10, .84, .80), .55); blob(0, ey - .36, .16, .13, (1.08, .86, .82), .5, False); blob(ex, ey + .02, .24, .12, (.80, .72, .70), .55); blob(ex, ey - .12, .2, .06, (.86, .78, .76), .5)
    lip = np.exp(-(np.abs(X) / .27) ** 4 - ((Y - mouth) / .085) ** 4) * up; im[:] = im * (1 - lip[..., None] * .62) + np.array([.64, .36, .33]) * (sk.mean() + .28) * lip[..., None] * .62; ln = np.exp(-(np.abs(X) / .27) ** 6 - ((Y - mouth) / .011) ** 2) * .6 * up; im *= 1 - ln[..., None]
    hc = hx(c["hair"]) * .8; st = gaussian_filter(r.random((S, S)), (1.5, .55)); st = np.clip((st - st.mean()) / st.std() * .5 + .5, 0, 1)
    t = np.clip((np.abs(X) - .10) / .44, 0, 1); by = ey + .245 + .085 * np.sin(np.clip(t * 1.15, 0, 1) * np.pi * .75) - .06 * t; bh = .052 * (1 - t) ** .5 * c.get("browh", 1) + .012; brow = np.exp(-((Y - by) / bh) ** 4) * ((np.abs(X) > .10) & (np.abs(X) < .54)) * up * c.get("brow", 1); a = np.clip(brow * (.62 + .6 * st), 0, .94)[..., None]; im = im * (1 - a) + hc * a
    lid = np.exp(-(((np.abs(X) - ex) / .155) ** 4) - ((Y - (ey + .062 - ((np.abs(X) - ex) / .3) ** 2 * .3)) / .02) ** 2) * up * .85; im = im * (1 - lid[..., None]) + np.array([.07, .05, .05]) * lid[..., None]
    b = c.get("beard", 0); jaw = np.clip((mouth + .22 - Y + np.clip(np.abs(X) - .38, 0, 1) * 1.55) / .16, 0, 1) * np.clip((Y - (mouth - .62 + .70 * np.clip(np.abs(X) - .30, 0, 1))) / .16, 0, 1); must = np.exp(-(np.abs(X) / .30) ** 6 - ((Y - (mouth + .155)) / .06) ** 4); keep = 1 - np.exp(-(np.abs(X) / .30) ** 6 - ((Y - mouth) / .085) ** 6); cheek = np.clip((ey - .30 - Y + np.clip(np.abs(X) - .55, 0, 1) * 1.6) / .14, 0, 1)
    d = np.clip(np.clip((.72 - np.abs(X)) / .10, 0, 1) * jaw * cheek * keep * b + must * max(b if b > .4 else b * .5, c.get("must", 0)), 0, 1) * up; s2 = gaussian_filter(r.random((S, S)), (1.1, .5)); s2 = np.clip((s2 - s2.mean()) / s2.std() * .28 + .5, 0, 1); a = np.clip(d * (.74 + .34 * s2 if b > .4 else .5 + .55 * s2), 0, .93)[..., None]; im = im * (1 - a) + hc * (1.05 + .5 * s2[..., None]) * a
    # eyes: sclera with iris in the strip below
    px = int(S * .9); q = np.hypot(np.arange(100) - 50, (np.arange(100) - 50)[:, None]) / 50; e = np.ones((100, 100, 3)) * np.array([.76, .73, .70]); e *= (1 - .25 * np.clip(q - .5, 0, 1))[..., None]; ir = np.clip((.47 - q) / .04, 0, 1)[..., None]; an = np.arctan2(np.arange(100) - 50, (np.arange(100) - 50)[:, None] + .01); e = e * (1 - ir) + (hx(c.get("eye", 0x4A2C18)) * (.75 + .3 * np.sin(an * 23)[..., None] * .5 + .5 * q[..., None])) * ir; pu = np.clip((.2 - q) / .04, 0, 1)[..., None]; e *= 1 - pu; rim = np.exp(-((q - .46) / .05) ** 2)[..., None] * .55; e *= 1 - rim; hl = np.clip((.09 - np.hypot(np.arange(100) - 60, (np.arange(100) - 38)[:, None]) / 50) / .04, 0, 1)[..., None]; e = e * (1 - hl) + hl; im[px - 0:px + 100, 20:120] = e
    write_tex("face_" + name, np.clip(im, 0, 1), "DXT1")
def make(name, c, clips, ratio=1.0):
    base = name.replace("_lo", "").replace("_far", "")      # the lighter copies share the face picture
    V = BV.copy(); fem = c.get("female", 0); target(V, "caucasian-female-young" if fem else "caucasian-male-young", 1 - c.get("old", 0)); 
    if c.get("old"): target(V, "caucasian-male-old", c["old"])
    for t, k in c.get("morph", {}).items(): target(V, t, k)
    ec = np.mean([(V[q].min(0) + V[q].max(0)) / 2 for q in (np.array(sorted({a[0] for f in BF[g] for a in f})) for g in ('helper-l-eye', 'helper-r-eye'))], 0); V += np.array([0, 7.285, 1.245]) - np.array([0, ec[1], ec[2]])      # head at a known place for every body
    c = dict(c, mouth=(jhead(V, "oris05")[1] + jhead(V, "oris01")[1]) / 2); rig = Rig(V); S = []; ftv = np.array([d.startswith(("foot", "toe")) for d in np.array(BONES)[WM.argmax(1)]]); ftv[np.setdiff1d(np.arange(len(V)), np.unique([a[0] for f in BF['body'] for a in f]))] = False; rig.sole = V[ftv, 1].min() - .10      # surfaces: (material, verts, tris, uv, weights, colour)
    dom = np.array(BONES)[WM.argmax(1)]; ys = V[:, 1]; body = tri(BF["body"]); tights = tri(BF["helper-tights"]); skirt = tri(BF["helper-skirt"]); arm = np.array([d.startswith(("upperarm", "lowerarm", "wrist", "finger")) for d in dom]); up_arm = np.array([d.startswith("upperarm") for d in dom]); lowa = np.array([d.startswith("lowerarm") for d in dom]); hand = np.array([d.startswith(("wrist", "finger")) for d in dom]); headm = np.array([d in ("head", "neck01", "neck02") for d in dom]); foot = np.array([d.startswith(("foot", "toe")) for d in dom]); neckY = rig.h["neck01"][1]
    ANK = rig.h["foot.L"][1]; elbow = rig.h["lowerarm01.L"]; sh = rig.h["upperarm01.L"]; ax = (elbow - sh) / np.linalg.norm(elbow - sh); wr = rig.h["wrist.L"]; ax2 = (wr - elbow) / np.linalg.norm(wr - elbow); along = lambda P: np.where((np.abs(P) * 0 + 1)[:, 0] > 0, (np.stack([np.abs(P[:, 0]), P[:, 1], P[:, 2]], 1) - sh) @ ax / np.linalg.norm(elbow - sh), 0)
    AL = along(V); AL2 = (np.stack([np.abs(V[:, 0]), V[:, 1], V[:, 2]], 1) - elbow) @ ax2 / np.linalg.norm(wr - elbow); robe = c.get("robe"); slv = c.get("sleeve", .74); longs = slv > 1; NB = vnorm(V, np.array([[a[0] for a in t] for t in body + tights + skirt]))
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
    if robe:
        zc = (rig.h["spine03"][2] + rig.h["root"][2]) / 2 + .15; core = ~arm & ~headm & ~foot; vs = np.unique([a[0] for t in tights for a in t if core[a[0]]]); ys_ = np.linspace(sh[1] - .3, ANK, 60); na = 48; R = np.zeros((na, 60)); q = V[vs]; an = np.arctan2(q[:, 0], q[:, 2] - zc); rr = np.hypot(q[:, 0], q[:, 2] - zc)
        for j, y in enumerate(ys_):
            k = np.abs(q[:, 1] - y) < .28
            for i in range(na): da = np.abs((an[k] - 2 * math.pi * i / na + math.pi) % (2 * math.pi) - math.pi); w_ = da < .16; R[i, j] = (rr[k][w_] * np.cos(da[w_])).max() if w_.any() else 0
        hipj = int(np.argmin(np.abs(ys_ - rig.h["upperleg01.L"][1])))
        for i in range(na):
            for j in range(1, hipj + 1): R[i, j] = max(R[i, j], R[i, j - 1])          # hangs from the widest point above
            pts = [(0, R[i, 0])]
            for j in range(1, hipj + 1):
                while len(pts) > 1 and (pts[-1][1] - pts[-2][1]) * (j - pts[-1][0]) < (R[i, j] - pts[-1][1]) * (pts[-1][0] - pts[-2][0]): pts.pop()
                pts.append((j, R[i, j]))
            R[i, :hipj + 1] = np.interp(np.arange(hipj + 1), *zip(*pts)); R[i, hipj:] = R[i, hipj] * np.linspace(1, 1.12, 60 - hipj)
        R = gaussian_filter(R, (1.6, 2.0), mode=("wrap", "nearest")); fold = 1 + .018 * np.sin(np.arange(na) / na * 2 * math.pi * 9)[:, None] * np.linspace(0, 1, 60)[None]; R = R * fold + .16
        def drape(P, on):
            a = (np.arctan2(P[:, 0], P[:, 2] - zc) / (2 * math.pi) * na) % na; b = np.clip((ys_[0] - P[:, 1]) / (ys_[0] - ys_[-1]) * 59, 0, 58.999); i0, j0 = a.astype(int) % na, b.astype(int); fa, fb = a - a.astype(int), b - j0; i1 = (i0 + 1) % na; want = (R[i0, j0] * (1 - fa) + R[i1, j0] * fa) * (1 - fb) + (R[i0, j0 + 1] * (1 - fa) + R[i1, j0 + 1] * fa) * fb; r_ = np.hypot(P[:, 0], P[:, 2] - zc) + 1e-6; t = np.clip((sh[1] - .2 - P[:, 1]) / 1.2, 0, 1) * on; k = 1 + t * (np.maximum(want / r_, 1) - 1); Q = P.copy(); Q[:, 0] *= k; Q[:, 2] = zc + (Q[:, 2] - zc) * k; return Q
    bare = headm | hand | (arm & ((AL > slv - .22) if not longs else (AL2 > slv - 1 - .32))) | ((ys > neckY - .75) & ~arm & (np.abs(V[:, 0]) < .95)); isface = headm & (ys > 5.8)
    def uvskin(P, vi, uv):
        k = np.clip((P[:, 1] - 5.95) / .25, 0, 1) * headm[vi]; face = k > 0; u = np.where(face, np.clip((P[:, 0] + 1.15) / 2.3, .01, .99), .42 + .05 * np.sin(P[:, 1])); v = np.where(face, np.clip((8.75 - P[:, 1]) / 3.0 * .75, .005, .70), .80 + .02 * np.sin(P[:, 2] * 2)); return np.stack([u, v], 1)
    # hairline
    hz = np.array([-1.3, -.9, -.3, .1, .45, .62, .9, 1.15, 1.45]); hy = np.array([6.62, 6.62, 6.75, 7.05, 7.12, 7.42, 7.78, 7.98, 8.02]) + c.get("hairline", 0); ear = (np.abs(V[:, 0]) > .74) & (V[:, 2] > -.12) & (V[:, 2] < .66) & (ys > 6.8) & (ys < 7.62); line = np.interp(V[:, 2], hz, hy); scalp = headm & (ys > line) & ~ear; hc = hx(c["hair"])
    def skinfn(P, N, vi, C): d = np.clip((P[:, 1] - np.interp(P[:, 2], hz, hy)) / .12, 0, 1) * (~ear[vi]) * headm[vi] * (0 if c.get("bald") else 1); return P, C * (1 - d[:, None]) + hc * 1.3 * d[:, None]
    bt = sel(body, bare); isb = lambda t: np.mean([V[a[0]][2] for a in t]) < -.12 and headm[t[0][0]]
    surf("face_" + base, [t for t in bt if not isb(t)], skinfn, uvskin); surf("face_" + base, [t for t in bt if isb(t)], skinfn, lambda P, vi, uv: np.stack([.42 + .05 * np.sin(P[:, 1]), .80 + .02 * np.sin(P[:, 2] * 2)], 1))
    for g, e in (("helper-l-eye", 0), ("helper-r-eye", 1)):
        t = tri(BF[g]); vs = np.array(sorted({a[0] for f in t for a in f})); cen = (V[vs].min(0) + V[vs].max(0)) / 2; rad = (V[vs].max(0) - V[vs].min(0)).max() / 2
        surf("face_" + base, t, None, lambda P, vi, uv: np.stack([(70 + np.clip((P[:, 0] - cen[0]) / rad * 54, -48, 48)) / 1024, (int(1024 * .9) + 50 - np.clip((P[:, 1] - cen[1] + EYE * rad) / rad * 54, -48, 48)) / 1024], 1)); 
        if e == 0: eL = cen
        else: eR = cen
    if base == name: face_tex(name, c, V, eL, eR)
    # ---- clothes from the fitted helper shell
    hem = rig.h["upperleg01.L"][1] - .55; sc, pc, so = hx(c["shirt"]), hx(c["trousers"]), hx(c["shoes"]); loose = c.get("loose", 1.0); belly = c.get("belly", 0)
    def shirt(P, N, vi, C):
        a = arm[vi]; k = np.where(a, .040 + .06 * np.clip(AL[vi], 0, 1), .075 + .11 * np.clip((sh[1] - P[:, 1]) / 3, 0, 1)) * loose + (0 if robe else .10) * np.clip((hem + 1.5 - P[:, 1]) / 1.5, 0, 1) * ~a; cr = 1 - np.abs(noise3(P * [.7, 1.5, .7] + P[:, [1, 1, 1]] * [.35, 0, .2], 2.6, 2)); k = k + .03 * noise3(P, 2.3, 1) * loose + .045 * (cr - .6) * np.where(a, .6, 1); Q = P + N * k[:, None]; f = np.clip((1.0 - np.abs(P[:, 1] - 1.6) / 2.4), 0, 1) * (N[:, 2] > 0) * belly * ~a; Q[:, 2] += f * .5
        C = C * (1 + .05 * noise3(P, 3, 5))[:, None]
        if robe: Q = drape(Q, (~a).astype(float))
        else: e = P[:, 1] < hem + .02; Q[e, 1] = hem
        if c.get("trim"): C[(np.abs(AL[vi] - slv) < .07) & a] = hx(c["trim"])
        return Q, C
    cloth = lambda P, vi, uv: np.stack([P[:, 0] * .55 + P[:, 2] * .55, P[:, 1] * .55], 1)
    cp = lambda z: CY - .75 * np.clip((z + .1) / 1.0, 0, 1) ** 1.6; tors = ~foot & (~headm | (ys < cp(V[:, 2]) + .1)) & (ys > hem) & (~arm | (AL < slv) if not longs else ~arm | (AL2 < slv - 1)) & ~hand
    ab = ys > cp(V[:, 2]); V0 = V.copy()
    def hemline(m, y, top=99):      # triangles of m that reach above y; what hangs below is moved up to y
        t = [t for t in sel(tights, m & (ys < top)) if any(ys[a[0]] > y for a in t)]; nw = {}
        for f in t:
            for a in f:
                for b in f:
                    if V0[a[0], 1] < y <= V0[b[0], 1]: nw.setdefault(a[0], []).append(V0[a[0]] + (V0[b[0]] - V0[a[0]]) * (y - V0[a[0], 1]) / (V0[b[0], 1] - V0[a[0], 1]))
        for a, l in nw.items(): V[a] = np.mean(l, 0)
        return t
    def legmix(s, width, keep=1):      # cloth between the legs follows both of them, so the hem does not tear when they part
        L_ = [i for i, b in enumerate(BONES) if b.endswith(".L") and b.startswith(("upperleg", "lowerleg", "foot", "toe"))]; R_ = [BI[BONES[i][:-2] + ".R"] for i in L_]; w = s[4]; tot = w[:, L_] + w[:, R_]; k = np.clip(.5 + s[1][:, :1] / width, 0, 1); w[:, L_] = tot * k * keep; w[:, R_] = tot * (1 - k) * keep; w[:, BI["root"]] += tot.sum(1) * (1 - keep)
    torsh = tors if robe else tors | (~arm & ~foot & ~headm & (ys <= hem))
    neckt = [t for t in hemline(torsh, hem) if not all(ab[a[0]] for a in t)]; mv = np.unique([a[0] for t in neckt for a in t if ab[a[0]]]); V[mv, 1] = cp(V[mv, 2])
    surf(c.get("smat", "fabric"), neckt, shirt, cloth, sc, c.get("sub", 1), 14); ishirt = len(S) - 1; V[:] = V0; legmix(S[-1], 1.7, 1 if robe else .42)
    if c.get("hijab") is None:      # band: ring of 32 around the neck
        P, T, _u, w_ = S[-1][1], S[-1][2], S[-1][3], S[-1][4]; an = np.arctan2(P[:, 0], P[:, 2] - .2); top = P[:, 1] > cp(P[:, 2]) - .16; nr = 32; B, Wb = [], []
        for i in range(nr):
            t = 2 * math.pi * i / nr; d = np.abs((an - t + math.pi) % (2 * math.pi) - math.pi); k = np.where(top & (np.hypot(P[:, 0], P[:, 2] - .2) < 1.5))[0]; q = k[np.argsort(d[k])[:3]]; B.append(P[q].mean(0)); Wb.append(w_[q].mean(0))
        B = np.array(B); Wb = np.array(Wb); B = (np.roll(B, 1, 0) + 2 * B + np.roll(B, -1, 0)) / 4; cen = B.mean(0); out = B - cen; out[:, 1] = 0; out /= np.linalg.norm(out, axis=1)[:, None]
        if c.get("collar"):
            fa = np.abs((np.arange(nr) / nr * 2 * math.pi + math.pi) % (2 * math.pi) - math.pi); tip = np.exp(-(fa / .55) ** 2)[:, None]; up_ = np.array([0, 1.0, 0]); rows = [B + out * (.10 + .05 * tip) + up_ * (.02 - .26 * tip), B - out * .05 + up_ * .25, B - out * .13 + up_ * .27, B - out * .16 + up_ * .20, B - out * .10 - up_ * .10]; ok = lambda i: 0 < i < nr - 1
        else: ok = lambda i: True
        rows = rows if c.get("collar") else [B - out * .02 - [0, .10, 0], B + out * .05 - [0, .06, 0], B + out * .03 + [0, .10, 0], B - out * .07 + [0, .17, 0], B - out * .15 + [0, .12, 0], B - out * .16 - [0, .10, 0]]; n_ = len(rows); PB = np.stack(rows, 1).reshape(-1, 3); TB = np.array([x for i in range(nr) if ok(i) for j in range(n_ - 1) for x in ((i * n_ + j, ((i + 1) % nr) * n_ + j, ((i + 1) % nr) * n_ + j + 1), (i * n_ + j, ((i + 1) % nr) * n_ + j + 1, i * n_ + j + 1))])
        S.append(["fabric", PB, TB, PB[:, :2] * .55, np.repeat(Wb, n_, 0), np.ones((len(PB), 3)) * sc * .82])
    V[:] = V0
    if c.get("vest"):      # a separate sleeveless layer, open at the neck, with one reflective strip
        def vest(P, N, vi, C): k = .21 + .11 * np.clip((sh[1] - .3 - P[:, 1]) / 2, 0, 1) + .02 * noise3(P, 2.3, 1); return P + N * k[:, None], C * (1 + .05 * noise3(P, 3, 5))[:, None]
        surf("fabric", sel(tights, tors & ~arm & (ys > hem + .9) & (ys < cp(V[:, 2]) - .12)), vest, cloth, hx(c["vest"]), 1, 12)
        surf("fabric", sel(tights, tors & ~arm & (np.abs(ys - (hem + 2.2)) < .34)), lambda P, N, vi, C: (P + N * .43, C), cloth, (.84, .86, .82), 1, 12); S[-1].append('keep')
    if not robe:
        top = hem + .8
        def pants(P, N, vi, C): d = np.clip((hem - P[:, 1]) / 5, 0, 1); k = (.07 + .16 * d) * c.get("wide", 1) + .03 * noise3(P * [1, .6, 1], 3.2, 3) + .05 * (.4 - np.abs(noise3(P * [.6, 1.8, .6], 2.8, 7))); Q = P + N * k[:, None]; e = P[:, 1] < ANK - .06; Q[e, 1] = ANK - .08; return Q, C * (1 + .06 * noise3(P, 2.6, 6))[:, None] * (1 - .25 * np.clip((ANK + 1.2 - P[:, 1]) / 2, 0, 1))[:, None]
        surf("fabric", hemline(~arm & ~headm, ANK - .08, top), pants, cloth, pc, 0, 10); V[:] = V0
    else:
        def gown(P, N, vi, C): k = .16 + .12 * np.clip((1.8 - P[:, 1]) / 8, 0, 1) + .05 * noise3(P * [1.6, .15, 1.6], 3.4, 4); N2 = N.copy(); N2[:, 1] *= .2; Q = drape(P, np.ones(len(P))); Q = Q + (P + N2 * k[:, None] - Q) * 0 + np.stack([Q[:, 0], 0 * Q[:, 0], Q[:, 2] - zc], 1) / np.hypot(Q[:, 0], Q[:, 2] - zc)[:, None] * .05; return Q, C * (1 + .05 * noise3(P * [1, .3, 1], 3, 5))[:, None]
        surf(c.get("smat", "fabric"), skirt, gown, cloth, sc, 1); legmix(S[-1], 2.6)
        surf("fabric", hemline(~arm & ~headm, ANK - .08, ANK + 1.6), lambda P, N, vi, C: (P + N * .06, C), cloth, pc * .8, 0, 10); V[:] = V0
    def shoe(P, N, vi, C):
        Q = P + N * .085; base = P[:, 1].min() - .10; sole = P[:, 1] < base + .34; Q[sole, 1] = np.minimum(Q[sole, 1], base + .30); lo = Q[:, 1] < base + .20; Q[lo, 1] = base + .12; return Q, C
    surf("shoe", sel(tights, foot & (ys < ANK + .25)), shoe, None, so)
    from scipy.spatial import ConvexHull
    P, w = S[-1][1], S[-1][4]; b0 = P[:, 1].min() - .12
    for z in (1, -1):
        f = np.where((P[:, 0] * z > 0) & (P[:, 1] < b0 + .55))[0]; q = P[f][:, [0, 2]]; h = q[ConvexHull(q).vertices]; h = np.concatenate([h, h[:1]]); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(h, axis=0), axis=1))]); n = 14 if ratio < .1 else 24; t = np.arange(n) / n * L[-1]; o = np.stack([np.interp(t, L, h[:, 0]), np.interp(t, L, h[:, 1])], 1); d = o - o.mean(0); d /= np.linalg.norm(d, axis=1)[:, None]
        r = [np.stack([o[:, 0] + d[:, 0] * k, np.full(n, b0 + y), o[:, 1] + d[:, 1] * k], 1) for k, y in ((-.25, .25), (.045, .24), (.05, .20), (.03, 0))]; mid = o.mean(0); Q = np.concatenate(r + [np.array([[mid[0], b0, o[i, 1]] for i in range(n)])]); m = 5; T = [x for j in range(m - 1) for i in range(n) for x in ((j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n), (j * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n))]; T = np.array(T)
        if vnorm(Q, T)[n, 0] * d[0, 0] + vnorm(Q, T)[n, 2] * d[0, 1] < 0: T = T[:, ::-1]
        wq = np.stack([w[f[np.argsort(((q - [x[0], x[2]]) ** 2).sum(1))[:4]]].mean(0) for x in Q]); S.append(["shoe", Q, T, Q[:, [0, 2]] * .3, wq, np.ones((len(Q), 3)) * hx(c.get("sole", 0xD8D4CA)), "keep"])
    # ---- hair or head cover
    if c.get("hijab") is not None:
        zc_ = .38; yt, yb = 7.93, jhead(V, "oris01")[1] - .30; far = ratio < .1; nc, n1, n2 = (18, 8, 7) if far else (40, 19, 15); sq, sw = S[ishirt][1], S[ishirt][4]; hb = np.unique([a[0] for t in body for a in t]); hb = hb[headm[hb] & (ys[hb] > neckY - .3)]
        half = lambda y: .77 * np.sqrt(np.clip(1 - ((y - (yt + yb) / 2) / ((yt - yb) / 2)) ** 2, 0, 1)) * ((y > yb + .004) & (y < yt - .004)); k = (np.abs(sq[:, 0]) < 1.9) & (sq[:, 1] > neckY - 2.6); Q = np.concatenate([V[hb], sq[k]]); QW = np.concatenate([WM[hb], sw[k]]); q_ = Q - [0, 0, zc_]; an = np.arctan2(q_[:, 0], q_[:, 2]); rr = np.hypot(q_[:, 0], q_[:, 2]); inside = (np.abs(an) < half(Q[:, 1]) - .06) & (Q[:, 1] > yb) & (Q[:, 1] < yt)
        an, rr, yy = an[~inside], rr[~inside], Q[~inside, 1]; NA, NY = 72, 90; y0 = V[hb, 1].max() + .02; Y_ = np.linspace(y0, neckY - 2.2, NY); E = np.zeros((NA, NY))
        for i in range(NA):
            d = np.abs((an - 2 * math.pi * i / NA + math.pi) % (2 * math.pi) - math.pi); m = (d < .17) | (rr < .25)
            for j in range(NY): w_ = m & (yy > Y_[j] - .04); E[i, j] = rr[w_].max() if w_.any() else 0      # hangs straight down from the widest point above
        E = gaussian_filter(E, (1.5, 1.2), mode=("wrap", "nearest")); dj = int(np.argmin(np.abs(Y_ - y0 + .85))); dome = np.sqrt(np.clip(1 - ((Y_[:dj] - Y_[dj]) / (y0 - Y_[dj])) ** 2, 0, 1)); E[:, :dj] = np.where(Y_[None, :dj] > y0 - .12, E[:, dj:dj + 1] * dome, np.maximum(E[:, dj:dj + 1] * dome, E[:, :dj])); fold = np.sin(np.arange(NA) / NA * 2 * math.pi * 11)[:, None] * np.clip((yb - Y_) / 1.2, 0, 1)[None] * .035; E = E + fold
        def env(f, y): f = (f / (2 * math.pi) * NA) % NA; i = int(f); u = f - i; return (1 - u) * np.interp(-y, -Y_, E[i % NA]) + u * np.interp(-y, -Y_, E[(i + 1) % NA])
        top_ = np.array(sorted(set(np.concatenate([y0 - (y0 - yb) * np.linspace(.0, 1, n1) ** 1.6, [yt, yt - .04, yb + .04] if far else [yt, yt - .045, yb + .05]]).round(4)), reverse=True)); n1 = len(top_); G_ = np.zeros((nc + 1, n1 + n2, 3)); LN = []
        for i in range(nc + 1):      # length of the part below the chin: to the chest in front and behind, to the shoulder at the sides
            f = 2 * math.pi * i / nc; ys2 = np.linspace(yb, neckY - 2.2, 70); rs = np.array([env(f, y) for y in ys2]); L_ = np.concatenate([[0], np.cumsum(np.hypot(np.diff(rs), np.diff(ys2)))]); st_ = (rs > 1.62) | (ys2 < neckY - 1.55); LN.append((ys2, rs, L_, L_[np.argmax(st_)] if st_.any() else L_[-1]))
        ln = gaussian_filter(np.array([q[3] for q in LN][:-1]), 1.6, mode="wrap"); ln = np.append(ln, ln[0])
        for i in range(nc + 1):
            for j in range(n1): h_ = half(top_[j]) if yb < top_[j] < yt else 0; f = h_ + (2 * math.pi - 2 * h_) * i / nc; r_ = env(f, top_[j]) if j else 0; G_[i, j] = (math.sin(f) * r_, top_[j], zc_ + math.cos(f) * r_)
            f = 2 * math.pi * i / nc; l_ = ln[i] * np.linspace(0, 1, n2 + 1)[1:]; r_ = np.interp(l_, LN[i][2], LN[i][1]); G_[i, n1:] = np.stack([math.sin(f) * r_, np.interp(l_, LN[i][2], LN[i][0]), zc_ + math.cos(f) * r_], 1)
        nr = n1 + n2; P = G_.reshape(-1, 3); T = np.array([x for i in range(nc) for j in range(nr - 1) for x in ((i * nr + j, i * nr + j + 1, (i + 1) * nr + j + 1), (i * nr + j, (i + 1) * nr + j + 1, (i + 1) * nr + j)) if j or x[0] != i * nr or x[1] != (i + 1) * nr]); N = vnorm(P, T); G_ = (P + N * np.where(P[:, 1] > yb - .1, .10, .085)[:, None]).reshape(nc + 1, nr, 3); G_[-1, n1:] = G_[0, n1:]
        rim = [j for j in range(n1) if yb - .01 < top_[j] < yt + .25]; P = G_.reshape(-1, 3); ex_, tx = [], []
        for e_, i in enumerate((0, nc)):      # the border is folded in, towards the face
            for q, j in enumerate(rim): o_ = G_[i, j] - [0, (yt + yb) / 2, zc_]; o_[1] *= .25; ex_.append(G_[i, j] - o_ / np.linalg.norm(o_) * .32)
            for q in range(len(rim) - 1): a_, b_ = i * nr + rim[q], i * nr + rim[q + 1]; c_, d_ = len(P) + e_ * len(rim) + q, len(P) + e_ * len(rim) + q + 1; tx += [(a_, c_, d_), (a_, d_, b_)] if e_ == 0 else [(a_, d_, c_), (a_, b_, d_)]
        P = np.concatenate([P, np.array(ex_)]); T = np.concatenate([T, np.array(tx)]); kd = KDTree(len(Q)); [kd.insert(p, i) for i, p in enumerate(Q)]; kd.balance(); wq = np.stack([np.mean([QW[i] for _, i, _d in kd.find_n(p, 10)], 0) for p in P]); hd = np.zeros(len(BONES)); hd[BI["head"]] = 1; u = np.clip((P[:, 1] - yb + .35) / .5, 0, 1)[:, None]; wq = wq * (1 - u) + hd * u; wq /= wq.sum(1, keepdims=True)
        cu_ = np.concatenate([np.repeat(np.arange(nc + 1), nr) / nc, np.repeat([0, 1.0], len(rim))]); S.append([c.get("smat", "fabric"), P, T, np.stack([cu_ * 3, P[:, 1] * .55], 1), wq, np.ones((len(P), 3)) * hx(c["hijab"]) * (1 + .05 * noise3(P, 4, 3))[:, None], "keep"])
    elif not c.get("bald"):
        hl = c.get("hairlen", .12); cu = c.get("curl", 0)
        def hairf(P, N, vi, C): e = np.clip((P[:, 1] - np.interp(P[:, 2], hz, hy)) / .55, 0, 1); topk = np.clip((P[:, 1] - 7.3) / .9, 0, 1); k = .010 + hl * (.34 + .66 * topk) * e; k = k * (1 + cu * (.30 * noise3(P, 19, 11) + .34 * noise3(P, 37, 12))); return P + N * k[:, None], C * (1 + .35 * noise3(P, 17, 13) * (.4 + cu))[:, None]
        surf("hair", sel(body, scalp), hairf, lambda P, vi, uv: np.stack([np.arctan2(P[:, 0], P[:, 2] - .3) * 1.0, P[:, 1] * .35 + np.hypot(P[:, 0], P[:, 2] - .3) * .35], 1), hc, 1 if cu else 0, 10)
    if c.get("cap") is not None:
        cc = hx(c["cap"]); hw = np.zeros(len(BONES)); hw[BI["head"]] = 1; q = V[headm & (ys > 7.66)]; zc = (q[:, 2].min() + q[:, 2].max()) / 2; r0 = np.abs(q[:, 0]).max() + .13; rz_ = (q[:, 2].max() - q[:, 2].min()) / 2 + .13; tall = c.get("tall", 0)
        P, T = lathe((0, 7.66, zc), [(r0 - .05, .02), (r0, 0), (r0 * 1.01, .28 + tall), (r0 * (1.14 if c.get("peak") == 2 or tall else .97), .55 + tall), (r0 * .84, .86 + tall), (r0 * .4, .99 + tall), (.001, 1.02 + tall)], 26, 1, rz_ / r0); S.append(["cap", P, T, P[:, :2] * .5, np.tile(hw, (len(P), 1)), np.ones((len(P), 3)) * cc])
        if c.get("peak"): a = np.linspace(-1.0, 1.0, 13); P = np.array([[math.sin(t) * r0 * (.98 + (q - 1) * .55), 7.70 - (q - 1) * .30, zc + math.cos(t) * rz_ * (1 + (q - 1) * 1.7 * math.cos(t * .9))] for t in a for q in (.98, 1.16, 1.32)]); T = np.array([x for i in range(12) for j in range(2) for x in ((i * 3 + j, i * 3 + j + 1, (i + 1) * 3 + j + 1), (i * 3 + j, (i + 1) * 3 + j + 1, (i + 1) * 3 + j))]); S.append(["cap", P, T, P[:, :2], np.tile(hw, (len(P), 1)), np.ones((len(P), 3)) * cc * .7])
        for s_ in S:
            if s_[0] == "hair": hi = s_[1][:, 1] > 7.6; s_[1][hi] = np.array([0, 7.6, zc]) + (s_[1][hi] - np.array([0, 7.6, zc])) * .86      # keep the hair inside the cap
    # ---- reduce
    if ratio < 1:
        q = [s for s in S if s[0].startswith("face")][:2]; n_ = len(q[0][1]); q[0][1:6] = [np.concatenate([q[0][1], q[1][1]]), np.concatenate([q[0][2], q[1][2] + n_])] + [np.concatenate([q[0][k], q[1][k]]) for k in (3, 4, 5)]; S = [s for s in S if s is not q[1]]
        for s in S:
            if len(s[1]) < 90 or s[0] == "cap" or len(s) > 6: continue
            k = min(1, ratio * (1.5 if s[0].startswith("face") else 3 if s[0] == "hair" else 1)); me = bpy.data.meshes.new("m"); _, w1, wi = np.unique(np.round(s[1], 4), axis=0, return_index=True, return_inverse=True); wi = wi.reshape(-1); me.from_pydata(s[1][w1].tolist(), [], wi[s[2]].tolist()); o = bpy.data.objects.new("m", me); bpy.context.collection.objects.link(o); u = me.uv_layers.new(name="u"); u.data.foreach_set("uv", s[3][s[2].reshape(-1)].reshape(-1)); m = o.modifiers.new("d", "DECIMATE"); m.ratio = k; e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()); d = e.to_mesh(); d.calc_loop_triangles()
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
            else: Q[:, 1] -= Q[:, 1].min() if gm != "run" else min(rig.sole, Q[:, 1].min()); Q[:, 2] -= .3
            Q = conv(Q) * sz; fr.append((Q, vnorm(Q, T)))
    a = ao_bake(fr[0][0], fr[0][1], [(fr[0][0], T)], .5, True, 20); k = (np.abs(P[:, 1] - hem) < 2.2) & (np.abs(P[:, 0]) < 2.2) if robe else np.zeros(len(P), bool); a = np.where(k, np.maximum(a, .85), a); lo, hi = np.min([f[0].min() for f in fr]), np.max([f[0].max() for f in fr]); sc_ = max(-lo, hi) / 32000
    with open(f"{OUT}/{name}.anm", "wb") as f:
        f.write(b"ANM1" + struct.pack("<IIIIIf", nv, ni, len(parts), len(fr), len(cl), sc_))
        for m, s, k in parts: f.write(m.encode().ljust(24, b"\0") + struct.pack("<II", s, k))
        for m, s, k in cl: f.write(m.encode().ljust(8, b"\0") + struct.pack("<II", s, k))
        r = np.zeros(nv, np.dtype([("uv", "<f4", 2), ("c", "u1", 4)])); r["uv"] = UV; r["c"][:, :3] = np.clip(C, 0, 1) * 255; r["c"][:, 3] = np.clip(a, .2, 1) * 255; f.write(r.tobytes()); f.write(T.reshape(-1).astype("<u2").tobytes()); f.write(b"\0\0" * (len(T) * 3 & 1))
        for Q, N in fr: r = np.zeros(nv, np.dtype([("p", "<i2", 3), ("n", "i1", 3), ("z", "i1")])); r["p"] = np.round(Q / sc_); r["n"] = np.round(N * 127); f.write(r.tobytes()[: nv * 10] if r.itemsize == 10 else r.tobytes())
    print(name, nv, "verts", ni // 3, "tris", len(fr), "frames", os.path.getsize(f"{OUT}/{name}.anm") // 1024, "KB", [p[0] for p in parts])
SKIN = 0xC08A66
PEOPLE = {
 "salam": (dict(skin=0xC48F6A, hair=0x17110E, hairlen=.20, curl=.40, beard=.16, shirt=0x226E69, trousers=0x7C6E5A, shoes=0xCFC8BA, height=1.84, morph={"head-oval": .7, "universal-male-young-averagemuscle-maxweight": -.22}), CLIPS_H, .42),
 "ahmad": (dict(skin=0xB9825C, hair=0x120E0C, hairlen=.05, beard=.95, sleeve=1.45, shirt=0xA2572B, trousers=0x2B3A55, shoes=0x4A3324, sole=0x2A2420, height=1.72, belly=.8, armout=4, morph={"universal-male-young-averagemuscle-maxweight": .85, "head-square": .5, "chin-width-incr": .4}), CLIPS_H, .42),
 "man1": (dict(skin=SKIN, hair=0x1A1412, hairlen=.10, must=.9, beard=.12, collar=1, shirt=0xD9DCDD, sleeve=1.92, trousers=0x3C4048, shoes=0x1E1A18, sole=0x141210, height=1.74, morph={"universal-male-young-averagemuscle-maxweight": .3}), CLIPS_D, .15),
 "man2": (dict(skin=0xB07C58, hair=0x8E8A84, hairlen=.07, beard=.8, robe=1, collar=1, shirt=0xE4DFD2, sleeve=1.95, trousers=0xE4DFD2, shoes=0x5A3E2A, sole=0x2A2018, old=.8, height=1.70, morph={"universal-male-young-averagemuscle-maxweight": .35}), CLIPS_D, .15),
 "woman1": (dict(female=1, skin=0xCB9A78, hair=0x1A1210, robe=1, hijab=0x1B1B1F, shirt=0x202025, sleeve=1.95, trousers=0x202025, shoes=0x1C1A1A, sole=0x141212, brow=.6, browh=.55, armout=3, height=1.64), CLIPS_P, .15),
 "woman2": (dict(female=1, skin=0xC99672, hair=0x1A1210, robe=1, hijab=0xC9B49A, shirt=0x5C6E8C, sleeve=1.95, trousers=0x5C6E8C, shoes=0x6A5240, brow=.6, browh=.55, armout=3, sole=0x2A2420, height=1.66), CLIPS_P, .15),
 "worker": (dict(skin=0xA8734F, hair=0x15100E, hairlen=.10, beard=.35, shirt=0x4C5A6B, vest=0xD8A21C, sleeve=1.9, trousers=0x4A4438, shoes=0x3A2C20, cap=0xD8A21C, peak=1, height=1.75, morph={"head-round": .8, "nose-scale-horiz-incr": .8}), CLIPS_D, .15),
 "police": (dict(skin=0xB98560, hair=0x15100E, hairlen=.07, must=.8, shirt=0x8FA9C4, sleeve=.66, trousers=0x1E2A40, shoes=0x121214, sole=0x0C0C0E, cap=0x1E2A40, peak=2, collar=1, height=1.79, morph={"head-square": .9, "chin-width-incr": .9, "nose-hump-incr": .9, "eyebrows-trans-down": .7}), CLIPS_P, .15),
 "cook": (dict(skin=0xBC8864, hair=0x2A2422, hairlen=.07, must=1, shirt=0xEDEBE4, sleeve=.7, trousers=0x3A3A40, shoes=0x2A2420, cap=0xF0EEE8, tall=.45, belly=.7, height=1.72, morph={"universal-male-young-averagemuscle-maxweight": .7, "head-round": 1, "l-cheek-volume-incr": .8, "r-cheek-volume-incr": .8}), CLIPS_P, .15),
}
if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for n in sys.argv[1:] or PEOPLE:
        c, cl, r = PEOPLE[n]; make(n, c, cl, r)
        if n in ("salam", "ahmad"): make(n + "_lo", c, cl, .15)
        else: make(n + "_far", c, cl, .035)      # walkers further than a few steps
