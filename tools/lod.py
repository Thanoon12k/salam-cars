"""Lighter copies of heavy models for the distance: assets/<name>.mdl -> assets/<name>_lo.mdl
and the near copies for the PS3: assets/<name>.mdl -> assets/ps3/<name>.mdl
usage: python lod.py lo|ps3 ratio name...      python lod.py leaves keep grow name...   (trees: fewer, larger leaf cards)"""
import sys, os, struct, numpy as np, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl
VT = np.dtype([("p", "<f4", 3), ("n", "<i2", 4), ("uv", "<f4", 2), ("c", "u1", 4)])
def read(name):
    b = open(f"{mdl.OUT}/{name}.mdl", "rb").read(); nv, ni, np_ = struct.unpack("<III", b[4:16]); o = 16; P = []
    for i in range(np_): P.append((b[o:o + 24].split(b"\0")[0].decode(),) + struct.unpack("<II", b[o + 24:o + 32])); o += 32
    V = np.frombuffer(b, VT, nv, o); return V, np.frombuffer(b, "<u2", ni, o + nv * 32).astype(int), P
def lod(name, ratio, out):
    V, I, P = read(name); T = I.reshape(-1, 3); mat = np.zeros(len(T), int)
    for k, (_, s, c) in enumerate(P): mat[s // 3:(s + c) // 3] = k
    # one closed mesh again: points of the same place are welded, everything else stays on the corners
    _, ix, w = np.unique(np.round(V["p"], 4), axis=0, return_index=True, return_inverse=True); w = w.reshape(-1); F = w[T]
    ok = (F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2]); s = np.sort(F, axis=1); _, first = np.unique(s, axis=0, return_index=True); un = np.zeros(len(F), bool); un[first] = True; ok &= un; F, T, mat = F[ok], T[ok], mat[ok]
    me = bpy.data.meshes.new(name); me.from_pydata(V["p"][ix].astype(float).tolist(), [], F.tolist()); me.polygons.foreach_set("material_index", mat.astype(np.int32))
    for m in P: me.materials.append(bpy.data.materials.new(m[0]))
    li = np.zeros(len(me.loops), int); me.loops.foreach_get("vertex_index", li); assert (li == F.reshape(-1)).all(); c = T.reshape(-1)
    uv = me.uv_layers.new(name="uv"); uv.data.foreach_set("uv", V["uv"][c].astype(np.float32).reshape(-1)); co = me.color_attributes.new("c", "FLOAT_COLOR", "CORNER"); co.data.foreach_set("color", (V["c"][c] / 255.).astype(np.float32).reshape(-1))
    ob = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(ob); md = ob.modifiers.new("d", "DECIMATE"); md.ratio = ratio; md.use_collapse_triangulate = True
    e = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); n = len(e.loops); p = np.zeros(len(e.vertices) * 3, np.float32); e.vertices.foreach_get("co", p); p = p.reshape(-1, 3)
    vi = np.zeros(n, int); e.loops.foreach_get("vertex_index", vi); u = np.zeros(n * 2, np.float32); e.uv_layers["uv"].data.foreach_get("uv", u); q = np.zeros(n * 4, np.float32); e.color_attributes["c"].data.foreach_get("color", q); mt = np.zeros(len(e.polygons), np.int32); e.polygons.foreach_get("material_index", mt); u = u.reshape(-1, 2); q = q.reshape(-1, 4)
    A, IB, PP, nv, ni = [], [], [], 0, 0
    for k, m in enumerate(P):
        f = np.nonzero(mt == k)[0]
        if not len(f): continue
        l = (f[:, None] * 3 + np.arange(3)).reshape(-1); X = p[vi[l]].astype(float); tri = np.arange(len(l)).reshape(-1, 3); T2, N = mdl.corner_normals(X, tri, 42); i = T2.reshape(-1)
        if not len(i): continue
        a = np.concatenate([X[i], N.reshape(-1, 3), u[l][i], q[l][i][:, :3], np.zeros((len(i), 1)), q[l][i][:, 3:]], 1); _, ix, inv = np.unique(np.round(a, 3), axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1); order = np.argsort(ix); rank = np.empty_like(order); rank[order] = np.arange(len(order))
        A.append(a[ix[order]]); IB.append(rank[inv] + nv); PP.append((m[0], ni, len(i))); nv += len(ix); ni += len(i)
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
