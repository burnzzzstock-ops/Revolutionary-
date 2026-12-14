"""Alder Brook | deterministic painterly trim atlas. Only requires Blender's bundled NumPy."""
import bpy, numpy as np, zlib, struct
from pathlib import Path
PALETTE=dict(
    oak='92613f',oakLight='b88a57',oakDark='60422e',pine='c79d6b',aged='99856a',bark='56452f',
    red='964536',redLight='af5841',redDark='77312b',sage='405749',cream='e1d5b3',slate='515b5c',
    shingle='72645a',shingleLight='837365',shingleDark='594e48',iron='414143',brass='bf8845',glass='304550',
    shadow='211b19',stone='898175',stoneLight='aba395',stoneDark='666563',brick='a65038',brickDark='833b2b',
    mortar='b9a88d',straw='d3a14b',cloth='d7be92',rope='ab8551',coal='262223',ember='ff5810',
    honey='be985e',wheat='c8a874',siding='b49770',sidingB='c4a779',sidingC='ad926a',blue='41545f')
INDEX={k:i for i,k in enumerate(PALETTE)}
NAME='M_RV_AlderBrook'
PFX='T_RV_AlderBrook_'
def png(path,data):
    def chunk(k,b): return struct.pack('!I',len(b))+k+b+struct.pack('!I',zlib.crc32(k+b)&0xffffffff)
    h,w,c=data.shape
    rows=b''.join(b'\0'+row.tobytes() for row in data[::-1])
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(rows,4))+chunk(b'IEND',b''))

def bake(root):
    s=683
    rand=np.random.default_rng(1775)
    y,x=np.mgrid[0:s,0:s].astype('f')/s
    C,N,R=[np.zeros((6*s,6*s,3),dtype=np.uint8) for _ in range(3)]
    def noise(a,b):
        m=rand.standard_normal((b+1,a+1),dtype='f')
        i=(x*a).astype('i'); j=(y*b).astype('i')
        u=x*a-i; v=y*b-j
        u=u*u*(3-2*u); v=v*v*(3-2*v)
        return (m[j,i]*(1-u)+m[j,i+1]*u)*(1-v)+(m[j+1,i]*(1-u)+m[j+1,i+1]*u)*v
    for k,he in PALETTE.items():
        i=INDEX[k]
        sl=np.s_[i//6*s:(i//6+1)*s,i%6*s:(i%6+1)*s]
        rgb=np.array(list(bytes.fromhex(he)),dtype='f')
        fine=noise(330,330)
        clouds=noise(4,5)*.48+noise(11,12)*.28+noise(28,28)*.17+noise(75,72)*.12
        v=clouds*.15+fine*.045; h=clouds*.45+fine*.065
        rough=.79; metal=0
        if i<=14 or i>=30 or k in ('straw','rope'):
            u=y+.012*noise(3,5)+.002*noise(9,20)
            knot=np.sqrt((x-rand.uniform(.25,.75))**2+((y-rand.uniform(.23,.77))*1.9)**2)
            u+=.06*np.exp(-knot*16)
            grain=np.sin(155*u+4*np.sin(20*u)+13*x+3*clouds)
            fiber=noise(10,165)*.54+noise(5,59)*.45+noise(15,350)*.35
            scores=np.maximum(noise(5,245)-1.4,0)
            v+=.078*fiber+.033*grain-.16*scores-.38*np.exp(-knot*70)
            h+=.17*fiber+.035*grain-.21*scores
            if k in ('red','redLight','redDark','sage','cream','blue'):
                v+=.10*np.maximum(0,fiber+clouds-1.3)
        elif k in ('iron','brass','glass'):
            rough,metal={'iron':(.49,.83),'glass':(.18,.36),'brass':(.34,.8)}[k]
            v*=.45; h*=.1
        elif k=='cloth':
            weft=np.cos(625*x)*np.sin(625*y)
            v+=weft*.05; h+=weft*.17
        else:
            p=noise(86,86)
            v+=.062*p+.025*fine; h+=.18*p
        C[sl]=np.clip((1+v[:,:,None])*rgb,0,255)
        dy,dx=np.gradient(h)
        nn=np.stack((-dx*1.38,-dy*1.38,np.ones_like(dx)),axis=2)
        N[sl]=np.clip(127.5+127.5*nn/np.linalg.norm(nn,axis=2,keepdims=True),0,255).round()
        R[sl]=np.stack((np.full_like(x,255),np.clip(255*(rough+v*.26),5,255),np.full_like(x,255*metal)),axis=2)
    for label,arr in [('BC',C),('N_GL',N),('ORM',R)]: png(root/(PFX+label+'.png'),arr[:4096,:4096])

def material(root):
    m=bpy.data.materials.new(NAME);m.use_nodes=True
    m.diffuse_color=(.4,.27,.16,1)
    t=m.node_tree; new=t.nodes.new; link=t.links.new
    p=t.nodes['Principled BSDF']; p.location=(120,350)
    t.nodes.get('Material Output').location=(440,350)
    def tex(key,y):
        im=bpy.data.images.load(str(root/(PFX+key+'.png')),check_existing=True)
        if key!='BC': im.colorspace_settings.name='Non-Color'
        node=new('ShaderNodeTexImage');node.image=im;node.location=(-680,y)
        return node.outputs[0]
    bc=tex('BC',440);link(bc,p.inputs['Base Color'])
    normal=new('ShaderNodeNormalMap');normal.location=(-235,-220);normal.inputs['Strength'].default_value=.65
    link(tex('N_GL',-200),normal.inputs[1]);link(normal.outputs[0],p.inputs['Normal'])
    split=new('ShaderNodeSeparateColor');split.location=(-245,110)
    link(tex('ORM',120),split.inputs[0]);link(split.outputs[1],p.inputs['Roughness']);link(split.outputs[2],p.inputs['Metallic'])
    # Only the atlas cell reserved for the coals supplies light.
    uv=new('ShaderNodeTexCoord');uv.location=(-1170,-600)
    sep=new('ShaderNodeSeparateXYZ');sep.location=(-960,-620);link(uv.outputs['UV'],sep.inputs[0])
    def op(a,fn,b,x,y):
        o=new('ShaderNodeMath');o.operation=fn;o.location=(x,y);link(a,o.inputs[0])
        if isinstance(b,float):o.inputs[1].default_value=b
        else:link(b,o.inputs[1])
        return o.outputs[0]
    mask=op(op(sep.outputs[0],'GREATER_THAN',5/6,-770,-625),'MULTIPLY',op(op(sep.outputs[1],'GREATER_THAN',4/6,-770,-810),'MULTIPLY',op(sep.outputs[1],'LESS_THAN',5/6,-770,-1010),-565,-810),-360,-620)
    p.inputs['Emission Color'].default_value=(1,.112,.008,1)
    link(op(mask,'MULTIPLY',3.0,-155,-620),p.inputs['Emission Strength'])
    return m

