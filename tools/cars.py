#!/usr/bin/env python3
"""Vehicle modeller (Blender bpy). All bodies are original designs: lofted shells, boolean openings, projected panels. -> assets/<name>.mdl"""
import bpy, bmesh, sys, os, math, numpy as np
from mathutils import Vector, geometry
from mathutils.bvhtree import BVHTree
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mdl import write_mdl, ao_bake
# axes: x forward, y up, z right. y = 0 is the ground
def new_obj(name, V, F):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in V], [], [tuple(f) for f in F]); me.update(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); return o
def apply(o):
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); o.modifiers.clear(); o.data = me; return o
def smoothstep(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def interp(keys, x):
    """monotone cubic through (x, value) keys"""
    k = np.array(sorted(keys), float); X, Y = k[:, 0], k[:, 1]
    if len(X) == 1: return float(Y[0])
    d = np.diff(Y) / np.diff(X); m = np.concatenate([[d[0]], np.where(d[:-1] * d[1:] > 0, 2 * d[:-1] * d[1:] / (d[:-1] + d[1:] + 1e-12), 0), [d[-1]]]); x = min(max(x, X[0]), X[-1]); i = min(np.searchsorted(X, x, "right") - 1, len(X) - 2); h = X[i + 1] - X[i]; t = (x - X[i]) / h
    return float((2 * t ** 3 - 3 * t ** 2 + 1) * Y[i] + (t ** 3 - 2 * t ** 2 + t) * h * m[i] + (-2 * t ** 3 + 3 * t ** 2) * Y[i + 1] + (t ** 3 - t ** 2) * h * m[i + 1])
def loft(name, xs, ring, closed_ends=True):
    V, F = [], []; n = None
    for x in xs:
        r = ring(x); n = len(r); V += [(x, y, z) for y, z in r]
    m = len(xs)
    for i in range(m - 1):
        for j in range(n): a, b = i * n + j, i * n + (j + 1) % n; F.append((a, b, b + n, a + n))
    for base, sx in ((0, -1), ((m - 1) * n, 1)):      # end caps as shrinking rings, so that they subdivide without a star
        R = np.array(V[base:base + n]); cen = R.mean(0); prev = base
        for k in (.78, .52, .26, .06):
            st = len(V); V += [tuple(cen + (p - cen) * k + np.array([sx * .012 * (1 - k * k), 0, 0])) for p in R]
            for j in range(n): q = (prev + j, prev + (j + 1) % n, st + (j + 1) % n, st + j); F.append(q if sx < 0 else q[::-1])
            prev = st
        F.append(tuple(prev + j for j in range(n)))
    o = new_obj(name, V, F)
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); return o
def prism(poly, axis, a, b):
    """poly in (x,y) for axis z, (z,y) for axis x, (x,z) for axis y"""
    n = len(poly); f = {"z": lambda p, t: (p[0], p[1], t), "x": lambda p, t: (t, p[1], p[0]), "y": lambda p, t: (p[0], t, p[1])}[axis]; V = [f(p, a) for p in poly] + [f(p, b) for p in poly]; F = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]; o = new_obj("p", V, F)
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); return o
def rounded(poly, r, seg=5):
    out = []; n = len(poly)
    for i in range(n):
        p0, p1, p2 = Vector(poly[i - 1]), Vector(poly[i]), Vector(poly[(i + 1) % n]); a, b = p0 - p1, p2 - p1; q = min(r, a.length * .45, b.length * .45); a.normalize(); b.normalize(); s, e = p1 + a * q, p1 + b * q
        for k in range(seg + 1): t = k / seg; out.append(tuple((1 - t) ** 2 * s + 2 * t * (1 - t) * p1 + t * t * e))
    return out
def boolean(o, cutter, op="DIFFERENCE"):
    m = o.modifiers.new("b", "BOOLEAN"); m.object = cutter; m.operation = op; m.solver = "EXACT"; apply(o); bpy.data.objects.remove(cutter); return o
class Parts:
    def __init__(s): s.d = {}
    def add(s, mat, o, smooth=40, keep=False):
        me = o.data if hasattr(o, "data") else o; me.calc_loop_triangles(); V = np.array([v.co for v in me.vertices], float).reshape(-1, 3); T = np.array([t.vertices for t in me.loop_triangles], int).reshape(-1, 3); s.d.setdefault(mat, []).append((V, T, smooth))
        if hasattr(o, "data") and not keep: bpy.data.objects.remove(o)
    def raw(s, mat, V, T, smooth=40): s.d.setdefault(mat, []).append((np.array(V, float), np.array(T, int), smooth))
    def mirror(s, mat, V, T, smooth=40): V = np.array(V, float); T = np.array(T, int); s.raw(mat, V, T, smooth); s.raw(mat, V * [1, 1, -1], T[:, ::-1], smooth)
LITE = [0]    # wheels: 0 full, 1 near copy for the PS3, 2 far copy
def fewer(n, lo=6): return n if not LITE[0] else max(lo, int(n * (1, .6, .4)[LITE[0]] + .5))
def cyl(c, axis, r, L, seg=24, r2=None, cap=True):
    seg = fewer(seg)
    r2 = r if r2 is None else r2; V, T = [], []; ax = {"x": 0, "y": 1, "z": 2}[axis]; u, v = [(1, 2), (2, 0), (0, 1)][ax]
    for s, rr in ((-.5, r), (.5, r2)):
        for i in range(seg): a = 2 * math.pi * i / seg; p = [0, 0, 0]; p[ax] = s * L; p[u] = math.cos(a) * rr; p[v] = math.sin(a) * rr; V.append([p[k] + c[k] for k in range(3)])
    for i in range(seg): j = (i + 1) % seg; T += [(i, j, seg + j), (i, seg + j, seg + i)]
    if cap: T += [(0, i + 1, i) for i in range(1, seg - 1)] + [(seg, seg + i, seg + i + 1) for i in range(1, seg - 1)]
    return V, T
def lathe(c, axis, prof, seg=28, a0=0, a1=2 * math.pi):
    """prof: (radius, along-axis) list"""
    seg = fewer(seg)
    V, T = [], []; ax = {"x": 0, "y": 1, "z": 2}[axis]; u, v = [(1, 2), (2, 0), (0, 1)][ax]; full = abs(a1 - a0 - 2 * math.pi) < 1e-6; m = seg if full else seg + 1; n = len(prof)
    for i in range(m):
        a = a0 + (a1 - a0) * i / seg
        for r, h in prof: p = [0, 0, 0]; p[ax] = h; p[u] = math.cos(a) * r; p[v] = math.sin(a) * r; V.append([p[k] + c[k] for k in range(3)])
    for i in range(seg):
        i2 = (i + 1) % m
        for j in range(n - 1): a, b, d, e = i * n + j, i2 * n + j, i2 * n + j + 1, i * n + j + 1; T += [(a, b, d), (a, d, e)]
    return V, T
def tube(path, r, seg=8, closed=False):
    P = [Vector(p) for p in path]; V, T = [], []; n = len(P); prev = None
    for i in range(n):
        d = ((P[(i + 1) % n] if closed or i + 1 < n else P[i]) - (P[i - 1] if closed or i else P[i])).normalized(); up = Vector((0, 1, 0)) if abs(d.y) < .95 else Vector((1, 0, 0)); 
        if prev is not None: up = prev
        s = d.cross(up).normalized(); u = s.cross(d).normalized(); prev = u
        for k in range(seg): a = 2 * math.pi * k / seg; V.append(tuple(P[i] + s * math.cos(a) * r + u * math.sin(a) * r))
    for i in range(n if closed else n - 1):
        for k in range(seg): a, b, c, d = i * seg + k, i * seg + (k + 1) % seg, ((i + 1) % n) * seg + (k + 1) % seg, ((i + 1) % n) * seg + k; T += [(a, c, b), (a, d, c)]
    if not closed: T += [(0, k, k + 1) for k in range(1, seg - 1)] + [((n - 1) * seg, (n - 1) * seg + k + 1, (n - 1) * seg + k) for k in range(1, seg - 1)]
    return V, T
def rbox(lo, hi, r=.02, seg=2):
    lo, hi = np.minimum(lo, hi), np.maximum(lo, hi); bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts: v.co = Vector([(lo[i] + hi[i]) / 2 + v.co[i] * (hi[i] - lo[i]) for i in range(3)])
    r = min(r, min(hi - lo) * .48)
    if r > .002: bmesh.ops.bevel(bm, geom=bm.edges[:], offset=r, segments=seg, affect="EDGES", profile=.5)
    bmesh.ops.triangulate(bm, faces=bm.faces); bm.verts.index_update(); V = [tuple(v.co) for v in bm.verts]; T = [tuple(v.index for v in f.verts) for f in bm.faces]; bm.free(); return V, T
class Surf:
    """projects 2D outlines on to a finished shell"""
    def __init__(s, o): me = o.data; me.calc_loop_triangles(); s.t = BVHTree.FromPolygons([v.co[:] for v in me.vertices], [t.vertices[:] for t in me.loop_triangles])
    def hit(s, axis, p, side):
        d = {"z": Vector((0, 0, -side)), "x": Vector((-side, 0, 0)), "y": Vector((0, -side, 0))}[axis]; o = {"z": Vector((p[0], p[1], 0)), "x": Vector((0, p[1], p[0])), "y": Vector((p[0], 0, p[1]))}[axis] - d * 6; h = s.t.ray_cast(o, d); return (h[0], h[1]) if h[0] is not None else (None, None)
    def patch(s, poly, axis, side, off=.004, step=.05, depth=.02, bulge=0, lim=2.5):
        """triangulated patch over the outline, lifted by off, with a skirt back into the body"""
        P = [Vector(p) for p in poly]; B = []; n = len(P)
        for i in range(n):
            a, b = P[i], P[(i + 1) % n]; k = max(1, int((b - a).length / step)); B += [a + (b - a) * (j / k) for j in range(k)]
        x0, x1 = min(p.x for p in B), max(p.x for p in B); y0, y1 = min(p.y for p in B), max(p.y for p in B); I = []; nb = len(B)
        for i in range(1, int((x1 - x0) / step) + 1):
            for j in range(1, int((y1 - y0) / step) + 1):
                q = Vector((x0 + i * step, y0 + j * step))
                if inside(q, B) and min((q - c).length for c in B) > step * .45: I.append(q)
        vs, es, fs, *_ = geometry.delaunay_2d_cdt(B + I, [(i, (i + 1) % nb) for i in range(nb)], [], 1, 1e-5); V, ok = [], []; cen = sum(B, Vector((0, 0))) / nb; rad = max((b - cen).length for b in B)
        for v in vs:
            h, nn = s.hit(axis, v, side)
            if h is None: V.append(None); continue
            V.append(h + nn * (off + bulge * max(0, 1 - ((v - cen).length / rad) ** 2)))
        good = [f for f in fs if all(V[i] is not None for i in f)]
        if not good: return [], []
        T = []
        for f in good:
            a, b, c = f[0], f[1], f[2]; nrm = (V[b] - V[a]).cross(V[c] - V[a])
            if max((V[a] - V[b]).length, (V[b] - V[c]).length, (V[c] - V[a]).length) > lim * step: continue
            d = {"z": nrm.z, "x": nrm.x, "y": nrm.y}[axis] * side; T.append((a, b, c) if d > 0 else (a, c, b))
        if not T: return [], []
        # skirt
        cnt = {}
        for t in T:
            for e in ((t[0], t[1]), (t[1], t[2]), (t[2], t[0])): cnt[e] = 1
        inv = {"z": Vector((0, 0, -side)), "x": Vector((-side, 0, 0)), "y": Vector((0, -side, 0))}[axis] * depth; W = [v if v is not None else Vector((0, 0, 0)) for v in V]; m = {}
        for (a, b) in list(cnt):
            if (b, a) in cnt: continue
            for q in (a, b):
                if q not in m: m[q] = len(W); W.append(W[q] + inv)
            T += [(b, a, m[a]), (b, m[a], m[b])]
        return [tuple(v) for v in W], T
    def seam(s, path, axis, side, w=.006, off=.0025, step=.015):
        """thin dark line for shut gaps"""
        P = [Vector(p) for p in path]; Q = []
        for i in range(len(P) - 1): k = max(1, int((P[i + 1] - P[i]).length / step)); Q += [P[i] + (P[i + 1] - P[i]) * (j / k) for j in range(k)]
        Q.append(P[-1]); V, T = [], []
        for i, q in enumerate(Q):
            d = (Q[min(i + 1, len(Q) - 1)] - Q[max(i - 1, 0)]).normalized(); nn = Vector((-d.y, d.x)) * w / 2; r = []
            for e in (q + nn, q - nn): h, m = s.hit(axis, e, side); r.append(None if h is None else h + m * off)
            if None in r: V += [None, None]
            else: V += r
        for i in range(len(Q) - 1):
            a, b, c, d = i * 2, i * 2 + 1, i * 2 + 3, i * 2 + 2
            if any(V[k] is None for k in (a, b, c, d)): continue
            nrm = (V[b] - V[a]).cross(V[c] - V[a]); g = {"z": nrm.z, "x": nrm.x, "y": nrm.y}[axis] * side; T += [(a, b, c), (a, c, d)] if g > 0 else [(a, c, b), (a, d, c)]
        return [tuple(v) if v is not None else (0, 0, 0) for v in V], T
def inside(q, B):
    c = False; n = len(B)
    for i in range(n):
        a, b = B[i], B[i - 1]
        if (a.y > q.y) != (b.y > q.y) and q.x < (b.x - a.x) * (q.y - a.y) / (b.y - a.y) + a.x: c = not c
    return c
def dense(P, step=.05, closed=True):
    out = []; n = len(P)
    for i in range(n if closed else n - 1):
        a, b = np.array(P[i], float), np.array(P[(i + 1) % n], float); k = max(1, int(np.linalg.norm(b - a) / step)); out += [tuple(a + (b - a) * j / k) for j in range(k)]
    return out if closed else out + [tuple(P[-1])]
CUR = {}      # design numbers of the car being built
def rail(poly2, z): return [(p[0], p[1], z) for p in poly2]
# ------------------------------------------------------------------ wheels
def copy_name(n): return (n, "ps3/" + n, n + "_lo")[LITE[0]]
def wheel(name, r, w, style, rim=.64):
    P = Parts(); h = w / 2; R = r * rim
    pr = [(R * .97, -h * .86), (R * 1.04, -h * .98), (r * .82, -h * 1.06), (r * .93, -h * .98), (r * .985, -h * .8), (r, -h * .55), (r, h * .55), (r * .985, h * .8), (r * .93, h * .98), (r * .82, h * 1.06), (R * 1.04, h * .98), (R * .97, h * .86)]
    if LITE[0]: pr = [pr[i] for i in ((0, 1, 3, 5, 6, 8, 9, 10, 11) if LITE[0] == 1 else (1, 3, 5, 6, 8, 10))]
    P.raw("rubber", *lathe((0, 0, 0), "z", pr, 40), 50)
    for k in range(0 if LITE[0] else 40):      # tread blocks
        a = 2 * math.pi * k / 40
        for s in (-1, 1):
            V, T = rbox((r * .985, -.018 * r / .33, s * h * .32 - h * .2), (r * 1.012, .018 * r / .33, s * h * .32 + h * .2), 0); c, q = math.cos(a + s * .04), math.sin(a + s * .04); P.raw("rubber", [(x * c - y * q, x * q + y * c, z) for x, y, z in V], T, 20)
    metal = {"steel": "alloy", "alloy": "alloy", "sport": "alloy", "van": "steel", "buggy": "yellow", "plain": "steel"}[style]
    ring = [(R * .97, h * .86), (R * 1.0, h * .9), (R * .95, h * .8), (R * .9, h * .3), (R * .86, -h * .5), (R * .97, -h * .86)]
    if LITE[0] == 2: ring = [(R * 1.04, h * .98), (R * .9, h * .3), (R * .97, -h * .9)]
    P.raw(metal, *lathe((0, 0, 0), "z", ring, 40), 40)
    P.raw("darkmetal", *cyl((0, 0, -h * .1), "z", R * .62, h * .25, 28), 30)
    if style in ("alloy", "sport"):
        n = 5 if style == "alloy" else 10
        for k in range(n):
            a = 2 * math.pi * k / n
            for tw in ((-.13, .13) if style == "alloy" else (0,)):
                w0, w1 = (.085, .07) if style == "alloy" else (.075, .05); V, T = [], []; prof = [(R * .12, h * .62), (R * .5, h * .66), (R * .93, h * .8)]
                for i, (q, z) in enumerate(prof): ww = R * (w0 + (w1 - w0) * i / 2); off = tw * q * .9; V += [(q, off - ww, z - h * .22), (q, off - ww * .7, z), (q, off + ww * .7, z), (q, off + ww, z - h * .22)]
                for i in range(2 if LITE[0] < 2 else 0):
                    for j in range(3): a0, b0 = i * 4 + j, i * 4 + j + 1; T += [(a0, a0 + 4, b0 + 4), (a0, b0 + 4, b0)]
                if LITE[0] == 2: T = [(1, 9, 10), (1, 10, 2)]
                c, q = math.cos(a), math.sin(a); P.raw(metal, [(x * c - y * q, x * q + y * c, z) for x, y, z in V], T, 35)
        P.raw(metal, *lathe((0, 0, 0), "z", [(0, h * .72), (R * .13, h * .7), (R * .17, h * .62), (R * .2, h * .4)][::-1], 20), 40)
        for k in range(5 if LITE[0] < 2 else 0): a = 2 * math.pi * (k + .5) / 5; P.raw("chrome", *cyl((math.cos(a) * R * .24, math.sin(a) * R * .24, h * .6), "z", R * .03, h * .1, 6), 20)
    else:
        disc = [(0, h * .55), (R * .2, h * .55), (R * .26, h * .42), (R * .5, h * .34), (R * .7, h * .5), (R * .9, h * .42)]
        if LITE[0] == 2: disc = [(0, h * .55), (R * .5, h * .36), (R * .92, h * .46)]
        P.raw(metal, *lathe((0, 0, 0), "z", disc[::-1], 32), 45)
        for k in range(8 if LITE[0] < 2 else 0): a = 2 * math.pi * k / 8; P.raw("black", *cyl((math.cos(a) * R * .74, math.sin(a) * R * .74, h * .44), "z", R * .07, h * .14, 10), 20)
        P.raw("chrome", *lathe((0, 0, 0), "z", [(0, h * .74), (R * .12, h * .72), (R * .17, h * .56), (R * .18, h * .4)][::-1], 18), 45)
        for k in range(5 if LITE[0] < 2 else 0): a = 2 * math.pi * k / 5; P.raw("chrome", *cyl((math.cos(a) * R * .36, math.sin(a) * R * .36, h * .44), "z", R * .04, h * .12, 6), 20)
    write_mdl(copy_name(name), P.d, ao=lambda V, N: np.clip(.45 + .55 * (V[:, 2] / h * .5 + .5), .4, 1))
# ------------------------------------------------------------------ road cars
def seat(P, x, z, y, w=.48, mat="seat"):
    P.raw("trim", *rbox((x - .20, y - max(.06, CUR.get("seath", .06) + .02), z - w * .36), (x + .20, y + .02, z + w * .36), .01)); P.raw(mat, *rbox((x - .26, y, z - w / 2), (x + .26, y + CUR.get("cush", .16), z + w / 2), min(.05, CUR.get("cush", .16) * .45), 3)); V, T = rbox((-.07, 0, -w / 2), (.07, .56, w / 2), .05, 3); a = CUR.get("rake", .28); dx_ = .56 * (math.sin(.28) - math.sin(a)); P.raw(mat, [(x - .24 + p[0] * math.cos(a) - p[1] * math.sin(a), y + .1 + p[0] * math.sin(a) + p[1] * math.cos(a), z + p[2]) for p in V], T)
    for q in (-.06, .06): P.raw("chrome", *tube([(x - .375 + dx_, y + .57, z + q), (x - .405 + dx_, y + .70, z + q)], .007, 5))
    V, T = rbox((-.05, 0, -.13), (.05, .17, .13), .04, 3); P.raw(mat, [(x - .41 + dx_ + p[0], y + .66 + p[1], z + p[2]) for p in V], T)
def steering(P, x, y, z, r=.185):
    a = .45; ring = [(x + math.sin(a) * math.sin(t) * r, y + math.cos(a) * math.sin(t) * r, z + math.cos(t) * r) for t in np.linspace(0, 2 * math.pi, 28, endpoint=False)]; P.raw("trim", *tube(ring, .014, 6, True)); P.raw("trim", *tube([(x, y, z), (x + .3, y - .16, z)], .025, 8)); P.raw("trim", *tube([(x, y, z - r), (x, y, z + r)], .014, 6))
def road_car(name, c):
    """c: dict of design numbers"""
    CUR.clear(); CUR.update(c); P = Parts(); L0, L1 = c["x0"], c["x1"]; W = c["hw"]; wx = c["wx"]; wr = c["wr"]; sill = c.get("sill", .24); belt, top, plan = c["belt"], c["roof"], c["plan"]; rb, rf = c["base"]   # cabin base from rear glass foot to windscreen foot
    def w_at(x): return W * interp(plan, x)
    def ring(x):
        yb = interp(belt, x); w = w_at(x); s = sill + interp(c.get("under", [(L0, .14), (L0 + .5, 0), (L1 - .5, 0), (L1, .1)]), x); cr = interp(c.get("crown", [(L0, .02), (L1, .03)]), x); sh = c.get("shoulder", .05); mid = s + (yb - s) * .52; r = []; q = min(1, (yb - s) / .42)
        side = [(s, w * .90), (s + .04 * q, w * .955), (s + .16 * q, w * .985), (mid - .03 * q, w), (mid + .04 * q, w * 1.0), (yb - .14 * q, w * .985), (yb - .075 * q, w * .968), (yb - .025 * q, w * .93), (yb, w * .885)]; topc = [(yb + cr * .55, w * .62), (yb + cr * .9, w * .32), (yb + cr, 0)]
        r += side + topc; r += [(y, -z) for y, z in (side + topc)[-2::-1]]; r += [(s - .02, -w * .7), (s - .02, 0), (s - .02, w * .7)]; return r
    xs = sorted(set(np.round(np.concatenate([np.linspace(L0, L1, 46), [L0 + .02, L0 + .05, L1 - .02, L1 - .05]]), 4))); body = loft("body", xs, ring)
    m = body.modifiers.new("s", "SUBSURF"); m.levels = 1; m.subdivision_type = "CATMULL_CLARK"; apply(body)
    # cabin: base follows the belt, roof narrower, pillars slanted
    tr, tf = c["top"]; cw = c.get("cabw", .86); tw = c.get("topw", .68); n = 15
    def cab(inset=0.0):
        V, F = [], []; N = 26; M = 9
        for i in range(N + 1):
            u = i / N
            for j in range(M):
                v = j / (M - 1); xb = rb + (rf - rb) * u; xt = tr + (tf - tr) * u; x = xb + (xt - xb) * v; yb = interp(belt, xb) - .05; yt = interp(top, xt); e = v; y = yb + (yt - yb) * e - (inset if v > .9 else 0); bow = .035 * math.sin(math.pi * v); zz = (w_at(xb) * cw * (1 - v) + W * tw * v) + bow - inset
                V.append((x - (inset * 1.2 if u > .5 else -inset * 1.2) * (abs(2 * u - 1)), y - (.12 if inset and not j else 0), zz))      # the hollow reaches below the shell: its floor must not close the cabin
        rows = N + 1; allv = [];
        # ring per station: right side up, roof across, left side down
        for i in range(rows):
            s = V[i * M:(i + 1) * M]; x, y, z = s[-1]; R = list(s); cr = .035 + .02 * math.sin(math.pi * i / N)
            for k, q in ((1, .92), (2, .74), (3, .4), (4, 0), (3, -.4), (2, -.74), (1, -.92)): R.append((x, y + cr * (1 - q * q) + .012, z * q))
            R += [(a, b, -d) for a, b, d in s[::-1]]; allv += R
        m_ = len(allv) // rows; F = [(i * m_ + j, i * m_ + j + 1, (i + 1) * m_ + j + 1, (i + 1) * m_ + j) for i in range(rows - 1) for j in range(m_ - 1)] + [(i * m_ + m_ - 1, i * m_, (i + 1) * m_, (i + 1) * m_ + m_ - 1) for i in range(rows - 1)] + [tuple(range(m_)), tuple((rows - 1) * m_ + j for j in range(m_))[::-1]]
        o = new_obj("cab", allv, F); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); return o
    cabin = cab(); solidc = cab(.0)
    # side glass outline follows the pillars
    g = c.get("pillar", .07); yb = lambda x: interp(belt, x) + c.get("winlift", .012); yt = lambda x: interp(top, x) - c.get("rail", .055)
    def side_line(u, v): xb = rb + (rf - rb) * u; xt = tr + (tf - tr) * u; y0, y1 = yb(xb), yt(xt); return (xb + (xt - xb) * (v * (y1 - y0) + .06) / (interp(top, xt) - interp(belt, xb) + .05), y0 + (y1 - y0) * v)
    Lc = rf - rb; pw = g / Lc; cuts = c["windows"]; sides = []
    for a, b in cuts:
        pts = [side_line(a + (b - a) * t, 0) for t in np.linspace(0, 1, 6)] + [side_line(b + (a - b) * t, 1) for t in np.linspace(0, 1, 6)]; sides.append(rounded([pts[0], pts[5], pts[6], pts[11]], .045) if len(cuts) > 9 else rounded([pts[0], pts[2], pts[5], pts[6], pts[8], pts[11]], .04))
    for poly in sides: boolean(cabin, prism(poly, "z", -2, 2))
    # front and rear glass, cut along x
    def end_poly(u, y0m, y1m, inn):
        xb = rb if u == 0 else rf; xt = tr if u == 0 else tf; y0, y1 = interp(belt, xb) + y0m, interp(top, xt) - y1m; w0, w1 = min(w_at(xb), w_at(xt)) * cw - inn, W * tw - inn + .012; return rounded([(-w0, y0), (w0, y0), (w1, y1), (-w1, y1)], .06)
    front = end_poly(1, .02, .035, .045); rear = end_poly(0, .03, .05, .05); xm = (tr + tf) / 2
    inner = cab(.035); boolean(cabin, inner)
    boolean(cabin, prism(front, "x", xm, rf + 1)); 
    if c.get("rearglass", 1): boolean(cabin, prism(rear, "x", rb - 1, xm))
    # wheel openings and cockpit tub
    for x in wx:
        a = c.get("arch", 1.17) * wr; arch = [(x + math.cos(t) * a, max(-.2, wr + math.sin(t) * a * 1.02)) for t in np.linspace(-.62, math.pi + .62, 32)]
        for s in (-1, 1): boolean(body, prism(arch, "z", s * (W - (.48 if x > 0 else .30)), s * (W + .4)))
    tub = [(rb + .12, sill + .12), (rf - .12, sill + .12), (rf - .16, 3), (rb + .16, 3)]; full = new_obj("t", [], []); bpy.data.objects.remove(full); solid_s = Surf(body); zt = min(W * .80, min(w_at(x) for x in np.linspace(rb + .1, rf - .1, 20)) * cw - .035); boolean(body, prism(tub, "z", -zt, zt))
    if c.get("bed"): b0, b1 = c["bed"]; boolean(body, prism([(b0, c.get("bedfloor", .62)), (b1, c.get("bedfloor", .62)), (b1, 3), (b0, 3)], "z", -(W * .84), W * .84))
    P.add("paint", body, 38, True); P.add("paint", cabin, 38, True); S = Surf(body); SC = Surf(solidc)
    # glass a few millimetres inside the openings
    for poly in sides:
        for s in (-1, 1): P.raw("glass", *SC.patch([(p[0], p[1]) for p in poly], "z", s, -.008, .12, 0, lim=99))
        cen = np.mean(poly, 0); big = [tuple(np.array(p) + (np.array(p) - cen) / (np.linalg.norm(np.array(p) - cen) + 1e-6) * .016) for p in poly]
        for s in (-1, 1): Q = [SC.hit("z", p, s) for p in dense(big)]; P.raw("trim" if not c.get("chrome") else "chrome", *tube([tuple(h + nn * .001) for h, nn in Q if h is not None], .008, 5, True))
    P.raw("glass", *SC.patch(front, "x", 1, -.006, .14, 0, lim=99))
    if c.get("rearglass", 1): P.raw("glass", *SC.patch(rear, "x", -1, -.006, .14, 0, lim=99))
    for poly, s in ((front, 1), (rear, -1)):
        if s < 0 and not c.get("rearglass", 1): continue
        Q = [SC.hit("x", p, s) for p in dense(poly)]; P.raw("trim", *tube([tuple(h + nn * .002) for h, nn in Q if h is not None], .011, 5, True))
    # wipers
    for z in (-.42, .12): a = SC.hit("x", (z, front[0][1] - .02), 1); b = SC.hit("x", (z + .46, front[0][1] + .05), 1); m = SC.hit("x", (z + .23, front[0][1] + .015), 1); P.raw("trim", *tube([tuple(h + nn * .001) for h, nn in (a, m, b)], .007, 5))
    # shut lines
    ys = sill + .07; doors = c["doors"]
    for door in doors:
        x0, x1, sl = door[:3]; ys = door[3] if len(door) > 3 else sill + .07
        top_ = lambda x: interp(belt, x) - .012; path = [(x0 + sl, top_(x0 + sl)), (x0, ys + .20), (x0 + .02, ys), (x1 - .02, ys), (x1, ys + .20), (x1 + c.get("fslant", 0), top_(x1))]; path = rounded_path(path, .06)
        for s in (-1, 1): P.raw("black", *S.seam(path, "z", s))
        hx = x0 + .14; hy = interp(belt, hx) - .13
        for s in (-1, 1):
            h, nn = S.hit("z", (hx, hy), s)
            if h is not None: P.raw("chrome" if c.get("chrome") else "paint", *rbox((hx - .075, hy - .012, h.z + s * .004), (hx + .075, hy + .014, h.z + s * .03), .01, 2)); P.raw("black", *S.patch(rounded([(hx - .06, hy - .03), (hx + .06, hy - .03), (hx + .06, hy + .01), (hx - .06, hy + .01)], .015), "z", s, .001, .05, .002))
    hoodx = rf + .03
    for z in (-1, 1): P.raw("black", *S.seam([(hoodx, z * w_at(hoodx) * .84), (L1 - .16, z * w_at(L1 - .16) * .84)], "y", 1, .007))
    P.raw("black", *S.seam([(L1 - .15, -w_at(L1) * .84), (L1 - .13, 0), (L1 - .15, w_at(L1) * .84)], "y", 1, .007))
    if c.get("boot"):
        bx = c["boot"]
        for z in (-1, 1): P.raw("black", *S.seam([(bx, z * w_at(bx) * .82), (L0 + .07, z * w_at(L0 + .1) * .82)], "y", 1, .007))
        P.raw("black", *S.seam([(bx, -w_at(bx) * .82), (bx, w_at(bx) * .82)], "y", 1, .007))
    if c.get("moulding"):
        ym = sill + (interp(belt, 0) - sill) * .46
        for a, b in ((wx[0] + wr * 1.35, wx[1] - wr * 1.35),):
            for s in (-1, 1): P.raw(c["moulding"], *S.patch(rounded([(a, ym - .025), (b, ym - .025), (b, ym + .025), (a, ym + .025)], .02), "z", s, .010, .16, .012))
    # sills, arches
    for s in (-1, 1): P.raw("trim", *S.patch([(wx[0] + wr * 1.25, sill + .03), (wx[1] - wr * 1.25, sill + .03), (wx[1] - wr * 1.25, sill + .1), (wx[0] + wr * 1.25, sill + .1)], "z", s, .008, .04, .012, lim=6))
    if c.get("flare"):
        for x in wx:
            a = c.get("arch", 1.17) * wr
            for s in (-1, 1):
                pts = []
                for t in np.linspace(-.12, math.pi + .12, 22):
                    h, nn = S.hit("z", (x + math.cos(t) * (a + .02), wr + math.sin(t) * (a + .02) * 1.02), s)
                    if h is not None: pts.append(tuple(h + Vector((0, 0, s * .006))))
                P.raw(c["flare"], *tube(pts, .022, 6))
    c["details"](P, S, c, w_at)
    for x in wx:      # dark wheel wells
        R = wr * 1.15; a0 = math.asin(max(-.95, min(.95, (sill - wr) / R))); zo, zi = w_at(x) * .895, W - (.47 if x > 0 else .29)
        for s in (-1, 1): V, T = lathe((x, wr, 0), "z", [(R, s * zo), (R, s * zi), (0, s * zi)], 22, a0, math.pi - a0); P.raw("black", V, T); P.raw("black", V, [t[::-1] for t in T])
    P.raw("black", *rbox((L0 + .45, sill - .06, -W * .62), (L1 - .45, sill - .005, W * .62), .02))
    if c.get("exhaust", 1):
        z = -W * .55; P.raw("darkmetal", *lathe((0, sill - .035, z), "x", [(.022, L0 + .02), (.030, L0 + .02), (.030, L0 + .50), (.022, L0 + .50)], 12)); P.raw("black", *lathe((0, sill - .035, z), "x", [(.022, L0 + .02), (.020, L0 + .12), (0, L0 + .12)][::-1], 12)); P.raw("darkmetal", *cyl((L0 + .66, sill - .05, z), "x", .08, .5, 12)); P.raw("darkmetal", *tube([(L0 + .9, sill - .04, z), (L0 + 1.4, sill - .03, z * .4), (L1 - 1.2, sill - .03, z * .3)], .028, 8))
    # mirrors
    mx = rf - .16 + c.get("mirx", 0); my = interp(belt, mx) + .1
    for s in (-1, 1): zz = w_at(mx) * cw + .05; P.raw(c.get("mirror", "paint"), *rbox((mx - .05, my - .06, s * zz), (mx + .07, my + .07, s * (zz + .17)), .035, 3)); P.raw("chrome", *rbox((mx - .0525, my - .032, s * (zz + .028)), (mx - .045, my + .042, s * (zz + .142)), .0)); P.raw("trim", *tube([(mx, my - .06, s * (zz - .15)), (mx + .01, my - .02, s * (zz + .02))], .018, 6))
    # interior
    fl = sill + c.get("floor", .13); P.raw("interior", *rbox((rf - .38, fl + .32, -W * .74), (rf - .12, interp(belt, rf - .3) - .01, W * .74), .05, 3)); P.raw("interior", *rbox((rb + .2, fl - .01, -W * .62), (rf - .3, fl + .04, W * .62), .01))
    x = rf - .38 - .004; y = interp(belt, rf - .4) - .10; P.raw("black", *rbox((x - .012, y - .05, -.52), (x + .02, y + .05, -.22), .01))
    for z in (-.45, -.30): V, T = lathe((x - .013, y, z), "x", [(0, 0), (.036, 0), (.040, .004)], 18); P.raw("white", V, T); P.raw("white", V, [q[::-1] for q in T]); P.raw("red", *rbox((x - .017, y - .003, z - .002), (x - .0145, y + .024, z + .002), 0))
    P.raw("trim", *rbox((x - .008, y - .07, -.10), (x + .02, y + .03, .12), .008)); dx = c.get("drv", .1); sc = c.get("sc", .92); hipy = fl + c.get("seath", .06) + c.get("cush", .16) - .06; ln = c.get("lean", 0); steering(P, dx - .22 + (.56 * math.cos(ln) - .52 * math.sin(ln)) * sc, hipy + (.52 * math.cos(ln) + .56 * math.sin(ln)) * sc, -.37, .18 * sc); print(name, "seat", round(dx - .22, 3), round(hipy, 3), sc)      # wheel where the driving pose holds it
    for z in (-.37, .37): seat(P, dx, z, fl + c.get("seath", .06))
    for x in c.get("rows", (rb + .60,) if c.get("rearseat", 1) else ()):
        h = c.get("seath", .06) * .6; P.raw("seat", *rbox((x - .25, fl + .06 + h, -W * .62), (x + .25, fl + .25 + h, W * .62), .05, 3)); P.raw("seat", *rbox((x - .32, fl + .18 + h, -W * .62), (x - .18, fl + .72 + h, W * .62), .05, 3)); P.raw("trim", *rbox((x - .2, fl, -W * .5), (x + .2, fl + .10 + h, W * .5), .01))
    if c.get("flap", 1):      # fuel flap, aerial
        x, y = wx[0] - wr * .2, (interp(belt, wx[0]) + wr * 2.2) / 2 - .02; P.raw("black", *S.seam(dense([(x + math.cos(t) * .075, y + math.sin(t) * .075) for t in np.linspace(0, 2 * math.pi, 17)], .03, False), "z", 1, .006))
    ax, az = rf + .16, -w_at(rf + .16) * .80; h, nn = S.hit("y", (ax, az), 1)
    if h is not None and c.get("aerial", 1): P.raw("trim", *cyl((h.x, h.y + .008, h.z), "y", .014, .02, 10)); P.raw("chrome", *tube([(h.x, h.y, h.z), (h.x - .16, h.y + .62, h.z)], .0035, 5))
    for o in (body, cabin, solidc): bpy.data.objects.remove(o)
    write_mdl(name, P.d, skip_ao=("glass", "lens", "plate", "headlight", "taillight", "indicator")); return P
def rounded_path(p, r, seg=4):
    out = [p[0]]
    for i in range(1, len(p) - 1):
        p0, p1, p2 = Vector(p[i - 1]), Vector(p[i]), Vector(p[i + 1]); a, b = p0 - p1, p2 - p1; q = min(r, a.length * .45, b.length * .45); a.normalize(); b.normalize(); s, e = p1 + a * q, p1 + b * q; out += [tuple((1 - t) ** 2 * s + 2 * t * (1 - t) * p1 + t * t * e) for t in np.linspace(0, 1, seg + 1)]
    return out + [p[-1]]
def box_xy(z0, z1, y0, y1, r=.03): return rounded([(z0, y0), (z1, y0), (z1, y1), (z0, y1)], r)
def plate(P, S, y, s, off=0, w=.24, h=.055):
    q, nn = S.hit("x", (0, y), s); x = q.x + s * (.012 + off); P.raw("trim", *rbox((x - s * .045, y - h - .01, -w - .01), (x + s * .012, y + h + .01, w + .01), .004)); P.raw("plate", *rbox((x, y - h, -w), (x + s * .016, y + h, w), .002)); x += s * .008
    for k in range(6): z = -w * .72 + k * w * .29; P.raw("black", *rbox((x + s * .008, y - h * .5, z - .012), (x + s * .0105, y + h * .5, z + .012), 0))
def lamp(P, S, poly, s, mat="headlight", depth=.05, bulge=.02, inner=True):
    P.raw("black", *S.patch(poly, "x", s, .003, .02, .01, lim=5)); cen = np.mean(poly, 0)
    if inner:
        P.raw("chrome", *S.patch([tuple(cen + (np.array(p) - cen) * .93) for p in poly], "x", s, .008, .02, .010, lim=5)); w = max(p[0] for p in poly) - min(p[0] for p in poly); h = max(p[1] for p in poly) - min(p[1] for p in poly); n = max(1, min(2, round(w / h / .9))); r = min(h * (.38 if len(poly) <= 24 else .28), w / n * .42); m = 20
        for k in range(n):
            z = cen[0] + (k - (n - 1) / 2) * w / n * .92; V, T = [], []
            for q, o in ((0, .017), (r * .5, .016), (r * .82, .013), (r, .010)):
                for i in range(m): t = 2 * math.pi * i / m; pt, nn = S.hit("x", (z + math.cos(t) * q, cen[1] + math.sin(t) * q), s); V.append(None if pt is None else tuple(pt + nn * o))
            for j in range(3):
                for i in range(m):
                    e = [j * m + i, j * m + (i + 1) % m, (j + 1) * m + (i + 1) % m, (j + 1) * m + i]
                    if any(V[i_] is None for i_ in e): continue
                    T += [(e[0], e[1], e[2]), (e[0], e[2], e[3])] if s < 0 else [(e[0], e[2], e[1]), (e[0], e[3], e[2])]
            nv = [v if v is not None else (0, 0, 0) for v in V]
            if T: a_, b_, c_ = (Vector(nv[q]) for q in T[-1]); T = T if (b_ - a_).cross(c_ - a_).x * s > 0 else [q[::-1] for q in T]; P.raw(mat, nv, T)
        P.raw("lens", *S.patch(poly, "x", s, .024, .02, .026, bulge * .4, lim=5))
    else: P.raw(mat, *S.patch([tuple(cen + (np.array(p) - cen) * .96) for p in poly], "x", s, .010, .02, .014, bulge * .5, lim=5))
def grille(P, S, poly, s, bars, mat="chrome", vertical=0, frame="chrome"):
    P.raw("black", *S.patch(poly, "x", s, .005, .025, .01, lim=5)); z0, z1 = min(p[0] for p in poly), max(p[0] for p in poly); y0, y1 = min(p[1] for p in poly), max(p[1] for p in poly)
    for k in range(bars):
        y = y0 + (y1 - y0) * (k + .5) / bars; hh = (y1 - y0) / bars * .22; pts = []
        for z in np.linspace(z0 + .02, z1 - .02, 11): q, _ = S.hit("x", (z, y), s); pts.append((q.x + s * .008, y, z))
        P.raw(mat, *tube(pts, hh, 5))
    for k in range(vertical): z = z0 + (z1 - z0) * (k + .5) / vertical; pts = [(S.hit("x", (z, y), s)[0].x + s * .012, y, z) for y in (y0 + .01, (y0 + y1) / 2, y1 - .01)]; P.raw(mat, *tube(pts, .006, 5))
    pts = [S.hit("x", p, s)[0] for p in poly]; P.raw(frame, *tube([(q.x + s * .008, q.y, q.z) for q in pts if q is not None], .010, 6, True))
def bumper(P, S, s, y0, y1, w_at, x, mat, off=.035, wrap=.42, W=0):
    """one strip: along the flank, round the corner, across the nose and back"""
    y = (y0 + y1) / 2; wx = CUR["wx"][1 if s > 0 else 0]; lim = CUR.get("arch", 1.17) * CUR["wr"] + .035; xe = max(x - wrap, wx + lim) if s > 0 else min(x + wrap, wx - lim); c = Vector((x - s * .75, y, 0)); O = []
    for t in np.linspace(-1.45, 1.45, 90):
        d = Vector((s * math.cos(t), 0, math.sin(t))); h = S.t.ray_cast(c + d * 6, -d)
        if h[0] is not None and (h[0].x - xe) * s >= 0: O.append(Vector((h[0].x, h[0].z)))
    O = [O[0]] + [(O[i - 1] + O[i] * 2 + O[i + 1]) / 4 for i in range(1, len(O) - 1)] + [O[-1]]; prof = ((y0, -.04), (y0 + .006, off * .55), (y0 + .022, off * .92), (y, off), (y1 - .022, off * .92), (y1 - .004, off * .55), (y1 + .002, -.04)); n = len(prof); V, T = [], []
    for i, p in enumerate(O):
        g = (O[min(i + 1, len(O) - 1)] - O[max(i - 1, 0)]).normalized(); nn = Vector((g.y, -g.x)); nn = nn if (p - Vector((c.x, 0))).dot(nn) > 0 else -nn; end = min(1, min(i, len(O) - 1 - i) / 2.5)
        for yy, o in prof: q = p + nn * (o * end if o > 0 else o); V.append((q.x, y + (yy - y) * (.9 + .1 * end), q.y))
    for i in range(len(O) - 1):
        for j in range(n - 1): a, b, e, f = i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j; T += [(a, b, e), (a, e, f)]
    k = len(O) // 2 * n + 2; t = [q for q in T if k in q][0]; a, b, e = (Vector(V[q]) for q in t); T = T if (b - a).cross(e - a).x * s > 0 else [q[::-1] for q in T]; P.raw(mat, V, T, 50)
