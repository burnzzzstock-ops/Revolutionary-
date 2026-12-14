"""Render the three construction stages as one orthographic Blender scene.
blender -b -t 4 --factory-startup -P art/homestead_study.py -- KIT PHASES OUTPUT.png [WIDTH]
KIT is the original village kit. PHASES includes both construction FBXs.
"""
from pathlib import Path
import bpy, sys
from mathutils import Vector
argv=sys.argv[sys.argv.index('--')+1:]
kit,phases,out=map(lambda s:Path(s).resolve(),argv[:3])
assert out.suffix=='.png' and not out.exists() and out.parent.is_dir()
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here/'src'))
import surfaces
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=24 if len(argv)<4 else 4
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.cycles.diffuse_bounces=2
scene.cycles.use_adaptive_sampling=True
scene.render.resolution_x=3840 if len(argv)<4 else int(argv[3])
scene.render.resolution_y=scene.render.resolution_x*9//16
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.world=bpy.data.worlds.new('Morning')
scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background']
bg.inputs['Color'].default_value=(.69,.79,1.,1.)
bg.inputs['Strength'].default_value=.76
def material(name,color,rough=.88,emissive=False):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*color,1.)
    bs.inputs['Roughness'].default_value=rough
    if emissive:
        bs.inputs['Emission Color'].default_value=(*color,1.)
        bs.inputs['Emission Strength'].default_value=1.
    return mat
dark=material('Pine ink',(.012,.033,.034))
soil=material('Sandy clay',(.298,.19,.104))
trim=material('Cut edge',(.17,.095,.047))
ivory=material('Cream',(.95,.87,.64),emissive=True)
gilt=material('Ochre',(.91,.47,.15),emissive=True)
stone=material('Faded ink',(.38,.53,.49),emissive=True)
atlas=surfaces.material(kit/'Textures')
def box(name,pos,size,mat,bevel=0.,rot=0.):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
    ob=bpy.context.object
    ob.name=name
    ob.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    ob.rotation_euler[2]=rot
    ob.data.materials.append(mat)
    if bevel:
        mod=ob.modifiers.new('Rounded edges','BEVEL')
        mod.width=bevel
        mod.segments=3
    return ob
cam=bpy.data.cameras.new('Parallel projection')
c=bpy.data.objects.new('Three views',cam)
scene.collection.objects.link(c)
scene.camera=c
cam.type='ORTHO'
cam.ortho_scale=39
center=Vector((0.,0.,2.2))
sight=Vector((.415,-.867,.623)).normalized()
c.location=center+54*sight
rot=(-sight).to_track_quat('-Z','Y')
c.rotation_euler=rot.to_euler()
right=rot@Vector((1,0,0))
up=rot@Vector((0,1,0))
def text(s,x,y,h,mat,align='LEFT',space=1.):
    font=bpy.data.curves.new(s,'FONT')
    font.body=s
    font.size=h
    font.align_x=align
    font.align_y='CENTER'
    font.space_character=space
    ob=bpy.data.objects.new(s,font)
    scene.collection.objects.link(ob)
    ob.rotation_euler=c.rotation_euler
    ob.location=center+right*x+up*y+10*sight
    ob.data.materials.append(mat)
    ob.visible_shadow=False
    ob.visible_diffuse=False
    return ob
def rule(x,y,width):
    ob=box('Rule',center+right*x+up*y+10*sight,(width,.022,.012),gilt)
    ob.rotation_euler=c.rotation_euler
    ob.visible_shadow=False
def sun(pos,strength,angle,color):
    obj=bpy.data.lights.new('Window light','SUN')
    obj.energy=strength
    obj.angle=angle
    obj.color=color
    ob=bpy.data.objects.new('Window light',obj)
    scene.collection.objects.link(ob)
    ob.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
sun((-6,-5,10),3.,.17,(1.,.865,.69))
sun((4,6,5),1.3,.36,(.8,.91,1.))
box('Backdrop',(0,0,-1.05),(200,200,.5),dark)
text('R E V O L U T I O N A R Y     /     A L D E R   B R O O K',-18,9.67,.37,gilt)
text('A house takes shape',-18,8.03,1.74,ivory)
text('BLENDER    /    ART STUDY',18,9.67,.35,stone,'RIGHT',1.16)
text('MASSACHUSETTS     1775',18,7.82,.45,ivory,'RIGHT',1.09)
rule(0,6.55,36)
for col,(suffix,title,note) in enumerate([('_Foundation','Fieldstone & sill','Footing, floor joists and steps'),('_Frame','Timber frame','Posts, braces and roof timbers'),('','Clapboard dwelling','Completed house from the village kit')]):
    shift=(col-1)*12.35
    origin=right*shift
    box('Earth section',origin+Vector((0,-.25,-.326)),(9.18,8.13,.625),trim,.11)
    box('Grade',origin+Vector((0,-.25,-.062)),(9.18,8.13,.114),soil,.05)
    name='SM_RV_TimberDwelling'+suffix
    source,=(phases if suffix else kit/'FBX').rglob(name+'.fbx')
    bpy.ops.import_scene.fbx(filepath=str(source),use_image_search=False,use_custom_normals=False,use_custom_props=False)
    for ob in list(bpy.context.selected_objects):
        if ob.name.startswith('UCX_') or ob.type!='MESH':
            ob.hide_render=True
            continue
        print('MODEL',ob.name,tuple(round(v,2) for v in ob.dimensions))
        assert 7.5<ob.dimensions.x<10.0
        ob.location+=origin
        ob.data.materials.clear()
        ob.data.materials.append(atlas)
        for p in ob.data.polygons:p.material_index=0
    rule(shift,-6.12,11.22)
    text('0'+str(col+1),shift-5.61,-7.39,.51,gilt)
    text(title,shift-4.49,-7.39,.852,ivory)
    text(note,shift-4.49,-8.55,.435,stone)
scene.render.filepath=str(out)
bpy.ops.render.render(write_still=True)
assert out.is_file()
print('STUDY_PASS',out)
