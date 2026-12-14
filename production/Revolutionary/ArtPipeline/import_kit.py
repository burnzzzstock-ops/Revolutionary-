"""Unreal Editor entry point. Use Stage.ps1 with -ExecutePythonScript. See README.md."""
import json
import os
from pathlib import Path
import sys
from uuid import uuid4

import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
try:
    from kit_rules import (assert_vacant, check_measurement, checked_plan, require, SLOT)
finally:
    sys.path.pop(0)


def configure(obj, **settings):
    for name, value in settings.items():
        obj.set_editor_property(name, value)
    return obj


def import_one(tools, source, folder, name, expected, options=None):
    task = configure(ue.AssetImportTask(), filename=source, destination_path=folder,
                     destination_name=name, automated=True, replace_existing=False,
                     save=False)
    if options is not None:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])
    # Interchange can ignore destination_name. Never bind a suffixed or unrelated asset.
    results = list(task.get_objects())
    require(len(results) == 1 and isinstance(results[0], expected),
            f"Expected one {expected.__name__} in {folder}, got {results}")
    obj = results[0]
    require(obj.get_path_name() == f"{folder}/{name}.{name}",
            f"Unexpected import name {obj.get_path_name()} for {name}")
    return obj


def build_atlas(tools, plan):
    folder = plan["atlas_folder"]
    editor = ue.MaterialEditingLibrary
    mat = tools.create_asset(SLOT, folder, ue.Material, ue.MaterialFactoryNew())
    require(mat is not None, f"Could not create {folder}/{SLOT}")
    prop, tc, sampler = ue.MaterialProperty, ue.TextureCompressionSettings, ue.MaterialSamplerType
    maps = (
        ("BC", tc.TC_DEFAULT, sampler.SAMPLERTYPE_COLOR, [("", prop.MP_BASE_COLOR)]),
        ("N_GL", tc.TC_NORMALMAP, sampler.SAMPLERTYPE_NORMAL, [("", prop.MP_NORMAL)]),
        ("ORM", tc.TC_MASKS, sampler.SAMPLERTYPE_MASKS,
         [("R", prop.MP_AMBIENT_OCCLUSION), ("G", prop.MP_ROUGHNESS), ("B", prop.MP_METALLIC)]),
    )
    for i, (key, compression, sample_type, outputs) in enumerate(maps):
        source = plan["textures"][key]["source"]
        tex = import_one(tools, source, folder, Path(source).stem, ue.Texture2D)
        configure(tex, compression_settings=compression, srgb=key == "BC",
                  flip_green_channel=key == "N_GL")
        node = editor.create_material_expression(mat, ue.MaterialExpressionTextureSample,
                                                 -440, -280 + i * 300)
        require(node is not None, f"Texture sample creation failed for {key}")
        configure(node, texture=tex, sampler_type=sample_type)
        for channel, target in outputs:
            require(editor.connect_material_property(node, channel, target),
                    f"Cannot connect {key}.{channel} to {target}")
    editor.recompile_material(mat)
    return mat


def fbx_options():
    options = configure(ue.FbxImportUI(), automated_import_should_detect_type=False,
                        mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                        override_full_name=True, import_as_skeletal=False, import_mesh=True,
                        import_materials=False, import_textures=False, import_animations=False)
    configure(options.get_editor_property("static_mesh_import_data"),
              import_uniform_scale=1.0, convert_scene=True, convert_scene_unit=True,
              force_front_x_axis=True, transform_vertex_to_absolute=True,
              combine_meshes=False, auto_generate_collision=False,
              one_convex_hull_per_ucx=True, import_mesh_lods=False)
    return options


def vector(v):
    return [float(v.x), float(v.y), float(v.z)]


def import_mesh(tools, subsystem, item, material):
    uid = item["id"]
    mesh = import_one(tools, item["lods"][0]["source"], item["folder"], item["name"],
                      ue.StaticMesh, fbx_options())
    require(subsystem.import_lod(mesh, 1, item["lods"][1]["source"]) == 1 and
            subsystem.get_lod_count(mesh) == 2, f"{uid} needs both authored LODs")
    triangles = [mesh.get_num_triangles(n) for n in (0, 1)]
    require(0 < triangles[1] < triangles[0], f"{uid} invalid LOD triangles {triangles}")
    for n, count in enumerate(triangles):
        expected = item["lods"][n]["triangles"]
        require(abs(count - expected) <= expected * .01,
                f"{uid} LOD{n} expected about {expected} triangles, imported {count}")
    require(all(subsystem.get_num_uv_channels(mesh, n) >= 1 for n in (0, 1)),
            f"{uid} missing UVs")
    slots = mesh.get_editor_property("static_materials")
    require(len(slots) == 1 and str(slots[0].get_editor_property("material_slot_name")) == SLOT,
            f"{uid} expected the single {SLOT} material slot")
    mesh.set_material(0, material)
    require(mesh.get_material(0) == material, f"{uid} material assignment failed")
    bounds = mesh.get_bounds()
    dimensions = [2 * x for x in vector(bounds.box_extent)]
    origin = vector(bounds.origin)
    check_measurement(uid + " dimensions", dimensions, item["size_cm"])
    check_measurement(uid + " bounds center relative to pivot", origin, item["center_cm"])
    convex = subsystem.get_convex_collision_count(mesh)
    simple = subsystem.get_simple_collision_count(mesh)
    require(convex == item["ucx_count"] and simple >= 0,
            f"{uid} expected {item['ucx_count']} UCX hulls, got {convex} convex / {simple} simple")
    return dict(id=uid, object=mesh.get_path_name(), dimensions_cm=dimensions, center_cm=origin,
                triangles=triangles, convex=convex, simple=simple, material=material.get_path_name())


def main():
    plan = checked_plan(Path(os.environ["REVOLUTIONARY_ART_PLAN"]).resolve(strict=True))
    require(not ue.SystemLibrary.get_console_variable_bool_value("Interchange.FeatureFlags.Import.FBX"),
            "Use the standard FBX importer for this plan. See ArtPipeline/README.md.")
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    tools = ue.AssetToolsHelpers.get_asset_tools()
    library = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    meshes = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve()

    def occupied(folder):
        physical = content / folder.removeprefix("/Game/")
        require(physical.resolve().is_relative_to(content), f"Unsafe Content path: {folder}")
        return (physical.exists() or physical.with_suffix(".uasset").exists() or
                library.does_directory_exist(folder) or library.does_asset_exist(folder))

    targets = [{"folder": plan["atlas_folder"]}, *plan["meshes"]]
    assert_vacant(targets, occupied)
    material = build_atlas(tools, plan)
    rows = []
    for item in plan["meshes"]:
        rows.append(import_mesh(tools, meshes, item, material))
        ue.log("Revolutionary inspected " + json.dumps(rows[-1]))
    # Defer explicit saves until every input and imported mesh passes inspection.
    for target in targets:
        folder = target["folder"]
        require(library.save_directory(folder, False, True), f"Could not save {folder}")
    objects = [row["object"] for row in plan["meshes"]] + [material.get_path_name()]
    for tex in plan["textures"].values():
        name = Path(tex["source"]).stem
        objects.append(f"{plan['atlas_folder']}/{name}.{name}")
    for obj in objects:
        package = obj.split(".")[0].removeprefix("/Game/")
        require(library.does_asset_exist(obj) and (content / (package + ".uasset")).is_file(),
                f"Missing saved package {obj}")
    saved = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir()))
    saved.mkdir(exist_ok=True, parents=True)
    receipt = saved / f"KitImport-{uuid4().hex}.json"
    with receipt.open("x", encoding="utf-8") as file:
        json.dump({"manifest_sha256": plan["manifest_sha256"], "assets": rows,
                   "engine": ue.SystemLibrary.get_engine_version()}, file, indent=2)
    ue.log(f"REVOLUTIONARY_KIT_SAVED {receipt}")


if __name__ == "__main__":
    main()


