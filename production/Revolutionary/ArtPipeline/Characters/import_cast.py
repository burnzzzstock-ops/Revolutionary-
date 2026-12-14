"""Rendered UE editor only. Use Stage-Cast.ps1. Never replace an existing kit."""
import json
import os
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
from rig_contract import validate, insist, TARGET, MATERIAL, SKINS, LOOPS, TEXTURES, hierarchy
sys.path.pop(0)

assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
graph = ue.MaterialEditingLibrary


def set_props(obj, **kw):
    for key, value in kw.items():
        obj.set_editor_property(key, value)
    return obj


def load_one(path, cls, options=None):
    name = path.stem
    task = set_props(ue.AssetImportTask(), automated=True, replace_existing=False, save=False,
                     filename=str(path), destination_path=TARGET, destination_name=name)
    if options is not None:
        set_props(task, options=options, factory=ue.FbxFactory())
    tools.import_asset_tasks([task])
    matches = [o for o in task.get_objects() if isinstance(o, cls)]
    insist(len(matches) == 1 and matches[0].get_path_name() == f"{TARGET}/{name}.{name}",
           f"{path.name} unexpected type, name or path. Check the FBX importer settings.")
    return matches[0]


def fbx_options(skeleton=None, clip=None):
    anim = clip is not None
    mode = ue.FBXImportType.FBXIT_ANIMATION if anim else ue.FBXImportType.FBXIT_SKELETAL_MESH
    opt = set_props(ue.FbxImportUI(), automated_import_should_detect_type=False,
                    mesh_type_to_import=mode, override_full_name=True, import_mesh=not anim,
                    import_as_skeletal=True, import_animations=anim, import_materials=False,
                    import_textures=False, create_physics_asset=False)
    if skeleton is not None:
        set_props(opt, skeleton=skeleton)
    data = opt.get_editor_property("anim_sequence_import_data" if anim else "skeletal_mesh_import_data")
    set_props(data, import_uniform_scale=1., convert_scene=True, convert_scene_unit=True,
              force_front_x_axis=False)
    if anim:
        set_props(opt, override_animation_name=clip)
        set_props(data, use_default_sample_rate=False, custom_sample_rate=24, import_bone_tracks=True,
                  animation_length=ue.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    else:
        set_props(data, import_mesh_lods=False, use_t0_as_ref_pose=False,
                  normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    return opt


def material(root):
    mat = tools.create_asset(MATERIAL, TARGET, ue.Material, ue.MaterialFactoryNew())
    insist(mat is not None, "Cannot create character material")
    set_props(mat, used_with_skeletal_mesh=True)
    def node(kind, x, y, **props):
        obj = graph.create_material_expression(mat, getattr(ue, "MaterialExpression"+kind), x, y)
        insist(obj is not None, f"Missing shader expression {kind}")
        return set_props(obj, **props)
    def connect(a, b, socket="", channel=""):
        insist(graph.connect_material_expressions(a, channel, b, socket), f"Cannot connect {socket}")
    def output(a, prop, channel=""):
        insist(graph.connect_material_property(a, channel, getattr(ue.MaterialProperty, "MP_"+prop)), prop)

    bc, orm = [load_one(root/(name+".png"), ue.Texture2D) for name in TEXTURES]
    set_props(bc, srgb=True, compression_settings=ue.TextureCompressionSettings.TC_DEFAULT)
    set_props(orm, srgb=False, compression_settings=ue.TextureCompressionSettings.TC_MASKS)
    color = node("TextureSample", -960, -460, texture=bc, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
    packed = node("TextureSample", -340, 510, texture=orm, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    for channel, target in zip("RGB", ("AMBIENT_OCCLUSION","ROUGHNESS","METALLIC")):
        output(packed, target, channel)
    # Blender's bottom atlas row becomes V tile 3 after FBX import. Multiplying only
    # the selected coat square preserves skin, stockings, buttons, hair and headwear.
    uv = node("TextureCoordinate", -1770, 40)
    scaled = node("Multiply", -1570, 40, const_b=4.)
    cell = node("Floor", -1370, 40)
    tile = node("VectorParameter", -1570, 300, parameter_name="CoatTile",
                default_value=ue.LinearColor(0,3,0,1))
    xy = node("ComponentMask", -1320, 300, r=True, g=True, b=False, a=False)
    distance = node("Distance", -1120, 40)
    limit = node("Saturate", -920, 40)
    mask = node("OneMinus", -710, 40)
    dye = node("VectorParameter", -960, -185, parameter_name="CoatDye",
               default_value=ue.LinearColor(1,1,1,1))
    cloth = node("Multiply", -630, -300)
    result = node("LinearInterpolate", -330, -180)
    connect(uv, scaled, "A")
    connect(scaled, cell)
    connect(tile, xy)
    connect(cell, distance, "A")
    connect(xy, distance, "B")
    connect(distance, limit)
    connect(limit, mask)
    connect(color, cloth, "A")
    connect(dye, cloth, "B")
    connect(color, result, "A")
    connect(cloth, result, "B")
    connect(mask, result, "Alpha")
    output(result, "BASE_COLOR")
    graph.recompile_material(mat)
    return mat, bc, orm


def check_bones(mesh):
    probe = ue.SkeletalMeshComponent()
    probe.set_skeletal_mesh_asset(mesh)
    actual = {}
    for i in range(probe.get_num_bones()):
        name = probe.get_bone_name(i)
        parent = str(probe.get_parent_bone(name))
        actual[str(name)] = None if parent in ("None","") else parent
    insist(actual == hierarchy(), f"{mesh.get_name()} expected 22 bones, one root and no Armature wrapper")
    probe.set_skeletal_mesh_asset(None)


def main():
    plan_path = Path(os.environ["RV_CAST_PLAN"])
    plan = json.loads(plan_path.read_text(encoding="utf8"))
    root = Path(plan["root"])
    insist(validate(root) == plan, "Kit changed after offline validation")
    version = ue.SystemLibrary.get_engine_version()
    insist(version.startswith("5.9."), f"Expected UE 5.9, got {version}")
    insist(not assets.list_assets(TARGET, recursive=True, include_folder=False),
           "Import target already contains assets. Use a fresh project copy.")
    material_asset, base, masks = material(root)
    objects = [base, masks, material_asset]
    subsystem = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    skeleton = None
    for name in SKINS:
        mesh = load_one(root/(name+".fbx"), ue.SkeletalMesh, fbx_options(skeleton))
        if skeleton is None:
            skeleton = mesh.get_editor_property("skeleton")
            insist(skeleton and skeleton.get_path_name().startswith(TARGET+"/"), "Missing local skeleton")
            objects.append(skeleton)
        insist(mesh.get_editor_property("skeleton") == skeleton, "Expected a shared skeleton")
        check_bones(mesh)
        lod = subsystem.import_lod(mesh, 1, str(root/(name+"_LOD1.fbx")))
        insist(lod == 1 and subsystem.get_lod_count(mesh) == 2, f"{name} needs the hand-authored LOD1")
        slots = mesh.get_editor_property("materials")
        insist(len(slots)==1, f"{name} expected one material")
        slot = slots[0]
        set_props(slot, material_interface=material_asset)
        set_props(mesh, materials=[slot])
        objects.append(mesh)
    durations = {}
    for name, end in LOOPS.items():
        seq = load_one(root/(name+".fbx"), ue.AnimSequence, fbx_options(skeleton, name))
        insist(seq.get_editor_property("skeleton") == skeleton, "Clip targets a different skeleton")
        set_props(seq, enable_root_motion=False)
        duration = float(seq.get_editor_property("sequence_length"))
        insist(abs(duration - (end-1)/24) < .025, f"{name} wrong length {duration}")
        durations[name] = duration
        objects.append(seq)
    insist(assets.save_loaded_assets(objects, only_if_is_dirty=False), "Could not save all cast assets")
    paths = [obj.get_path_name() for obj in objects]
    insist(len(set(paths)) == 4+len(SKINS)+len(LOOPS) and all(assets.does_asset_exist(p) for p in paths), "Incomplete saved cast")
    receipt = {"engine": version, "assets": paths, "durations": durations,
               "files": plan["files"], "bones": 22, "lod_count": 2}
    with plan_path.with_suffix(".receipt.json").open("x", encoding="utf8") as file:
        json.dump(receipt, file, indent=2)
    ue.log("REVOLUTIONARY_CAST_IMPORTED")


if __name__ == "__main__":
    main()
