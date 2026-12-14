"""Reusable solid mesh builder. Z up, Y north. One material draw per LOD."""
from mathutils import Matrix, Vector as V, Euler
from math import pi,sin,cos
from random import Random
from itertools import product
import bpy
from surfaces import INDEX

SIGN=list(product((-1,1),repeat=3))
def box_topology(chamfer):
    verts=[(s,k) for s in SIGN for k in (range(3) if chamfer else [-1])]
    lookup={v:i for i,v in enumerate(verts)}
    faces=[]
    def panel(indices):
        points=[V([a*(1.0 if q==k else .8) for q,a in enumerate(s)]) for s,k in indices]
        c=sum(points,V())/len(points)
        if (points[1]-points[0]).cross(points[2]-points[1]).dot(c)<0:indices.reverse()
        faces.append(tuple(lookup[i] for i in indices))
    for k in range(3):
        for sign in (-1,1):
            ring=[(s,k if chamfer else -1) for s in SIGN if s[k]==sign]
            panel([ring[q] for q in (0,1,3,2)])
        if chamfer:
            a,b=(k+1)%3,(k+2)%3
            for s in SIGN:
                if s[k]<0:
                    t=list(s);t[k]=1;t=tuple(t)
                    panel([(s,a),(s,b),(t,b),(t,a)])
    if chamfer:
        for s in SIGN:panel([(s,k) for k in range(3)])
    return verts,faces
PLAIN,CHAMFER=box_topology(False),box_topology(True)
def solid(c,size,rot,bevel=0.0):
    center=V(c); half=V(size)*.5
    assert min(half)>0,(c,size)
    b=min(bevel,min(half)*.7)
    vv,ff=CHAMFER if b>0 else PLAIN
    return [center+rot@V([a*(half[q]-(b if q!=k else 0)) for q,a in enumerate(s)]) for s,k in vv],ff

def basis(a,b):
    z=(V(b)-V(a)).normalized()
    x=V((-z.y,z.x,0)).normalized() if abs(z.z)<.99999 else V((0,1,0)).cross(z).normalized()
    return Matrix((x,z.cross(x),z)).transposed()

class Batch:
    def __init__(self):
        self.verts=[];self.faces=[];self.uv=[]
    def make(self,name,col,material):
        me=bpy.data.meshes.new(name);me.from_pydata(self.verts,[],self.faces)
        if material:
            me.materials.append(material)
            layer=me.uv_layers.new(name='UV0')
            layer.data.foreach_set('uv',self.uv)
        assert not me.validate(verbose=True),name
        me.update()
        ob=bpy.data.objects.new(name,me);col.objects.link(ob)
        return ob

class Builder:
    def __init__(self,lod):
        self.lod=lod;self.hulls=[];self.parts={};self.random=Random(219)
        self.group('Structure')
    def group(self,name):
        self.part=self.parts.setdefault(name,Batch())
    def hull(self,center,size,rot=(0,0,0)):
        if self.lod:return
        h=Batch()
        h.verts,h.faces=solid(center,size,Euler(rot).to_matrix())
        self.hulls.append(h)
    def box(self,center,size,mat,rot=(0,0,0),bevel=0.0):
        self.mesh(*solid(center,size,Euler(rot).to_matrix(),bevel if not self.lod else 0),mat)
    def beam(self,a,b,w,h,mat,bevel=0.0):
        self.mesh(*solid((V(a)+V(b))*.5,(w,h,(V(a)-V(b)).length),basis(a,b),bevel if not self.lod else 0),mat)
    def cyl(self,a,b,r,mat,n=12,r2=None):
        if r2 is None:r2=r
        u=basis(a,b)
        ring=[u@V((cos(i*2*pi/n),sin(i*2*pi/n),0)) for i in range(n)]
        verts=[V(a)+v*r for v in ring]
        faces=[tuple(reversed(range(n)))]
        if r2==0:
            verts.append(V(b));faces.extend((i,(i+1)%n,n) for i in range(n))
        else:
            verts.extend(V(b)+v*r2 for v in ring)
            faces.append(tuple(range(n,2*n)))
            faces.extend((i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n))
        self.mesh(verts,faces,mat)
    def mesh(self,verts,faces,mat):
        p=self.part;off=len(p.verts)
        vv=[V(v) for v in verts];p.verts.extend(vv)
        idx=INDEX[mat]
        # Project along the major edge in each face. Fit inside the trim with mip padding.
        for f in faces:
            p.faces.append(tuple(i+off for i in f))
            pts=[vv[i] for i in f]
            edges=[b-a for a,b in zip(pts,pts[1:]+pts[:1])]
            u=max(edges,key=lambda e:e.length_squared).normalized()
            normal=edges[0].cross(edges[1]).normalized()
            v=normal.cross(u).normalized()
            assert v.length>.5,(f,pts)
            xy=[(u.dot(a),v.dot(a)) for a in pts]
            x,y=zip(*xy);xmin=min(x);ymin=min(y)
            dx=max(x)-xmin;dy=max(y)-ymin
            scale_u=.93/max(1.35,dx); scale_v=.93/max(.66,dy)
            x0=idx%6+.035+self.random.random()*(.93-dx*scale_u)
            y0=idx//6+.035+self.random.random()*(.93-dy*scale_v)
            for xx,yy in xy:p.uv.extend(((x0+(xx-xmin)*scale_u)/6,(y0+(yy-ymin)*scale_v)/6))
    def merged(self):
        m=Batch()
        for b in self.parts.values():
            off=len(m.verts);m.verts.extend(b.verts)
            m.faces.extend(tuple(i+off for i in f) for f in b.faces)
            m.uv.extend(b.uv)
        return m
