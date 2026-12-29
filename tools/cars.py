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
def cyl(c, axis, r, L, seg=24, r2=None, cap=True):
    r2 = r if r2 is None else r2; V, T = [], []; ax = {"x": 0, "y": 1, "z": 2}[axis]; u, v = [(1, 2), (2, 0), (0, 1)][ax]
    for s, rr in ((-.5, r), (.5, r2)):
        for i in range(seg): a = 2 * math.pi * i / seg; p = [0, 0, 0]; p[ax] = s * L; p[u] = math.cos(a) * rr; p[v] = math.sin(a) * rr; V.append([p[k] + c[k] for k in range(3)])
    for i in range(seg): j = (i + 1) % seg; T += [(i, j, seg + j), (i, seg + j, seg + i)]
    if cap: T += [(0, i + 1, i) for i in range(1, seg - 1)] + [(seg, seg + i, seg + i + 1) for i in range(1, seg - 1)]
    return V, T
def lathe(c, axis, prof, seg=28, a0=0, a1=2 * math.pi):
    """prof: (radius, along-axis) list"""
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
    def patch(s, poly, axis, side, off=.004, step=.05, depth=.02, bulge=0):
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
            a, b, c = f[0], f[1], f[2]; nrm = (V[b] - V[a]).cross(V[c] - V[a]); d = {"z": nrm.z, "x": nrm.x, "y": nrm.y}[axis] * side; T.append((a, b, c) if d > 0 else (a, c, b))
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
    def seam(s, path, axis, side, w=.006, off=.0015, step=.04):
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
def rail(poly2, z): return [(p[0], p[1], z) for p in poly2]
# ------------------------------------------------------------------ wheels
def wheel(name, r, w, style, rim=.64):
    P = Parts(); h = w / 2; R = r * rim
    pr = [(R * .97, -h * .86), (R * 1.04, -h * .98), (r * .82, -h * 1.06), (r * .93, -h * .98), (r * .985, -h * .8), (r, -h * .55), (r, h * .55), (r * .985, h * .8), (r * .93, h * .98), (r * .82, h * 1.06), (R * 1.04, h * .98), (R * .97, h * .86)]
    P.raw("rubber", *lathe((0, 0, 0), "z", pr, 40), 50)
    for k in range(40):      # tread blocks
        a = 2 * math.pi * k / 40
        for s in (-1, 1):
            V, T = rbox((r * .985, -.018 * r / .33, s * h * .32 - h * .2), (r * 1.012, .018 * r / .33, s * h * .32 + h * .2), 0); c, q = math.cos(a + s * .04), math.sin(a + s * .04); P.raw("rubber", [(x * c - y * q, x * q + y * c, z) for x, y, z in V], T, 20)
    metal = {"steel": "white", "alloy": "alloy", "sport": "alloy", "van": "steel", "buggy": "yellow", "plain": "steel"}[style]
    P.raw(metal, *lathe((0, 0, 0), "z", [(R * .97, h * .86), (R * 1.0, h * .9), (R * .95, h * .8), (R * .9, h * .3), (R * .86, -h * .5), (R * .97, -h * .86)], 40), 40)
    P.raw("darkmetal", *cyl((0, 0, -h * .1), "z", R * .62, h * .25, 28), 30)
    if style in ("alloy", "sport"):
        n = 5 if style == "alloy" else 10
        for k in range(n):
            a = 2 * math.pi * k / n
            for tw in ((-.13, .13) if style == "alloy" else (0,)):
                w0, w1 = (.085, .07) if style == "alloy" else (.075, .05); V, T = [], []; prof = [(R * .12, h * .62), (R * .5, h * .66), (R * .93, h * .8)]
                for i, (q, z) in enumerate(prof): ww = R * (w0 + (w1 - w0) * i / 2); off = tw * q * .9; V += [(q, off - ww, z - h * .22), (q, off - ww * .7, z), (q, off + ww * .7, z), (q, off + ww, z - h * .22)]
                for i in range(2):
                    for j in range(3): a0, b0 = i * 4 + j, i * 4 + j + 1; T += [(a0, a0 + 4, b0 + 4), (a0, b0 + 4, b0)]
                c, q = math.cos(a), math.sin(a); P.raw(metal, [(x * c - y * q, x * q + y * c, z) for x, y, z in V], T, 35)
        P.raw(metal, *lathe((0, 0, 0), "z", [(0, h * .72), (R * .13, h * .7), (R * .17, h * .62), (R * .2, h * .4)][::-1], 20), 40)
        for k in range(5): a = 2 * math.pi * (k + .5) / 5; P.raw("chrome", *cyl((math.cos(a) * R * .24, math.sin(a) * R * .24, h * .6), "z", R * .03, h * .1, 6), 20)
    else:
        P.raw(metal, *lathe((0, 0, 0), "z", [(0, h * .55), (R * .2, h * .55), (R * .26, h * .42), (R * .5, h * .34), (R * .7, h * .5), (R * .9, h * .42)][::-1], 32), 45)
        for k in range(8): a = 2 * math.pi * k / 8; P.raw("black", *cyl((math.cos(a) * R * .74, math.sin(a) * R * .74, h * .44), "z", R * .07, h * .14, 10), 20)
        P.raw("chrome", *lathe((0, 0, 0), "z", [(0, h * .74), (R * .12, h * .72), (R * .17, h * .56), (R * .18, h * .4)][::-1], 18), 45)
        for k in range(5): a = 2 * math.pi * k / 5; P.raw("chrome", *cyl((math.cos(a) * R * .36, math.sin(a) * R * .36, h * .44), "z", R * .04, h * .12, 6), 20)
    write_mdl(name, P.d, ao=lambda V, N: np.clip(.45 + .55 * (V[:, 2] / h * .5 + .5), .4, 1))
# ------------------------------------------------------------------ road cars
def seat(P, x, z, y, w=.48, mat="seat"):
    P.raw(mat, *rbox((x - .26, y, z - w / 2), (x + .26, y + .16, z + w / 2), .05, 3)); V, T = rbox((-.07, 0, -w / 2), (.07, .56, w / 2), .05, 3); a = .28; P.raw(mat, [(x - .24 + p[0] * math.cos(a) - p[1] * math.sin(a), y + .1 + p[0] * math.sin(a) + p[1] * math.cos(a), z + p[2]) for p in V], T)
    V, T = rbox((-.05, 0, -.13), (.05, .17, .13), .04, 3); P.raw(mat, [(x - .41 + p[0], y + .66 + p[1], z + p[2]) for p in V], T)
def steering(P, x, y, z, r=.185):
    a = .45; ring = [(x - math.sin(a) * math.sin(t) * r, y + math.cos(a) * math.sin(t) * r, z + math.cos(t) * r) for t in np.linspace(0, 2 * math.pi, 28, endpoint=False)]; P.raw("trim", *tube(ring, .014, 6, True)); P.raw("trim", *tube([(x, y, z), (x + .3, y - .16, z)], .025, 8)); P.raw("trim", *tube([(x, y, z - r), (x, y, z + r)], .014, 6))
def road_car(name, c):
    """c: dict of design numbers"""
    P = Parts(); L0, L1 = c["x0"], c["x1"]; W = c["hw"]; wx = c["wx"]; wr = c["wr"]; sill = c.get("sill", .24); belt, top, plan = c["belt"], c["roof"], c["plan"]; rb, rf = c["base"]   # cabin base from rear glass foot to windscreen foot
    def w_at(x): return W * interp(plan, x)
    def ring(x):
        yb = interp(belt, x); w = w_at(x); s = sill + interp(c.get("under", [(L0, .14), (L0 + .5, 0), (L1 - .5, 0), (L1, .1)]), x); cr = interp(c.get("crown", [(L0, .02), (L1, .03)]), x); sh = c.get("shoulder", .05); mid = s + (yb - s) * .52; r = []
        side = [(s, w * .90), (s + .04, w * .955), (s + .16, w * .985), (mid - .03, w), (mid + .04, w * 1.0), (yb - .14, w * .985), (yb - .075, w * .968), (yb - .025, w * .93), (yb, w * .885)]; topc = [(yb + cr * .55, w * .62), (yb + cr * .9, w * .32), (yb + cr, 0)]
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
                V.append((x - (inset * 1.2 if u > .5 else -inset * 1.2) * (abs(2 * u - 1)), y, zz))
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
    g = c.get("pillar", .07); yb = lambda x: interp(belt, x) + .012; yt = lambda x: interp(top, x) - c.get("rail", .055)
    def side_line(u, v): xb = rb + (rf - rb) * u; xt = tr + (tf - tr) * u; y0, y1 = yb(xb), yt(xt); return (xb + (xt - xb) * (v * (y1 - y0) + .06) / (interp(top, xt) - interp(belt, xb) + .05), y0 + (y1 - y0) * v)
    Lc = rf - rb; pw = g / Lc; cuts = c["windows"]; sides = []
    for a, b in cuts:
        pts = [side_line(a + (b - a) * t, 0) for t in np.linspace(0, 1, 6)] + [side_line(b + (a - b) * t, 1) for t in np.linspace(0, 1, 6)]; sides.append(rounded([pts[0], pts[5], pts[6], pts[11]], .045) if len(cuts) > 9 else rounded([pts[0], pts[2], pts[5], pts[6], pts[8], pts[11]], .04))
    for poly in sides: boolean(cabin, prism(poly, "z", -2, 2))
    # front and rear glass, cut along x
    def end_poly(u, y0m, y1m, inn):
        xb = rb if u == 0 else rf; xt = tr if u == 0 else tf; y0, y1 = interp(belt, xb) + y0m, interp(top, xt) - y1m; w0, w1 = w_at(xb) * cw - inn, W * tw - inn + .012; return rounded([(-w0, y0), (w0, y0), (w1, y1), (-w1, y1)], .06)
    front = end_poly(1, .02, .035, .075); rear = end_poly(0, .03, .05, .085); xm = (tr + tf) / 2
    inner = cab(.035); boolean(cabin, inner)
    boolean(cabin, prism(front, "x", xm, rf + 1)); 
    if c.get("rearglass", 1): boolean(cabin, prism(rear, "x", rb - 1, xm))
    # wheel openings and cockpit tub
    for x in wx:
        a = c.get("arch", 1.17) * wr; arch = [(x + math.cos(t) * a, max(-.2, wr + math.sin(t) * a * 1.02)) for t in np.linspace(-.45, math.pi + .45, 30)]
        for s in (-1, 1): boolean(body, prism(arch, "z", s * (W - .27), s * (W + .4)))
    tub = [(rb + .12, sill + .12), (rf - .12, sill + .12), (rf - .16, 3), (rb + .16, 3)]; full = new_obj("t", [], []); bpy.data.objects.remove(full); solid_s = Surf(body); boolean(body, prism(tub, "z", -(W * .80), W * .80))
    if c.get("bed"): b0, b1 = c["bed"]; boolean(body, prism([(b0, c.get("bedfloor", .62)), (b1, c.get("bedfloor", .62)), (b1, 3), (b0, 3)], "z", -(W * .84), W * .84))
    P.add("paint", body, 38, True); P.add("paint", cabin, 38, True); S = Surf(body); SC = Surf(solidc)
    # glass a few millimetres inside the openings
    for poly in sides:
        for s in (-1, 1): P.raw("glass", *SC.patch([(p[0], p[1]) for p in poly], "z", s, -.008, .12, 0))
        cen = np.mean(poly, 0); big = [tuple(np.array(p) + (np.array(p) - cen) / (np.linalg.norm(np.array(p) - cen) + 1e-6) * .016) for p in poly]
        for s in (-1, 1): Q = [SC.hit("z", p, s) for p in big]; P.raw("trim" if not c.get("chrome") else "chrome", *tube([tuple(h + nn * .001) for h, nn in Q if h is not None], .008, 5, True))
    P.raw("glass", *SC.patch(front, "x", 1, -.006, .14, 0))
    if c.get("rearglass", 1): P.raw("glass", *SC.patch(rear, "x", -1, -.006, .14, 0))
    for poly, s in ((front, 1), (rear, -1)):
        if s < 0 and not c.get("rearglass", 1): continue
        Q = [SC.hit("x", p, s) for p in poly]; P.raw("trim", *tube([tuple(h + nn * .002) for h, nn in Q if h is not None], .011, 5, True))
    # wipers
    for z in (-.42, .12): a = SC.hit("x", (z, front[0][1] + .05), 1)[0]; b = SC.hit("x", (z + .46, front[0][1] + .14), 1)[0]; P.raw("trim", *tube([tuple(a + Vector((.02, .005, 0))), tuple(b + Vector((.014, .006, 0)))], .007, 5))
    # shut lines
    ys = sill + .07; doors = c["doors"]
    for x0, x1, sl in doors:
        top_ = lambda x: interp(belt, x) - .012; path = [(x0 + sl, top_(x0 + sl)), (x0, ys + .25), (x0 + .02, ys), (x1 - .02, ys), (x1, ys + .25), (x1 + c.get("fslant", 0), top_(x1))]; path = rounded_path(path, .06)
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
    for s in (-1, 1): P.raw("trim", *S.patch([(wx[0] + wr * 1.25, sill + .03), (wx[1] - wr * 1.25, sill + .03), (wx[1] - wr * 1.25, sill + .1), (wx[0] + wr * 1.25, sill + .1)], "z", s, .006, .2, .01))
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
        for s in (-1, 1): V, T = lathe((x, wr, s * (W - .16)), "z", [(wr * 1.2, .13), (wr * 1.2, -.11), (0, -.11)] if s > 0 else [(wr * 1.2, -.13), (wr * 1.2, .11), (0, .11)], 20, -.12, math.pi + .12); T = [t[::-1] for t in T] if s < 0 else T; P.raw("black", V, T); P.raw("black", V, [t[::-1] for t in T])
    P.raw("black", *rbox((L0 + .25, sill - .06, -W * .72), (L1 - .25, sill + .02, W * .72), .03)); P.raw("darkmetal", *cyl((L0 + .12, sill - .02, -W * .55), "x", .03, .34, 12)); P.raw("darkmetal", *cyl((L0 + .55, sill - .06, -W * .5), "x", .08, .5, 12))
    # mirrors
    mx = rf - .16 + c.get("mirx", 0); my = interp(belt, mx) + .1
    for s in (-1, 1): zz = w_at(mx) * cw + .1; P.raw(c.get("mirror", "paint"), *rbox((mx - .05, my - .06, s * zz), (mx + .07, my + .07, s * (zz + .17)), .035, 3)); P.raw("chrome", *rbox((mx - .054, my - .045, s * (zz + .015)), (mx - .049, my + .055, s * (zz + .155)), .0)); P.raw("trim", *tube([(mx, my - .06, s * (zz - .1)), (mx + .01, my - .02, s * (zz + .02))], .018, 6))
    # interior
    fl = sill + .13; P.raw("interior", *rbox((rf - .55, fl + .32, -W * .74), (rf - .12, interp(belt, rf - .3) - .01, W * .74), .05, 3)); P.raw("interior", *rbox((rb + .2, fl - .01, -W * .76), (rf - .3, fl + .04, W * .76), .01)); dx = c.get("drv", .1); steering(P, dx + .42, interp(belt, dx) + .0, -.38 if False else -.37)
    for z in (-.37, .37): seat(P, dx, z, fl + c.get("seath", .06))
    if c.get("rearseat", 1): P.raw("seat", *rbox((rb + .35, fl + .08, -W * .7), (rb + .85, fl + .27, W * .7), .05, 3)); P.raw("seat", *rbox((rb + .28, fl + .2, -W * .7), (rb + .42, fl + .72, W * .7), .05, 3))
    for o in (body, cabin, solidc): bpy.data.objects.remove(o)
    write_mdl(name, P.d); return P
def rounded_path(p, r, seg=4):
    out = [p[0]]
    for i in range(1, len(p) - 1):
        p0, p1, p2 = Vector(p[i - 1]), Vector(p[i]), Vector(p[i + 1]); a, b = p0 - p1, p2 - p1; q = min(r, a.length * .45, b.length * .45); a.normalize(); b.normalize(); s, e = p1 + a * q, p1 + b * q; out += [tuple((1 - t) ** 2 * s + 2 * t * (1 - t) * p1 + t * t * e) for t in np.linspace(0, 1, seg + 1)]
    return out + [p[-1]]
def box_xy(z0, z1, y0, y1, r=.03): return rounded([(z0, y0), (z1, y0), (z1, y1), (z0, y1)], r)
def plate(P, S, y, s, off=0, w=.24, h=.055):
    q, nn = S.hit("x", (0, y), s); x = q.x + s * (.012 + off); P.raw("trim", *rbox((x - .012, y - h - .01, -w - .01), (x + .012, y + h + .01, w + .01), .004)); P.raw("plate", *rbox((x, y - h, -w), (x + s * .016, y + h, w), .002)); x += s * .008
    for k in range(6): z = -w * .72 + k * w * .29; P.raw("black", *rbox((x + s * .008, y - h * .5, z - .012), (x + s * .0105, y + h * .5, z + .012), 0))
def lamp(P, S, poly, s, mat="headlight", depth=.05, bulge=.02, inner=True):
    P.raw("black", *S.patch(poly, "x", s, .001, .05, .01)); cen = np.mean(poly, 0)
    if inner:
        P.raw("chrome", *S.patch([tuple(cen + (np.array(p) - cen) * .93) for p in poly], "x", s, .003, .05, .004)); w = max(p[0] for p in poly) - min(p[0] for p in poly); h = max(p[1] for p in poly) - min(p[1] for p in poly); n = max(1, min(2, round(w / h / .9))); r = min(h * .4, w / n * .42)
        for k in range(n):
            z = cen[0] + (k - (n - 1) / 2) * w / n * .92; q, _ = S.hit("x", (z, cen[1]), s)
            if q is not None: V, T = lathe((q.x + s * .012, cen[1], z), "x", [(0, .012 * s), (r * .55, .009 * s), (r * .8, 0), (r, -.004 * s)], 20); P.raw(mat, V, T if s < 0 else [t[::-1] for t in T])
        P.raw("lens", *S.patch(poly, "x", s, .016, .05, .02, bulge * .4))
    else: P.raw(mat, *S.patch([tuple(cen + (np.array(p) - cen) * .96) for p in poly], "x", s, .006, .05, .012, bulge * .5))
def grille(P, S, poly, s, bars, mat="chrome", vertical=0, frame="chrome"):
    P.raw("black", *S.patch(poly, "x", s, .003, .06, .01)); z0, z1 = min(p[0] for p in poly), max(p[0] for p in poly); y0, y1 = min(p[1] for p in poly), max(p[1] for p in poly)
    for k in range(bars):
        y = y0 + (y1 - y0) * (k + .5) / bars; hh = (y1 - y0) / bars * .22; pts = []
        for z in np.linspace(z0 + .02, z1 - .02, 11): q, _ = S.hit("x", (z, y), s); pts.append((q.x + s * .008, y, z))
        P.raw(mat, *tube(pts, hh, 5))
    for k in range(vertical): z = z0 + (z1 - z0) * (k + .5) / vertical; pts = [(S.hit("x", (z, y), s)[0].x + s * .012, y, z) for y in (y0 + .01, (y0 + y1) / 2, y1 - .01)]; P.raw(mat, *tube(pts, .006, 5))
    pts = [S.hit("x", p, s)[0] for p in poly]; P.raw(frame, *tube([(q.x + s * .008, q.y, q.z) for q in pts if q is not None], .010, 6, True))
def bumper(P, S, s, y0, y1, w_at, x, mat, off=.035, wrap=.42, W=0):
    """wrap-round bumper bar"""
    V, T = [], []; zs = np.linspace(-1, 1, 25); Wm = w_at(x); n = 6
    for u in zs:
        z = u * (Wm + .02); q, _ = S.hit("x", (max(-Wm * .9, min(Wm * .9, z)), (y0 + y1) / 2), s); xx = q.x - s * max(0, abs(u) - .86) * 1.6
        for y, o in ((y0, -.03), (y0 + .015, off * .75), ((y0 + y1) / 2 - .01, off), (y1 - .02, off * .9), (y1, off * .4), (y1 + .004, -.04)): V.append((xx + s * o, y, z))
    for i in range(len(zs) - 1):
        for j in range(n - 1): a, b, c, d = i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j; T += [(a, b, c), (a, c, d)] if s > 0 else [(a, c, b), (a, d, c)]
    P.raw(mat, V, T, 45)
    for u in (-1, 1):      # side returns
        xa, xb = sorted((x - s * .015, x - s * wrap)); P.raw(mat, *S.patch(box_xy(xa, xb, y0 + .004, y1 - .004, .03), "z", u, .022, .07, .03))
