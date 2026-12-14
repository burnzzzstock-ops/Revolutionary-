"""Wheelwright and cooper models. Metres, Z up, travel toward -Y.

All silhouettes and dimensions are original art direction. Historical context:
https://research.colonialwilliamsburg.org/Foundation/journal/Winter04-05/wheel.cfm
https://research.colonialwilliamsburg.org/DigitalLibrary/view/index.cfm?doc=ResearchReports%5CRR0316.xml
https://www.nps.gov/long/learn/historyculture/upload/Washington-Headquarters-HRS.pdf#page=588

Craft details extrapolate from Virginia. No specific wagon is reproduced.
For freight placement, use the rectangle [-.60,.60] x [-1.27,1.27] at Z=.91.
"""

from math import sin, cos, pi, tau

DECK = .91
SIGNS = (-1, 1)
FORE = (-.865, .505)
AFT = (.865, .655)


def _loft(g, rings, mat):
    """Extrude closed CCW sections in order, with outward-facing end caps."""
    n = len(rings[0])
    top = (len(rings) - 1) * n
    faces = [tuple(range(n - 1, -1, -1)), tuple(range(top, top + n))]
    for k in range(0, top, n):
        for j in range(n):
            a = k+j
            b = k+(j+1)%n
            faces.append((a, b, b+n, a+n))
    g.mesh([v for ring in rings for v in ring], faces, mat)


def _band(g, center, width, inner, outer, mat, steps, axis=0,
          start=0., arc=tau, taper=0.):
    """Annular rim or a segment, optionally tapered to follow a cask."""
    full = arc == tau
    verts, faces = [], []
    for j in range(steps+int(not full)):
        t = start + arc*j/steps
        for a, r in ((-1, inner), (-1, outer), (1, outer), (1, inner)):
            p = list(center)
            p[axis] += a*width*.5
            p[(axis+1)%3] += (r + a*taper)*cos(t)
            p[(axis+2)%3] += (r + a*taper)*sin(t)
            verts.append(tuple(p))
    for i in range(steps):
        k = i*4
        h = (0 if full and i == steps-1 else k+4)
        for j in range(4):
            jj = (j+1)%4
            faces.append((k+j,h+j,h+jj,k+jj))
    if not full:
        faces += [(0,1,2,3), tuple(4*steps+j for j in (3,2,1,0))]
    g.mesh(verts, faces, mat)


def _wheel(g, s, y, r):
    x = s*.839
    name = ('West' if s < 0 else 'East') + (' fore' if y < 0 else ' aft')
    g.group(name + ' wheel')
    hub_x = x-s*.033
    center = (x,y,r)
    # Place a joint between each pair of spokes. Tenons enter the rim.
    count = 12
    phase = (pi/12 if y < 0 else 0)
    if g.lod:
        _band(g,center,.075,r-.082,r,'oakDark',16)
    else:
        for k in range(count//2):
            _band(g,center,.074,r-.084,r-.015,
                  ('oak','oakLight','oak','oak','oakLight','oak')[k],
                  6, start=phase+(2*k-.5)*tau/count+.001, arc=tau/6-.002)
        _band(g,center,.080,r-.017,r,'iron',36)
    for i in range(count):
        t = i*tau/count + phase
        u, v = cos(t), sin(t)
        if g.lod:
            g.beam((hub_x,y+.09*u,r+.09*v), (x,y+(r-.066)*u,r+(r-.066)*v),
                   .042,.042,'oak')
        else:
            rings = []
            for xj, d, w, h in ((hub_x,.097,.027,.024), (x,r-.071,.017,.016)):
                c = .007
                cross = [(-w,-h+c),(-w,h-c),(-w+c,h),(w-c,h),
                         (w,h-c),(w,-h+c),(w-c,-h),(-w+c,-h)]
                rings.append([(xj+a,y+u*d-v*b,r+v*d+u*b) for a,b in cross])
            _loft(g,rings,'oak')
    def turn(a,b,r1,r2,mat,n=12):
        g.cyl((hub_x+s*a,y,r),(hub_x+s*b,y,r),r1,mat,n,r2)
    if g.lod:
        turn(-.106,.19,.122,.095,'oakDark',8)
    else:
        turn(-.116,-.048,.095,.121,'oakDark')
        turn(-.048,.047,.121,.121,'oak')
        turn(.047,.164,.121,.092,'oakLight')
        turn(-.09,-.053,.111,.123,'iron')
        turn(.065,.096,.120,.112,'iron')
        turn(.136,.169,.104,.097,'iron')
        turn(.162,.18,.088,.076,'oakDark')
        turn(.179,.206,.044,.040,'iron',8)
        # Projecting keeper on the axle tip.
        g.box((hub_x+s*.193,y,r+.005),(.021,.021,.132),'iron',(.26,0,0))
    g.hull((x,y,r),(.14,1.76*r,2*r))


def _gear(g):
    g.group('Reach and bolsters')
    for y,r in (FORE,AFT):
        g.box((0,y,r),(1.52,.14,.135),'oakDark',bevel=.009)
        g.box((0,y,(r+.064+.78)/2),(1.31,.181,.78-r-.064),'oak',bevel=.006)
        if not g.lod:
            for s in SIGNS:
                g.box((s*.597,y,r),(.058,.154,.15),'iron')
                g.box((s*.368,y,.789),(.142,.206,.031),'iron')
            g.cyl((0,y,.771),(0,y,.797),.125,'iron',12)
    for s in SIGNS:
        g.box((s*.375,0,.82),(.112,2.60,.095),'oakDark',bevel=.006)
        g.beam((s*.54,.89,.657),(s*.045,-.076,.6),.088,.09,'oak')
        g.beam((s*.54,-.84,.505),(s*.029,-1.62,.584),.076,.084,'oak')
    g.beam((0,-.88,.512),(0,.94,.651),.113,.112,'oakDark')
    g.group('Tongue and drawbar')
    g.beam((0,-.825,.506),(0,-3.584,.79),.098,.102,'oak',bevel=.008)
    g.box((0,-1.574,.65),(1.397,.086,.09),'oakDark',bevel=.008)
    _band(g,(0,-3.634,.792),.038,.045,.068,'iron',8 if g.lod else 14,2)
    if not g.lod:
        for y in (-1.59,-2.07,-3.495,-3.552):
            g.box((0,y,.506-.103*(y+.825)),(.106,.044,.11),'iron',(-.103,0,0))
        g.cyl((0,-1.574,.559),(0,-1.574,.714),.025,'iron',8)
        for s in SIGNS:
            g.box((s*.662,-1.574,.65),(.061,.096,.10),'iron')
            _band(g,(s*.663,-1.64,.65),.021,.028,.044,'iron',10,0)
    g.hull((0,-2.521,.681),(.136,2.30,.15),(-.103,0,0))
    for s in SIGNS:
        g.hull((s*.386,-1.57,.65),(.622,.098,.10))


def _bed(g):
    g.group('Floor and headboards')
    if g.lod:
        g.box((0,0,.888),(1.29,2.65,.044),'oak')
    else:
        for j in range(8):
            g.box(((j-3.5)*.161,0,.888),(.159,2.65,.044),
                  ('oak','oakLight','oak','pine')[j%4],bevel=.002)
    for s in SIGNS:
        for i in range(1 if g.lod else 3):
            z = 1.155 if g.lod else .99 + i*.165
            dx = .623+.11*(z-.91)
            g.box((0,s*1.301,z),(2*dx,.044,.49 if g.lod else .16),'sage',bevel=.004)
        for d in SIGNS:
            g.box((d*.51,s*1.34,1.15),(.067,.047,.57),'oakDark',bevel=.005)
        g.box((0,s*1.30,1.416),(1.361,.073,.037),'oakLight',bevel=.005)
    g.group('Splayed sides and stakes')
    for s in SIGNS:
        for i in range(1 if g.lod else 3):
            z = 1.155 if g.lod else .99+i*.165
            x = .627+.11*(z-.91)
            g.box((s*x,0,z),(.044,2.56,.498 if g.lod else .162),'sage',
                  (0,s*.10956,0),bevel=.003)
        g.box((s*.683,0,1.42),(.082,2.71,.051),'oakLight',bevel=.004)
        g.box((s*.621,0,.86),(.093,2.73,.092),'oakDark',bevel=.006)
        for y in (-1.237,-.43,.43,1.237):
            g.box((s*.706,y,1.145),(.066,.075,.652),'oak',(0,s*.10956,0),bevel=.006)
            if not g.lod:
                g.box((s*.675,y,.868),(.082,.088,.077),'iron',(0,s*.10956,0))
                for z in (.869,1.32):
                    x = .741+.11*(z-1.145)
                    g.cyl((s*(x-.011),y,z),(s*(x+.013),y,z),.021,'iron',6,.016)
        if not g.lod:
            for y in (-1.29,1.29):
                g.box((s*.694,y,1.422),(.085,.084,.06),'iron')
    g.hull((0,0,1.036),(1.45,2.724,.80))


def _radius(z):
    return .279 - .046*((z-.40)/.40)**2


def _head_planks(g,x,y,z,segments):
    """Clip five head boards to a polygon so the ends sit in the croze."""
    polygon = [(.229*cos(tau*j/segments),.229*sin(tau*j/segments))
               for j in range(segments)]
    for index in range(5):
        section = polygon
        for direction,limit in ((1,(index-2.5)*.095+.0013),
                                (-1,(index-1.5)*.095-.0013)):
            result = []
            for a,b in zip(section,section[1:]+section[:1]):
                inside_a = direction*(a[1]-limit) >= 0
                inside_b = direction*(b[1]-limit) >= 0
                if inside_a:
                    result.append(a)
                if inside_a != inside_b:
                    f = (limit-a[1])/(b[1]-a[1])
                    result.append((a[0]+f*(b[0]-a[0]),limit))
            section = result
        _loft(g,[[(x+dx,y+dy,z+dz) for dx,dy in section] for dz in (.759,.781)],
              'oakLight' if index in (0,3) else 'pine')


def _barrel(g,x,y,z,freight=False):
    hi = not g.lod and not freight
    n = 20 if hi else (14 if not g.lod else 8)
    if hi:
        g.group('Shaped staves')
        g.cyl((x,y,z+.002),(x,y,z+.770),.221,'oakDark',n)
        for j in range(n):
            t0 = j*tau/n+.004
            t1 = (j+1)*tau/n-.004
            rings = []
            for dz in (0,.11,.245,.40,.555,.69,.80):
                rad = _radius(dz)
                rings.append([(x+rr*cos(t),y+rr*sin(t),z+dz)
                              for rr,t in [(rad-.021,t0),(rad,t0),
                                           (rad,t1),(rad-.021,t1)]])
            _loft(g,rings,('oak','oak','oakLight','oak','pine','oak')[j%6])
        g.group('Fitted head')
        _head_planks(g,x,y,z,n)
        g.group('Splitwood hoops')
    else:
        rings = []
        for dz in ((0,.18,.4,.62,.775) if not g.lod else (0,.4,.80)):
            rings.append([(x+_radius(dz)*cos(i*tau/n),y+_radius(dz)*sin(i*tau/n),z+dz)
                          for i in range(n)])
        _loft(g,rings,'oak')
        if not g.lod:
            _band(g,(x,y,z+.782),.036,.216,.235,'oakDark',n,2)
            _head_planks(g,x,y,z,n)
    if hi:
        zs = (.037,.087,.181,.286,.514,.619,.713,.763)
    elif g.lod:
        zs = (.127,.673)
    else:
        zs = (.056,.232,.568,.744)
    for dz in zs:
        h = .016 if hi else .022
        if g.lod:
            # LOD body has a straight slope on each half.
            r = .233+.115*min(dz,.80-dz)
            taper = .115*h*(1 if dz < .4 else -1)
        else:
            r = _radius(dz)
            taper = (_radius(dz+h)-_radius(dz-h))*.5
        _band(g,(x,y,z+dz),2*h,r-.008,r+.011,'oakDark',n,2,taper=taper)


def barrel(g):
    if g.lod:
        g.group('Dry cask')
    _barrel(g,0,0,0)
    # Approximate the bulge with an intermediate-width box.
    g.hull((0,0,.40),(.466,.466,.80))


def _crate(g,x,y,z,freight=False):
    if g.lod:
        g.box((x,y,z+.23),(.772,.504,.46),'pine')
        return
    if freight:
        g.box((x,y,z+.22),(.704,.467,.409),'pine')
    else:
        g.group('Packing boards')
        g.box((x,y,z+.017),(.701,.458,.034),'oak')
        for s in SIGNS:
            for i in range(3):
                cz = z+.10+i*.133
                g.box((x,y+s*.216,cz),(.703,.028,.13),
                      ('pine','oakLight','pine')[i],bevel=.002)
                g.box((x+s*.336,y,cz),(.029,.406,.13),'pine',bevel=.002)
    if not freight:
        g.group('Cleats and nails')
    for s in SIGNS:
        for d in SIGNS:
            g.box((x+.319*s,y+d*.241,z+.23),(.064,.028,.46),'oakDark')
            if not freight:
                for ht in (.055,.397):
                    g.cyl((x+.319*s,y+d*.25,z+ht),(x+.319*s,y+d*.258,z+ht),
                          .01,'iron',6,.008)
        for ht in (.035,.423):
            g.box((x+s*.37,y,z+ht),(.04,.462,.068),'oak',bevel=.002 if not freight else 0.)
    if not freight:
        g.group('Planked lid')
    for j in range(4):
        g.box((x,y+(j-1.5)*.114,z+.446),(.704,.110,.028),
              ('oakLight','pine','pine','oakLight')[j],bevel=.002 if not freight else 0.)


def crate(g):
    if g.lod:
        g.group('Packing chest')
    _crate(g,0,0,0)
    g.hull((0,0,.23),(.78,.51,.46))


def _sack(g,x,y,z,phase=0.,freight=False):
    # Uneven weave and a slumped shoulder, pinched where the twine is tied.
    profile = [(0,.168,.117),(.039,.212,.155),(.147,.220,.166),
               (.302,.209,.149),(.408,.191,.139),(.473,.163,.115),
               (.540,.099,.069),(.563,.049,.039),(.601,.048,.037),
               (.637,.077,.061),(.676,.087,.066)]
    n = (8 if g.lod else 12 if freight else 20)
    if g.lod:
        profile = [profile[i] for i in [0,2,4,7,10]]
    def shift(dz):
        return (.032*(dz/.676)**2*cos(phase),.025*(dz/.676)**2*sin(phase))
    rings = []
    for dz,rx,ry in profile:
        dx,dy = shift(dz)
        section = []
        for j in range(n):
            t = tau*j/n
            fold = (.025+.068*(dz/.676)**4)
            wr = 1.+fold*sin(5*t+phase+dz*1.8)+.021*cos(3*t+phase-dz*3.2)
            rz = 0 if dz in (0,.676) else .009*sin(3*t+phase)*sin(pi*dz/.676)
            section.append((x+dx+rx*wr*cos(t),y+dy+ry*wr*sin(t),z+dz+rz))
        rings.append(section)
    # Use triangles for the gathered cloth, including the slightly concave mouth.
    faces,verts = [],[]
    for k,ring in enumerate(rings):
        verts.extend(ring)
        if k:
            for j in range(n):
                a,b = (k-1)*n+j,(k-1)*n+(j+1)%n
                faces.extend(((a,b,b+n),(a,b+n,a+n)))
    for k in (0,len(rings)-1):
        dx,dy = shift(profile[k][0])
        verts.append((x+dx,y+dy,z+profile[k][0]-(.022 if k else 0)))
        for j in range(n):
            a,b = k*n+j,k*n+(j+1)%n
            faces.append((a,b,len(verts)-1) if k else (b,a,len(verts)-1))
    g.mesh(verts,faces,'cloth')
    if not g.lod:
        dx,dy = shift(.582)
        a,b = x+dx,y+dy
        g.cyl((a,b,z+.561),(a,b,z+.599),.057,'rope',10)
        if not freight:
            for ht in (.565,.577,.589):
                _band(g,(a,b,z+ht),.009,.054,.06,'oakDark',12,2)
            g.box((a,b-.058,z+.581),(.028,.025,.024),'rope',(.15,.32,.1),.004)
            for s in SIGNS:
                g.cyl((a,b-.058,z+.578),(a+.059*s,b-.126,z+.475+s*.024),
                      .007,'rope',6)


def sack(g):
    g.group('Gathered linen')
    _sack(g,0,0,0)
    g.hull((0,0,.252),(.395,.281,.504))


def empty_wagon(g):
    _gear(g)
    _bed(g)
    for s in SIGNS:
        for y,r in (FORE,AFT):
            _wheel(g,s,y,r)


def wagon(g):
    empty_wagon(g)
    g.group('Freight   casks')
    for s in SIGNS:
        _barrel(g,s*.293,.917,DECK,True)
    g.group('Freight   chests')
    _crate(g,.184,-.932,DECK,True)
    _crate(g,.177,-.923,DECK+.46,True)
    _crate(g,-.178,-.356,DECK,True)
    g.group('Freight   linen sacks')
    for x,y,t in ((-.383,-.933,0.),(.385,-.354,pi),
                  (-.221,.144,1.),(.247,.217,1.9)):
        _sack(g,x,y,DECK,t,True)
    g.hull((0,0,1.616),(1.16,2.43,.34))


ASSETS = {
    'SupplyWagon': wagon,
    'SupplyWagonEmpty': empty_wagon,
    'Barrel': barrel,
    'Crate': crate,
    'GrainSack': sack,
}

