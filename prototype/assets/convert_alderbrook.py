"""Run with Blender 4.5 in background mode. Accepts the original kit directory after --."""
import bpy
import hashlib
import json
import shutil
import sys
from pathlib import Path

source = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
destination = Path(__file__).resolve().parent / "generated"
destination.mkdir(exist_ok=True)
manifest = json.loads((source / "manifest.json").read_text(encoding="utf-8-sig"))
assert manifest["schema"] == "revolutionary.alderbrook.1" and manifest["units"] == "m"
wanted = {"TimberBridge", "TimberDwelling", "EnglishBarn", "VillageSmithy", "SupplyWagon",
          "SupplyWagonEmpty", "Barrel", "Crate", "GrainSack", "SplitRail", "FenceEnd", "FieldstoneWall"}

def verified(entry):
    path = source / entry["file"]
    if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
        raise ValueError("Manifest hash mismatch for " + str(path))
    return path

bpy.ops.wm.read_factory_settings(use_empty=True)
used = {}
for entry in manifest["assets"]:
    asset = entry["id"]
    if asset not in wanted:
        continue
    lod = entry["lods"][0]
    path = verified(lod)
    bpy.ops.import_scene.fbx(filepath=str(path), use_image_search=False, use_anim=False)
    visual = bpy.data.objects.get(entry["mesh"])
    assert visual and visual.type == "MESH" and visual.data.uv_layers, entry["mesh"]
    visual.data.calc_loop_triangles()
    assert len(visual.data.loop_triangles) == lod["triangles"]
    for obj in list(bpy.context.selected_objects):
        if obj != visual:
            bpy.data.objects.remove(obj, do_unlink=True)
    visual.name = asset
    visual.data.name = asset
    visual.data.materials.clear()
    used[asset] = lod["sha256"]
    print(asset, tuple(round(d,3) for d in visual.dimensions))
assert set(used) == wanted
result = bpy.ops.export_scene.gltf(filepath=str(destination / "Village.glb"),
    export_format="GLB", export_materials="NONE", export_animations=False, export_yup=True,
    export_texcoords=True, export_normals=True, export_tangents=True, export_cameras=False,
    export_lights=False, export_extras=False)
assert result == {"FINISHED"}
for key, entry in manifest["textures"].items():
    shutil.copyfile(verified(entry), destination / (key + ".png"))
    used[key] = entry["sha256"]
(destination.parent / "source_hashes.json").write_text(json.dumps(used, indent=2, sort_keys=True) + "\n")

