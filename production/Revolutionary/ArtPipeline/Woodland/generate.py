"""Original deterministic May woodland. Blender 4.5+, background CPU only.
Run: blender --background --factory-startup --python generate.py -- --output PATH
"""
import argparse, hashlib, json, math, random, sys
from pathlib import Path
import bpy, bmesh
from mathutils import Vector

IDS=('Oak','Maple','Pine','Shrub','Grass','Reed','Stone','Greens')
BARK=(0x655447,0x766251,0x514a40)
OAK=(0x48632d,0x557339,0x728441,0x8b9e48)
MAPLE=(0x557732,0x69923b,0x859f48,0xa5b953)
NEEDLE=(0x294631,0x3c5e3a,0x557342,0x66854c)
UNDERCOAT=(0x314c2a,0x40562e,0x536633,0x617b3a)

def rgb(hexcode):return tuple(((hexcode>>shift)&255)/255 for shift in (16,8,0))
def linear(x):return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4

def basis(direction):
    z=Vector(direction).normalized();x=z.cross(Vector((0,0,1)))
    if x.length<.01:x=z.cross(Vector((0,1,0)))
    x.normalize();return x,z.cross(x).normalized()

class Mesh:
    def __init__(self,seed):self.r=random.Random(seed);self.v=[];self.f=[];self.c=[];self.sprigs={}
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
    def sprig(self,root,axis,width,palette,conifer=False):
        # Closed, gently folded fans. UV bands [2,3] and [4,5] identify
        # broadleaf and needle clusters in the shared spring material.
        along=Vector(axis)
        side,up=basis(along)
        twist=self.r.uniform(-.93,.93)
        spread=(side*math.cos(twist)+up*math.sin(twist))*width*.5
        fold=along.normalized().cross(spread)
        center=root+along*.56
        left=center-spread
        right=center+spread
        ridge=center+fold*.22
        first=len(self.v)
        self.add([root,left,root+along,right,ridge],
                 [(0,1,4),(1,2,4),(2,3,4),(3,0,4),(0,3,1),(1,3,2)],(self.r.choice(palette),))
        band=4 if conifer else 2
        for j,(x,y) in enumerate(((.5,0),(0,.56),(.5,1),(1,.56),(.5,.56))):
            self.sprigs[first+j]=(band+x,y)
    def bouquet(self,point,size,count,palette):
        # A radial tuft with a dark centre and bright new leaves on top.
        r=self.r
        for j in range(count):
            angle=j*2.39996+r.uniform(-.4,.4)
            slope=r.uniform(-.72,.94)
            d=Vector((math.cos(angle),math.sin(angle),slope))
            d.normalize()
            arm=size*r.uniform(.80,1.25)
            self.sprig(point-d*.09,d*arm,arm*r.uniform(.70,1.06),UNDERCOAT if slope<-.24 else palette)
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
    for i in range(13):
        a=i*2.39996+r.uniform(-.24,.24)
        d=Vector((math.cos(a),math.sin(a),0))
        lateral=Vector((-d.y,d.x,0))
        z=2.20+i*.41
        distance=(2.64 if oak else 2.37)*math.sqrt(1-(i/13)**2)*r.uniform(.79,1.16)
        base=Vector((.04,.08,z))
        end=d*distance+Vector((0,0,3.92+i*.337+r.uniform(-.36,.36)))
        fork=base*.48+end*.52+Vector((0,0,-.28))
        m.tube([base,fork,end],[.15-i*.008,.082,.019],sides=6)
        for j in range(7):
            dx,dy=math.cos(j*2.4),math.sin(j*2.4)
            start=fork.lerp(end,(j%4)/3)
            delta=d*(dx*.45+.34)+lateral*dy*r.uniform(.58,1.22)
            delta.z=r.uniform(.25,1.41)
            tip=start+delta
            m.tube([start,tip],[.035,.008],sides=4)
            m.bouquet(tip,r.uniform(.77,1.21),19,palette)
            m.bouquet(start+delta*.48,.72,7,UNDERCOAT)
    for j in range(5):
        m.bouquet(Vector((.12*math.sin(j),.12*math.cos(j),5.4+j*.803)),1.31,24,palette)
    m.scale(9.4 if oak else 9.0,6.7 if oak else 5.9)
    return m

def pine():
    m=Mesh(177510)
    r=m.r
    m.tube([(0,0,0),(.06,.02,4),(-.08,.03,8),(.05,0,12)],[.27,.19,.10,.007],sides=9)
    for tier in range(15):
        z=1.82+tier*.693
        radius=2.55*(1-tier/15)**.72
        for j in range(7):
            a=j*math.tau/7+tier*1.13+r.uniform(-.32,.32)
            d=Vector((math.cos(a),math.sin(a),0))
            side=Vector((-d.y,d.x,0))
            start=Vector((0,0,z+r.uniform(-.28,.28)))
            axis=d*radius*r.uniform(.77,1.18)+Vector((0,0,-.49+r.uniform(-.18,.27)+.05*tier))
            end=start+axis
            m.tube([start,end],[.058,.008],sides=4)
            for k in range(10):
                t=.11+.081*k
                for sign in (-1.,1.):
                    tip=(.68*d+side*sign*r.uniform(.42,1.1))*(1.2-.57*t)*(.34+radius*.223)
                    tip.z=r.uniform(-.12,.36)
                    m.sprig(start+axis*t,tip,tip.length*.88,NEEDLE,True)
            m.sprig(end-d*.29,d*.64+Vector((0,0,.25)),.51,NEEDLE,True)
    m.scale(12,5.9)
    return m

def shrub():
    m=Mesh(177511)
    r=m.r
    for i in range(11):
        a=i*2.39996
        tip=Vector((math.cos(a)*.56,math.sin(a)*.56,r.uniform(.32,.92)))
        m.tube([(0,0,0),tip*.53,tip],[.035,.020,.006],sides=4)
        m.bouquet(tip,.59,21,MAPLE)
        m.bouquet(tip*.54,.45,6,UNDERCOAT)
    m.scale(1.2,1.65)
    return m

def grass():
    m=Mesh(177512);r=m.r
    for i in range(28):
        a=i*2.39996;side=Vector((-math.sin(a),math.cos(a),0))*.007;base=Vector((math.cos(a)*.074,math.sin(a)*.074,0));tip=Vector((math.cos(a)*r.uniform(.08,.16),math.sin(a)*r.uniform(.08,.16),r.uniform(.105,.35)))
        m.add([base-side,base+side,tip,base+Vector((0,0,.07))],[(0,1,2),(0,3,1),(1,3,2),(2,3,0)],(0x85934d,0x9d9e59,0xb0a768,0x7d8a46))
    # A spray of narrow blades with mixed heights.
    m.scale(.35,.379);m.v=[(x,y*1.10,z) for x,y,z in m.v];return m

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

def greens():
    # Spiral of eleven curled leaves around a pale centre. The folded ribs
    # and veins catch the low morning light even from the path beside a bed.
    m=Mesh(177515)
    for leaf in range(11):
        r=m.r
        age=leaf/10.
        angle=leaf*2.39996+r.uniform(-.2,.2)
        d=Vector((math.cos(angle),math.sin(angle),0))
        side=Vector((-d.y,d.x,0))
        reach=.29-.23*age
        height=.16+.15*age
        tone=(0x3b6539,0x486e3b,0x547846) if leaf<5 else (0x658540,0x799b4e,0x8ca653)
        vs=[]
        for row in range(6):
            t=row/5.
            center=d*(reach*(t**1.25))+Vector((0,0,height*(1.4*t-.48*t*t)+.065*math.sin(t*math.pi)))
            width=(.008+(.116-.065*age)*math.sin(t*math.pi)**.6)
            for col in range(-2,3):
                edge=col*.5
                curl=.34*edge**2+r.uniform(-.11,.11)
                vs.append(center+side*width*edge+Vector((0,0,width*curl)))
        fs=[]
        for j in range(5):
            for k in range(4):
                n=j*5+k
                fs.extend(((n,n+5,n+6),(n,n+6,n+1)))
        bottom=[v-Vector((0,0,.003)) for v in vs]
        shell=fs+[(c+30,b+30,a+30) for a,b,c in fs]
        rim=list(range(0,30,5))+[26,27,28]+list(range(29,3,-5))+[3,2,1]
        for a,b in zip(rim,rim[1:]+rim[:1]):
            shell.extend(((a,b+30,b),(a,a+30,b+30)))
        m.add(vs+bottom,shell,tone)
        vein=[vs[k]+Vector((0,0,.002)) for k in range(2,30,5)]
        m.tube(vein,[.006,.005,.004,.003,.002,.001],(0x96ae6a,0xa3b671),sides=4)
    m.scale(.33,.59)
    return m

def create(name,m,material):
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(m.v,[],m.f);mesh.update();obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(material)
    color=mesh.color_attributes.new(name='Color',type='FLOAT_COLOR',domain='CORNER');uv=mesh.uv_layers.new(name='UVMap')
    for polygon,hexcode in zip(mesh.polygons,m.c):
        base=rgb(hexcode);variation=m.r.uniform(.94,1.05);light=1+.055*max(0,polygon.normal.z)
        value=tuple(linear(min(.97,c*variation*light)) for c in base)+(1.,)
        drop=max(range(3),key=lambda i:abs(polygon.normal[i]));axes=[i for i in range(3) if i!=drop]
        for loop in polygon.loop_indices:
            color.data[loop].color=value;p=mesh.vertices[mesh.loops[loop].vertex_index].co
            # FBX can flip V on import. The shader accepts both orientations.
            uv.data[loop].uv=m.sprigs.get(mesh.loops[loop].vertex_index,(p[axes[0]]*.072,p[axes[1]]*.072))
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
    cap=19500 if obj.name in ('Oak','Maple','Pine') else 2200 if obj.name in ('Shrub','Greens') else 125 if obj.name=='Grass' else 1000
    assert len(mesh.loop_triangles)<=cap,(obj.name,len(mesh.loop_triangles),cap)
    return dict(triangles=len(mesh.loop_triangles),vertices=len(mesh.vertices),bounds_m=bounds,materials=1,color_attribute='Color',color_domain='CORNER',alpha=1,uv='UVMap',winding='outward signed-volume-checked components')

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--output',type=Path,required=True);args=parser.parse_args(sys.argv[sys.argv.index('--')+1:]);out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if any((out/(name+'.fbx')).exists() for name in IDS):raise RuntimeError('Use a fresh output directory; existing FBXs are not overwritten')
    bpy.ops.wm.read_factory_settings(use_empty=True);scene=bpy.context.scene;scene.unit_settings.system='METRIC';scene.unit_settings.scale_length=1
    material=bpy.data.materials.new('Woodland_VertexColor');material.use_nodes=True
    nodes=material.node_tree.nodes;vertex=nodes.new('ShaderNodeVertexColor');vertex.layer_name='Color';principled=nodes.get('Principled BSDF');material.node_tree.links.new(vertex.outputs['Color'],principled.inputs['Base Color']);principled.inputs['Roughness'].default_value=.87
    material.use_backface_culling=True
    meshes=[deciduous('Oak'),deciduous('Maple'),pine(),shrub(),grass(),reed(),stone(),greens()];manifest={'schema':'revolutionary.woodland.1','seed':177508,'units':'metres','fbx_units':'centimetres via Blender metric FBX export','vertex_color':'Color: linear FLOAT_COLOR/CORNER, exported SRGB, alpha=1','assets':{}}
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
