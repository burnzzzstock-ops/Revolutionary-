"""Original Alder Brook draft horse. Run in Blender 4.5 -b -P horse.py -- DEST."""
import bpy,bmesh,sys,math,random
from pathlib import Path
from math import sin,cos,atan2,sqrt,pi,acos
from mathutils import Vector as V,Matrix as M
out=Path(sys.argv[-1]).resolve();out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.render.fps=24
random.seed(864)
# Artist's coordinates for carving longitudinal profiles: forward, up, right.
def P(f,z,s=0):return V((s,-f,z))
coat='904526';light='ab5a31';dark='602d1e';black='241919';hair='291e1b';sock='e2cfaa';hoof='493833'
leather='3c2118';edge='8b5431';tan='aa703e';metal='dba54e';iron='7e7370'
bones={'Root':((0,0),(0,.3),None),'Body':((0,1.17),(0,1.62),'Root'),
       'Crest':((.47,1.38),(.87,1.94),'Body'),'Head':((.88,1.916),(1.38,1.53),'Crest'),
       'Dock':((-.84,1.48),(-1.106,1.03),'Body'),'Tail':((-1.106,1.03),(-1.18,.24),'Dock')}
v=[];f=[];weights=[];colors=[];indices=[]
def add(p,w,c,shade=1):
    v.append(p);weights.append(w if type(w)==dict else {w:1})
    colors.append(tuple(min(1,(a/255.)**2.2*shade) for a in bytes.fromhex(c))+(1,))
    return len(v)-1
def face(q,idx=0):f.append(q);indices.append(idx)
def section(rings,c,w='Body',n=14,axis=(1,0),material=0,pattern=None):
    # Rings supplied as (forward,z,half-depth,half-width[,side offset]).
    prev=[]
    for i,row in enumerate(rings):
        a,b,h,r,*rest=row;center=rest[0] if rest else 0
        ring=[];dx,dy=axis
        for j in range(n):
            t=2*pi*j/n;u=cos(t);y=sin(t)
            wt=w[i] if type(w)==list else w
            color=c[i] if type(c)==list else c
            if pattern:color=pattern(i,j,color)
            ring.append(add(P(a-h*dy*u,b+h*dx*u,center+r*y),wt,color,.90+.12*u+.04*sin(3*t+.4*i)+random.uniform(-.025,.025)))
        if prev:
            for j in range(n):face((prev[j-1],prev[j],ring[j],ring[j-1]),material)
        else:face(tuple(reversed(ring)),material)
        prev=ring
    face(ring,material)
def tube(points,r,c,w='Body',n=7,mat=1,aspect=1.0,closed=False):
    pts=[P(*q) for q in points];loops=[];ref=None
    for i,p in enumerate(pts):
        d=(pts[(i+1)%len(pts) if closed else min(i+1,len(pts)-1)]-pts[i-1 if closed else max(0,i-1)]).normalized()
        if ref is None:ref=V((1,0,0)) if abs(d.x)<.86 else V((0,0,1))
        ref=(ref-d*ref.dot(d)).normalized();b=d.cross(ref)
        radius=r[i] if type(r)==list else r
        weight=w[i] if type(w)==list else w
        ring=[]
        for j in range(n):
            t=j*2*pi/n;ring.append(add(p+(ref*cos(t)*aspect+b*sin(t))*radius,weight,c,.95+.09*sin(t)))
        loops.append(ring)
    for i in range(0 if closed else 1,len(loops)):
        for j in range(n):face((loops[i-1][j-1],loops[i-1][j],loops[i][j],loops[i][j-1]),mat)
    if not closed:face(tuple(reversed(loops[0])),mat);face(loops[-1],mat)
def oval(a,b,s,x,y,d,c,w='Body',mat=0,n=12):
    rings=[(a+x*sin(t),b,max(.0004,y*cos(t)),max(.0004,d*cos(t)),s) for t in (-1.542,-1.15,-.69,-.31,0,.31,.69,1.15,1.542)]
    section(rings,c,w,n,material=mat)
def ring(a,b,s,r,w='Body',mat=2):
    tube([(a+r*cos(i*pi/8),b+r*sin(i*pi/8),s) for i in range(16)],r*.155,metal,w,6,mat,closed=True)
def blend(a,b,t):return {a:1-t,b:t}
body=[(-.974,1.326,.095,.105),(-.923,1.32,.217,.228),(-.821,1.322,.301,.313),(-.68,1.298,.361,.364),(-.50,1.273,.361,.365),(-.31,1.23,.345,.338),(-.13,1.214,.361,.362),(.065,1.219,.387,.38),(.258,1.244,.403,.38),(.428,1.279,.407,.366),(.569,1.302,.367,.33),(.703,1.3,.307,.267),(.788,1.302,.237,.165),(.834,1.309,.132,.078)]
section(body,coat,n=24,pattern=lambda i,j,c:dark if j in (11,12,13) else light if j in (4,20) and i in (3,4,8,9) else c)
neck=[(.345,1.305,.298,.30),(.486,1.441,.312,.308),(.596,1.564,.298,.28),(.665,1.687,.258,.242),(.734,1.793,.22,.202),(.808,1.874,.193,.167),(.903,1.932,.151,.135),(.996,1.944,.08,.095)]
section(neck,coat,['Body',blend('Body','Crest',.35),'Crest','Crest','Crest','Crest',blend('Crest','Head',.48),'Head'],20,(.716,.698))
# Tapered cheeks, long nasal plane, soft grey-brown muzzle and dark lip.
head=[(.85,1.901,.082,.09),(.962,1.91,.175,.157),(1.054,1.868,.203,.184),(1.132,1.825,.174,.168),(1.191,1.76,.132,.145),(1.253,1.685,.103,.119),(1.312,1.61,.097,.115),(1.37,1.548,.109,.125),(1.403,1.50,.083,.113),(1.416,1.471,.043,.078)]
def blaze(i,j,c):
    if j in (0,1,19) and i in (2,3,4) or j==0 and 4<i<8:return 'f0dcb7'
    return c
section(head,[coat,coat,light,coat,coat,coat,dark,'503431','412d2b','342425'],'Head',20,(.694,-.72),pattern=blaze)
for s in (-1,1):
    oval(1.029,1.806,s*.128,.121,.13,.066,coat,'Head')
    section([(.931,2.003,.048,.054,s*.092),(.928,2.066,.052,.043,s*.106),(.952,2.142,.04,.037,s*.13),(.99,2.219,.017,.016,s*.152),(1.004,2.23,.004,.005,s*.155)],[coat,coat,dark,black,black],'Head',10,(0,1))
    tube([(.976,2.059,s*.115),(.99,2.116,s*.127),(1.003,2.185,s*.148)],[.008,.024,.002],'5b3430','Head',7,0)
    oval(1.15,1.884,s*.158,.047,.039,.026,dark,'Head')
    oval(1.159,1.887,s*.178,.033,.023,.014,'1b1211','Head',3)
    oval(1.172,1.897,s*.19,.006,.006,.003,'ffe9cc','Head',3,8)
    tube([(1.115,1.904,.172*s),(1.146,1.922,.184*s),(1.184,1.907,.166*s)],[.005,.012,.005],dark,'Head',7,0)
    oval(1.405,1.568,s*.111,.039,.024,.012,'211514','Head',0)
    tube([(1.372,1.575,s*.117),(1.408,1.594,s*.118),(1.441,1.57,s*.105)],.006,'6b4a3c','Head',6,0)
    tube([(1.303,1.513,s*.079),(1.354,1.492,s*.103),(1.411,1.481,s*.108),(1.471,1.502,s*.058)],.005,'201719','Head',6,0)
# Falling locks on the crest and brow.
for i in range(23):
    t=i/22;a=.34+.543*t;b=1.682+.373*t+.071*sin(t*pi)
    w='Crest' if i>4 else blend('Body','Crest',t*4)
    s=1 if i%4 else -1
    tube([(a+.056,b-.09,0),(a,b+.022,0),(a-.055,b-.03,s*.094),(a-.089,b-.127,s*(.242-.09*t)),(a-.16,b-.23+random.uniform(-.045,.04),s*(.292-.10*t))],[.045,.052,.047,.03,.002],hair if i%3 else '422b21',w,7,0)
for i in range(-3,4):
    tube([(.94,2.029,i*.016),(1.011,2.089,i*.014),(1.103,2.063,i*.018),(1.198,1.988,i*.023)],[.027,.031,.026,.002],black,'Head',6,0)
for i in range(10):
    q=i*pi/5;a=cos(q)*.063;s=sin(q)*.081
    tube([(-.864,1.51,0),(-1.003+a*.6,1.476,s*.5),(-1.092+a,1.206,s),(-1.117+a,1.027,s),(-1.13+a,.766,s),(-1.175+a*1.35,.487,s),(-1.237+a*1.8,.263+random.random()*.19,s*1.15)],[.053,.056,.054,.05,.05,.04,.004],hair if i%3 else '48352c',['Dock','Dock','Dock',blend('Dock','Tail',.52),'Tail','Tail','Tail'],7,0)

legs=[]
for side in (-1,1):
    for front in (True,False):
        lateral=(.215 if front else .219)*side
        tag=('Near' if side>0 else 'Off')+('Fore' if front else 'Hind')
        names=[tag+q for q in ('Upper','Lower','Pastern','Hoof')]
        chain=[(.526,1.343),(.383,.983),(.554,.566),(.528,.206)] if front else [(-.58,1.366),(-.425,.93),(-.728,.585),(-.651,.206)]
        for k,(a,b) in enumerate(chain):
            end=chain[k+1] if k<3 else (a+.08,.04)
            bones[names[k]]=((a,b,lateral),(*end,lateral),names[k-1] if k else 'Body')
        legs.append((side,front,names,chain))
        U,L,C,H=names
        if front:
            path=[(.519,1.534,.093,.095),(.514,1.415,.20,.137),(.506,1.263,.224,.151),(.46,1.116,.181,.136),(.422,.986,.132,.107),(.425,.903,.122,.10),(.487,.776,.089,.085),(.54,.661,.068,.062),(.554,.576,.076,.065),(.541,.511,.052,.053),(.525,.398,.046,.046),(.521,.275,.054,.049),(.528,.209,.071,.063),(.549,.162,.064,.057),(.578,.112,.056,.058)]
        else:
            path=[(-.617,1.557,.132,.098),(-.661,1.435,.232,.146),(-.646,1.287,.267,.168),(-.609,1.114,.268,.157),(-.535,.97,.214,.132),(-.542,.874,.152,.126),(-.607,.768,.122,.098),(-.692,.656,.098,.071),(-.73,.585,.088,.066),(-.711,.505,.062,.052),(-.683,.395,.05,.049),(-.668,.294,.055,.05),(-.651,.203,.071,.062),(-.626,.158,.06,.056),(-.599,.119,.058,.06)]
        ws=['Body',blend('Body',U,.41),blend('Body',U,.74),U,blend(U,L,.43),L,L,L,blend(L,C,.52),C,C,C,blend(C,H,.43),H,H]
        pale=side==1 or not front
        section([(a,b,h,r,lateral) for a,b,h,r in path],[coat,coat,light,coat,coat,coat,dark,dark,'42251e','35201a',sock if pale else black,sock if pale else black,sock if pale else black,sock if pale else black,sock if pale else black],ws,14,(0,-1))
        a=chain[3][0]
        section([(a+.047,.138,.057,.061,lateral),(a+.064,.114,.085,.077,lateral),(a+.074,.052,.107,.089,lateral),(a+.08,.007,.119,.094,lateral),(a+.08,0,.117,.091,lateral)],['57443b','665347',hoof,'302724','302724'],H,14,(0,-1))
        for j in range(9):
            t=j*2*pi/9
            tube([(a+.049*cos(t),.284,lateral+.042*sin(t)),(a+.067*cos(t),.196,lateral+.059*sin(t)),(a+.012+.089*cos(t),.108+.026*cos(t),lateral+.079*sin(t))],[.012,.023,.002],sock if pale else black,[C,blend(C,H,.59),H],6,0)
# Harness. Padded collar, brass hames, girth, breeching, trace tugs and bridle.
def belt(points,r,w='Body',base=leather):
    tube(points,r,base,w,9,1,closed=True)
    tube([(a,b,s*1.028) for a,b,s in points],r*.72,edge,w,8,1,closed=True)
def ellipse(a,b,h,r,tilt=0):
    return [(a+tilt*cos(t),b+h*cos(t),r*sin(t)) for t in [i*2*pi/28 for i in range(28)]]
belt(ellipse(.643,1.395,.418,.323,-.181),.065)
belt(ellipse(.679,1.398,.424,.331,-.181),.029,base=tan)
belt(ellipse(.184,1.23,.419,.388),.039)
belt(ellipse(.098,1.228,.41,.388),.018)
belt(ellipse(1.31,1.624,.113,.125,.102),.02,'Head')
belt(ellipse(1.021,1.881,.195,.189,.018),.018,'Head')
tube([(-.862,1.445,0),(-.682,1.66,0),(-.525,1.656,0),(-.306,1.591,0),(-.098,1.594,0),(.12,1.646,0),(.26,1.657,0)],.034,leather)
tube([(-.604,1.252,-.409),(-.82,1.211,-.346),(-.964,1.194,-.206),(-.999,1.189,0),(-.964,1.194,.206),(-.82,1.211,.346),(-.604,1.252,.409)],.043,leather)
# Rear singletree and hooked traces. Pole yoke is supplied once by the wrapper.
tube([(-1.337,.681,-.437),(-1.337,.681,.437)],.032,'865237','Root',10,1)
for side in (-1,1):
    def strap(q,r,c=leather,w='Body',mat=1):
        tube([(a,b,side*s) for a,b,s in q],r,c,w,8,mat)
    strap([(.486,1.819,.103),(.558,1.698,.269),(.654,1.504,.371),(.738,1.296,.365),(.833,1.072,.221)],.023,metal,'Body',2)
    oval(.486,1.808,.115*side,.038,.041,.036,metal,'Body',2)
    strap([(.708,1.268,.396),(.408,1.174,.414),(.18,1.107,.418),(-.651,.878,.432),(-1.337,.681,.421)],.031,leather,['Body','Body','Body','Root','Root'])
    strap([(.695,1.275,.421),(.408,1.18,.443),(.18,1.11,.444),(-.651,.88,.457),(-1.337,.681,.443)],.007,tan,['Body','Body','Body','Root','Root'])
    strap([(-.54,1.64,.048),(-.552,1.553,.264),(-.58,1.389,.382),(-.604,1.252,.409),(-.64,.89,.433)],.023)
    strap([(-.604,1.252,.409),(-.22,1.26,.379),(.188,1.26,.407),(.698,1.317,.395)],.023)
    for a,b,s,r in ((.708,1.268,.419,.055),(.18,1.107,.438,.046),(-.603,1.251,.442,.043),(.19,1.26,.429,.037)):
        ring(a,b,s*side,r)
    for a in (-.52,-.45,-.38,.269,.33,.391):oval(a,1.264,side*(.427 if a>0 else .412),.011,.011,.01,metal,'Body',2,8)
    strap([(1.026,1.93,.197),(1.098,1.792,.186),(1.188,1.688,.157),(1.317,1.497,.134)],.016,leather,'Head')
    ring(1.316,1.491,side*.136,.042,'Head')
    ring(1.096,1.792,side*.198,.026,'Head')
    strap([(1.316,1.491,.144),(1.06,1.576,.22),(.838,1.623,.299),(.59,1.605,.36),(.19,1.588,.289),(-.155,1.581,.127),(-.51,1.649,.035)],.012,leather,['Head',blend('Head','Crest',.42),'Crest','Body','Body','Body','Body'])
    strap([(.844,1.072,.201),(.895,.984,.149),(.897,.847,.05),(.896,.79,0)],.025,leather)
    ring(.893,.82,side*.052,.044)
# Ground-center origin. The hooked yoke passes through the breast loops at +0.896.
arm=bpy.data.armatures.new('Rowan rig')
rig=bpy.data.objects.new('Rowan',arm);sc.collection.objects.link(rig)
bpy.context.view_layer.objects.active=rig;rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for name,(a,b,parent) in bones.items():
    e=arm.edit_bones.new(name);e.head=P(*a);e.tail=P(*b)
    if parent:e.parent=arm.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
mesh=bpy.data.meshes.new('Bay • original coat and harness')
mesh.from_pydata(v,[],f);mesh.update()
ob=bpy.data.objects.new('Bay',mesh);sc.collection.objects.link(ob)
for label,rough,metallic in [('Bay',.65,0),('Harness',.5,0),('Buckles',.31,.68),('Eyes',.19,.06)]:
    m=bpy.data.materials.new(label);m.use_nodes=True
    p=m.node_tree.nodes['Principled BSDF'];p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metallic
    color=m.node_tree.nodes.new('ShaderNodeVertexColor');color.layer_name='Pigment';color.location=(-370,240)
    m.node_tree.links.new(color.outputs['Color'],p.inputs['Base Color']);mesh.materials.append(m)
for poly,idx in zip(mesh.polygons,indices):poly.material_index=idx;poly.use_smooth=True
bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(mesh);bm.free()
attr=mesh.color_attributes.new(name='Pigment',type='FLOAT_COLOR',domain='POINT')
for x,c in zip(attr.data,colors):x.color=c
mesh.color_attributes.active_color=attr
for name in bones:ob.vertex_groups.new(name=name)
for i,wt in enumerate(weights):
    for key,val in wt.items():
        if val>0:ob.vertex_groups[key].add([i],val,'REPLACE')
ob.parent=rig;ob.modifiers.new('Skeleton','ARMATURE').object=rig
print('Mesh',len(mesh.vertices),len(mesh.loop_triangles),flush=True)

def T(pt):return M.Translation(pt)
def R(x):return M.Rotation(-x,4,'X')
def angle(a,b):return atan2(b[1]-a[1],b[0]-a[0])
def dist(a,b):return math.hypot(a[0]-b[0],a[1]-b[1])
def move(a,l,ang):return (a[0]+l*cos(ang),a[1]+l*sin(ang))
def spin(at,r):return T(P(*at))@R(r)@T(-P(*at))
def motion(t,walk):
    phase=2*pi*t
    heave=.018*sin(2*phase-.58) if walk else .007*sin(phase)
    transforms={'Root':M.Identity(4),'Body':T(P(0,heave))}
    nod=sin(2*phase-.7)*.041 if walk else .027*sin(phase)
    transforms['Crest']=transforms['Body']@spin(bones['Crest'][0],nod)
    transforms['Head']=transforms['Crest']@spin(bones['Head'][0],nod*.71-.013*cos(phase))
    transforms['Dock']=transforms['Body']@spin(bones['Dock'][0],.065*sin(phase))
    pivot=P(*bones['Tail'][0])
    transforms['Tail']=transforms['Dock']@T(pivot)@M.Rotation((.185 if walk else .24)*sin(phase-.82),4,'Y')@T(-pivot)
    for side,front,names,chain in legs:
        hip,knee,joint,foot=chain
        u=(t+(.5 if side<0 else 0)+(.75 if front else 0))%1
        stance=.63
        lift=0;stride=0;pitch=0
        if walk:
            if u<stance:stride=(stance/2-u)*1.46
            else:
                k=(u-stance)/(1-stance)
                stride=1.46*stance*(-.5+k*k*(3-2*k))
                lift=.178*sin(pi*k)**1.35
                pitch=-.49*sin(pi*k)*(1-k)
        target=(foot[0]+stride,foot[1]+lift)
        H=(hip[0],hip[1]+heave)
        theta=angle(hip,knee)+.69*stride+(-.72 if front else 1.57)*lift
        K=move(H,dist(hip,knee),theta)
        l1=dist(knee,joint);l2=dist(joint,foot);d=dist(K,target)
        beta=angle(K,target)+(1 if front else -1)*acos(max(-1.,min(1.,(l1*l1+d*d-l2*l2)/(2*l1*d))))
        J=move(K,l1,beta)
        for i,(a,b) in enumerate(((H,K),(K,J),(J,target))):
            # Pin the next joint independently for reach at the limits of stride.
            transforms[names[i]]=T(P(*a))@R(angle(a,b)-angle(chain[i],chain[i+1]))@T(-P(*chain[i]))
        transforms[names[3]]=T(P(*target))@R(pitch)@T(-P(*foot))
    return transforms
rig.animation_data_create()
for label,count in [('Idle',72),('Walk',24)]:
    act=bpy.data.actions.new(label);act.use_fake_user=True;rig.animation_data.action=act
    previous={}
    for frame in range(0,count+1,1 if count==24 else 3):
        ts=motion(frame/count,label=='Walk')
        for bone in rig.pose.bones:
            rest=bone.bone.matrix_local
            parent=ts[bone.parent.name] if bone.parent else M.Identity(4)
            local=rest.inverted()@parent.inverted()@ts[bone.name]@rest
            bone.location=local.translation
            q=local.to_quaternion()
            if bone.name in previous and q.dot(previous[bone.name])<0:q.negate()
            previous[bone.name]=q
            bone.rotation_quaternion=q
            for prop in ('location','rotation_quaternion'):bone.keyframe_insert(prop,frame=frame,group=bone.name)
    act.use_frame_range=True;act.frame_start=0;act.frame_end=count
    rig.animation_data.action=None
rig.animation_data.action=bpy.data.actions['Idle'];sc.frame_start=0;sc.frame_end=72;sc.frame_set(0)
rig.hide_render=True;arm.display_type='STICK'
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        a.spaces.active.shading.color_type='VERTEX'
        a.spaces.active.overlay.show_overlays=False
        a.spaces.active.region_3d.view_distance=4
        a.spaces.active.region_3d.view_location=(0,0,1.08)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Rowan.blend'),compress=True)
bpy.ops.export_scene.gltf(filepath=str(out/'DraftHorse.glb'),export_format='GLB',export_animation_mode='ACTIONS',export_anim_single_armature=True,export_force_sampling=True,export_frame_range=False,export_optimize_animation_size=True,export_yup=True,export_vertex_color='MATERIAL',export_apply=False)
