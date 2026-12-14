"""CPU studio inspection of an existing editable timber yard and bare frame."""
import bpy,sys
from pathlib import Path
from mathutils import Vector as V
root=Path(sys.argv[sys.argv.index('--output')+1]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'TimberYard.blend'))
sc=bpy.context.scene
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=5;sc.cycles.max_bounces=3;sc.cycles.use_denoising=True
sc.world=bpy.data.worlds.new('Morning');sc.world.color=(.39,.43,.51)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.01))
floor=bpy.context.object;floor.name='Studio'
m=bpy.data.materials.new('Studio');m.diffuse_color=(.145,.133,.115,1);floor.data.materials.append(m)
def obj(name,data):
    o=bpy.data.objects.new(name,data);sc.collection.objects.link(o);return o
for pos,power,color,size in [((-6,4,7),1350,(1,.84,.69),4),((-5,-3,4),590,(.75,.8,1),4),((3,2,6),1850,(1,.85,.65),3)]:
    light=bpy.data.lights.new('Softbox','AREA');light.energy=power;light.color=color;light.shape='DISK';light.size=size
    o=obj('Softbox',light);o.location=pos;o.rotation_euler=(V((0,0,1))-o.location).to_track_quat('-Z','Y').to_euler()
cam=obj('Camera',bpy.data.cameras.new('Camera'));sc.camera=cam;cam.data.type='ORTHO'
sc.view_settings.look='AgX - Medium High Contrast'
def shoot(name,span,xyz,focus):
    cam.data.ortho_scale=span;cam.location=xyz;cam.rotation_euler=(V(focus)-cam.location).to_track_quat('-Z','Y').to_euler()
    sc.render.resolution_x=1280;sc.render.resolution_y=832;sc.render.resolution_percentage=100
    sc.render.filepath=str(root.parent/(root.name+'-'+name+'.png'));bpy.ops.render.render(write_still=True)
shoot('TimberYard',10.3,(-11,6,6),(0,0,1.38))
sc.objects['SM_RV_TimberYard'].hide_render=True
sc.objects['SM_RV_YardFrame'].hide_render=False
shoot('YardFrame',10.3,(-9,-6,6),(0,0,1.38))
