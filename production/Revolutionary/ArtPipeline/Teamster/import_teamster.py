"""Fresh-destination UE 5.9 import. Use Stage-Teamster.ps1; never overwrite art."""
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import unreal as ue

NAME="SM_RV_Teamster"
MATERIAL="M_RV_Teamster"
TARGET="/Game/Revolutionary/Characters/Teamster"


def insist(ok,why):
    if not ok:raise RuntimeError(why)


def configure(obj,**props):
    for key,value in props.items():obj.set_editor_property(key,value)
    return obj


def source_plan(root):
    def pairs(items):
        result={}
        for k,v in items:
            insist(k not in result,"Duplicate manifest key: "+k);result[k]=v
        return result
    raw=(root/"manifest.json").read_bytes()
    insist(len(raw)<65536,"Manifest too large")
    data=json.loads(raw,object_pairs_hook=pairs)
    insist(data.get("schema")=="revolutionary.teamster.1" and data.get("asset")==NAME and data.get("units")=="metres","Wrong teamster manifest")
    insist(data.get("fbx_roundtrip")=="PASS bounds/triangles/UV/CORNER colors/opaque alpha/material","Missing Blender round-trip check")
    meta=data["measurements"]
    insist(type(meta["triangles"]) is int and 1000<meta["triangles"]<24000,"Unexpected triangle budget")
    insist(meta["materials"]==1 and meta["color"]=="Color" and meta["color_domain"]=="CORNER" and meta["alpha"]==1 and meta["uv"]=="UVMap","Wrong material/color/UV contract")
    bounds=meta["bounds_stage_m"]
    insist(isinstance(bounds,list) and len(bounds)==3,"Missing stage bounds")
    for pair in bounds:
        insist(isinstance(pair,list) and len(pair)==2 and all(type(v) in (int,float) and math.isfinite(v) for v in pair) and pair[1]>pair[0],"Invalid bounds")
    insist(1.2<bounds[0][0]<1.5 and 2<bounds[0][1]<2.15 and -.57<=bounds[1][0]<-.5 and .5<bounds[1][1]<=.57 and .80<bounds[2][0]<.93 and 2.5<bounds[2][1]<2.6,"Wrong seated wagon placement")
    insist(data["anchors_stage_m"]["hand_left"]==[1.84,-.16,1.98] and data["anchors_stage_m"]["hand_right"]==[1.84,.16,1.98],"Wrong rein anchors")
    path=root/(NAME+".fbx");insist(27<path.stat().st_size<16*1024*1024,"FBX size")
    contents=path.read_bytes()
    insist(contents[:23]==b"Kaydara FBX Binary  \x00\x1a\x00" and struct.unpack_from("<I",contents,23)[0] in (7400,7500),"Wrong binary FBX")
    insist(hashlib.sha256(contents).hexdigest()==data["fbx_sha256"],"FBX checksum mismatch")
    backup=data.get("color_backup",{})
    insist(backup.get("channels")==["UVMap","PigmentRG","PigmentB"] and backup.get("space")=="linear RGB" and backup.get("ue_decode")=="float3(UV1.x, 1-UV1.y, UV2.x)","Expected explicit pigment UV backup")
    return path,data


def material(tools):
    mat=tools.create_asset(MATERIAL,TARGET,ue.Material,ue.MaterialFactoryNew());insist(mat is not None,"Material creation failed")
    configure(mat,used_with_instanced_static_meshes=True,two_sided=False)
    graph=ue.MaterialEditingLibrary
    uv1=graph.create_material_expression(mat,ue.MaterialExpressionTextureCoordinate,-950,0);uv1.set_editor_property("coordinate_index",1)
    uv2=graph.create_material_expression(mat,ue.MaterialExpressionTextureCoordinate,-950,300);uv2.set_editor_property("coordinate_index",2)
    def mask(source,channel,x,y):
        node=graph.create_material_expression(mat,ue.MaterialExpressionComponentMask,x,y)
        configure(node,r=channel=="r",g=channel=="g",b=False,a=False)
        insist(graph.connect_material_expressions(source,"",node,"Input"),"Color UV mask")
        return node
    red=mask(uv1,"r",-730,0);green=mask(uv1,"g",-730,150);blue=mask(uv2,"r",-730,300)
    unflip=graph.create_material_expression(mat,ue.MaterialExpressionOneMinus,-540,150)
    insist(graph.connect_material_expressions(green,"",unflip,"Input"),"Undo FBX V inversion")
    rg=graph.create_material_expression(mat,ue.MaterialExpressionAppendVector,-350,0)
    color=graph.create_material_expression(mat,ue.MaterialExpressionAppendVector,-150,0)
    for source,target,socket in ((red,rg,"A"),(unflip,rg,"B"),(rg,color,"A"),(blue,color,"B")):
        insist(graph.connect_material_expressions(source,"",target,socket),"Assemble color UV channels")
    rough=graph.create_material_expression(mat,ue.MaterialExpressionConstant,-400,180);rough.set_editor_property("r",.82)
    insist(graph.connect_material_property(color,"",ue.MaterialProperty.MP_BASE_COLOR),"UV pigment connection")
    insist(graph.connect_material_property(rough,"",ue.MaterialProperty.MP_ROUGHNESS),"Roughness connection")
    graph.recompile_material(mat);return mat


def main():
    root=Path(os.environ["REV_TEAMSTER_SOURCE"]).resolve(strict=True)
    report=Path(os.environ["REV_TEAMSTER_RECEIPT"]).resolve()
    insist(not report.exists() and report.parent.is_dir(),"Receipt must be fresh in an existing directory")
    source,plan=source_plan(root)
    insist(not ue.SystemLibrary.get_console_variable_bool_value("Interchange.FeatureFlags.Import.FBX"),"Use the standard FBX importer")
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    library=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    for name in (MATERIAL,NAME):insist(not library.does_asset_exist(TARGET+"/"+name),"Occupied destination: "+name)
    tools=ue.AssetToolsHelpers.get_asset_tools();system=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    options=configure(ue.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
        override_full_name=True,import_as_skeletal=False,import_mesh=True,import_materials=False,import_textures=False,import_animations=False)
    configure(options.get_editor_property("static_mesh_import_data"),import_uniform_scale=1.,convert_scene=True,convert_scene_unit=True,
        force_front_x_axis=True,transform_vertex_to_absolute=True,combine_meshes=True,auto_generate_collision=False,
        import_mesh_lods=False,generate_lightmap_u_vs=False,vertex_color_import_option=ue.VertexColorImportOption.REPLACE,
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    task=configure(ue.AssetImportTask(),filename=str(source),destination_path=TARGET,destination_name=NAME,
        automated=True,replace_existing=False,save=False,options=options,factory=ue.FbxFactory())
    tools.import_asset_tasks([task]);objects=list(task.get_objects())
    insist(len(objects)==1 and isinstance(objects[0],ue.StaticMesh),"Expected one static mesh")
    mesh=objects[0];insist(mesh.get_path_name()==f"{TARGET}/{NAME}.{NAME}","Unexpected object identity")
    insist(len(mesh.get_editor_property("static_materials"))==1 and system.get_num_uv_channels(mesh,0)==3,"Expected one material and three UV channels")
    insist(system.get_simple_collision_count(mesh)==0,"Unexpected collision geometry")
    triangles=mesh.get_num_triangles(0);insist(triangles==plan["measurements"]["triangles"],"Triangle count changed")
    box=mesh.get_bounds();center=[box.origin.x,box.origin.y,box.origin.z];extent=[box.box_extent.x,box.box_extent.y,box.box_extent.z]
    bounds=[[c-e,c+e] for c,e in zip(center,extent)]
    wanted=plan["measurements"]["bounds_stage_m"]
    insist(all(math.isfinite(v) for p in bounds for v in p) and all(abs(a-100*b)<.1 for p,q in zip(bounds,wanted) for a,b in zip(p,q)),"Wrong pivot, axis or centimetre scale: "+str(bounds))
    mat=material(tools);mesh.set_material(0,mat)
    for asset in (mat,mesh):
        insist(library.save_loaded_asset(asset,only_if_is_dirty=False),"Could not save "+asset.get_name())
        insist(library.does_asset_exist(asset.get_path_name()),"Missing saved asset")
    receipt=dict(schema="revolutionary.teamster.import.1",action="Teamster",engine=ue.SystemLibrary.get_engine_version(),
        destination=TARGET,objects=[MATERIAL,NAME],sha256=plan["fbx_sha256"],triangles=triangles,bounds_cm=bounds,
        anchors_stage_m=plan["anchors_stage_m"],materials=1,simple_collision=0,uv_channels=3,color_backup=plan["color_backup"])
    with report.open("x",encoding="utf8") as stream:json.dump(receipt,stream,indent=2)
    ue.log("REVOLUTIONARY_TEAMSTER_IMPORTED "+str(report))


if __name__=="__main__":main()
