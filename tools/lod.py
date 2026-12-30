"""Lighter copies of heavy models for the distance: assets/<name>.mdl -> assets/<name>_lo.mdl
usage: python lod.py ratio name..."""
import sys, os, struct, numpy as np, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl
VT = np.dtype([("p", "<f4", 3), ("n", "<i2", 4), ("uv", "<f4", 2), ("c", "u1", 4)])
def read(name):
    b = open(f"{mdl.OUT}/{name}.mdl", "rb").read(); nv, ni, np_ = struct.unpack("<III", b[4:16]); o = 16; P = []
    for i in range(np_): P.append((b[o:o + 24].split(b"\0")[0].decode(),) + struct.unpack("<II", b[o + 24:o + 32])); o += 32
    V = np.frombuffer(b, VT, nv, o); return V, np.frombuffer(b, "<u2", ni, o + nv * 32).astype(int), P
def lod(name, ratio):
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
    with open(f"{mdl.OUT}/{name}_lo.mdl", "wb") as f:
        f.write(b"MDL1" + struct.pack("<III", len(A), len(IB), len(PP)))
        for m, s, c in PP: f.write(m.encode()[:23].ljust(24, b"\0") + struct.pack("<II", s, c))
        f.write(mdl.vbytes(A[:, :12], A[:, 12])); f.write(IB.astype("<u2").tobytes())
    print(f"{name}: {len(V)} -> {len(A)} verts, {len(I) // 3} -> {len(IB) // 3} tris")
if __name__ == "__main__":
    for n in sys.argv[2:]: lod(n, float(sys.argv[1]))
