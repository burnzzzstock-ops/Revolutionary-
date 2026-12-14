"""Author small, tilled plots in metres in the Unreal material editor."""
from pathlib import Path
import importlib.util
import unreal as ue

source = Path(__file__).resolve().parent/'Woodland/surfaces.py'
spec = importlib.util.spec_from_file_location('rev_woodland', source)
land = importlib.util.module_from_spec(spec)
spec.loader.exec_module(land)

# Match the nearest row across the rounded shoulders and the compacted floor.
# The line and granule detail fades out at distance to avoid sparkle.
FIELD = land.NOISE + """
float2 p = (float2)Site.xy * .01 - (float2)Approach.xy;
float footprint = length(fwidth(p));
float fade = 1.-smoothstep(.012,.073,footprint);
float close = 1.-smoothstep(.003,.023,footprint);
float slow = f.detail(float2(p.x*1.8,p.y*.68));
float lumps = f.detail(p*float2(9.,6.));
float dust = lerp(.5,f.n(p*51.),fade);
float row = abs(frac(p.x/.86+.5)-.5)*.86;
float aisle = smoothstep(.22,.405,row+.083*(lumps-.5));
float grooves = f.n(float2(p.x*42.+.26*slow+.47*lumps,p.y*3.6));
float grit = lerp(.5,f.n(p*121.),close);
float2 q = p*float2(19.,29.);
float2 h = floor(q);
float2 d = frac(q)-.5 + .18*float2(f.hash(h)-.5,f.hash(h+25.)-.5);
float pebble = (1.-smoothstep(.09,.29,length(d)))*smoothstep(.63,.95,f.hash(h+19.))*fade;
float rim = smoothstep(-.16,.09,d.y+.52*d.x);
float a = saturate(.36*slow+.35*lumps+.21*dust+.08*grit);
float3 soil = lerp(float3(.034,.014,.008), float3(.237,.108,.047),smoothstep(.18,.87,a));
soil = lerp(soil,soil*float3(.72,.78,.87),aisle);
soil *= 1.+(.53*(grooves-.5)+.32*(dust-.5))*fade + .56*(grit-.5)*close;
soil = lerp(soil,lerp(float3(.037,.027,.017),float3(.34,.258,.162),rim),pebble*.84);
float crossrow = abs(frac((p.y+5.01)/.555+.5)-.5)*.555;
soil *= .64+.36*smoothstep(.045,.237,length(float2(row,crossrow))+.05*(lumps-.5));
float border = max(abs(p.x)*.98,abs(p.y)) + .51*(slow-.5)+.36*(lumps-.5);
float3 verge = lerp(float3(.038,.059,.016),float3(.193,.202,.055),saturate(.55*slow+.45*dust));
return lerp(soil,verge,smoothstep(5.37,5.97,border));
"""

def build():
    folder = '/Game/Revolutionary/Landscape'
    name = 'M_RV_Furrow'
    db = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    if db.does_asset_exist(folder+'/'+name):
        raise RuntimeError("Use a fresh import directory for the tilled soil")
    tools = ue.AssetToolsHelpers.get_asset_tools()
    material = land.surface(ue,tools,folder,name,FIELD,[
        ('Site',ue.MaterialExpressionWorldPosition),
        ('Approach',ue.MaterialExpressionVectorParameter)],.91)
    material.set_editor_property("used_with_instanced_static_meshes",True)
    ue.MaterialEditingLibrary.recompile_material(material)
    if not db.save_loaded_asset(material,only_if_is_dirty=False) or not db.does_asset_exist(folder+'/'+name):
        raise RuntimeError("Could not stage the furrow material")
    ue.log("REVOLUTIONARY_FURROW_READY "+material.get_path_name())

if __name__=="__main__":
    build()
