"""Lighter copies of heavy models for the distance: assets/<name>.mdl -> assets/<name>_lo.mdl
and the near copies for the PS3: assets/<name>.mdl -> assets/ps3/<name>.mdl
usage: python lod.py lo|ps3 ratio name...      (cars: ps3 .42, lo .16; moto dirt stuta buggy tractor: lo .35; the wheels come from carlist.py wheels_ps3 wheels_lo)
       python lod.py leaves keep grow name...   (trees: fewer, larger leaf cards)"""
import sys, os, struct, numpy as np, bpy, bmesh
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl
from mathutils import Vector
from mathutils.bvhtree import BVHTree
VT = np.dtype([("p", "<f4", 3), ("n", "<i2", 4), ("uv", "<f4", 2), ("c", "u1", 4)])
def read(name):
    b = open(f"{mdl.OUT}/{name}.mdl", "rb").read(); nv, ni, np_ = struct.unpack("<III", b[4:16]); o = 16; P = []
    for i in range(np_): P.append((b[o:o + 24].split(b"\0")[0].decode(),) + struct.unpack("<II", b[o + 24:o + 32])); o += 32
    V = np.frombuffer(b, VT, nv, o); return V, np.frombuffer(b, "<u2", ni, o + nv * 32).astype(int), P
def refit(P, T, a, X, idx):
    """vertex shade of the new triangles that comes nearest to the shade a of the old surface (P, T) everywhere, not only at the corners: one dark corner must not draw a dark streak over a long triangle.
    X: corners of the new triangles (n, 3, 3), idx: shared vertex of each corner"""
    bv = BVHTree.FromPolygons(P.tolist(), T.tolist()); ar = np.linalg.norm(np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]), axis=1) / 2; nn = np.cross(X[:, 1] - X[:, 0], X[:, 2] - X[:, 0]); nn /= np.linalg.norm(nn, axis=1)[:, None] + 1e-12
    W, B, I, G = [], [], [], []
    for k in range(len(X)):
        m = 2 if ar[k] < 4e-5 else 3 if ar[k] < 4e-4 else 5 if ar[k] < 4e-3 else 9 if ar[k] < 4e-2 else 16; c = [((i + 1 / 3) / m, (j + 1 / 3) / m) for i in range(m) for j in range(m - i)]
        for u, v in c:
            w = (1 - u - v, u, v); q = Vector(X[k].T @ w); h = bv.find_nearest(q)
            t = T[h[2]]; A, b, d = P[t[0]], P[t[1]] - P[t[0]], P[t[2]] - P[t[0]]; e = np.array(h[0]) - A; bb, bd, dd, eb, ed = b @ b, b @ d, d @ d, e @ b, e @ d; z = bb * dd - bd * bd
            if z < 1e-18: continue
            f, g = (dd * eb - bd * ed) / z, (bb * ed - bd * eb) / z; W.append(w); I.append(idx[k]); B.append(a[t[0]] * (1 - f - g) + a[t[1]] * f + a[t[2]] * g); G.append(ar[k] / len(c))
    n = idx.max() + 1; W = np.array(W); I = np.array(I); B = np.clip(np.array(B), 0, 1); G = np.array(G); at = lambda r: np.bincount(I.reshape(-1), (W * (G * r)[:, None]).reshape(-1), n)
    s0 = np.bincount(I.reshape(-1), (W * G[:, None]).reshape(-1), n); x0 = at(B) / np.maximum(s0, 1e-12); lam = .03 * s0 + 1e-9; M = np.bincount(I.reshape(-1), (W * W * G[:, None]).reshape(-1), n) + lam      # conjugate gradients, held lightly to the local mean
    f = lambda x: at((W * x[I]).sum(1)) + lam * x; x = x0.copy(); r = at(B) + lam * x0 - f(x); z = r / M; p = z.copy(); rz = r @ z
    for _ in range(60):
        q = f(p); al = rz / (p @ q + 1e-30); x += al * p; r -= al * q; z = r / M; r2 = r @ z
        if r2 < 1e-12: break
        p = z + p * (r2 / rz); rz = r2
    return np.clip(x, .14, 1)
def plates(V, F, T, mat, names):
    """number plates are too thin to be thinned out (the white sheet falls behind its dark frame): plate and figures become single faces, a little further out"""
    out, drop = {}, np.zeros(len(T), bool)
    if "plate" not in names: return F, T, mat, out
    def pieces(sel):
        g = {}; [g.setdefault(int(v), int(v)) for v in F[sel].reshape(-1)]
        def top(v):
            while g[v] != v: v = g[v]
            return v
        for f in F[sel]: g[top(int(f[1]))] = top(int(f[0])); g[top(int(f[2]))] = top(int(f[0]))
        r = {}; [r.setdefault(top(int(F[k][0])), []).append(k) for k in sel]; return r.values()
    def quad(k, t, s, x):
        q = V["p"][T[t]].reshape(-1, 3); lo, hi = q.min(0), q.max(0); c = np.zeros((4, 13)); c[:, 0] = x; c[:, 1] = [lo[1], lo[1], hi[1], hi[1]]; c[:, 2] = [hi[2], lo[2], lo[2], hi[2]] if s > 0 else [lo[2], hi[2], hi[2], lo[2]]
        c[:, 3] = s; c[:, 6:8] = V["uv"][T[t[0], 0]]; c[:, 8:11] = V["c"][T[t[0], 0]][:3] / 255.; c[:, 12] = 1; out.setdefault(k, []).append(c); drop[t] = True
    ip = names.index("plate"); ib = names.index("black") if "black" in names else -1; dark = [(t, V["p"][T[t]].reshape(-1, 3)) for t in pieces(np.nonzero(mat == ib)[0])] if ib >= 0 else []
    for t in pieces(np.nonzero(mat == ip)[0]):
        q = V["p"][T[t]].reshape(-1, 3); lo, hi = q.min(0), q.max(0); s = 1 if lo[0] + hi[0] > 0 else -1; x = (hi if s > 0 else lo)[0]; quad(ip, t, s, x + s * .006)
        for u, d in dark:
            if (d.min(0) > lo - [.012, 0, 0]).all() and (d.max(0) < hi + [.012, 0, 0]).all(): quad(ib, u, s, x + s * .012)
    return F[~drop], T[~drop], mat[~drop], out
def lod(name, ratio, out):
    V, I, P = read(name); T = I.reshape(-1, 3); mat = np.zeros(len(T), int)
    for k, (_, s, c) in enumerate(P): mat[s // 3:(s + c) // 3] = k
    # one closed mesh again: points of the same place are welded, everything else stays on the corners
    _, ix, w = np.unique(np.round(V["p"], 4), axis=0, return_index=True, return_inverse=True); w = w.reshape(-1); F = w[T]
    ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); s = np.sort(F, axis=1); _, first = np.unique(s, axis=0, return_index=True); un = np.zeros(len(F), bool); un[first] = True
    # a sheet with two faces (mudguards, wheel wells) keeps both: the back gets points of its own
    odd = np.array([(f[0] > f[1]) ^ (f[1] > f[2]) ^ (f[0] > f[2]) for f in F]); _, f2 = np.unique(np.column_stack([s, odd]), axis=0, return_index=True); bk = np.zeros(len(F), bool); bk[f2] = True; bk &= ~un; F = F + bk[:, None] * len(ix); ix = np.concatenate([ix, ix]); ok &= un | bk; F, T, mat = F[ok], T[ok], mat[ok]
    F, T, mat, flat = plates(V, F, T, mat, [m[0] for m in P]) if ratio < .4 else (F, T, mat, {})
    u, F = np.unique(F, return_inverse=True); F = F.reshape(-1, 3); ix = ix[u]
    me = bpy.data.meshes.new(name); me.from_pydata(V["p"][ix].astype(float).tolist(), [], F.tolist()); me.polygons.foreach_set("material_index", mat.astype(np.int32))
    for m in P: me.materials.append(bpy.data.materials.new(m[0]))
    li = np.zeros(len(me.loops), int); me.loops.foreach_get("vertex_index", li); assert (li == F.reshape(-1)).all(); c = T.reshape(-1)
    uv = me.uv_layers.new(name="uv"); uv.data.foreach_set("uv", V["uv"][c].astype(np.float32).reshape(-1)); co = me.color_attributes.new("c", "FLOAT_COLOR", "CORNER"); co.data.foreach_set("color", (V["c"][c] / 255.).astype(np.float32).reshape(-1))
    # the cuts leave faces without area; thinned out they would open into sheets
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.dissolve_degenerate(bm, dist=2e-4, edges=bm.edges[:]); bmesh.ops.triangulate(bm, faces=bm.faces[:]); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); md = ob.modifiers.new("d", "DECIMATE"); md.ratio = ratio; md.use_collapse_triangulate = True
    e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); n = len(e.loops); p = np.zeros(len(e.vertices) * 3, np.float32); e.vertices.foreach_get("co", p); p = p.reshape(-1, 3)
    vi = np.zeros(n, int); e.loops.foreach_get("vertex_index", vi); u = np.zeros(n * 2, np.float32); e.uv_layers["uv"].data.foreach_get("uv", u); q = np.zeros(n * 4, np.float32); e.color_attributes["c"].data.foreach_get("color", q); mt = np.zeros(len(e.polygons), np.int32); e.polygons.foreach_get("material_index", mt); u = u.reshape(-1, 2); q = q.reshape(-1, 4)
    A, IB, PP, nv, ni = [], [], [], 0, 0
    for k, m in enumerate(P):
        f = np.nonzero(mt == k)[0]
        if k in flat:
            i = np.concatenate([np.array([0, 1, 2, 0, 2, 3]) + 4 * j for j in range(len(flat[k]))]); A.append(np.concatenate(flat[k])); IB.append(i + nv); PP.append((m[0], ni, len(i))); nv += len(A[-1]); ni += len(i)
        if not len(f): continue
        l = (f[:, None] * 3 + np.arange(3)).reshape(-1); X = p[vi[l]].astype(float); tri = np.arange(len(l)).reshape(-1, 3); T2, N = mdl.corner_normals(X, tri, 42); i = T2.reshape(-1)
        if not len(i): continue
        a = np.concatenate([X[i], N.reshape(-1, 3), u[l][i], q[l][i][:, :3], np.zeros((len(i), 1)), q[l][i][:, 3:]], 1)
        if P[k][0] not in ("glass", "lens"): _, w2 = np.unique(np.round(a[:, :6], 2 if ratio < .3 else 3), axis=0, return_inverse=True); o = V["p"][T[mat == k]].astype(float); a[:, 12] = refit(o.reshape(-1, 3), np.arange(len(o) * 3).reshape(-1, 3), V["c"][T[mat == k]][:, :, 3].reshape(-1) / 255., X[i].reshape(-1, 3, 3), w2.reshape(-1, 3))[w2.reshape(-1)]
        _, ix, inv = np.unique(np.round(a, 3), axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1); order = np.argsort(ix); rank = np.empty_like(order); rank[order] = np.arange(len(order))
        A.append(a[ix[order]]); IB.append(rank[inv] + nv); nv += len(ix); ni += len(i)
        if k in flat: PP[-1] = (m[0], PP[-1][1], PP[-1][2] + len(i))
        else: PP.append((m[0], ni - len(i), len(i)))
    A = np.concatenate(A); IB = np.concatenate(IB)
    with open(f"{mdl.OUT}/{out % name}.mdl", "wb") as f:
        f.write(b"MDL1" + struct.pack("<III", len(A), len(IB), len(PP)))
        for m, s, c in PP: f.write(m.encode()[:23].ljust(24, b"\0") + struct.pack("<II", s, c))
        f.write(mdl.vbytes(A[:, :12], A[:, 12])); f.write(IB.astype("<u2").tobytes())
    print(f"{name}: {len(V)} -> {len(A)} verts, {len(I) // 3} -> {len(IB) // 3} tris")
def leaves(name, keep, grow, out):
    """cards are loose pieces: keeps a share of them, each larger about its own middle; the trunk keeps its shape"""
    V, I, P = read(name); T = I.reshape(-1, 3); _, w = np.unique(np.round(V["p"], 4), axis=0, return_inverse=True); w = w.reshape(-1); rng = np.random.default_rng(5); N, J, Q, nv, ni = [], [], [], 0, 0
    for m, s, c in P:
        t = T[s // 3:(s + c) // 3]; g = np.arange(len(V))
        while 1:                                       # label the connected pieces
            a = g[t].min(1); h = g.copy(); np.minimum.at(h, t.reshape(-1), np.repeat(a, 3)); h = h[h]
            if (h == g).all(): break
            g = h
        lab = g[t[:, 0]]; ids, cnt = np.unique(lab, return_counts=True)
        if len(ids) > (6 if m == "fabric" else 30) and m != "bark":
            sel = set(rng.permutation(ids)[:max(6, int(len(ids) * keep))].tolist()); t = t[[l in sel for l in lab]]; v = V.copy()
            for l in sel: k = np.unique(t[g[t[:, 0]] == l]); mid = v["p"][k].mean(0); v["p"][k] = mid + (v["p"][k] - mid) * (1.1 if m == "fabric" else grow)
        else: v = V
        u, inv = np.unique(t.reshape(-1), return_inverse=True); N.append(v[u]); J.append(inv.reshape(-1) + nv); Q.append((m, ni, len(inv.reshape(-1)))); nv += len(u); ni += Q[-1][2]
    N = np.concatenate(N); J = np.concatenate(J)
    with open(f"{mdl.OUT}/{out % name}.mdl", "wb") as f:
        f.write(b"MDL1" + struct.pack("<III", len(N), len(J), len(Q)))
        for m, s, c in Q: f.write(m.encode()[:23].ljust(24, b"\0") + struct.pack("<II", s, c))
        f.write(N.tobytes()); f.write(J.astype("<u2").tobytes())
    print(f"{name}: {len(T)} -> {len(J) // 3} tris", [q[0] for q in Q])
if __name__ == "__main__":
    a = sys.argv; os.makedirs(mdl.OUT + "/ps3", exist_ok=True); out = {"lo": "%s_lo", "ps3": "ps3/%s"}
    if a[1] == "leaves":
        for n in a[4:]: leaves(n, float(a[2]), float(a[3]), "%s_lo")
    else:
        for n in a[3:]: lod(n, float(a[2]), out[a[1]])
