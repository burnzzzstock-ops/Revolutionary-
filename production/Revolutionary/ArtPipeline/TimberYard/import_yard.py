"""Isolated Unreal 5.9 standard-FBX stage. Run through Stage-TimberYard.ps1."""
from pathlib import Path
import json
import os
import sys
import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
from check_export import ASSETS,MATERIAL,TARGET,TEXTURES,OBJECTS,plan,require,sha,check_receipt,check_meshes
sys.path.pop(0)


def configure(obj,**fields):
    for key,value in fields.items():obj.set_editor_property(key,value)
    return obj


def one(source,kind,options=None):
    name=source.stem
    task=configure(ue.AssetImportTask(),filename=str(source),destination_path=TARGET,destination_name=name,
                   automated=True,replace_existing=False,save=False)
    if options is not None:configure(task,options=options,factory=ue.FbxFactory())
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    loaded=list(task.get_objects())
    require(len(loaded)==1 and isinstance(loaded[0],kind) and
            loaded[0].get_path_name()==f'{TARGET}/{name}.{name}',name+' import identity')
    return loaded[0]


def surfaces(root):
    tools=ue.AssetToolsHelpers.get_asset_tools()
    mat=tools.create_asset(MATERIAL,TARGET,ue.Material,ue.MaterialFactoryNew())
    require(mat is not None,'Material creation failed')
    configure(mat,used_with_instanced_static_meshes=True)
    graph=ue.MaterialEditingLibrary;prop=ue.MaterialProperty
    ct=ue.TextureCompressionSettings;sample=ue.MaterialSamplerType
    textures=[]
    for i,name in enumerate(TEXTURES):
        tex=one(root/(name+'.png'),ue.Texture2D)
        configure(tex,srgb=not i,compression_settings=ct.TC_MASKS if i else ct.TC_DEFAULT)
        node=graph.create_material_expression(mat,ue.MaterialExpressionTextureSample,-450,-135+310*i)
        configure(node,texture=tex,sampler_type=sample.SAMPLERTYPE_MASKS if i else sample.SAMPLERTYPE_COLOR)
        outputs=[('R',prop.MP_AMBIENT_OCCLUSION),('G',prop.MP_ROUGHNESS),('B',prop.MP_METALLIC)] if i else [('',prop.MP_BASE_COLOR)]
        for ch,slot in outputs:require(graph.connect_material_property(node,ch,slot),f'Cannot connect {name} {ch}')
        textures.append(tex)
    graph.recompile_material(mat)
    return textures+[mat]


def mesh_import(root,rows,mat,subsystem):
    options=configure(ue.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
        override_full_name=True,import_as_skeletal=False,import_mesh=True,import_materials=False,import_textures=False,import_animations=False)
    configure(options.get_editor_property('static_mesh_import_data'),import_uniform_scale=1.,convert_scene=True,convert_scene_unit=True,
        force_front_x_axis=True,transform_vertex_to_absolute=True,combine_meshes=False,auto_generate_collision=False,
        one_convex_hull_per_ucx=True,import_mesh_lods=False,generate_lightmap_u_vs=False,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh=one(root/rows[0]['file'],ue.StaticMesh,options)
    require(subsystem.import_lod(mesh,1,str(root/rows[1]['file']))==1,'Could not add hand-authored LOD1')
    mesh.set_material(0,mat)
    return mesh


def main():
    root=Path(os.environ['REV_TIMBER_SOURCE']).resolve(strict=True)
    report=Path(os.environ['REV_TIMBER_RECEIPT']).resolve()
    action=os.environ['REV_TIMBER_ACTION']
    require(action in ('Import','Verify') and not report.exists() and report.parent.is_dir(),'Invalid action or receipt')
    source=plan(root)
    version=ue.SystemLibrary.get_engine_version()
    require(version.startswith('5.9.'),'Use UE 5.9')
    require(not ue.SystemLibrary.get_console_variable_bool_value('Interchange.FeatureFlags.Import.FBX'),'Use standard FBX')
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    lib=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    system=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    content=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve()
    folder=content/TARGET.removeprefix('/Game/')
    if action=='Import':
        require(not lib.list_assets(TARGET,recursive=True,include_folder=False) and
                (not folder.exists() or not any(folder.iterdir())),'TimberYard destination occupied')
        objects=surfaces(root)
        for name in ASSETS:objects.append(mesh_import(root,source['assets'][name],objects[2],system))
    else:objects=[lib.load_asset(TARGET+'/'+name) for name in OBJECTS]
    for asset,name in zip(objects,OBJECTS):
        require(asset is not None and asset.get_path_name()==f'{TARGET}/{name}.{name}',name+' missing')
    require(objects[0].get_editor_property('srgb') and not objects[1].get_editor_property('srgb'),'Atlas color spaces')
    rows={}
    for mesh in objects[3:]:
        name=mesh.get_name()
        require(system.get_lod_count(mesh)==2 and mesh.get_material(0)==objects[2] and
                len(mesh.get_editor_property('static_materials'))==1,name+' LOD or material')
        b=mesh.get_bounds();c,e=b.origin,b.box_extent
        rows[name]=dict(object=mesh.get_path_name(),material=MATERIAL,
            bounds_cm=[[c.x-e.x,c.y-e.y,c.z-e.z],[c.x+e.x,c.y+e.y,c.z+e.z]],
            triangles=[mesh.get_num_triangles(i) for i in range(2)],
            uv_channels=[system.get_num_uv_channels(mesh,i) for i in range(2)],
            convex=system.get_convex_collision_count(mesh))
        ue.log('Timber Yard '+name+' '+json.dumps(rows[name]))
    receipt=dict(schema='revolutionary.timberyard.import.1',action=action,destination=TARGET,engine=version,
                 objects=OBJECTS,manifest_sha256=source['manifest_sha256'],meshes=rows)
    # Validate inspected assets before committing any packages.
    check_meshes(source,receipt)
    if action=='Import':
        for asset in objects:require(lib.save_loaded_asset(asset,only_if_is_dirty=False),'Could not save '+asset.get_name())
    receipt['packages']={name:sha(folder/(name+'.uasset')) for name in OBJECTS}
    check_receipt(source,receipt)
    with report.open('x',encoding='utf8') as stream:json.dump(receipt,stream,indent=2,allow_nan=False)
    ue.log('RV_TIMBER_YARD_PASS '+action+' '+str(report))


if __name__=='__main__':main()
