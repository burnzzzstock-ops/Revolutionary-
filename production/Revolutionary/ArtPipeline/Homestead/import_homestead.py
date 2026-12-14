"""Run through Stage-Homestead.ps1 in a separate UE 5.9 project copy."""
import json
import os
from pathlib import Path
import sys
import unreal as ue

sys.path.insert(0, str(Path(__file__).resolve().parent))
from check import source_plan, digest, close_bounds, require, MATERIAL, DWELLING


def configure(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)
    return obj


def snapshot(content):
    return {p.relative_to(content).as_posix():digest(p) for p in sorted(content.rglob('*')) if p.is_file()}


def read_bounds(mesh):
    box = mesh.get_bounds()
    c, e = box.origin, box.box_extent
    return [[c.x-e.x,c.y-e.y,c.z-e.z], [c.x+e.x,c.y+e.y,c.z+e.z]]


def import_settings(data):
    result = {key:data.get_editor_property(key) for key in
              ('import_uniform_scale','convert_scene','convert_scene_unit','force_front_x_axis','transform_vertex_to_absolute')}
    translation = data.get_editor_property('import_translation')
    rotation = data.get_editor_property('import_rotation')
    result['translation'] = [translation.x,translation.y,translation.z]
    result['rotation_pitch_yaw_roll'] = [rotation.pitch,rotation.yaw,rotation.roll]
    return result


def inspect(mesh, item, subsystem, material, reference_settings):
    require(mesh is not None and isinstance(mesh, ue.StaticMesh) and mesh.get_path_name() == item['object'], 'Unexpected mesh identity')
    require(import_settings(mesh.get_editor_property('asset_import_data')) == reference_settings, 'Import transform differs from original dwelling')
    slots = mesh.get_editor_property('static_materials')
    require(len(slots) == 1 and str(slots[0].get_editor_property('material_slot_name')) == 'M_RV_AlderBrook', 'Wrong atlas slot')
    require(mesh.get_material(0) == material, 'Atlas material differs')
    triangles = mesh.get_num_triangles(0)
    require(triangles == item['triangles'], 'Triangle count changed')
    uv, lods = subsystem.get_num_uv_channels(mesh,0), subsystem.get_lod_count(mesh)
    simple, convex = subsystem.get_simple_collision_count(mesh), subsystem.get_convex_collision_count(mesh)
    require(uv == 1 and lods == 1 and simple == 0 and convex == 0, 'Unexpected UV, LOD or collision data')
    bounds = read_bounds(mesh)
    close_bounds(bounds,item['bounds_cm'])
    return dict(id=item['id'],object=mesh.get_path_name(),sha256=item['sha256'],triangles=triangles,
                bounds_cm=bounds,material=material.get_path_name(),material_slots=1,uv_channels=uv,lods=lods,
                simple_collision=simple,convex_collision=convex,import_settings=reference_settings)


def main():
    action = os.environ['REV_HOMESTEAD_ACTION']
    require(action in ('Import','Verify'), 'Unknown action')
    receipt = Path(os.environ['REV_HOMESTEAD_RECEIPT']).resolve()
    require(receipt.parent.is_dir() and not receipt.exists(), 'Receipt must be fresh')
    plan = source_plan(os.environ['REV_HOMESTEAD_SOURCE'],os.environ['REV_HOMESTEAD_KIT'])
    require(ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'Expected Unreal 5.9')
    require(not ue.SystemLibrary.get_console_variable_bool_value('Interchange.FeatureFlags.Import.FBX'), 'Use the standard FBX importer')
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    library = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    subsystem = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve()
    protected = snapshot(content)
    material = library.load_asset(MATERIAL)
    dwelling = library.load_asset(DWELLING)
    require(material is not None and isinstance(dwelling,ue.StaticMesh), 'Original dwelling and atlas must already exist')
    require(dwelling.get_material(0) == material, 'Original dwelling no longer uses the expected atlas')
    close_bounds(read_bounds(dwelling),plan['dwelling_bounds_cm'])
    require(dwelling.get_num_triangles(0) == plan['dwelling_triangles'], 'Original dwelling is not the validated source')
    reference = import_settings(dwelling.get_editor_property('asset_import_data'))
    require(reference == dict(import_uniform_scale=1.,convert_scene=True,convert_scene_unit=True,
        force_front_x_axis=True,transform_vertex_to_absolute=True,translation=[0.,0.,0.],rotation_pitch_yaw_roll=[0.,0.,0.]), 'Unexpected original dwelling transform')
    for item in plan['assets']:
        physical = content/item['folder'].removeprefix('/Game/')
        if action == 'Import':
            require(not physical.exists() and not library.does_directory_exist(item['folder']) and not library.does_asset_exist(item['object']), 'Construction destination already exists')
        else:
            require(physical.is_dir() and library.does_asset_exist(item['object']), 'Missing saved construction stage')
    rows, meshes = [], []
    for item in plan['assets']:
        if action == 'Import':
            options = configure(ue.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                override_full_name=True,import_as_skeletal=False,import_mesh=True,import_materials=False,import_textures=False,import_animations=False)
            configure(options.get_editor_property('static_mesh_import_data'),import_uniform_scale=1.,convert_scene=True,convert_scene_unit=True,
                force_front_x_axis=True,transform_vertex_to_absolute=True,combine_meshes=False,auto_generate_collision=False,
                import_mesh_lods=False,generate_lightmap_u_vs=False,normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
            task = configure(ue.AssetImportTask(),filename=item['source'],destination_path=item['folder'],destination_name=item['name'],
                automated=True,replace_existing=False,save=False,options=options,factory=ue.FbxFactory())
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            objects = list(task.get_objects())
            require(len(objects) == 1 and isinstance(objects[0],ue.StaticMesh), 'Expected one static mesh')
            mesh = objects[0]
            mesh.set_material(0,material)
        else:
            mesh = library.load_asset(item['object'])
        rows.append(inspect(mesh,item,subsystem,material,reference))
        meshes.append(mesh)
    # Save only these meshes, and only after both pass every in-memory check.
    if action == 'Import':
        for mesh in meshes:
            require(library.save_loaded_asset(mesh,only_if_is_dirty=False), 'Could not save construction mesh')
    for item,row in zip(plan['assets'],rows):
        relative = item['object'].split('.')[0].removeprefix('/Game/')+'.uasset'
        require((content/relative).is_file(), 'Saved mesh package missing')
        row.update(package=relative,package_sha256=digest(content/relative))
    after = snapshot(content)
    require(all(after.get(p) == sha for p,sha in protected.items()), 'An existing Content file changed')
    expected_new = {r['package'] for r in rows} if action == 'Import' else set()
    require(set(after)-set(protected) == expected_new, 'Unexpected new Content files')
    result = dict(schema='revolutionary.homestead.import.1',action=action,engine=ue.SystemLibrary.get_engine_version(),
        manifest_sha256=plan['manifest_sha256'],kit_manifest_sha256=plan['kit_manifest_sha256'],assets=rows,
        material=MATERIAL,dwelling=DWELLING,dwelling_bounds_cm=read_bounds(dwelling),import_settings=reference,
        axis_mapping=plan['axis_mapping'],actor_scale=plan['actor_scale'],entrance_local_cm=plan['entrance_local_cm'],
        protected_content_unchanged=True,protected_content_files=len(protected),protected_content_sha256=protected,
        scope='Imported static art only; runtime construction, collision and navigation are separate integration work')
    with receipt.open('x',encoding='utf8') as stream:
        json.dump(result,stream,indent=2,allow_nan=False)
    ue.log('RV_HOMESTEAD_PASS '+action+' '+str(receipt))


if __name__ == '__main__':
    main()
