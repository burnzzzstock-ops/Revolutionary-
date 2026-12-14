"""Render actual export geometry in a small working hamlet. Blender 4.5 LTS."""
import bpy,sys,math,random,os,argparse,json
from pathlib import Path
import numpy as np
from mathutils import Vector as V, Matrix, Euler
from math import sin,cos,exp,pi,sqrt,hypot,radians,atan2
sys.path.insert(0,str(Path(__file__).resolve().parent))
import surfaces,trees
parser=argparse.ArgumentParser()
parser.add_argument('kit',type=Path)
parser.add_argument('--preview',type=Path)
parser.add_argument('--width',type=int,default=2000)
parser.add_argument('--samples',type=int,default=14)
parser.add_argument('--camera',default='Crossing')
parser.add_argument('--no-render',action='store_true',help='Save the village blend without rendering')
opt=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
kit=opt.kit.resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.name='Alder Brook | The mill road'
sc.unit_settings.system='METRIC'
rng=random.Random(728)
u=rng.uniform
def collection(name):
    c=bpy.data.collections.new(name);sc.collection.children.link(c);return c
art=collection('01   |   Alder Brook • shipped meshes')
land=collection('02   |   Stream, banks and wheel tracks')
flora=collection('03   |   Woods, meadow and flowers')
light=collection('04   |   Afternoon light and cameras')
def obj(name,data,coll,loc=(0,0,0),ang=0,s=1):
    o=bpy.data.objects.new(name,data);coll.objects.link(o)
    o.location=loc;o.rotation_euler[2]=radians(ang);o.scale=(s,s,s) if isinstance(s,(float,int)) else s
    return o
def mesh(name,verts,faces,mats,idx=None):
    me=bpy.data.meshes.new(name)
    me.from_pydata(verts,[],faces)
    for m in mats:me.materials.append(m)
    if idx is not None:me.polygons.foreach_set('material_index',np.array(idx,dtype='i'))
    me.update()
    return me
def rgb(h):
    return tuple((x/255)**2.2 for x in bytes.fromhex(h))+(1,)
def swatch(title,h,rough=.8,sheen=0):
    m=bpy.data.materials.new(title);m.use_nodes=True;m.diffuse_color=rgb(h)
    p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=rgb(h);p.inputs['Roughness'].default_value=rough
    if sheen:
        p.inputs['Emission Color'].default_value=rgb(h);p.inputs['Emission Strength'].default_value=sheen
    return m
def textured(name,base,scale,strength):
    m=swatch(name,base)
    t=m.node_tree;new=t.nodes.new;link=t.links.new
    p=t.nodes['Principled BSDF']
    co=new('ShaderNodeTexCoord');co.location=(-1330,100)
    noise=new('ShaderNodeTexNoise');noise.location=(-860,50);noise.inputs['Scale'].default_value=scale;noise.inputs['Detail'].default_value=6
    link(co.outputs['Object'],noise.inputs[0])
    b=new('ShaderNodeBump');b.location=(-340,-240)
    b.inputs['Strength'].default_value=strength;b.inputs['Distance'].default_value=.035
    link(noise.outputs[0],b.inputs['Height']);link(b.outputs[0],p.inputs['Normal'])
    return m,t,p,noise
mat=surfaces.material(kit/'Textures')
lib={}
for a in json.loads((kit/'manifest.json').read_text(encoding='utf8'))['assets']:
    bpy.ops.import_scene.fbx(filepath=str(kit/a['lods'][0]['file']),use_image_search=False,use_custom_normals=False,use_custom_props=False)
    ob=bpy.data.objects[a['mesh']]
    me=ob.data;me.transform(ob.matrix_world);me.materials.clear();me.materials.append(mat)
    lib[a['id']]=me
    for item in list(bpy.context.selected_objects):bpy.data.objects.remove(item,do_unlink=True)
def put(key,x,y,a=0,z=0):
    return obj(key,lib[key],art,(x,y,z),a)
def moor(x,y):
    return -10+.78*sin(.27*(x+1))*(1-exp(-((x+1)/3)**2))
def grade(x,y):
    d=abs(y-moor(x,y));v=max(0,min(1,(d-2.62)/2.03))
    deck=-1.66*(1-v*v*(3-2*v))
    lift=max(0,min(1,(max(abs(x)*.92,y)-15)/13))
    return deck-.027+.017*sin(2*x+y)*cos(1.24*y-x)+lift*(1.1+1.16*sin(x*.21)*cos(y*.17)+.042*max(0,y-13))
def lane(x,y):
    # Fork around the cottage. The two shallow wheel ruts follow each bend.
    k=max(0,min(1,(y+5)/9));c=-1-3.46*k*k*(3-2*k)+.76*max(0,sin((y-4)*.52))*max(0,min(1,(y-4)*.5))
    d1=abs(x-c)
    d2=abs(y+2.0-.39*sin(x*.48)-.037*x)
    if x<-11:d2+=(-x-11)
    if x>7:d2=max(0,d2+(x-7)*.19)
    d3=abs(x-1.56)+max(0,-2-y)+max(0,y-1.71)
    d4=abs(x-9.95)+max(0,-1.85-y)+max(0,y-6.4)
    smith=max(abs(x+9.12)-2.96,0)+max(-y-1.8,y-1.07,0)
    road=min(d1,d2+.14,d4+.06)
    return min(road,d3+.92,smith+.76),abs(road-.842)
def ground(x,y):
    d,r=lane(x,y)
    return grade(x,y)-.034*exp(-(r/.115)**2)
put('TimberDwelling',1.56,4.24,-4)
shop=put('VillageSmithy',-9.55,3.09,18)
put('EnglishBarn',12.35,10.66,-21)
put('TimberBridge',-1,-10)
put('SupplyWagon',6.71,-1.35,-77,-.023)
put('SupplyWagonEmpty',-7.42,9.15,43)
for x,y,key,ang in [(4.49,1.04,'Barrel',0),(5.19,.99,'Barrel',13),(4.93,.52,'GrainSack',-18),(3.81,1.02,'Crate',5),(-6.38,.19,'Barrel',12),(-6.69,-.525,'Barrel',8),(-7.46,-.34,'Crate',-25),(-7.72,-.92,'GrainSack',9),(-7.22,-1.02,'GrainSack',-13),(-.01,1.54,'Barrel',17),(8.38,5.33,'Barrel',5),(8.77,4.59,'Crate',3)]:put(key,x,y,ang,-.016)
def run(x,y,a,n,kind='SplitRail',gate=-1):
    for i in range(n):
        put('FieldGate' if i==gate else kind,x,y,a)
        x+=3*cos(radians(a));y+=3*sin(radians(a))
    if kind!='FieldstoneWall':put('FenceEnd',x,y,a)
run(-3.9,-4.6,176,5,'FieldstoneWall')
run(2.2,-4.35,5,1)
run(8.7,-4.16,4,3,gate=1)
run(-16.3,-3.3,83,7)
run(7.05,2.1,7,1,'FieldstoneWall')
run(-2.76,1.7,90,4)
run(6.93,2.44,92,5)
run(-13.7,7.02,0,3,'FieldstoneWall')
run(-4.1,-15.7,-122,3)
run(1.75,-15.44,-12,5)

print('Village staged',flush=True)

def tile(t):
    return np.array(rgb(t)[:3])
earth,t,p,no=textured('Ruts • dry loam and moss','918056',11,.48)
attr=t.nodes.new('ShaderNodeAttribute');attr.attribute_name='Pigment';attr.location=(-860,310)
contrast=t.nodes.new('ShaderNodeValToRGB');contrast.location=(-580,20)
contrast.color_ramp.elements[0].position=.26;contrast.color_ramp.elements[0].color=(.42,.385,.31,1)
contrast.color_ramp.elements[1].position=.73;contrast.color_ramp.elements[1].color=(1.34,1.29,1.2,1)
mix=t.nodes.new('ShaderNodeMixRGB');mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1;mix.location=(-276,185)
t.links.new(no.outputs[0],contrast.inputs[0]);t.links.new(contrast.outputs[0],mix.inputs[2]);t.links.new(attr.outputs[0],mix.inputs[1]);t.links.new(mix.outputs[0],p.inputs['Base Color'])
soil=tile('b08961');rut=tile('805437');moss=tile('798237');bank=tile('6a5640')
def grid(a,b,n):
    return [a+(b-a)*i/n for i in range(n)]
xs=grid(-74,-19,61)+grid(-19,19,406)+grid(19,74,61)+[74]
ys=grid(-36,-17,35)+grid(-17,15,340)+grid(15,75,68)+[75]
v=[];f=[];cols=[];nx=len(xs)
for iy,y in enumerate(ys):
    for ix,x in enumerate(xs):
        z=ground(x,y);d,r=lane(x,y)
        v.append((x,y,z))
        if ix and iy:
            k=iy*nx+ix;f.append((k-nx-1,k-nx,k,k-1))
        softness=sin(x*3.62+y*3.46)*.08+sin(y*9.4-x*5.28)*.064+.15*sin(x*1.8-y)
        a=max(0,min(1,(d-1.29+softness)*2.13))
        b=max(0,min(1,(r-.064+softness*.13)*6.7))
        col=(soil*b+rut*(1-b))*(1-a)+moss*a
        if z<-.29:col=bank
        w=u(.92,1.07)+.14*sin(x*.62+y*1.12)*sin(x*2.61-y)
        cols.append((*list(col*w),1))
me=mesh('Banks',v,f,[earth]);co=me.color_attributes.new(name='Pigment',type='FLOAT_COLOR',domain='POINT')
co.data.foreach_set('color',np.array(cols,dtype='f').ravel());me.polygons.foreach_set('use_smooth',np.ones(len(f),dtype=bool))
obj('Mill road',me,land)
del v,f,cols
water,t,p,no=textured('Brook • shallow green','345757',4,.31)
p.inputs['Roughness'].default_value=.105;p.inputs['Metallic'].default_value=.33;p.inputs['IOR'].default_value=1.333
p.inputs['Coat Weight'].default_value=.29;p.inputs['Coat Roughness'].default_value=.125
v=[];f=[]
for j in range(87):
    for i in range(354):
        x=-23+i*.13;y=-16+j*.136
        v.append((x,y,-.91+.012*sin(6*y+2*x+1.41*sin(x*3))+.009*sin(x*8+y*7.3)+u(-.008,.008)))
        k=len(v)-1
        if i*j:f.append((k-355,k-354,k,k-1))
me=mesh('Surface',v,f,[water]);me.polygons.foreach_set('use_smooth',np.ones(len(f),dtype=bool));obj('Alder Brook',me,land)
print('Ground completed',flush=True)
import bmesh
rockmats=[textured('Glacial • '+name,col,7,.76)[0] for name,col in (('slate','655e52'),('grey','78776d'),('warm','9e8872'),('lichen','85815f'))]
rocks=[]
for i in range(10):
    bm=bmesh.new();bmesh.ops.create_icosphere(bm,subdivisions=2,radius=1)
    for a in bm.verts:
        a.co*=u(.8,1.15);a.co.z=max(-.65,min(.67,a.co.z))
    me=bpy.data.meshes.new('Fieldstone');bm.to_mesh(me);bm.free()
    me.materials.append(rng.choice(rockmats));rocks.append(me)
def stone(x,y,z,r):
    o=obj('Cobble',rng.choice(rocks),land,(x,y,z),u(0,360),(r,r*u(.56,1.18),r*u(.54,1.18)));o.rotation_euler[0]=u(-.48,.48)
for i in range(460):
    x=u(-21,21);y=moor(x,0)+rng.choice((-1,1))*u(2.18,4.77)
    if abs(x+1)>1.85:stone(x,y,ground(x,y)+.03,u(.06,.54))
for i in range(1250):
    x=u(-15,17);y=u(-7,8)
    if lane(x,y)[0]<1.91:stone(x,y,ground(x,y)-.008,u(.014,.075))
for x,y,r in [(-5.42,-9.25,.84),(6.6,-10.44,.91),(6.85,-10.11,.89),(7.65,-10.29,.83),(-9.1,-10.83,1.36),(4.62,-8.73,.93)]:
    stone(x,y,-1.22,r)

greens=[swatch('Meadow • '+str(i),col,.77,.045) for i,col in enumerate(('61662e','868b3a','9d9e4c','abaf59','577032','a49644','c2ac63','ecd798','fff6d7','d98c23'))]
def meadow(seed,flower=False):
    rr=random.Random(seed);v=[];f=[];indices=[]
    for k in range(162):
        x=rr.uniform(-.51,.51);y=rr.uniform(-.5,.5)
        w=rr.uniform(.007,.019);a=rr.uniform(0,6.28);h=rr.uniform(.056,.225)
        dx=sin(a)*w;dy=cos(a)*w;lx=h*.59*cos(a);ly=-h*.66*sin(a)
        i=len(v)
        v.extend([(x-dx,y-dy,-.035),(x+dx,y+dy,-.035),(x+.32*lx+.62*dx,y+.32*ly+.62*dy,h*.63),(x+.32*lx-.62*dx,y+.32*ly-.62*dy,h*.63),(x+lx,y+ly,h)])
        f.extend([(i,i+1,i+2,i+3),(i+3,i+2,i+4)])
        m=rr.choice((0,0,1,1,1,2,4,5));indices.extend((m,rr.choice((m,1,2,3,5,6))))
        if flower and k%8==1:
            i=len(v);h+=.16
            v.extend([(x-.005,y,0),(x+.005,y,0),(x+.005,y,h),(x-.005,y,h)])
            f.append((i,i+1,i+2,i+3));indices.append(1)
            i=len(v);v.append((x,y,h-.006))
            for j in range(6):
                d=j*pi/3;v.append((x+.038*sin(d),y+.038*cos(d),h+rr.uniform(.002,.024)))
                f.append((i,i+1+(j+1)%6,i+1+j));indices.append(8 if seed%3 else 9)
    return mesh('Bentgrass',v,f,greens,indices)
tufts=[meadow(i,i>=8) for i in range(12)]
for i in range(4800):
    x=u(-24,24);y=u(-19,18);d,_=lane(x,y)
    if d<1.55 or abs(y-moor(x,y))<3.57 or (-14<x<-4.8 and -.6<y<6.2) or (abs(x+1)<2.04 and -15.5<y<-4.6):continue
    if (-2.41<x<5.32 and 1.4<y<7) or (7.1<x<16.43 and 5.4<y<10.4):continue
    t=min(1.,max(.26,(d-1.44)*1.6));s=u(.59,1.48)*t
    obj('Field',rng.choice(tufts[:8] if rng.random()<.9 else tufts[8:]),flora,(x,y,ground(x,y)-.013),u(0,360),(s,s,s*u(.61,1.38)))
for x,y in [(0,1),(-1.68,1.34),(2.93,1.15),(3.45,.98),(5.57,.82),(2.3,-4.1),(2.8,-4.75),(-4.6,-4.19),(-6.93,-4.92),(-9.43,-4.52)]:
    obj('Wildflowers',rng.choice(tufts[8:]),flora,(x,y,grade(x,y)),u(0,360),.94)
leaf=[swatch('Leaves • '+str(i),k,.82,.088 if i>=2 else 0) for i,k in enumerate(('52402e','766148','344428','50632b','758033','9b9e45','bfb345'))]
canopy=[]
for i in range(5):
    v,f,ids=trees.tree(149+i);canopy.append(mesh('Maple' if i%2==0 else 'Oak',v,f,leaf,ids))
def tree(x,y,s):
    obj('Woodlot',rng.choice(canopy),flora,(x,y,grade(x,y)-.12),u(0,360),s)
for x,y,s in [(-14.8,-1.76,1.43),(-13.78,-4.22,.83),(-13,8,1.26),(-6.71,8,1.08),(-1.04,11,1.07),(5.06,11.66,.74),(18.66,1.23,1.19),(15.76,-4.84,1.02),(-11.34,-14,1.5),(13.05,-14.5,1.31),(-12.37,-16.4,1.27),(15,-16.87,.92)]:tree(x,y,s)
for i in range(160):
    x=u(-43,43);y=u(13,47)
    if y>17 or x < -13:tree(x,y,u(.48,1.15))
for i in range(62):
    x=rng.choice((1,-1))*u(18,33);y=u(-17,22)
    if abs(y+10)>4.63:tree(x,y,u(.71,1.52))
for i in range(98):
    x=u(-22,22);y=u(-7,16)
    if lane(x,y)[0]<2.12 or not (abs(y+5)<1.07 or y>8 or abs(x)>14):continue
    tree(x,y,u(.095,.215))
# A little atmospheric perspective on the distant wood. Only the diorama uses this.
for pigment in leaf+[earth]:
    t=pigment.node_tree; new=t.nodes.new; link=t.links.new
    view=new('ShaderNodeCameraData');view.location=(-145,620)
    depth=new('ShaderNodeMapRange');depth.location=(85,630)
    depth.inputs[1].default_value=29;depth.inputs[2].default_value=68
    depth.inputs[4].default_value=.76
    link(view.outputs['View Distance'],depth.inputs[0])
    air=new('ShaderNodeEmission');air.location=(225,455)
    air.inputs[0].default_value=(.31,.444,.548,1)
    mix=new('ShaderNodeMixShader');mix.location=(461,393)
    out=t.nodes.get('Material Output');out.location=(705,360)
    link(depth.outputs[0],mix.inputs[0]);link(t.nodes.get('Principled BSDF').outputs[0],mix.inputs[1]);link(air.outputs[0],mix.inputs[2]);link(mix.outputs[0],out.inputs[0])
# Small bright ripples and stream-margin grasses.
spark=swatch('Ripples','b3c8c8',.3,.35)
v=[];f=[]
for i in range(720):
    x=u(-14,17);y=moor(x,0)+u(-3.23,3.23)
    z=-.898+.012*sin(6*y+2*x+1.41*sin(x*3))+.009*sin(x*8+y*7.3)
    if abs(x+1)<2 or (sin(1.4*x+2*y)+sin(x*4*y)<.21):continue
    a=u(.013,.18);i=len(v)
    v.extend(((x-a,y,z-.001),(x,y-.008,z),(x+a,y+.012,z),(x,y+.011,z+.004)))
    f.append((i,i+1,i+2,i+3))
obj('Riffles',mesh('Riffles',v,f,[spark]),land)
for i in range(186):
    x=u(-11,16);y=moor(x,0)+rng.choice((-1,1))*u(3.58,4.73)
    if abs(x+1)<2.07:continue
    obj('Reeds',rng.choice(tufts[:8]),flora,(x,y,ground(x,y)),u(0,360),(.54,.5,u(1.46,3.64)))

print('Woodland completed',flush=True)

sc.world=bpy.data.worlds.new('Late afternoon')
sc.world.use_nodes=True
t=sc.world.node_tree;new=t.nodes.new;link=t.links.new
bg=t.nodes.get('Background');bg.inputs[0].default_value=(.61,.773,1.,1);bg.inputs[1].default_value=.71
o=t.nodes.get('World Output');o.location=(705,170)
path=new('ShaderNodeLightPath');path.location=(-480,415)
mix=new('ShaderNodeMixShader');mix.location=(430,200)
sky=new('ShaderNodeBackground');sky.location=(170,-30);sky.inputs[1].default_value=1.02
co=new('ShaderNodeTexCoord');co.location=(-1100,-285)
sep=new('ShaderNodeSeparateXYZ');sep.location=(-843,-311)
ramp=new('ShaderNodeValToRGB');ramp.location=(-461,-195)
ramp.color_ramp.elements[0].color=(1.86,1.95,2.04,1);ramp.color_ramp.elements[1].position=.21;ramp.color_ramp.elements[1].color=(.194,.424,.752,1)
link(co.outputs[0],sep.inputs[0]);link(sep.outputs[2],ramp.inputs[0]);link(ramp.outputs[0],sky.inputs[0])
link(path.outputs[0],mix.inputs[0]);link(bg.outputs[0],mix.inputs[1]);link(sky.outputs[0],mix.inputs[2]);link(mix.outputs[0],o.inputs[0])
sun=bpy.data.lights.new('Sun','SUN');sun.energy=5.1;sun.color=(1,.811,.587);sun.angle=.067
ob=obj('Sun',sun,light,(-10,-15,20));ob.rotation_euler=V((.49,.84,-.73)).to_track_quat('-Z','Y').to_euler()
fire=bpy.data.lights.new('Hearth','POINT');fire.energy=96;fire.color=(1,.207,.029);fire.shadow_soft_size=.47
bpy.context.view_layer.update()
obj('Coals',fire,light,shop.matrix_world@V((1.3,-.93,1.28)))
def camera(name,location,target,lens):
    data=bpy.data.cameras.new(name);data.lens=lens;data.clip_end=350
    c=obj(name,data,light,location)
    c.rotation_euler=(V(target)-V(location)).to_track_quat('-Z','Y').to_euler()
    return c
camera('Crossing',(6.02,-25.92,6.08),(.67,-1.84,1.82),30)
camera('Threshold',(8.93,-9.96,2.44),(1.1,2.39,2.42),42)
camera('Road',(-5.08,-8.97,2.23),(-6.2,2.92,1.95),34)
camera('Survey',(15,-32,27),(0,-.86,.07),38)
sc.camera=bpy.data.objects[opt.camera]
sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=opt.samples;sc.cycles.use_denoising=True
sc.cycles.max_bounces=4;sc.cycles.diffuse_bounces=2;sc.cycles.glossy_bounces=2
sc.render.resolution_x=opt.width;sc.render.resolution_y=round(opt.width*.5625);sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGB';sc.render.image_settings.color_depth='8'
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast';sc.view_settings.exposure=.27
sc.render.filepath=str(opt.preview.resolve() if opt.preview else kit/'Renders'/(opt.camera+'.png'))
if not opt.preview:
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=None
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                a.spaces.active.region_3d.view_perspective='CAMERA'
                a.spaces.active.shading.color_type='MATERIAL'
                a.spaces.active.overlay.show_overlays=False
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(kit/'AlderBrook_Village.blend'),compress=True)
if not opt.no_render:
    bpy.ops.render.render(write_still=True)



