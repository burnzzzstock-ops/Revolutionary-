"""Linked scenery for the village vignette. Pure Python, deterministic per seed.

Even seeds give a broad oak habit, odd seeds a more upright maple. Both use
folded leaves on branching stems. Leaf shape is simplified for the scene scale.
Index 0 and 1 are bark and 2 through 6 are shade-to-sun foliage pigments.
"""
from random import Random
from math import pi, sin, cos, sqrt, hypot


def _add(a,b):
    return a[0]+b[0], a[1]+b[1], a[2]+b[2]


def _sub(a,b):
    return a[0]-b[0], a[1]-b[1], a[2]-b[2]


def _offset(a,d,s):
    return a[0]+s*d[0], a[1]+s*d[1], a[2]+s*d[2]


def _unit(v):
    l = sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2])
    return v[0]/l,v[1]/l,v[2]/l


def _cross(a,b):
    return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])


def _horizontal(angle):
    return cos(angle),sin(angle),0


def _mix(a,b,t):
    return _offset(a,_sub(b,a),t)


_UP = (0,0,1)
_RAD = 2.39996322972865


def tree(seed:int, autumn:float=0.0):
    """Return local verts, polygons, and one material index per polygon.

    autumn biases the pigment selection toward light outer foliage. The scene
    controls the actual palette. Pivot is centered at the root collar, Z up.
    """
    rng = Random(seed)
    r = rng.uniform
    oak = not (seed%2)
    autumn = max(0,min(1,autumn))
    verts,faces,indices = [],[],[]

    def face(f,i):
        faces.append(f)
        indices.append(i)

    def wood(path,radii,n,detail=True):
        # Transport a frame down the branch to keep fluting and bark highlights
        # continuous across bends. Longitudinal strips end in closed caps.
        axis = _unit(_sub(path[1],path[0]))
        sideways = _horizontal(r(-pi,pi)) if abs(axis[2])>.75 else _UP
        radial = [r(.87,1.13) if detail else 1 for _ in range(n)]
        colors = [int(rng.random()<(.34 if detail else .12)) for _ in range(n)]
        phase = [2*pi*j/n for j in range(n)]
        first = len(verts)
        for k,(p,radius) in enumerate(zip(path,radii)):
            axis = _unit(_sub(path[min(len(path)-1,k+1)],path[max(0,k-1)]))
            up = _unit(_cross(axis,sideways))
            sideways = _cross(up,axis)
            idx = len(verts)
            for j,t in enumerate(phase):
                w = radius*radial[j]
                verts.append(_offset(_offset(p,sideways,w*cos(t)),up,w*sin(t)))
                if k:
                    j2 = (j+1)%n
                    face((idx-n+j,idx-n+j2,idx+j2,idx+j),colors[j])
        face(tuple(range(first+n-1,first-1,-1)),0)
        face(tuple(range(idx,idx+n)),1)

    def leaf(base,direction,light):
        # Two distinct half-blades with a slightly cupped central vein.
        t = _unit(direction)
        tangent = _unit(_cross(_unit((r(-.64,.64),r(-.64,.64),1)),t))
        normal = _cross(t,tangent)
        ln = r(.135,.224) * (1 if oak else 1.07)
        w = ln*(r(.279,.391) if oak else r(.330,.448))
        tip = _offset(_offset(base,t,ln),_UP,-r(.0,.039))
        middle = _offset(_offset(base,t,ln*r(.43,.62)),normal,w*r(.11,.43))
        idx = len(verts)
        verts.extend((base,_offset(middle,tangent,-w),tip,_offset(middle,tangent,w)))
        col = max(2,min(6,round(light+r(-.74,.74))))
        face((idx,idx+1,idx+2),col)
        face((idx,idx+2,idx+3),col)

    def shoot(base,angle,span,rise,light):
        # A tapered triangular shoot carries opposite pairs and a terminal leaf.
        fwd = _horizontal(angle)
        tangent = _horizontal(angle+pi*.5)
        tip = _offset(_offset(base,fwd,span),_UP,rise)
        axis = _unit(_sub(tip,base))
        normal = _cross(axis,tangent)
        idx = len(verts)
        verts.extend((_offset(base,normal,.005),_offset(base,tangent,-.005),
                      _offset(base,tangent,.005),tip))
        face((idx,idx+1,idx+3),0)
        face((idx+1,idx+2,idx+3),0)
        face((idx+2,idx,idx+3),0)
        tilt = r(-.63,.63)
        tangent = _unit(_offset(tangent,normal,tilt))
        for t in (.15,.49,.837):
            for s in (-1,1):
                d = _offset(_offset(tangent,axis,s*(.28+.63*t+r(-.19,.15))),_UP,s*r(-.49,.45))
                d = tuple(s*v for v in d)
                leaf(_mix(base,tip,t+r(-.054,.048)),d,light+.3*t)
        leaf(tip,_offset(axis,_UP,r(-.49,.48)),light+.35)

    def spray(start,angle,rise,reach,light):
        direction = _horizontal(angle)
        end = _offset(_offset(start,direction,reach),_UP,rise)
        joint = _offset(_mix(start,end,.51),_UP,r(-.12,.07))
        wood([start,joint,end],[.014,.009,.004],3,False)
        for j in range(5):
            t = (j+1)*.2
            p = _mix(start,joint,t*2) if t<.5 else _mix(joint,end,t*2-1)
            a = angle+((-1)**j)*r(.77,1.46) if j<4 else angle+r(-.42,.42)
            shoot(p,a,r(.19,.316),.16*rise+r(-.168,.20),light+r(-.22,.21))

    def twigs(points,az,level):
        # Spread each cluster into five independently angled fans. Bias leaf
        # value by crown exposure, retaining dark interior pockets.
        exposed = min(1, hypot(*points[-1][:2]) / 3)
        value = 2.08+level*.98+exposed*1.16+r(-.53,.48)+.41*autumn
        for j in range(5):
            a = az+(-1)**j*r(.49,1.57) if j<4 else az+r(-.35,.35)
            t = .37+.154*j
            base = (_mix(points[1],points[2],t*3-1) if t<2/3 else
                    _mix(points[2],points[3],t*3-2))
            rise = r(-.36,.37)+level*.33-.073
            spray(base,a,rise,r(.35,.67),value+.14*j+r(-.45,.38))

    phase = r(-pi,pi)
    lean = _horizontal(phase+1.02)
    trunk = [(0,0,-.16),(0,0,.22)]
    for j in range(1,11):
        x,y,_ = _offset((.114*sin(j*1.1+phase),.113*cos(j*.89+phase),0),lean,.051*j)
        trunk.append((x,y,.22+.647*j))
    radius = .332 if oak else .283
    wood(trunk,[radius*s for s in (1.48,1.18,.98,.92,.87,.736,.58,.442,.351,.25,.15,.076)],11)
    # Interlocking root flares avoid a pole-like contact at the ground.
    for j in range(7):
        a = phase+j*_RAD
        d = _horizontal(a)
        wood([(0,0,r(.48,.89)),_offset((0,0,.09),d,.327),
              _offset((0,0,-.011),d,.612),_offset((0,0,-.102),_horizontal(a+.09),r(.83,1.15))],
             [.167,.147,.092,.032],5)
    # Rotate scaffold origins independently of the world axes. Successive
    # tiers interleave, an open skirt giving way to a higher central crown.
    for i in range(16):
        if i<6:
            level = .14
            az = phase+2*pi*i/6+r(-.24,.24)
            h = r(3.83,4.86)
            span = r(2.19,2.88)
            start = trunk[3+i%3]
            rad = r(.118,.167)
        elif i<12:
            level = .58
            az = phase+.53+2*pi*i/6+r(-.29,.29)
            h = r(5.54,6.49)
            span = r(1.84,2.68)
            start = trunk[5+i%3]
            rad = r(.107,.145)
        else:
            level = 1
            az = phase+1.26+pi*(i-12)*.5+r(-.33,.33)
            h = r(7.24,7.89)
            span = r(.75,1.74)
            start = trunk[8+i%4]
            rad = (.099,.082,.059,.038)[i%4]
        if not oak:
            span *= .92
            h += .15*level
        reach = _horizontal(az)
        tangent = _horizontal(az+pi*.5)
        end = _offset(_offset((0,0,h),lean,.31),reach,span)
        bend = r(-.42,.42)
        path=[start]
        for j in range(1,6):
            t = j/6
            p = _mix(start,end,t)
            p = _offset(p,tangent,bend*sin(t*pi)+r(-.123,.123))
            p = _offset(p,_UP,(-.10 if oak else .142)*sin(t*pi)+r(-.12,.12))
            path.append(p)
        path.append(end)
        wood(path,[rad*s for s in (1,.86,.74,.58,.44,.34,.213)],7)
        for j in range(5):
            a = az+((-1)**j)*r(.55,1.45) if j<4 else az+r(-.44,.44)
            p = path[j+2]
            dist = r(.52,.968) if j<4 else r(.241,.443)
            q = _offset(_offset(p,_horizontal(a),dist),_UP,r(-.274,.647)+.184*level)
            middle = _offset(_mix(p,q,.33),_UP,r(-.084,.077))
            outer = _offset(_mix(p,q,.673),_horizontal(a+pi*.5),r(-.119,.133))
            points = [p,middle,outer,q]
            wood(points,[.046-.004*j,.034-.003*j,.022,.011],5)
            twigs(points,a,level)
    return verts,faces,indices

