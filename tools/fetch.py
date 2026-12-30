#!/usr/bin/env python3
"""Download the CC0 source material (Poly Haven, MakeHuman) into third_party/src."""
import json, os, sys, urllib.request, concurrent.futures as cf
D = sys.argv[1] if len(sys.argv) > 1 else "third_party/src"
UA = {"User-Agent": "Mozilla/5.0"}
TEX = dict(  # our name -> poly haven id
 asphalt="asphalt_02", pavers="concrete_pavers", concrete="concrete_wall_008", plaster="beige", brick="yellow_bricks", redbrick="red_brick_03",
 sand="aerial_sand", dune="sand_01", snow="snow_02", grass="sparse_grass", dirt="brown_mud_leaves_01", soil="excavated_soil_wall", rock="rock_face_03",
 mud="brown_mud_03", palmbark="palm_tree_bark", bark="pine_bark", planks="wood_planks_dirt", shutter="painted_metal_shutter", reed="reed_roof_04",
 roof="concrete_floor_worn_001", rust="rusty_metal_02", plaster2="yellow_plaster", plaster3="white_plaster_02", dryground="dry_ground_01", gravel="gravel_floor")
TEX["plaster"] = "plastered_wall_04"
TEX.update(trail="dirt_floor", sandroad="gravelly_sand", dustroad="sandy_gravel_02", marshroad="coast_sand_01")
SKY = dict(day="kloofendal_48d_partly_cloudy_puresky", clear="qwantani_afternoon_puresky", golden="table_mountain_2_puresky", snow="drakensberg_solitary_mountain_puresky", pink="belfast_sunset_puresky", night="qwantani_moonrise_puresky")
MODELS = ["island_tree_02", "fir_tree_01", "shrub_02", "grass_medium_01", "namaqualand_boulder_02", "rock_07"]
MH = "https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/"
def get(u, p):
    if os.path.exists(p): return
    os.makedirs(os.path.dirname(p), exist_ok=True)
    b = urllib.request.urlopen(urllib.request.Request(u, headers=UA), timeout=60).read()
    open(p + ".part", "wb").write(b); os.replace(p + ".part", p)
HD = ["brick", "redbrick", "plaster", "grass", "dustroad", "trail", "asphalt"]      # also fetched at 2k, for the computer
def api(k): return json.load(urllib.request.urlopen(urllib.request.Request("https://api.polyhaven.com/files/" + k, headers=UA), timeout=60))
def tex(kv):
    n, k = kv; d = api(k)
    for m, s in (("Diffuse", "d"), ("nor_gl", "n"), ("Rough", "r"), ("AO", "a")):
        if m in d: get(d[m]["1k"]["jpg"]["url"], f"{D}/tex/{n}_{s}.jpg")
        if m in d and n in HD and s != "r": get(d[m]["2k"]["jpg"]["url"], f"{D}/tex2/{n}_{s}.jpg")
    return n
def sky(kv): n, k = kv; get(api(k)["hdri"]["4k"]["hdr"]["url"], f"{D}/hdr/{n}.hdr"); return n
if __name__ == "__main__":
    with cf.ThreadPoolExecutor(8) as ex:
        fs = [ex.submit(tex, i) for i in TEX.items()] + [ex.submit(sky, i) for i in SKY.items()]
        for f in fs:
            try: print("ok", f.result())
            except Exception as e: print("ERR", e)
