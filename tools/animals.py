#!/usr/bin/env python3
"""animaJS (MIT, github.com/maxliebscher/animaJS) light animal meshes -> assets/an_*.mdl.
   usage: animals.py <folder with animals-*-far.glb>   Only the static GLB data is read; colours are toned to our palette."""
import json, os, struct, sys, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # brings mathutils
from mdl import write_mdl
# our name: pack, key, height in metres, saturation, gain
LIST = {"an_sheep": ("flock", "sheep", .82, .8, .62), "an_ram": ("flock", "ram", .92, .8, .56), "an_lamb": ("flock", "lamb", .48, .8, .68), "an_goat": ("flock", "goat", .86, .9, .8), "an_billy": ("flock", "billy-goat", .98, .9, .75),
        "an_cow": ("cattle", "cow", 1.42, .9, .85), "an_buffalo": ("cattle", "water-buffalo", 1.45, .8, .9), "an_donkey": ("equines", "donkey", 1.32, .8, .85), "an_horse": ("equines", "horse", 1.75, .9, .85), "an_dog": ("workingDogs", "farm-dog", .72, .85, .85),
        "an_rooster": ("poultry", "rooster", .46, .9, .9), "an_hen": ("poultry", "hen", .38, .9, .9), "an_stork": ("riverside", "white-stork", 1.05, .9, .92), "an_heron": ("riverside", "grey-heron", .95, .9, .9), "an_pigeon": ("streets", "feral-pigeon", .24, .9, .9), "an_cat": ("barnCats", "calico-cat", .34, .85, .85),
        "an_stork_fly": ("riverside", "white-stork", 0, .9, .92), "an_pigeon_fly": ("streets", "feral-pigeon", 0, .9, .9)}
FOLD, FLY = ("armL", "handL", "armR", "handR", "trailing", "tuckedNeck"), ("feet", "tibia", "shank", "tuckedNeck")
def glb(p):
    b = open(p, "rb").read(); n = struct.unpack("<I", b[12:16])[0]; j = json.loads(b[20:20 + n]); return j, b[28 + n:]
def acc(j, b, i):
    a = j["accessors"][i]; v = j["bufferViews"][a["bufferView"]]; dt = {5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4", 5120: "i1", 5122: "<i2"}[a["componentType"]]; k = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]; o = v.get("byteOffset", 0) + a.get("byteOffset", 0); st = v.get("byteStride", 0); sz = np.dtype(dt).itemsize * k
    r = np.frombuffer(b, dt, a["count"] * k, o).reshape(-1, k) if st in (0, sz) else np.stack([np.frombuffer(b, dt, k, o + q * st) for q in range(a["count"])])
    r = r.astype(float); return r / {"u1": 255, "<u2": 65535, "i1": 127, "<i2": 32767}[dt] if a.get("normalized") else r
def local(n):
    M = np.eye(4)
    if "matrix" in n: return np.array(n["matrix"], float).reshape(4, 4).T
    if "scale" in n: M = np.diag(list(n["scale"]) + [1.]) @ M
    if "rotation" in n: x, y, z, w = n["rotation"]; R = np.eye(4); R[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]; M = R @ M
    if "translation" in n: T = np.eye(4); T[:3, 3] = n["translation"]; M = T @ M
    return M
def run(src, name):
    pack, key, H, sat, gain = LIST[name]; j, b = glb(f"{src}/animals-{pack}-far.glb"); V, T, C = [], [], []; o = 0; seen = []
    for n in j["nodes"]:
        nm = n.get("name", "")
        if "mesh" not in n or not nm.startswith(key + "-") or any(k != key and k.startswith(key + "-") and nm.startswith(k + "-") for k in {q.get("name", "").rsplit("-", 1)[0] for q in j["nodes"]}): continue
        part = nm[len(key) + 1:]; two = any(q.get("name") == key + "-armL" for q in j["nodes"])
        if two and part in (FLY if name.endswith("_fly") else FOLD): continue
        seen.append((nm, n.get("translation"), n.get("extras"))); M = local(n)
        for p in j["meshes"][n["mesh"]]["primitives"]:
            v = acc(j, b, p["attributes"]["POSITION"]); c = acc(j, b, p["attributes"]["COLOR_0"])[:, :3]; t = acc(j, b, p["indices"]).astype(int).reshape(-1, 3) if "indices" in p else np.arange(len(v)).reshape(-1, 3); v = v @ M[:3, :3].T + M[:3, 3]; V.append(v); T.append(t + o); C.append(c); o += len(v)
    if not V: print(name, "MISSING", sorted({n.get("name", "").rsplit("-", 1)[0] for n in j["nodes"]})); return
    V, T, C = np.concatenate(V), np.concatenate(T), np.concatenate(C); lo, hi = V.min(0), V.max(0)
    if "-v" in sys.argv: print(name, np.round(lo, 3), np.round(hi, 3), [(a[0][len(key):], a[1]) for a in seen][:14])
    k = H / (hi[1] - lo[1]) if H else {"an_stork_fly": 1.0, "an_pigeon_fly": 1.0}[name]; V = (V - [(lo[0] + hi[0]) / 2, lo[1], (lo[2] + hi[2]) / 2]) * k
    if hi[2] - lo[2] > hi[0] - lo[0] and not name.endswith("_fly"): V = V[:, [2, 1, 0]] * [1, 1, -1]           # nose along +x
    l = C.mean(1, keepdims=True); C = np.clip((l + (C - l) * sat) * gain, 0, 1) ** (1 / 2.2); C = C * np.array([1, .95, .86]) if key in ("sheep", "ram", "lamb") else C
    if key in ("sheep", "ram", "lamb"): h = np.clip((V[:, 0:1] / V[:, 0].max() - .62) / .12, 0, 1); C = C * (1 - h) + C * np.array([.46, .33, .25]) * h; g = np.clip(1 - V[:, 1:2] / (H * .5), 0, 1); C = C * (1 - .28 * g)       # brown heads, dusty legs
    write_mdl(name, {"fur": [(V, T, 60, None, C)]}, aodist=.5 * H)
if __name__ == "__main__":
    a = [x for x in sys.argv[2:] if x[0] != "-"]
    for n in a or LIST: run(sys.argv[1], n)
