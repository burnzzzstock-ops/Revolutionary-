"""Original deterministic May woodland. Blender 4.5+, background CPU only.
Run: blender --background --factory-startup --python generate.py -- --output PATH
"""
import argparse, hashlib, json, math, random, sys
from pathlib import Path
import bpy, bmesh
from mathutils import Vector

IDS=('Oak','Maple','Pine','Shrub','Grass','Reed','Stone')
BARK=(0x655447,0x766251,0x514a40)
OAK=(0x657e40,0x768c47,0x8d9b51,0x9da65b)
MAPLE=(0x6b8644,0x7e944c,0x96a458,0xa5af62)
NEEDLE=(0x556d41,0x667c46,0x7b8d4d,0x8c9958)
UNDERCOAT=(0x526b39,0x60733b,0x718044,0x7d8949)

def rgb(hexcode):return tuple(((hexcode>>shift)&255)/255 for shift in (16,8,0))
def linear(x):return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4

def basis(direction):
    z=Vector(direction).normalized();x=z.cross(Vector((0,0,1)))
    if x.length<.01:x=z.cross(Vector((0,1,0)))
    x.normalize();return x,z.cross(x).normalized()

class Mesh:
    def __init__(self,seed):self.r=random.Random(seed);self.v=[];self.f=[];self.c=[]
    def add(self,verts,faces,palette):
        start=len(self.v);self.v.extend(tuple(v) for v in verts)
        faces=list(faces);origin=Vector(verts[0])
        volume=sum((Vector(verts[f[0]])-origin).dot((Vector(verts[f[1]])-origin).cross(Vector(verts[f[2]])-origin)) for f in faces)
        assert abs(volume)>1e-14, 'Closed component has no volume'
        if volume<0:faces=[tuple(reversed(f)) for f in faces]
        for f in faces:
            a,b,c=(Vector(verts[i]) for i in f)
            if (b-a).cross(c-a).length_squared<1e-20:continue
            self.f.append(tuple(start+i for i in f));self.c.append(self.r.choice(palette))
    def tube(self,points,radii,palette=BARK,sides=7):
        p=list(map(Vector,points));vs=[];fs=[]
        for i,center in enumerate(p):
            direction=p[min(i+1,len(p)-1)]-p[max(0,i-1)];x,y=basis(direction)
            for j in range(sides):
                a=2*math.pi*j/sides;vs.append(center+(x*math.cos(a)+y*math.sin(a))*radii[i])
        for i in range(len(p)-1):
            for j in range(sides):
                a=i*sides+j;b=i*sides+(j+1)%sides;c=(i+1)*sides+j;d=(i+1)*sides+(j+1)%sides
                fs.extend(((a,b,d),(a,d,c)))
        for j in range(1,sides-1):fs.extend(((0,j+1,j),((len(p)-1)*sides,(len(p)-1)*sides+j,(len(p)-1)*sides+j+1)))
        self.add(vs,fs,palette)
    def leaf(self,center,length,width,palette):
        r=self.r;c=Vector(center);az=r.uniform(0,math.tau);tilt=r.uniform(-.45,.75)
        axis=Vector((math.cos(az),math.sin(az),tilt)).normalized();side=Vector((-math.sin(az),math.cos(az),0));up=axis.cross(side).normalized()
        vs=[c-axis*length*.5,c+side*width*.5,c+axis*length*.5,c-side*width*.5,c+up*width*.10,c-up*width*.035]
        fs=[]
        for i in range(4):fs.extend(((i,(i+1)%4,4),((i+1)%4,i,5)))
        self.add(vs,fs,palette)
    def cloud(self,center,radius,count,palette):
        r=self.r;c=Vector(center)
        for i in range(count):
            az=r.uniform(0,math.tau);z=r.uniform(-.85,1);rad=math.sqrt(max(0,1-z*z))*r.uniform(.62,1)
            p=c+Vector((math.cos(az)*rad*radius[0],math.sin(az)*rad*radius[1],z*radius[2]))
            self.leaf(p,r.uniform(.29,.47),r.uniform(.15,.28),palette)
    def crown(self,center,radius,palette,segments=12,angle=0):
        # Closed, lobed leaf masses: four asymmetric tapered rings, never spheres.
        r=self.r;c=Vector(center);vs=[];fs=[];phase=r.uniform(0,math.tau)
        levels=((-0.82,.46),(-.33,.90),(.20,1.),(.68,.66))
        for level,(z,spread) in enumerate(levels):
            for j in range(segments):
                a=j*math.tau/segments
                lobe=1+.14*math.sin(a*3+phase)+.10*math.cos(a*5-phase)+r.uniform(-.055,.055)
                dx=math.cos(a)*radius[0]*spread*lobe+.09*radius[0]*z
                dy=math.sin(a)*radius[1]*spread*lobe-.07*radius[1]*z
                dz=radius[2]*(z+r.uniform(-.085,.085))
                vs.append(c+Vector((dx*math.cos(angle)-dy*math.sin(angle),dx*math.sin(angle)+dy*math.cos(angle),dz)))
        vs.extend((c+Vector((-.08*radius[0],.05*radius[1],-radius[2])),c+Vector((.13*radius[0],-.1*radius[1],radius[2]))))
        for level in range(len(levels)-1):
            for j in range(segments):
                a=level*segments+j;b=level*segments+(j+1)%segments;d=b+segments;e=a+segments
                fs.extend(((a,b,d),(a,d,e)))
        for j in range(segments):
            fs.extend(((j,(j+1)%segments,4*segments),(3*segments+(j+1)%segments,3*segments+j,4*segments+1)))
        first=len(self.c);self.add(vs,fs,palette)
        for i in range(first,len(self.c)):
            z=sum(self.v[v][2] for v in self.f[i])/3
            if z<c.z-radius[2]*.12:self.c[i]=r.choice(UNDERCOAT)
    def scale(self,height,width=None):
        minimum=min(p[2] for p in self.v);span=max(p[2] for p in self.v)-minimum
        xy=1 if width is None else width/max(max(p[k] for p in self.v)-min(p[k] for p in self.v) for k in (0,1))
        self.v=[(p[0]*xy,p[1]*xy,(p[2]-minimum)*height/span) for p in self.v]

def deciduous(name):
    m=Mesh(177508 if name=='Oak' else 177509);r=m.r;oak=name=='Oak';palette=OAK if oak else MAPLE
    m.tube([(0,0,0),(.08,-.05,2.1),(-.10,.12,4.0),(.10,.20,6.0),(.17,.03,8.1)],[.34,.27,.20,.12,.025],sides=9)
    for i in range(7):
        a=i*math.tau/7+r.uniform(-.15,.15);d=Vector((math.cos(a),math.sin(a),0))
        m.tube([(0,0,.25),d*.56+Vector((0,0,.10)),d*1.05+Vector((0,0,.035))],[.17,.095,.018],sides=6)
    for i in range(8):
        a=i*2.39996+r.uniform(-.17,.17);d=Vector((math.cos(a),math.sin(a),0));z=2.8+i*.37
        base=Vector((.05,.08,z));tip=d*r.uniform(2.1,2.8)+Vector((0,0,5.55+i*.32))
        m.tube([base,base*.45+tip*.55+Vector((0,0,-.25)),tip],[.17-i*.009,.087,.024])
        m.crown(tip+Vector((0,0,.30)),(1.48,1.23,1.18 if oak else 1.35),palette,angle=a)
        for j in range(3):
            b=a+(j-1)*.70;end=tip+Vector((math.cos(b)*r.uniform(.35,.85),math.sin(b)*r.uniform(.35,.85),r.uniform(.2,1.15)))
            start=tip-d*.48;m.tube([start,(start+end)*.5+Vector((0,0,.10)),end],[.04,.022,.006],sides=5)
            m.crown(end,(.88,.76,.78 if oak else .94),palette,segments=8,angle=b)
            m.cloud(end,(.94,.82,.86 if oak else 1.02),11,palette)
    for i in range(3):
        m.crown((.1+math.sin(i*2.4)*.3,.1+math.cos(i*2.4)*.3,5.7+i*1.25),(1.65-i*.21,1.60-i*.19,1.15),palette)
    m.cloud((.1,.1,8.25),(.98,.95,1.01),16,palette)
    m.scale(9.4 if oak else 9.0,6.7 if oak else 5.9);return m

def spray(m,start,end,width):
    a=Vector(start);b=Vector(end);axis=(b-a);side=Vector((-axis.y,axis.x,0)).normalized();vs=[]
    for i in range(6):
        t=i/5;w=width*math.sin(math.pi*(.1+.9*t))*(1 if i%2 else .68)
        vs.append(a+axis*t+side*w)
    for i in reversed(range(6)):
        t=i/5;w=width*math.sin(math.pi*(.1+.9*t))*(.68 if i%2 else 1)
        vs.append(a+axis*t-side*w)
    vs.extend(((a+b)*.5+Vector((0,0,.14)),(a+b)*.5-Vector((0,0,.10))))
    fs=[]
    for i in range(12):fs.extend(((i,(i+1)%12,12),((i+1)%12,i,13)))
    m.add(vs,fs,NEEDLE)

def pine():
    m=Mesh(177510);r=m.r;m.tube([(0,0,0),(.06,.02,4),(-.08,.03,8),(.05,0,12)],[.27,.19,.10,.007],sides=9)
    for tier in range(10):
        z=2.3+tier*.91;radius=2.65*(1-tier/11)**.75
        for j in range(6):
            a=j*math.tau/6+tier*1.13+r.uniform(-.16,.16);d=Vector((math.cos(a),math.sin(a),0));start=Vector((0,0,z));end=d*radius+Vector((0,0,z-.20+r.uniform(-.16,.25)))
            m.tube([start,start+d*radius*.55+Vector((0,0,-.18)),end],[.07*(1-tier/14),.035,.006],sides=5)
            m.crown(start+d*radius*.48+Vector((0,0,-.02)),(radius*.68,radius*.46,.61-tier*.028),NEEDLE,segments=8,angle=a)
            b=a+r.uniform(-.16,.16);tip=end+Vector((math.cos(b)*radius*.22,math.sin(b)*radius*.22,.21))
            spray(m,start+d*radius*.28,tip,max(.08,radius*.26))
    m.scale(12,5.9);return m

def shrub():
    m=Mesh(177511);r=m.r
    for i in range(4):
        a=i*2.39996;tip=Vector((math.cos(a)*.48,math.sin(a)*.48,.74+r.uniform(-.10,.14)))
        m.tube([(0,0,0),tip*.53,tip],[.035,.020,.006],sides=4)
        m.crown(tip,(.51,.46,.47),MAPLE,segments=8,angle=a);m.cloud(tip,(.57,.52,.53),6,MAPLE)
    m.scale(1.2,1.65);return m

def grass():
    m=Mesh(177512);r=m.r
    for i in range(9):
        a=i*2.39996;side=Vector((-math.sin(a),math.cos(a),0))*.017;base=Vector((math.cos(a)*.022,math.sin(a)*.022,0));tip=Vector((math.cos(a)*r.uniform(.08,.16),math.sin(a)*r.uniform(.08,.16),r.uniform(.23,.35)))
        m.add([base-side,base+side,tip,base+Vector((0,0,.07))],[(0,1,2),(0,3,1),(1,3,2),(2,3,0)],(0x85934d,0x9d9e59,0xb0a768,0x7d8a46))
    # Nine olive/gold folded blades; no repeated white flower carpet.
    m.scale(.35,.228);m.v=[(x,y*1.10,z) for x,y,z in m.v];return m

def reed():
    m=Mesh(177513);r=m.r
    for i in range(4):
        a=i*2.4;foot=Vector((math.cos(a)*.065,math.sin(a)*.065,0));tip=foot+Vector((.04*math.cos(a),.04*math.sin(a),r.uniform(.55,.75)))
        m.tube([foot,tip],[.009,.004],(0x929851,0xb0a364),sides=4)
        for j in range(2):m.leaf(foot+(tip-foot)*(.42+j*.24)+Vector((.10*math.cos(a+j),.10*math.sin(a+j),0)),.30,.045,(0x83934d,0xa0a35d))
    m.scale(.75);return m

def stone():
    m=Mesh(177514);bm=bmesh.new();bmesh.ops.create_icosphere(bm,subdivisions=2,radius=1);bm.verts.ensure_lookup_table();bm.verts.index_update()
    verts=[(v.co.x*m.r.uniform(.88,1.12),v.co.y*.76*m.r.uniform(.88,1.1),v.co.z*.59*m.r.uniform(.88,1.12)) for v in bm.verts]
    m.add(verts,[tuple(v.index for v in f.verts) for f in bm.faces],(0x8c8c7d,0x9d9b88,0x7a8176,0x989885));bm.free();m.scale(.46,.84);return m

def create(name,m,material):
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(m.v,[],m.f);mesh.update();obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(material)
    color=mesh.color_attributes.new(name='Color',type='FLOAT_COLOR',domain='CORNER');uv=mesh.uv_layers.new(name='UVMap')
    for polygon,hexcode in zip(mesh.polygons,m.c):
        base=rgb(hexcode);variation=m.r.uniform(.94,1.05);light=1+.055*max(0,polygon.normal.z)
        value=tuple(linear(min(.97,c*variation*light)) for c in base)+(1.,)
        drop=max(range(3),key=lambda i:abs(polygon.normal[i]));axes=[i for i in range(3) if i!=drop]
        for loop in polygon.loop_indices:
            color.data[loop].color=value;p=mesh.vertices[mesh.loops[loop].vertex_index].co
            uv.data[loop].uv=(p[axes[0]]*.4,p[axes[1]]*.4)
    mesh.color_attributes.active_color=color;mesh.color_attributes.render_color_index=0
    obj['purpose']='Static decorative foliage. No collision, navigation or gameplay ownership.';obj['seed']=177508+IDS.index(name);obj['original_geometry']=True
    return obj

def stats(obj):
    mesh=obj.data;mesh.calc_loop_triangles();points=[obj.matrix_world@v.co for v in mesh.vertices]
    bounds=[[min(p[k] for p in points),max(p[k] for p in points)] for k in range(3)]
    color=mesh.color_attributes.get('Color');assert color and color.domain=='CORNER' and len(color.data)==len(mesh.loops)
    assert len(mesh.materials)==1 and mesh.uv_layers and all(math.isfinite(c) for p in points for c in p)
    assert all(abs(c.color[3]-1)<1e-6 and all(math.isfinite(v) and 0<=v<=1 for v in c.color) for c in color.data)
    assert abs(bounds[2][0])<.0001 and all(len(p.vertices)==3 and p.area>1e-12 for p in mesh.polygons)
    cap=8000 if obj.name in ('Oak','Maple','Pine') else 650 if obj.name=='Shrub' else 39 if obj.name=='Grass' else 1000
    assert len(mesh.loop_triangles)<=cap,(obj.name,len(mesh.loop_triangles),cap)
    return dict(triangles=len(mesh.loop_triangles),vertices=len(mesh.vertices),bounds_m=bounds,materials=1,color_attribute='Color',color_domain='CORNER',alpha=1,uv='UVMap',winding='outward signed-volume-checked components')

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--output',type=Path,required=True);args=parser.parse_args(sys.argv[sys.argv.index('--')+1:]);out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if any((out/(name+'.fbx')).exists() for name in IDS):raise RuntimeError('Use a fresh output directory; existing FBXs are not overwritten')
    bpy.ops.wm.read_factory_settings(use_empty=True);scene=bpy.context.scene;scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=1
    material=bpy.data.materials.new('Woodland_VertexColor');material.use_nodes=True
    nodes=material.node_tree.nodes;vertex=nodes.new('ShaderNodeVertexColor');vertex.layer_name='Color';principled=nodes.get('Principled BSDF');material.node_tree.links.new(vertex.outputs['Color'],principled.inputs['Base Color']);principled.inputs['Roughness'].default_value=.87
    material.use_backface_culling=True
    meshes=[deciduous('Oak'),deciduous('Maple'),pine(),shrub(),grass(),reed(),stone()];manifest={'schema':'revolutionary.woodland.1','seed':177508,'units':'metres','fbx_units':'centimetres via Blender metric FBX export','vertex_color':'Color: linear FLOAT_COLOR/CORNER, exported SRGB, alpha=1','assets':{}}
    for name,mesh in zip(IDS,meshes):
        obj=create(name,mesh,material);manifest['assets'][name]=stats(obj)
        bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
        bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Y',axis_up='Z',use_mesh_modifiers=True,mesh_smooth_type='FACE',use_tspace=True,bake_anim=False,add_leaf_bones=False,colors_type='SRGB',path_mode='STRIP')
        manifest['assets'][name]['sha256']=hashlib.sha256((out/(name+'.fbx')).read_bytes()).hexdigest()
    for obj in bpy.context.scene.objects:obj.hide_set(obj.name!='Oak')
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Woodland.blend'))
    # Read our own exports back on CPU to check actual exported scale, UVs and colors.
    for name in IDS:
        bpy.ops.wm.read_factory_settings(use_empty=True);bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=1
        bpy.ops.import_scene.fbx(filepath=str(out/(name+'.fbx')),use_custom_normals=True,colors_type='SRGB')
        imported=[o for o in bpy.context.scene.objects if o.type=='MESH'];assert len(imported)==1;obj=imported[0];obj.name=name;got=stats(obj);expected=manifest['assets'][name]
        assert got['triangles']==expected['triangles']
        assert max(abs(a-b) for pair,pair2 in zip(got['bounds_m'],expected['bounds_m']) for a,b in zip(pair,pair2))<.001,(name,got['bounds_m'],expected['bounds_m'])
        expected['fbx_roundtrip']='PASS bounds/triangles/CORNER color/opaque alpha/UV/material'
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print('WOODLAND_PASS '+json.dumps({n:v['triangles'] for n,v in manifest['assets'].items()}))

if __name__=='__main__':main()
