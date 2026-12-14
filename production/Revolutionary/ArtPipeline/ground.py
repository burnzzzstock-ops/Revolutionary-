"""Create the shared world-space tint material in a rendered Unreal editor."""
import unreal as ue

def build():
    folder = "/Game/Revolutionary/Landscape"
    name = "M_RV_Meadow"
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    path = f"{folder}/{name}"
    if assets.does_asset_exist(path):
        raise RuntimeError("Material already exists. Inspect it before making another version.")
    editor = ue.MaterialEditingLibrary
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create landscape material")
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    def node(kind, x, y, **properties):
        obj = editor.create_material_expression(mat,kind,x,y)
        for key, value in properties.items():
            obj.set_editor_property(key,value)
        return obj

    tint = node(ue.MaterialExpressionVectorParameter,-650,-200,parameter_name="Color",
                default_value=ue.LinearColor(0.19,0.27,0.09,1.0))
    noise = node(ue.MaterialExpressionNoise,-650,100,scale=0.0028,levels=2,output_min=0.57,output_max=0.95)
    mult = node(ue.MaterialExpressionMultiply,-300,-100)
    rough = node(ue.MaterialExpressionConstant,-300,190,r=0.88)
    if not all([editor.connect_material_expressions(tint,"",mult,"A"),
                editor.connect_material_expressions(noise,"",mult,"B"),
                editor.connect_material_property(mult,"",ue.MaterialProperty.MP_BASE_COLOR),
                editor.connect_material_property(rough,"",ue.MaterialProperty.MP_ROUGHNESS)]):
        raise RuntimeError("Incomplete color or noise graph")
    editor.recompile_material(mat)
    if not assets.save_loaded_asset(mat,only_if_is_dirty=False) or not assets.does_asset_exist(path):
        raise RuntimeError("Unverified ground material")
    ue.log("REVOLUTIONARY_GROUND_READY "+mat.get_path_name())

if __name__=="__main__":
    build()
