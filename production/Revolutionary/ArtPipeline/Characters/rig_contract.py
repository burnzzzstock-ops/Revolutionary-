"""Offline contract for the five original Alder Brook skins and their loops."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from fbx_probe import Records, insist
sys.path.pop(0)

TARGET = "/Game/Revolutionary/Characters/AlderBrook"
SKINS = ("SK_RV_Officer", "SK_RV_Militiaman", "SK_RV_Civilian",
         "SK_RV_EnochPike", "SK_RV_ReubenFiske")
LOOPS = {"A_RV_Idle": 73, "A_RV_Walk": 25}
MATERIAL = "M_RV_Militia"
TEXTURES = ("T_RV_Militia_BC", "T_RV_Militia_ORM")


def hierarchy():
    tree = {"root": None, "pelvis": "root", "spine_01": "pelvis", "spine_02": "spine_01",
            "neck": "spine_02", "head": "neck"}
    for side in ("_l", "_r"):
        for parent, chain in (("spine_02", ("clavicle", "upperarm", "lowerarm", "hand")),
                              ("pelvis", ("thigh", "calf", "foot", "ball"))):
            for bone in chain:
                tree[bone + side] = parent
                parent = bone + side
    return tree


def label(value):
    return value.split(b"\0", 1)[0].decode()


def inspect_fbx(data, name, row, reference_bind=None):
    f = Records(data)
    settings = f.settings(f.one(f.root, b"GlobalSettings"))
    insist([settings[k][0] for k in (b"UnitScaleFactor", b"UpAxis", b"UpAxisSign", b"FrontAxis",
                                    b"FrontAxisSign", b"CustomFrameRate")] == [1, 2, 1, 1, 1, 24],
           f"{name} requires the authored centimetre axes and frame rate")
    objects = f.one(f.root, b"Objects")
    nodes = lambda kind: list(f.children(objects, kind))
    records = [f.values(n) for n in nodes(b"Model")]
    bones = {mid: label(title) for mid, title, kind in records if kind == b"LimbNode"}
    wrapper = [mid for mid, title, kind in records if kind == b"Null" and label(title) == "Armature"]
    links = {v[1]: v[2] for v in (f.values(n) for n in f.children(f.one(f.root, b"Connections"), b"C"))
             if v[0] == b"OO" and v[1] in bones and (v[2] in bones or v[2] in wrapper)}
    insist(len(wrapper) == 1 and len(bones) == len(links) == 22 and
           {bone: bones.get(links[mid]) for mid, bone in bones.items()} == hierarchy(),
           f"{name} skeleton does not match the complete shared hierarchy")
    if name in LOOPS:
        stacks = nodes(b"AnimationStack")
        insist(len(stacks) == 1 and not nodes(b"Geometry"), f"{name} expected one animation only")
        opts = f.settings(stacks[0])
        frame = 46186158000 // 24
        count = LOOPS[name]
        insist(opts[b"LocalStart"] == [frame] and opts[b"LocalStop"] == [frame*count],
               f"{name} time range")
        moving = 0
        for curve in nodes(b"AnimationCurve"):
            keys = f.array(curve, b"KeyTime")
            vals = f.array(curve, b"KeyValueFloat")
            insist(keys == tuple(frame*i for i in range(1, count+1)) and len(vals) == count and
                   all(map(math.isfinite, vals)) and abs(vals[0]-vals[-1]) < .001, f"{name} loop keys")
            moving += max(vals)-min(vals) > .0001
        insist(moving >= 3, f"{name} static clip")
        return {"frames": count, "moving_curves": moving}
    insist(not nodes(b"AnimationStack") and len(nodes(b"Geometry")) == 1, f"{name} geometry")
    insist([label(f.values(m)[1]) for m in nodes(b"Material")] == [MATERIAL], f"{name} material")
    insist([label(title) for _,title,kind in records if kind == b"Mesh"] == [name],
           f"{name} wrong mesh identity")
    geom = nodes(b"Geometry")[0]
    xyz = f.array(geom, b"Vertices")
    indices = f.array(geom, b"PolygonVertexIndex")
    n = row["vertices"]
    insist(len(xyz) == 3*n and all(map(math.isfinite, xyz)) and
           len(indices) == 3*row["triangles"] and
           all((i < 0) == (j % 3 == 2) and 0 <= (i if i >= 0 else ~i) < n for j, i in enumerate(indices)),
           f"{name} invalid triangles or vertices")
    uv = f.array(f.one(geom, b"LayerElementUV"), b"UV")
    insist(uv and len(uv) % 2 == 0 and all(0 <= x <= 1 for x in uv), f"{name} UV0")
    coat = 0 if "Officer" in name else 1
    insist(any(int(4*u) == coat and 0 < v < .25 for u, v in zip(uv[::2], uv[1::2])), f"{name} coat tile")
    totals = [0.0]*n
    influences = [0]*n
    bind = {}
    for cluster in nodes(b"Deformer"):
        if f.values(cluster)[2] != b"Cluster":
            continue
        bone = label(f.values(cluster)[1])
        insist(bone not in bind, f"{name} duplicate bind for {bone}")
        matrices = f.array(cluster, b"Transform") + f.array(cluster, b"TransformLink")
        insist(len(matrices)==32 and all(map(math.isfinite, matrices)), f"{name} bad bind for {bone}")
        bind[bone] = matrices
        if not list(f.children(cluster, b"Indexes")):
            continue
        ids, weights = f.array(cluster, b"Indexes"), f.array(cluster, b"Weights")
        insist(len(ids) == len(weights), f"{name} weights length")
        for i, weight in zip(ids, weights):
            insist(0 <= i < n and 0 < weight <= 1, f"{name} bad weight")
            totals[i] += weight
            influences[i] += 1
    insist(bind.keys() == hierarchy().keys(), f"{name} incomplete bind pose")
    if reference_bind is not None:
        if not reference_bind:
            reference_bind.update(bind)
        insist(reference_bind == bind, f"{name} bind differs from shared skeleton")
    insist(max(influences) <= 2 and all(abs(s-1) < .0001 for s in totals), f"{name} skin weights")
    return {"triangles": len(indices)//3, "weighted_vertices": n, "height_cm": row["dimensions_m"][2]*100}


def validate(root):
    root = Path(root).resolve(strict=True)
    doc = json.loads((root/"manifest.json").read_text(encoding="utf-8-sig"))
    proof = json.loads((root/"validation.json").read_text(encoding="utf-8-sig"))
    insist(proof["result"] == "PASS" and doc["schema"] == "revolutionary.militia.1" and
           doc["kit"] == "AlderBrookMilitia", "Expected verified original Alder Brook kit")
    insist((doc["units"], doc["cm_per_m"], doc["fbx_units"], doc["up"], doc["front"], doc["pivot"]) ==
           ("m", 100, "cm", "+Z", "-Y", "ground between ankles"), "Units, pivot or facing")
    insist(doc["grid"] == [4,4] and doc["surface_grid_bottom_to_top"][:2] == ["indigo", "walnut"] and
           doc["material_slots"] == [MATERIAL] and
           doc["textures"] == {"BC": TEXTURES[0]+".png", "ORM": TEXTURES[1]+".png"}, "Atlas contract")
    insist(len(doc["bones"]) == 22 and {b["name"]: b["parent"] for b in doc["bones"]} == hierarchy(),
           "Manifest bone hierarchy")
    insist(doc["fps"] == 24 and doc["locomotion"] == {"root_motion": False, "walk_cm_s": 96} and
           doc["checks"]["loops_closed"], "Locomotion contract")
    result = {}
    def read(filename):
        path = (root/filename).resolve(strict=True)
        insist(path.parent == root and path.stat().st_size <= 8000000, f"Unexpected source {filename}")
        data = path.read_bytes()
        digest = sha256(data).hexdigest()
        insist(proof["sha256"][filename] == digest, f"{filename} checksum mismatch")
        result[filename] = {"sha256": digest}
        return data
    expected = {skin+suffix for skin in SKINS for suffix in ("","_LOD1")}
    insist(len(doc["models"]) == len(expected) and {m["name"] for m in doc["models"]} == expected,
           "Expected exactly five skins and their authored LOD1s")
    reference_bind = {}
    for skin in SKINS:
        prior = 100000
        for suffix in ("", "_LOD1"):
            name = skin + suffix
            filename = name + ".fbx"
            rows = [row for row in doc["models"] if row["name"] == name]
            insist(len(rows) == 1 and rows[0]["fbx"] == filename, f"{name} manifest")
            row = rows[0]
            ref = proof["assets"][filename]
            insist(ref["bones"] == 22 and 0 < ref["triangles"] == row["triangles"] < prior and
                   1.75 < row["dimensions_m"][2] < 1.9 and
                   abs(row["dimensions_m"][2]-ref["dimensions_m"][2]) < .001, f"{name} Blender bounds")
            prior = row["triangles"]
            data = read(filename)
            result[filename].update(inspect_fbx(data, name, row, reference_bind))
    for name, end in LOOPS.items():
        filename = name+".fbx"
        rows = [row for row in doc["actions"] if row["fbx"] == filename]
        insist(len(rows) == 1 and rows[0]["loop"] and rows[0]["frames"] == [1,end] and
               proof["assets"][filename]["range"] == [1,end], f"{name} loop metadata")
        data = read(filename)
        result[filename].update(inspect_fbx(data, name, rows[0]))
    for name in TEXTURES:
        data = read(name+".png")
        insist(data.startswith(b"\x89PNG\r\n\x1a\n") and struct.unpack_from(">II", data, 16) == (1024,1024),
               f"{name} atlas size")
    return {"root": str(root), "target": TARGET, "files": result}


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("kit", type=Path)
    parser.add_argument("--plan", type=Path)
    args = parser.parse_args()
    plan = validate(args.kit)
    if args.plan:
        with args.plan.open("x", encoding="utf8") as out:
            json.dump(plan, out, indent=2)
    print(json.dumps(plan["files"], indent=2))
    print("PASS offline only | five skins, five authored LOD1s, 22 bones, two 24 fps loops, two atlases")
