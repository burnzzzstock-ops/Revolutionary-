"""Original next-integration handcart, modeled in runtime metres. No rendering."""
import argparse
import hashlib
import json
from math import cos, sin, pi, tau
from pathlib import Path
import shutil
import sys
import bpy
from mathutils import Vector


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream,'sha256').hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,required=True,help='Original art/src folder')
    parser.add_argument('--kit',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    sys.path.insert(0,str(args.source.resolve()))
    from timber import Builder
    from wheelwright import _band
    import surfaces

    class StageBuilder(Builder):
        def mesh(self,verts,faces,mat):
            # Inverse of the existing UE import mapping 100*(-Y,-X,Z).
            # The reflection requires reversed winding to retain outward shells.
            super().mesh([(-v[1],-v[0],v[2]) for v in verts],[tuple(reversed(f)) for f in faces],mat)

    def bed():
        g=StageBuilder(0)
        g.group('Axle and paired oak runners')
        g.box((0,0,.395),(.105,1.34,.115),'oakDark',bevel=.008)
        for side in (-1,1):
            g.cyl((0,side*.45,.395),(0,side*.674,.395),.027,'iron',12)
            g.box((.28,side*.395,.49),(2.25,.07,.09),'oak',bevel=.008)
            g.cyl((1.15,side*.395,.49),(1.402,side*.395,.49),.041,'oakLight',12,.036)
            for x in (-.60,.60):
                g.box((x,side*.395,.49),(.07,.086,.106),'iron',bevel=.003)
            g.box((0,side*.395,.458),(.22,.09,.022),'iron',bevel=.002)
        g.group('Planked bed and tenoned crossmembers')
        for x in (-.58,0,.58):
            g.box((x,0,.49),(.09,.88,.105),'oakDark',bevel=.005)
        for j in range(5):
            g.box((0,(j-2)*.153,.541),(1.55,.148,.054),('oak','oakLight','pine','oak','aged')[j],bevel=.003)
        g.group('Side rails stakes and pegged shoulders')
        for side in (-1,1):
            g.box((0,side*.43,.66),(1.55,.06,.16),'oak',bevel=.006)
            for end in (-1,1):
                x=end*.58
                g.box((x,side*.44,.82),(.075,.065,.60),'oakDark',bevel=.005)
                g.box((x,side*.44,.555),(.10,.084,.042),'oakLight',bevel=.003)
                g.cyl((x,side*.40,.66),(x,side*.487,.66),.017,'oakLight',8,.014)
                g.box((x,side*.48,.54),(.10,.019,.11),'iron',bevel=.003)
                for z in (.51,.58):
                    g.cyl((x,side*.477,z),(x,side*.50,z),.012,'iron',8)
        g.group('End cleats and small forged corner shoes')
        for end in (-1,1):
            g.box((end*.733,0,.601),(.065,.82,.067),'oakLight',bevel=.004)
            for side in (-1,1):
                g.box((end*.738,side*.398,.546),(.09,.084,.027),'iron',bevel=.003)
        return g

    def wheel():
        g=StageBuilder(0)
        g.group('Six joined felloes and continuous iron tyre')
        for i in range(6):
            _band(g,(0,0,0),.070,.316,.382,('oak','oakLight','oak','aged','oak','oakLight')[i],
                  8,axis=1,start=i*tau/6+.0015,arc=tau/6-.003)
        _band(g,(0,0,0),.082,.379,.395,'iron',64,axis=1)
        g.group('Twelve tapered spokes with seated tenons')
        for i in range(12):
            angle=i*tau/12
            x,z=cos(angle),sin(angle)
            # A chamfered spoke and narrower rim tenon are both closed solids.
            g.beam((x*.082,0,z*.082),(x*.331,0,z*.331),.038,.041,'oakLight' if i%3==0 else 'oak',.006)
            g.beam((x*.313,0,z*.313),(x*.344,0,z*.344),.021,.026,'oakDark',.002)
        g.group('Turned hub iron collars and axle bore accent')
        g.cyl((0,-.094,0),(0,-.048,0),.073,'oakDark',16,.093)
        g.cyl((0,-.048,0),(0,.048,0),.093,'oak',16)
        g.cyl((0,.048,0),(0,.094,0),.093,'oakLight',16,.073)
        for side in (-1,1):
            _band(g,(0,side*.063,0),.023,.079,.089,'iron',24,axis=1)
            _band(g,(0,side*.095,0),.013,.024,.065,'iron',24,axis=1)
            g.cyl((0,side*.097,0),(0,side*.104,0),.023,'shadow',12)
        return g

    def load():
        g=StageBuilder(0)
        g.group('Fifteen timbers matching the current visual load')
        for k in range(3):
            for j in range(5):
                g.box((.04*((j+k)%3)-.04,(j-2)*.153,.64+k*.158),(1.96,.146,.144),
                      ('oakLight','pine','oakLight','aged','pine')[(j+k)%5],bevel=.007)
        g.group('Bearing spacers between layers')
        for z in (.719,.877):
            for x in (-.55,.55):
                g.box((x,0,z),(.065,.766,.014),'oakDark',bevel=.002)
        g.group('Rope bindings over load and beneath the deck')
        for x in (-.55,.55):
            g.box((x,0,1.043),(.032,.81,.028),'rope',bevel=.004)
            g.box((x,0,.554),(.032,.81,.025),'rope',bevel=.004)
            for side in (-1,1):
                g.box((x,side*.395,.799),(.032,.025,.49),'rope',bevel=.004)
                if side==1:
                    g.box((x,.416,.84),(.062,.045,.046),'rope',(0,0,.3),.007)
        return g

    root=args.output.resolve()
    if root.exists() and any(root.iterdir()):
        raise ValueError('Use an empty output folder')
    root.mkdir(parents=True,exist_ok=True)
    texture_dir=root/'Textures';texture_dir.mkdir()
    atlas=json.loads((args.kit/'manifest.json').read_text())
    texture_records={}
    for key in ('BC','N_GL','ORM'):
        record=atlas['textures'][key];source=args.kit/record['file']
        assert sha(source)==record['sha256']
        target=texture_dir/source.name;shutil.copyfile(source,target)
        texture_records[key]={'file':'Textures/'+target.name,'sha256':sha(target)}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene;scene.name='Handcart | Next integration study'
    scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=1
    scene.render.threads_mode='FIXED';scene.render.threads=1
    material=surfaces.material(texture_dir)
    manifest={'schema':'revolutionary.handcart.1','status':'future art prototype; not imported or integrated',
              'units':'metres','blender_front':'-Y','up':'+Z','runtime_axes':'+X forward, +Y axle, +Z up',
              'runtime_from_blender_m':'(-Y,-X,Z)','ue_import_cm':'100*(-Y,-X,Z)',
              'wheel_radius_m':.395,'wheel_axle_local':[0,1,0],
              'wheel_centres_stage_m':[[0,-.563,.395],[0,.563,.395]],
              'load_contacts_stage_m':[[x,y,.568] for x in (-.55,.55) for y in (-.306,.306)],
              'grips_stage_m':[[1.28,-.395,.49],[1.28,.395,.49]],
              'material':'M_RV_AlderBrook','textures':texture_records,'assets':[],
              'provenance':'Original mesh design for Revolutionary using its original procedural atlas and builder helpers; no external art.',
              'source_hashes':{p.name:sha(p) for p in [Path(__file__),args.source/'timber.py',args.source/'surfaces.py',args.source/'wheelwright.py']}}
    for key,maker in (('Bed',bed),('Wheel',wheel),('Load',load)):
        name='SM_RV_Handcart_'+key
        col=bpy.data.collections.new(key+' | Editable source');scene.collection.children.link(col)
        g=maker();batch=g.merged();obj=batch.make(name,scene.collection,material)
        bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
        path=root/(name+'.fbx')
        assert bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},
            global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Y',axis_up='Z',
            use_triangles=True,bake_anim=False,path_mode='RELATIVE',mesh_smooth_type='FACE')=={'FINISHED'}
        stage=[(-v[1],-v[0],v[2]) for v in batch.verts]
        bounds=[[round(op(v),7) for v in zip(*stage)] for op in (min,max)]
        manifest['assets'].append(dict(id=key,mesh=name,file=path.name,sha256=sha(path),
            triangles=sum(len(f)-2 for f in batch.faces),bounds_stage_m=bounds,pivot_stage_m=[0,0,0],collision=[]))
        bpy.data.objects.remove(obj,do_unlink=True)
        for part,mesh in g.parts.items():
            if mesh.faces:
                editable=mesh.make(key+' | '+part,col,material)
                if key=='Wheel':
                    # Two linked instances in the assembly; the exported wheel remains at its axle pivot.
                    editable.location=(.563,0,.395)
                    other=editable.copy();other.data=editable.data;col.objects.link(other)
                    other.location=(-.563,0,.395)
        print('BUILT',name,manifest['assets'][-1]['triangles'],bounds,flush=True)
    bpy.ops.file.pack_all()
    for image in bpy.data.images:
        if image.source=='FILE':image.filepath='//Textures/'+Path(image.filepath).name
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                area.spaces.active.region_3d.view_distance=4
                area.spaces.active.region_3d.view_location=Vector((0,0,.5))
                area.spaces.active.shading.color_type='TEXTURE'
    blend=root/'Handcart.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(blend),compress=True)
    manifest['blend']={'file':blend.name,'sha256':sha(blend)}
    (root/'manifest.json').write_text(json.dumps(manifest,indent=2,allow_nan=False)+'\n',encoding='utf8')


if __name__=='__main__':main()
