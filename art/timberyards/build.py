"""Original white pine, split cedar shakes and hand-hewn oak. Blender 4.5, metres."""
import bpy, sys, math, json, hashlib, random, zlib, struct
from pathlib import Path
from mathutils import Vector as V
from math import pi, sin, cos, tau
import numpy as np

out=Path(sys.argv[sys.argv.index('--output')+1]).resolve()
out.mkdir(exist_ok=True,parents=True)
assert not any(out.iterdir()),'Use an empty kit directory'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
NAME='M_RV_TimberYard'
# Each 512px square is inset for mip filtering. Grain follows local member U.
OAK,HEWN,HONEY,BOARD,BARK,RIND,RING,HEART,SLATE,RED,SILVER,SMOKE,ROCK,IRON,ROPE,EARTH=range(16)
palette='795038 936541 c8955a deb77b 553728 68452c dca468 bf8355 746354 805945 8a7969 5f5249 817967 3b3936 ba9460 977651'.split()
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def png(path,img):
    def chunk(k,b):return struct.pack('!I',len(b))+k+b+struct.pack('!I',zlib.crc32(k+b))
    rows=b''.join(b'\0'+row.tobytes() for row in img[::-1])
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!IIBBBBB',2048,2048,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(rows,3))+chunk(b'IEND',b''))
def atlas():
    r=np.random.default_rng(177504)
    y,x=np.mgrid[0:512,0:512]/512
    def noise(a,b):
        g=r.normal(size=(b+1,a+1))
        i=(x*a).astype(int);j=(y*b).astype(int)
        u=x*a-i;v=y*b-j
        return (g[j,i]*(1-u)+g[j,i+1]*u)*(1-v)+(g[j+1,i]*(1-u)+g[j+1,i+1]*u)*v
    imgs=[np.empty((2048,2048,3),dtype='uint8') for _ in range(2)]
    for tile,col in enumerate(palette):
        fine=r.normal(size=x.shape)
        tint=.04*fine+.044*noise(17,19)+.04*noise(6,5)
        if tile in (RING,HEART):
            a=x-.49-.022*noise(3,2);b=y-.52-.014*noise(3,3)
            d=np.hypot(a,b);w=np.arctan2(a,b)
            tint+=.1*np.cos(d*234)-.18*(np.cos(d*234)>.89)-.12*(d<.04)
            for ang in [-2.9,-1.4,.8,1.3,2.33]:
                tint-=.53*((abs(w-ang+.05*np.sin(d*28))<.009)&(d>r.uniform(.19,.39)))
        elif tile in (BARK,RIND):
            v=y+.008*noise(5,7)
            split=np.sin(71*v+.5*noise(4,14)+.24*noise(10,55))
            tint+=.15*noise(12,92)+.15*noise(20,30)-.29*(split>.82)+.08*split
        elif tile in (ROCK,IRON,EARTH):
            tint+=.09*noise(44,44)+.09*noise(9,9)+.045*fine
            if tile==EARTH:tint+=.19*(noise(135,133)>1.25)
        elif tile==ROPE:tint+=.21*np.sin(194*x+45*y)
        else:
            ky=r.uniform(.27,.73);kx=r.uniform(.18,.82)
            d=np.hypot((x-kx)*2.6,y-ky)
            v=y+.021*noise(4,2)+.044*np.sin(3*x+y)+.14*(y-ky)/(d+.02)*np.exp(-d*9)
            phase=v*163+.27*noise(3,42)
            tint+=.066*np.sin(phase)-.12*(np.cos(phase)>.92)+.038*noise(8,193)
            tint-=.31*np.exp(-(d/.041)**2)+.13*(abs(d-.038)<.004)
            tint-=.22*((noise(3,157)>1.47)&(noise(7,10)>-.1))
        sl=np.s_[tile//4*512:(tile//4+1)*512,tile%4*512:(tile%4+1)*512]
        imgs[0][sl]=np.clip(np.array(list(bytes.fromhex(col)))*(1+tint[:,:,None]),0,255)
        imgs[1][sl]=np.clip(np.stack([251+np.minimum(tint,0)*130,(136 if tile==IRON else 202)-tint*50,np.full_like(x,180 if tile==IRON else 0)],axis=2),0,255)
    mat=bpy.data.materials.new(NAME);mat.use_nodes=True
    tree=mat.node_tree;bs=tree.nodes['Principled BSDF']
    for i,key in enumerate(['BC','ORM']):
        path=out/('T_RV_TimberYard_'+key+'.png');png(path,imgs[i])
        tex=tree.nodes.new('ShaderNodeTexImage');tex.location=(-640,340-i*340)
        tex.image=bpy.data.images.load(str(path))
        if i:
            tex.image.colorspace_settings.name='Non-Color'
            split=tree.nodes.new('ShaderNodeSeparateColor');split.location=(-265,-80)
            tree.links.new(tex.outputs[0],split.inputs[0])
            for channel,socket in [(1,'Roughness'),(2,'Metallic')]:tree.links.new(split.outputs[channel],bs.inputs[socket])
        else:tree.links.new(tex.outputs[0],bs.inputs['Base Color'])
        tex.image.pack()
    return mat

class Yard:
    def __init__(self,low):
        self.low=low;self.xyz=[];self.faces=[];self.uv=[];self.groups={};self.part='Footings'
        self.tex=random.Random(1871)
    def tri(self,tile,ids,uv):
        self.faces.append(ids)
        self.uv.extend([((tile%4+.038+.924*u)/4,(tile//4+.038+.924*v)/4) for u,v in uv])
    def sweep(self,a,b,outline,tile,ends=None,slices=None):
        # All structural members have a long-grain strip and two end cuts.
        a,b=V(a),V(b);axis=(b-a).normalized()
        u=(V((0,0,1)) if abs(axis.z)<.94 else V((1,0,0))).cross(axis).normalized()
        v=axis.cross(u)
        base=len(self.xyz);n=len(outline)
        if slices is None:slices=((0,1),(1,1))
        width=max(abs(x) for x,y in outline);height=max(abs(y) for x,y in outline)
        for t,q in slices:
            for x,y in outline:self.xyz.append(a+(b-a)*t+(x*u+y*v)*q)
        self.groups.setdefault(self.part,[]).extend(range(base,len(self.xyz)))
        for j in range(n):
            k=(j+1)%n
            du=min(.985,max(.07,(b-a).length/3.1))
            dv=min(.99,max(.08,math.dist(outline[j],outline[k])/.44))
            x=self.tex.random()*(1-du);y=self.tex.random()*(1-dv)
            for i in range(len(slices)-1):
                o=base+i*n
                p=x+du*slices[i][0];q=x+du*slices[i+1][0]
                self.tri(tile,(o+j,o+k,o+k+n),[(p,y),(p,y+dv),(q,y+dv)])
                self.tri(tile,(o+j,o+k+n,o+j+n),[(p,y),(q,y+dv),(q,y)])
        for end,offset in [(False,base),(True,base+(len(slices)-1)*n)]:
            for j in range(1,n-1):
                ids=[0,j,j+1] if end else [0,j+1,j]
                self.tri(ends if ends!=None else tile,tuple(offset+i for i in ids),
                    [(.5+.5*outline[i][0]/width,.5+.5*outline[i][1]/height) for i in ids])
    def beam(self,a,b,w,h,tile=HEWN,bevel=.012,end=None):
        w*=.5;h*=.5;r=min(w*.32,h*.32,bevel)
        shape=[(-w,-h),(w,-h),(w,h),(-w,h)] if self.low or not bevel else [
            (-w+r,-h),(w-r,-h),(w,-h+r),(w,h-r),(w-r,h),(-w+r,h),(-w,h-r),(-w,-h+r)]
        self.sweep(a,b,shape,tile,end)
    def rod(self,a,b,r,tile,n=10,end=None,slices=None,rough=0):
        if self.low:n=max(5,n//2)
        shape=[]
        for i in range(n):
            t=tau*i/n;rad=r*(1+rough*cos(3*t+.3))
            shape.append((rad*cos(t),rad*sin(t)))
        self.sweep(a,b,shape,tile,end,slices)
    def make(self,name,mat):
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata([(-p[1],-p[0],p[2]) for p in self.xyz],[],[f[::-1] for f in self.faces])
        mesh.update();assert not mesh.validate()
        if mat:
            mesh.materials.append(mat)
            layer=mesh.uv_layers.new(name='UVMap')
            layer.data.foreach_set('uv',np.array(self.uv,dtype='f').reshape((-1,3,2))[:,::-1,:].ravel())
            for tri in mesh.loop_triangles:
                a,b,c=[layer.data[i].uv for i in tri.loops]
                assert tri.area>1.e-10 and abs((b-a).cross(c-a))>1.e-11
        obj=bpy.data.objects.new(name,mesh);sc.collection.objects.link(obj)
        for key,ids in self.groups.items():obj.vertex_groups.new(name=key).add(ids,1.,'REPLACE')
        return obj

def frame(g):
    B,R=g.beam,g.rod
    for s in (-1,1):
        x=2.95*s
        for f in (-1,1):
            y=f*1.08;top=2.68+.19*y
            g.part='Footings'
            B((x,y,-.025),(x,y,.105),.44,.44,ROCK,.045)
            B((x,y,.105),(x,y,.16),.38,.39,ROCK,.043)
            g.part='Oak posts'
            B((x,y,.16),(x,y,top),.244,.244,OAK,.015,HEART)
            B((x,y,.19),(x,y,.29),.258,.258,HEWN)
            B((x,y,top-.78),(x-.80*s,y,top-.07),.145,.16,HEWN)
            B((x,y,top-.68),(x,0,top-.19*y-.1),.14,.14,OAK)
            if not g.low:
                for xx,z in [(x,top-.59),(x-.76*s,top-.09),(x,top-.113)]:
                    R((xx,y-.152,z),(xx,y+.152,z),.022,HONEY,8,HEART)
                for j in range(3):
                    R((x-.121,y+f*.124,.43+.077*j),(x-.064,y+f*.124,.47+.077*j),.004,HONEY,5)
        g.part='Tie beams'
        B((x,-1.47,2.68-.19*1.47),(x,1.47,2.68+.19*1.47),.232,.195,HEWN,.015,HEART)
    for f in (-1,1):
        y=1.08*f
        B((-3.46,y,2.68+.19*y),(3.46,y,2.68+.19*y),.213,.24,OAK,.017,HEART)
    g.part='Common rafters'
    for j in range(10):
        x=-3.33+.74*j
        B((x,-1.84,2.887-.19*1.84),(x,1.84,2.887+.19*1.84),.121,.18,HEWN,.009,HEART)
        if not g.low:
            B((x,1.49,3.13),(x,1.78,3.194),.125,.144,OAK)
    for j in range(9):
        y=-1.64+.41*j
        B((-3.54,y,3.004+.19*y),(3.54,y,3.004+.19*y),.135,.058,HEWN,.005,HEART)
    g.part='Wind braces'
    for s in (-1,1):
        B((2.95*s,-1.13,.36),(.63*s,-1.13,2.41),.128,.146,OAK)

def shakes(g):
    B=g.beam;rand=random.Random(134)
    g.part='Split cedar shakes'
    for j in range(10):
        y=-1.958+j*.385
        # Each shake pitches up separately. Its thick exposed butt overlaps the lower course.
        count=1 if g.low else 28+(j%2)
        step=7.24/count
        for i in range(count):
            x=-3.62+step*(i+.5)
            a=y-rand.uniform(0,.039);b=y+.491
            z=3.099+rand.uniform(-.005,.005)
            B((x,a,z+.19*a),(x,b,z+.19*b-.044),step-.002,.042,
              rand.choice([SLATE,SILVER,RED,SLATE,SLATE,SMOKE]),.004)
    for s in (-1,1):
        x=3.648*s
        B((x,-2.,3.039-.38),(x,2.,3.039+.38),.064,.152,OAK,.009,HEART)
        B((x,-2.009,3.123-.38),(x,2.009,3.123+.38),.089,.039,HEWN,.005)
    B((-3.68,1.988,3.418),(3.68,1.988,3.418),.075,.173,HEWN,.008,HEART)
    B((-3.69,2.003,3.513),(3.69,2.003,3.513),.105,.043,OAK,.007,HEART)

def stock(g):
    B,R=g.beam,g.rod;rand=random.Random(91)
    g.part='Drying crib'
    for x in (-2.39,-.59,1.21,2.39):
        B((x,-1,.092),(x,.19,.092),.166,.18,OAK,.009,HEART)
    for row in range(9):
        z=.224+.11*row
        for j in range(4):
            y=-.827+.258*j
            B((-2.708+rand.random()*.16,y,z),(2.67-rand.random()*.14,y,z),.246,.082,rand.choice([HONEY,BOARD,HEWN]),.007,HEART)
        if row<8:
            for x in (-2.39,-.59,1.21,2.39):
                B((x,-.95,z+.055),(x,.088,z+.055),.074,.028,HEWN,.003,HEART)
    g.part='Stacked roundwood'
    for x in (-2.17,-.38):
        B((x,.18,.073),(x,1.201,.073),.171,.15,OAK,.008,HEART)
    for row in range(3):
        for i in range(3-row):
            y=.366+.333*(i+row*.5);z=.314+.289*row
            x0=-2.697+rand.uniform(0,.12);x1=.08+rand.uniform(0,.135)
            R((x0,y,z),(x1,y,z),.162,BARK if (row+i)%2 else RIND,18,RING,
              [(0,1),(.48,1.035),(1,.985)],.013)
            if not g.low:
                for k in range(11):
                    angle=tau*(k+.32*rand.random())/11
                    dy=.161*cos(angle);dz=.161*sin(angle)
                    a=x0+rand.uniform(.01,1.37)
                    R((a,y+dy,z+dz),(a+rand.uniform(.43,1.22),y+dy,z+dz),rand.uniform(.004,.011),RIND if k%2 else BARK,5)
    for x in (-2.17,-.38):
        B((x,1.21,.011),(x,1.21,.557),.081,.083,HEWN)
    g.part='Racked boards'
    for i in range(5):
        x=-1.54+i*.227
        B((x,-.35,1.133),(x+.29,-1.105,2.28-.052*i),.194,.061,[HONEY,HEWN,BOARD][i%3],.008,HEART)

def joinery(g):
    B,R=g.beam,g.rod
    g.part='Joinery bench'
    for x in (.57,1.77):
        for side in (-1,1):
            B((x,.75+side*.301,.006),(x,.75+side*.184,.844),.094,.088,OAK)
        B((x,.389,.79),(x,1.114,.79),.131,.126,HEWN)
    for y in (.508,.992):
        B((.48,y,.34),(1.86,y,.34),.08,.104,HEWN)
    for j in range(3):
        B((.309,.5+j*.25,.902),(2.05,.5+j*.25,.902),.242,.105,HONEY if j!=1 else HEWN,.008,HEART)
    for j in range(8):
        R((.49+j*.185,1.02,.953),(.49+j*.185,1.02,.958),.016,OAK,8)
    B((.36,.643,.98),(1.84,.643,.98),.265,.051,BOARD,.006,HEART)
    B((.41,.85,1.03),(.41,.459,1.03),.055,.095,OAK)
    if not g.low:
        g.part='Plane and mallet'
        B((.692,.64,1.048),(1.057,.64,1.048),.112,.088,OAK)
        B((.787,.64,1.046),(.718,.64,1.193),.078,.027,IRON)
        B((.848,.64,1.061),(.787,.64,1.176),.066,.047,HONEY)
        R((1.,.64,1.092),(1.,.64,1.149),.03,HONEY)
        R((1.,.64,1.138),(1.,.64,1.166),.046,HEWN)
        R((1.375,.968,.988),(1.895,.972,.986),.024,OAK)
        B((1.886,.866,1.032),(1.886,1.086,1.032),.151,.161,BOARD,.02,HEART)
        # Curled shavings at the edge of the bench.
        for i in range(6):
            for j in range(8):
                def curl(k):
                    return (.53+.132*i+.033*cos(k*.61),.928+.033*sin(i)+.007*k,.99+.033*sin(k*.61))
                B(curl(j),curl(j+1),.014,.005,BOARD,.001)
        g.part='Bench vise'
        B((1.20,1.149,.83),(1.58,1.149,.83),.097,.194,HEWN)
        R((1.4,.991,.829),(1.4,1.238,.829),.042,OAK,12,HEART)
        R((1.51,1.218,.684),(1.291,1.218,.976),.018,BOARD,9)
    g.part='Coopered water butt'
    x=2.481;y=.55
    R((x,y,.012),(x,y,.788),.285,HEWN,18,HEART,[(0,.91),(.49,1.),(1,.91)])
    for z,r in [(.12,.273),(.34,.291),(.67,.274)]:
        R((x,y,z-.024),(x,y,z+.024),r,IRON,18)
    if not g.low:
        for i in range(18):
            a=tau*i/18
            for z,r,h,q in [(.014,.257,.394,.284),(.394,.284,.79,.257)]:
                R((x+r*cos(a),y+r*sin(a),z),(x+q*cos(a),y+q*sin(a),h),.006,BARK,5)
        R((x+.113,y,.788),(x+.113,y,.817),.031,OAK)
        g.part='Hemp line'
        # Four hanging turns secured to a wooden peg with a tied tail.
        R((-2.95,1.176,1.844),(-2.95,1.307,1.844),.021,HONEY)
        for k in range(4):
            for j in range(22):
                def hemp(i):
                    a=i*tau/22
                    return (-2.95+(.125-.009*k)*sin(a)*(1-.47*cos(a)),
                            1.235+.018*k+.007*sin(2*a),1.55+.309*cos(a)-.017*k)
                R(hemp(j),hemp(j+1),.012,ROPE,6)
        R((-2.994,1.271,1.771),(-3.083,1.274,1.094),.012,ROPE,6)
        R((-2.947,1.193,1.839),(-2.947,1.305,1.839),.028,HEWN)
        g.part='Tie bands'
        for z in [1.36,1.389,1.418]:
            for i in range(17):
                def loop(j):return (2.95+.163*sin(tau*j/17),1.08+.163*cos(tau*j/17),z)
                R(loop(i),loop(i+1),.015,ROPE,6)
        R((2.808,1.215,1.405),(2.777,1.243,.955),.017,ROPE,7)
    g.part='Back wall'
    for j in range(7):
        z=1.19+.166*j
        B((-2.94,-1.248,z),(2.94,-1.248,z),.067,.151,[HEWN,OAK,SLATE][j%3],.006)
    if not g.low:
        g.part='Lath rack'
        for x in (.23,1.6):
            for z in (1.478,1.979):R((x,-1.24,z),(x,-.705,z),.036,HEWN,9)
        for k in range(12):
            j=k%6
            z=1.539+.501*(k//6)+.044*(j//2)
            y=-1.01+.12*(j%2)
            B((-.261+.042*(j%3),y,z),(2.12+.067*j,y,z),.096,.041,HONEY if k%3 else BOARD,.004)

def apron(g):
    g.part='Packed earth'
    # One earthen pad under the shed. The sides slope back into the ground.
    g.sweep((0,0,-.031),(0,0,.009),
            [(-y,x) for x,y in [(-3.94,-1.82),(-3.04,-3.22),(2.97,-3.45),(3.86,-2.29),(3.69,1.69),
             (2.89,3.19),(-3.09,3.45),(-3.92,1.89)]],EARTH,slices=[(0,1),(.92,.953),(1,.913)])
    if g.low:return
    g.part='Sawdust and offcuts'
    r=random.Random(445)
    for j in range(203):
        x=r.uniform(-3.12,3.12);y=r.uniform(1.32,2.72-abs(x)*.072)
        a=r.random()*tau;d=r.uniform(.032,.128);z=.012+r.random()*.004
        g.beam((x,y,z),(x+d*cos(a),y+d*sin(a),z+.002),r.uniform(.009,.037),.007,r.choice([HONEY,BOARD,HEWN]),0)

def bounds(obj):
    pts=[v.co for v in obj.data.vertices]
    return [[round(f(v[k] for v in pts),6) for k in range(3)] for f in (min,max)]
def hulls(full):
    boxes=[(x,y,.0,.29,.29,2.45) for x in (-2.95,2.95) for y in (-1.08,1.08)]
    if full:
        boxes.extend([(0,-.506,0,5.44,1.42,1.14),(-1.26,.732,0,2.86,.98,1.0),
                      (1.17,.743,0,1.75,.813,.97),(2.481,.55,0,.56,.56,.808)])
    return boxes
def export(name,full,lod):
    g=Yard(lod);frame(g)
    if full:shakes(g);stock(g);joinery(g);apron(g)
    # Keep solid stock and structural posts out of both gable and frontage lanes.
    for key,indices in g.groups.items():
        if key in ('Packed earth','Sawdust and offcuts'):continue
        for i in indices:
            x,y,z=g.xyz[i]
            if z<2.15:assert abs(x)<=3.2 and abs(y)<=1.32,(key,x,y,z)
    o=g.make(name,mat)
    o['stage']='Ready' if full else 'Framing'
    o['UE_front']='+Y'
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True)
    bpy.context.view_layer.objects.active=o
    boxes=[] if lod else hulls(full)
    for j,(x,y,z,w,d,h) in enumerate(boxes):
        c=Yard(True)
        c.beam((x,y,z),(x,y,z+h),d,w)
        u=c.make(f'UCX_{name}_{j:02d}',None)
        u.display_type='WIRE';u.hide_render=True;u.select_set(True)
    path=out/(name+('_LOD1' if lod else '')+'.fbx')
    assert 'FINISHED' in bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},global_scale=1,
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Y',axis_up='Z',
        use_triangles=True,bake_anim=False,path_mode='STRIP',mesh_smooth_type='FACE')
    row=dict(file=path.name,sha256=sha(path),bounds_m=bounds(o),triangles=len(g.faces),hulls=len(boxes))
    print('EXPORTED',name,row,flush=True)
    if lod:o.name=name+'_LOD1'
    for part in bpy.context.selected_objects:
        if part!=o or lod or not full:part.hide_set(True);part.hide_render=True
    return row

mat=atlas()
assets={}
for name,full in [('SM_RV_YardFrame',False),('SM_RV_TimberYard',True)]:
    assets[name]=[export(name,full,lod) for lod in (True,False)][::-1]
bpy.ops.object.select_all(action='DESELECT')
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            sp=area.spaces.active;sp.shading.color_type='TEXTURE'
            sp.region_3d.view_distance=10;sp.region_3d.view_location=(0,0,1.45)
            sp.region_3d.view_rotation=V((9,5,-4)).to_track_quat('-Z','Y')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'TimberYard.blend'))
for name,rows in assets.items():
    for row in rows:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=str(out/row['file']),use_custom_normals=True)
        objs=[o for o in bpy.context.scene.objects if o.type=='MESH']
        assert len(objs)==row['hulls']+1
        o=next(o for o in objs if o.name==name)
        assert len(o.data.loop_triangles)==row['triangles'] and o.data.materials[0].name==NAME
        assert len(o.data.uv_layers)==1 and all(0<min(l.uv) and max(l.uv)<1 for l in o.data.uv_layers.active.data)
        assert all(abs(x-y)<.00005 for p,q in zip(bounds(o),row['bounds_m']) for x,y in zip(p,q))
        row['roundtrip']=True
doc=dict(schema='revolutionary.timberyard.1',units='m',pivot='lot center at grade',ue_cm='100*(-y,-x,z)',
    material=NAME,blender=bpy.app.version_string,assets=assets,feet_xy=[[x,y] for x in (-2.95,2.95) for y in (-1.08,1.08)],
    textures={p.name:sha(p) for p in sorted(out.glob('*.png'))},blend_sha256=sha(out/'TimberYard.blend'))
(out/'manifest.json').write_text(json.dumps(doc,indent=2),encoding='utf8')
print('TIMBER_YARD_PASS')
