"""Mesh finishing shared by the modellers: smoothing by angle, ambient occlusion, vertex welding, MDL1/ANM1 output."""
import os, struct, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
DIRS = None
def hemi(n=28):
    i = np.arange(n) + .5; ph = np.arccos(1 - i / n * .96); th = np.pi * (1 + 5 ** .5) * i; return np.stack([np.cos(th) * np.sin(ph), np.sin(th) * np.sin(ph), np.cos(ph)], 1), np.cos(ph)
def corner_normals(V, T, ang):
    a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]; fn = np.cross(b - a, c - a); ar = np.linalg.norm(fn, axis=1); ok = ar > 1e-12; T = T[ok]; fn = fn[ok] / ar[ok, None]; ar = ar[ok]
    _, w = np.unique(np.round(V, 5), axis=0, return_inverse=True); w = w.reshape(-1); W = w[T]; m = len(T); P = V[T]
    e = lambda i, j: (P[:, j] - P[:, i]) / (np.linalg.norm(P[:, j] - P[:, i], axis=1)[:, None] + 1e-12)
    an = np.stack([np.arccos(np.clip((e(0, 1) * e(0, 2)).sum(1), -1, 1)), np.arccos(np.clip((e(1, 2) * e(1, 0)).sum(1), -1, 1)), np.arccos(np.clip((e(2, 0) * e(2, 1)).sum(1), -1, 1))], 1)
    wt = (an * (ar[:, None] ** .5)).reshape(-1); vid = W.reshape(-1); fid = np.repeat(np.arange(m), 3); order = np.argsort(vid, kind="stable"); sv = vid[order]; st = np.searchsorted(sv, np.arange(w.max() + 2)); CN = np.zeros((m * 3, 3)); ct = np.cos(np.radians(ang))
    for v in range(w.max() + 1):
        s = order[st[v]:st[v + 1]]
        if not len(s): continue
        N = fn[fid[s]]; D = N @ N.T > ct; CN[s] = (D * wt[s][None, :]) @ N
    CN /= np.linalg.norm(CN, axis=1)[:, None] + 1e-12; return T, CN.reshape(m, 3, 3)
def ao_bake(P, N, tris, dist=1.2, ground=True, rays=28, bias=.006):
    H, _ = hemi(rays); V, F, o = [], [], 0
    for v, t in tris: V.append(v); F.append(t + o); o += len(v)
    V = np.concatenate(V); F = np.concatenate(F); bv = BVHTree.FromPolygons([tuple(p) for p in V], [tuple(map(int, f)) for f in F]); up = np.where(np.abs(N[:, 1:2]) < .9, [[0, 1, 0]], [[1, 0, 0]]); X = np.cross(up, N); X /= np.linalg.norm(X, axis=1)[:, None]; Y = np.cross(N, X); out = np.ones(len(P))
    for i in range(len(P)):
        D = H[:, 0:1] * X[i] + H[:, 1:2] * Y[i] + H[:, 2:3] * N[i]; o = P[i] + N[i] * bias; k = 0.
        ov = Vector(o)
        for d in D:
            h = bv.ray_cast(ov, Vector(d), dist)
            if h[0] is not None: k += 1 - .5 * h[3] / dist
            elif ground and d[1] < 0 and o[1] + d[1] * dist < 0: k += .45 * (1 - (o[1] / max(-d[1], 1e-3)) / dist)
        out[i] = 1 - k / len(D)
    return out
def build(d, ao=None, aodist=1.2, ground=True, occl=None, flip_uv=False, skip_ao=("glass", "lens"), aorays=28):
    """d: material -> [(V, T, smooth[, uv[, col[, wind]]])]; uv, col and wind per vertex"""
    parts, tris, VB, IB = [], [], [], []; nv = 0; PP = []
    for mat, L in d.items():
        for e in L:
            V, T = np.asarray(e[0], float), np.asarray(e[1], int)
            if len(T) and mat not in skip_ao and not (len(e) > 5 and e[5] is not None): tris.append((V, T))
    for mat, L in d.items():
        first = sum(len(i) for i in IB); acc = []
        for e in L:
            V, T, sm = np.asarray(e[0], float), np.asarray(e[1], int), e[2]
            if not len(T): continue
            uv = np.asarray(e[3], float) if len(e) > 3 and e[3] is not None else V[:, [0, 1]] + V[:, [2, 2]] * [.31, .17]; col = np.asarray(e[4], float) if len(e) > 4 and e[4] is not None else np.ones((len(V), 3)); wind = np.asarray(e[5], float) if len(e) > 5 and e[5] is not None else np.zeros(len(V))
            T, CN = corner_normals(V, T, sm); i = T.reshape(-1); acc.append(np.concatenate([V[i], CN.reshape(-1, 3), uv[i], col[i], wind[i, None]], 1))
        if not acc: continue
        A = np.concatenate(acc); _, ix, inv = np.unique(np.round(A, 4), axis=0, return_index=True, return_inverse=True); inv = inv.reshape(-1)
        # keep first-use order for the vertex cache
        order = np.argsort(ix); rank = np.empty_like(order); rank[order] = np.arange(len(order)); VB.append(A[ix[order]]); IB.append(rank[inv] + nv); PP.append((mat, first, len(inv))); nv += len(ix)
    A = np.concatenate(VB); I = np.concatenate(IB); assert nv < 65535, nv
    a = np.ones(nv)
    if ao is None: a = ao_bake(A[:, :3], A[:, 3:6], occl if occl is not None else tris, aodist, ground, aorays) if aodist else a
    else: a = ao(A[:, :3], A[:, 3:6])
    return A, I, PP, np.clip(a, .14, 1)
def vbytes(A, a):
    r = np.zeros(len(A), np.dtype([("p", "<f4", 3), ("n", "<i2", 4), ("uv", "<f4", 2), ("c", "u1", 4)])); r["p"] = A[:, :3]; r["n"][:, :3] = np.clip(A[:, 3:6], -1, 1) * 32767; r["n"][:, 3] = np.clip(A[:, 11], 0, 1) * 32767; r["uv"] = A[:, 6:8]; r["c"][:, :3] = np.clip(A[:, 8:11], 0, 1) * 255 + .5; r["c"][:, 3] = a * 255; return r.tobytes()
def write_mdl(name, d, **k):
    A, I, PP, a = build(d, **k)
    with open(f"{OUT}/{name}.mdl", "wb") as f:
        f.write(b"MDL1" + struct.pack("<III", len(A), len(I), len(PP)))
        for m, s, c in PP: f.write(m.encode()[:23].ljust(24, b"\0") + struct.pack("<II", s, c))
        f.write(vbytes(A, a)); f.write(I.astype("<u2").tobytes())
    print(name, len(A), "verts", len(I) // 3, "tris", len(PP), "parts")
