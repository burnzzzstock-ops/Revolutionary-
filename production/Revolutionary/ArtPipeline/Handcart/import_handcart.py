"""Deferred UE 5.9 import. No launch occurs by importing this source file."""
import json
import os
from pathlib import Path
import sys
import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
from check_export import plan,require,close,sha,MATERIAL

def configure(obj,**props):
    for key,value in props.items():obj.set_editor_property(key,value)
    return obj

def snapshot(content):
    return {p.relative_to(content).as_posix():sha(p) for p in sorted(content.rglob('*')) if p.is_file()}

def bounds(mesh):
    b=mesh.get_bounds();c,e=b.origin,b.box_extent
    return [[c.x-e.x,c.y-e.y,c.z-e.z],[c.x+e.x,c.y+e.y,c.z+e.z]]

def main():
    action=os.environ['REV_HANDCART_ACTION'];require(action in ('Import','Verify'),'Wrong action')
    report=Path(os.environ['REV_HANDCART_RECEIPT']);require(report.parent.is_dir() and not report.exists(),'Fresh receipt required')
    expected=plan(os.environ['REV_HANDCART_SOURCE'],os.environ['REV_HANDCART_PIPELINE'],os.environ['REV_HANDCART_KIT'])
    require(ue.SystemLibrary.get_engine_version().startswith('5.9.'),'Expected Unreal 5.9')
    require(not ue.SystemLibrary.get_console_variable_bool_value('Interchange.FeatureFlags.Import.FBX'),'Use standard FBX importer')
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    library=ue.get_editor_subsystem(ue.EditorAssetSubsystem);system=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    content=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve();before=snapshot(content)
    material=library.load_asset(MATERIAL)
    dwelling=library.load_asset('/Game/Revolutionary/Kit/TimberDwelling/SM_TimberDwelling.SM_TimberDwelling')
    require(material is not None and isinstance(dwelling,ue.StaticMesh) and dwelling.get_material(0)==material,'Original atlas/dwelling required')
    transform_keys=('import_uniform_scale','convert_scene','convert_scene_unit','force_front_x_axis','transform_vertex_to_absolute')
    desired=dict(zip(transform_keys,(1.,True,True,True,True)))
    original=dwelling.get_editor_property('asset_import_data')
    require(all(original.get_editor_property(k)==v for k,v in desired.items()),'Reference import transform differs')
    for item in expected['assets']:
        physical=content/item['folder'].removeprefix('/Game/')
        if action=='Import':require(not physical.exists() and not library.does_directory_exist(item['folder']),'Handcart destination occupied')
        else:require(physical.is_dir() and library.does_asset_exist(item['object']),'Missing saved handcart mesh')
    rows=[];meshes=[]
    for item in expected['assets']:
        if action=='Import':
            options=configure(ue.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                override_full_name=True,import_as_skeletal=False,import_mesh=True,import_materials=False,import_textures=False,import_animations=False)
            configure(options.get_editor_property('static_mesh_import_data'),**desired,combine_meshes=False,auto_generate_collision=False,
                import_mesh_lods=False,generate_lightmap_u_vs=False,normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
            task=configure(ue.AssetImportTask(),filename=item['source'],destination_path=item['folder'],destination_name=item['name'],
                automated=True,replace_existing=False,save=False,options=options,factory=ue.FbxFactory())
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task]);objects=list(task.get_objects())
            require(len(objects)==1 and isinstance(objects[0],ue.StaticMesh),'Expected one static mesh')
            mesh=objects[0];mesh.set_material(0,material)
        else:mesh=library.load_asset(item['object'])
        require(isinstance(mesh,ue.StaticMesh) and mesh.get_path_name()==item['object'],'Wrong mesh identity')
        data=mesh.get_editor_property('asset_import_data')
        require(all(data.get_editor_property(k)==v for k,v in desired.items()),'Wrong import scale or axes')
        translation=data.get_editor_property('import_translation');rotation=data.get_editor_property('import_rotation')
        require((translation.x,translation.y,translation.z,rotation.pitch,rotation.yaw,rotation.roll)==(0,0,0,0,0,0),'Unexpected import transform')
        require(mesh.get_num_triangles(0)==item['triangles'] and mesh.get_material(0)==material and len(mesh.get_editor_property('static_materials'))==1,'Geometry or atlas changed')
        uv=system.get_num_uv_channels(mesh,0);lods=system.get_lod_count(mesh)
        simple=system.get_simple_collision_count(mesh);convex=system.get_convex_collision_count(mesh)
        require(uv==1 and lods==1 and simple==convex==0,'Unexpected UV, LOD or collision')
        measured=bounds(mesh);close(measured,item['bounds_cm'],.01)
        rows.append(dict(id=item['id'],object=item['object'],sha256=item['sha256'],triangles=mesh.get_num_triangles(0),bounds_cm=measured,
                         material=MATERIAL,uv_channels=uv,lods=lods,simple_collision=simple,convex_collision=convex))
        meshes.append(mesh)
    if action=='Import':
        for mesh in meshes:require(library.save_loaded_asset(mesh,only_if_is_dirty=False),'Save failed')
    for row in rows:
        package=row['object'].split('.')[0].removeprefix('/Game/')+'.uasset'
        require((content/package).is_file(),'Saved package missing');row.update(package=package,package_sha256=sha(content/package))
    after=snapshot(content)
    require(all(after.get(k)==v for k,v in before.items()),'Existing Content changed')
    require(set(after)-set(before)==({r['package'] for r in rows} if action=='Import' else set()),'Unexpected new Content')
    result=dict(schema='revolutionary.handcart.import.1',action=action,engine=ue.SystemLibrary.get_engine_version(),
                manifest_sha256=expected['manifest_sha256'],kit_manifest_sha256=expected['kit_manifest_sha256'],
                assets=rows,protected_content_unchanged=True,protected_content_sha256=before,
                wheel_centres_cm=expected['wheel_centres_cm'],wheel_axle=expected['wheel_axle'],wheel_radius_cm=39.5,
                actor_scale=[1,1,1],scope='Static art import only; no rendered runtime acceptance')
    with report.open('x',encoding='utf8') as output:json.dump(result,output,indent=2,allow_nan=False)
    ue.log('RV_HANDCART_PASS '+action+' '+str(report))

if __name__=='__main__':main()
