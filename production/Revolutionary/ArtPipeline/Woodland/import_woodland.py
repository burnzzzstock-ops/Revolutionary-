"""Import one fresh landscape set into an Unreal 5.9 editor project."""
import hashlib
import json
import os
from pathlib import Path
import sys

import unreal as ue

sys.path.insert(0,str(Path(__file__).resolve().parent))
import surfaces
sys.path.pop(0)

names=("Oak","Maple","Pine","Shrub","Grass","Reed","Stone","Greens")
folder="/Game/Revolutionary/Landscape/Woodland"

def configure(obj,**settings):
    for prop,value in settings.items():
        obj.set_editor_property(prop,value)
    return obj

def check(ok,why):
    if not ok:
        raise RuntimeError(why)

# The mask is evaluated on the little folded fans exported by generate.py.
# UV0 stays near zero for solid surfaces. Broader leaves use the second
# tile and narrow evergreen sprays the fourth. Symmetry tolerates V reversal.
BLADE_MASK = """
if (BladeUV.x < 1.5) return 1.;
float2 p = float2(abs(frac(BladeUV.x) - .5), BladeUV.y);
float pine = step(3.5,BladeUV.x);
float count = lerp(6., 17., pine);
float pitch = (p.y - p.x*lerp(.54,.67,pine))*count;
float span = .47 - .73*abs((floor(pitch)+.5)/count - .39);
span *= .91 + .09*cos(floor(pitch)*5.15);
float u = p.x/max(.026,span);
float v = abs(frac(pitch)-.5)*lerp(2.15,2.76,pine);
float shape = length(float2(2.*u-1., v));
float blade = 1. - shape + .063*sin(p.x * 142.);
float vein = (.019 - p.x)*48.;
float edge = max(vein,blade);
// Preserve coverage where a single leaf is narrower than one pixel.
float distant = smoothstep(.045,.18,max(fwidth(BladeUV.x),fwidth(BladeUV.y)));
return saturate(.5 + edge*2.4 + distant*.42);
"""

def leaves(tools):
    name="M_RV_Spring"
    mat=tools.create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    configure(mat,used_with_instanced_static_meshes=True,two_sided=True,
              blend_mode=ue.BlendMode.BLEND_MASKED,opacity_mask_clip_value=.49)
    graph=ue.MaterialEditingLibrary
    mask=graph.create_material_expression(mat,ue.MaterialExpressionCustom,-550,-356)
    port=configure(ue.CustomInput(),input_name="BladeUV")
    configure(mask,code=BLADE_MASK,inputs=[port],output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1)
    uv=graph.create_material_expression(mat,ue.MaterialExpressionTextureCoordinate,-770,-356)
    check(graph.connect_material_expressions(uv,"",mask,"BladeUV"),"Leaf UV")
    check(graph.connect_material_property(mask,"",ue.MaterialProperty.MP_OPACITY_MASK),"Missing blade mask")
    source=graph.create_material_expression(mat,ue.MaterialExpressionVertexColor,-550,0)
    pigment=graph.create_material_expression(mat,ue.MaterialExpressionMultiply,-220,0)
    # Keep the blades in shadow distinct without making the whole verge glow.
    # Per-instance variation works for all seven instanced species.
    random=graph.create_material_expression(mat,ue.MaterialExpressionPerInstanceRandom,-875,300)
    shade=graph.create_material_expression(mat,ue.MaterialExpressionLinearInterpolate,-550,300)
    configure(shade,const_a=.47,const_b=.91)
    check(graph.connect_material_expressions(random,"",shade,"Alpha"),"Variation")
    check(graph.connect_material_expressions(shade,"",pigment,"B"),"Shade")
    check(graph.connect_material_expressions(source,"",pigment,"A"),"Missing RGB")
    check(graph.connect_material_property(pigment,"",ue.MaterialProperty.MP_BASE_COLOR),"Missing output")
    # The standalone village uses two directional lights. A small amount of
    # diffuse colour remains on the shaded side of grass blades and needles.
    back=graph.create_material_expression(mat,ue.MaterialExpressionMultiply,-240,350)
    back.set_editor_property('const_b',.091)
    check(graph.connect_material_expressions(source,"",back,"A"),"Missing leaf fill")
    check(graph.connect_material_property(back,"",ue.MaterialProperty.MP_EMISSIVE_COLOR),"Missing foliage fill")
    rough=graph.create_material_expression(mat,ue.MaterialExpressionConstant,-230,220)
    rough.set_editor_property("r",.87)
    check(graph.connect_material_property(rough,"",ue.MaterialProperty.MP_ROUGHNESS),"Missing roughness")
    ue.MaterialEditingLibrary.recompile_material(mat)
    return mat

def import_one(tools,system,mat,source,uid):
    options=configure(ue.FbxImportUI(),automated_import_should_detect_type=False,
                      mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                      override_full_name=True,import_as_skeletal=False,import_mesh=True,
                      import_materials=False,import_textures=False,import_animations=False)
    configure(options.get_editor_property("static_mesh_import_data"),
              import_uniform_scale=1.,convert_scene=True,convert_scene_unit=True,
              force_front_x_axis=True,transform_vertex_to_absolute=True,
              combine_meshes=True,auto_generate_collision=False,import_mesh_lods=False,
              vertex_color_import_option=ue.VertexColorImportOption.REPLACE,
              generate_lightmap_u_vs=False)
    name='SM_RV_'+uid
    task=configure(ue.AssetImportTask(),filename=str(source),destination_path=folder,
                   destination_name=name,automated=True,replace_existing=False,save=False,options=options)
    tools.import_asset_tasks([task])
    items=list(task.get_objects())
    check(len(items)==1 and isinstance(items[0],ue.StaticMesh),f"Import {uid} failed")
    mesh=items[0]
    check(mesh.get_path_name()==f"{folder}/{name}.{name}",f"Unexpected name for {uid}")
    check(len(mesh.get_editor_property("static_materials"))==1,"Expected one material")
    mesh.set_material(0,mat)
    check(mesh.get_material(0)==mat and system.get_num_uv_channels(mesh,0)>=1,f"Material and UVs {uid}")
    box=mesh.get_bounds()
    dims=[2*box.box_extent.x,2*box.box_extent.y,2*box.box_extent.z]
    heights=((480,1450),(480,1450),(750,1750),(43,230),(10,89),(30,170),(10,161),(14,54))
    lo,hi=heights[names.index(uid)]
    check(lo<dims[2]<hi and min(dims)>1,f"Bad centimetre bounds for {uid} {dims}")
    triangles=mesh.get_num_triangles(0)
    check(triangles>0 and system.get_simple_collision_count(mesh)==0,"Unexpected mesh or collision")
    return mesh,dict(id=uid,dimensions_cm=dims,triangles=triangles,sha256=hashlib.sha256(source.read_bytes()).hexdigest())

def main():
    job=os.environ["REV_WOOD_JOB"]
    receipt=Path(os.environ["REV_WOOD_RECEIPT"])
    check(not receipt.exists(),"Choose a fresh receipt file.")
    ue.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    library=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    tools=ue.AssetToolsHelpers.get_asset_tools()
    meshes=[]
    if job=="Surfaces":
        expected=["M_RV_Pasture","M_RV_Brook","M_RV_Daybreak"]
    elif job=="Foliage":
        expected=["M_RV_Spring"]+["SM_RV_"+n for n in names]
    else:
        raise RuntimeError("Specify Surfaces or Foliage")
    for asset in expected:
        check(not library.does_asset_exist(f"{folder}/{asset}"),"Occupied destination "+asset)
    if job=="Surfaces":
        made=surfaces.create(ue,tools,folder)
    else:
        root=Path(os.environ["REV_WOOD_SOURCE"]).resolve(strict=True)
        check(not ue.SystemLibrary.get_console_variable_bool_value("Interchange.FeatureFlags.Import.FBX"),
              "Configure the project to use standard FBX import")
        system=ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
        mat=leaves(tools)
        made=[mat]
        for uid in names:
            mesh,meta=import_one(tools,system,mat,root/(uid+".fbx"),uid)
            made.append(mesh)
            meshes.append(meta)
            ue.log("RV_WOOD_MESH "+str(meta))
    for asset,key in zip(made,expected):
        check(asset.get_name()==key,"Unexpected object name")
        check(library.save_loaded_asset(asset,only_if_is_dirty=False),f"Could not save {key}")
        check(library.does_asset_exist(f"{folder}/{key}"),f"Could not verify {key}")
    check(len(made)==len(expected),"Missing content")
    with receipt.open('x',encoding='utf8') as out:
        json.dump(dict(action=job,destination=folder,objects=expected,meshes=meshes),out,indent=2)
    ue.log("RV_WOOD_PASS "+job)

if __name__=="__main__":
    main()
