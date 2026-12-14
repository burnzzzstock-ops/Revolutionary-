"""blender -b --factory-startup -t 6 --python-exit-code 2 -P build.py -- OUTPUT_FOLDER"""
from pathlib import Path
import sys, bpy, json, hashlib, argparse
sys.path.insert(0,str(Path(__file__).resolve().parent))
import surfaces,crossing,wheelwright,outbuildings
from timber import Builder
from mathutils import Vector
args=argparse.ArgumentParser()
args.add_argument('kit',type=Path)
args.add_argument('--rebake',action='store_true')
arg=args.parse_args(sys.argv[sys.argv.index('--')+1:])
kit=arg.kit.resolve()
for folder in ('Textures','FBX','LOD1','Renders'):
    (kit/folder).mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.name='Alder Brook | Asset library'
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=1
tex=kit/'Textures'
if arg.rebake or not all((tex/(surfaces.PFX+x+'.png')).exists() for x in ('BC','N_GL','ORM')):surfaces.bake(tex)
m=surfaces.material(tex)
assets={}
if (Path(__file__).parent/'dwelling.py').is_file():
    import dwelling
    assets.update(dwelling.ASSETS)
for mod in (outbuildings,crossing,wheelwright):assets.update(mod.ASSETS)
positions=dict(TimberDwelling=(-11,6),EnglishBarn=(0,6),VillageSmithy=(12,6),TimberBridge=(-12,-4),
               SplitRail=(-8,-2),FenceEnd=(-2,-2),FieldGate=(-5,-2),FieldstoneWall=(-8,-4),SupplyWagon=(2,-3),
               SupplyWagonEmpty=(6,-3),Barrel=(9,-3),Crate=(10.2,-3),GrainSack=(11.4,-3))
walls={'TimberDwelling':[7.8,5.6],'EnglishBarn':[10.2,6.4],'VillageSmithy':[8.6,5.0]}
def col(name,parent=None):
    c=bpy.data.collections.new(name);(parent or sc.collection).children.link(c);return c
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def filedata(path):return {'file':path.relative_to(kit).as_posix(),'sha256':sha(path)}
data={'schema':'revolutionary.alderbrook.1','kit':'AlderBrook','blender':bpy.app.version_string,'units':'m',
      'up':'+Z','front':'-Y','cm_per_m':100,'material_slots':[surfaces.NAME],
      'textures':{k:filedata(tex/(surfaces.PFX+k+'.png')) for k in ('BC','N_GL','ORM')},
      'surface_grid_bottom_to_top':list(surfaces.PALETTE.keys()),'surface_grid_size':[6,6],
      'provenance':'Original procedural geometry and textures by the Revolutionary Blender art team. No third-party mesh or photo data. See README.md for research and rights notes.',
      'assets':[]}
for key,func in assets.items():
    name='SM_RV_'+key
    container=col(key)
    item={'id':key,'mesh':name,'material_slots':[surfaces.NAME],'source':func.__module__+'.py',
          'front':'-Y','pivot':'base center at ground','lods':[]}
    if key in walls:item.update(wall_footprint_m=walls[key],pivot='wall footprint center at grade')
    if key in ['SplitRail','FieldGate','FieldstoneWall']:item.update(pivot='start socket at grade',snap_end_m=[3,0,0])
    if key=='TimberBridge':item.update(pivot='deck center at grade',clear_width_m=3.004,ends_m=[[0,-5,0],[0,5,0]])
    if key.startswith('SupplyWagon'):item.update(pivot='ground under bed center',cargo_bounds_m=[[-.60,-1.27,.91],[.6,1.27,1.445]])
    for lod in (0,1):
        g=Builder(lod);func(g)
        src=col(f'{key} | LOD{lod}',container)
        merged=g.merged()
        ob=merged.make(name,src,m)
        assert ob.name==name,(ob.name,name)
        hulls=[]
        if not lod:
            cc=col(key+' | UCX',container)
            for i,h in enumerate(g.hulls):
                u=h.make(f'UCX_{name}_{i:02d}',cc,None);u.display_type='WIRE';u.hide_render=True;hulls.append(u)
        bpy.ops.object.select_all(action='DESELECT')
        for o in [ob]+hulls:o.select_set(True)
        bpy.context.view_layer.objects.active=ob
        f=kit/('LOD1' if lod else 'FBX')/(name+('_LOD1' if lod else '')+'.fbx')
        result=bpy.ops.export_scene.fbx(filepath=str(f),use_selection=True,object_types={'MESH'},global_scale=1,
            apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Y',axis_up='Z',
            use_triangles=True,bake_anim=False,path_mode='RELATIVE',mesh_smooth_type='FACE')
        assert 'FINISHED' in result
        bounds=[[round(op(x),6) for x in zip(*merged.verts)] for op in (min,max)]
        tris=sum(len(p)-2 for p in merged.faces)
        entry=dict(filedata(f),level=lod,mesh=name,triangles=tris,bounds_m=bounds,collision=[u.name for u in hulls])
        item['lods'].append(entry)
        print('BUILT',key,lod,tris,bounds,len(hulls),flush=True)
        if not lod:
            item['dimensions_m']=[round(b-a,6) for a,b in zip(*bounds)]
            item['footprint_m']=item['dimensions_m'][:2]
            item['footprint_bounds_m']=[b[:2] for b in bounds]
            item['pivot_offset_to_center_m']=[round((a+b)/2,6) for a,b in zip(*bounds)]
            item['library_location_m']=[*positions[key],0]
            for u in hulls:u.location=item['library_location_m']
            cc.hide_viewport=True;cc.hide_render=True
        bpy.data.objects.remove(ob,do_unlink=True)
        for part,batch in g.parts.items():
            if batch.faces:
                partob=batch.make(f'{key} • {lod} • {part}',src,m)
                partob.location=item['library_location_m']
        src.hide_render=src.hide_viewport=bool(lod)
    assert item['lods'][1]['triangles']<item['lods'][0]['triangles']
    data['assets'].append(item)
(kit/'manifest.json').write_text(json.dumps(data,indent=2),encoding='utf8')
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active=None
bpy.ops.file.pack_all()
for screen in bpy.data.screens:
    for a in screen.areas:
        if a.type=='VIEW_3D':
            a.spaces.active.region_3d.view_distance=35
            a.spaces.active.region_3d.view_location=Vector((0,0,1))
            a.spaces.active.shading.color_type='TEXTURE';a.spaces.active.overlay.show_floor=False
            a.spaces.active.shading.show_cavity=True
bpy.ops.wm.save_as_mainfile(filepath=str(kit/'AlderBrook_Library.blend'),compress=True)
