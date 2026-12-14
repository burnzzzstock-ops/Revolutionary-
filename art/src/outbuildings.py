"""Rural New England outbuildings. Units are metres, front is -Y.

The central bay and opposite wagon doors follow the English barn tradition.
Both structures, their paints and the open work bay are original interpretations.
Source links and regional limits are in the kit reference notes.
"""
from random import Random
from math import cos, sin, atan2, pi, hypot


def _slope(g, rng, high, direction, width, run, drop, courses, spacing, base='shingle'):
    """One roof plane. Closed triangular cedar wedges lap over the previous course."""
    dx, dy = direction
    length = hypot(run, drop)
    c, s = run / length, drop / length

    def point(u, v, w):
        t = v*c + w*s
        return high[0]+dy*u+dx*t, high[1]-dx*u+dy*t, high[2]-s*v+c*w

    def strip(u, v1, v2, w, b, h, mat):
        g.beam(point(u, v1, w), point(u, v2, w), b, h, mat)

    # Sheathing, edge rafters and fascia also survive at viewing distance.
    strip(0, -.012, length, -.05, width, .10, base if g.lod else 'shingleDark')
    for side in (-1, 1):
        strip(side*(width/2-.032), -.01, length+.02, -.064, .108, .17, 'aged')
    g.beam(point(-width/2, length-.024, -.10), point(width/2, length-.024, -.10),
           .108, .18, 'oakDark')
    if g.lod:
        return

    rafters = round((width-.65)/.66)
    for i in range(rafters+1):
        u = (width-.65)*(i/rafters-.5)
        strip(u, length-.84, length-.018, -.148, .09, .125, 'oak')
    # Seeded per-piece wear, offset joints and tapered butts. Winding is outward.
    faces = [(0, 3, 2, 1), (0, 1, 4, 5), (1, 2, 4), (0, 5, 3), (3, 5, 4, 2)]
    shades = [base]*6 + ['shingle', 'shingleLight', 'shingleDark']
    step = length/courses
    n = round(width/spacing)
    for row in range(courses):
        offset = .46*(row % 2)
        u0 = -width/2
        for j in range(1, n+1+(row % 2)):
            u1 = width/2 if j == n+(row % 2) else (
                width*((j-offset+rng.uniform(-.13, .13))/n-.5))
            a, b = u0+.002, u1-.002
            start = max(0, (row-.29)*step)
            toe = (row+1)*step+rng.uniform(-.012, .019)
            t = rng.uniform(.021, .035)
            verts = [point(a, start, -.004), point(b, start, -.004),
                     point(b, toe, -.004), point(a, toe, -.004),
                     point(b, toe, t), point(a, toe, t)]
            g.mesh(verts, faces, rng.choice(shades))
            u0 = u1


def _taper(g, low, high, mat):
    """Taper between two axis-aligned rectangles, each (x, y, z, width, depth)."""
    verts = [(x+i*w/2, y+j*d/2, z) for x, y, z, w, d in (low, high)
             for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    g.mesh(verts, [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4),
                   (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)], mat)


def _plinth(g, x, w, d, rng):
    """Low stone underpinning recessed behind a hewn sill."""
    g.box((x, 0, .057), (w-.06, d-.06, .214), 'stoneDark')
    g.box((x, 0, .207), (w+.025, d+.025, .101), 'oakDark')
    if g.lod:
        return
    for axis in (0, 1):
        for side in (-1, 1):
            span = d-.25 if axis else w
            n = round(span/.51)
            start = -.5*span
            for j in range(1, n+1):
                end = span*.5 if j == n else span*((j+rng.uniform(-.27, .27))/n-.5)
                a, b = (start+end)/2, side*((w if axis else d)/2-rng.uniform(.02, .052))
                h = rng.uniform(.152, .195)
                thick = rng.uniform(.134, .175)
                g.box((x+b if axis else x+a, a if axis else b, .155-.5*h),
                      (thick, end-start-.011, h) if axis else (end-start-.011, thick, h),
                      rng.choice(('stone','stoneLight','stoneDark','stone')),
                      (0, 0, rng.uniform(-.027,.027)))
                start = end


def _hinged(g, x, face, side, z, w, h, leaf, colors, trim, seed, pair=True):
    """Strapped ledged doors centered on x. Set face to wall surface, side to +/-1."""
    rng = Random(seed)
    def p(u, depth, height):
        return (x+u, face+side*depth, z+height)
    g.box(p(0,.022,h*.5), (w+.10,.065,h+.04), 'shadow')
    for edge in (-1,1):
        g.box(p(edge*(w/2+.068), .079, h/2), (.13, .155, h+.09), trim)
    g.box(p(0,.08,h+.083), (w+.45,.174,.16), trim)
    g.box(p(0,.123,h+.174), (w+.51,.242,.045), 'aged')
    width = w/2 if pair else w
    for hinge in ((-1,1) if pair else (-1,)):
        cx = hinge*(w/4+.005) if pair else 0
        n = max(4, round(width/.19)) if not g.lod else 1
        for j in range(n):
            g.box(p(cx+width*((j+.5)/n-.5), .081, h*.5),
                  ((width-.026)/n-.005, .061, h-.052), rng.choice(colors) if not g.lod else leaf)
        # Compression brace runs from hinge foot to meeting stile.
        q = width/2-.076
        g.beam(p(cx+hinge*q,.132,.265), p(cx-hinge*q,.132,h-.265),
               .049,.106,trim)
        for height in (.196, h-.196):
            g.box(p(cx,.144,height), (width-.028,.067,.14), trim)
            g.box(p(cx+hinge*width*.253,.184,height), (width*.56,.026,.062), 'iron')
            if not g.lod:
                g.cyl(p(cx+hinge*(width/2+.013),.179,height-.073),
                      p(cx+hinge*(width/2+.013),.179,height+.073), .031, 'iron', 8)
                for f in (.01, .39):
                    g.cyl(p(cx+hinge*f*width,.194,height),p(cx+hinge*f*width,.211,height),
                          .017, 'iron', 6)
    if not g.lod:
        handle_x = -.078 if pair else w/2-.108
        g.box(p(handle_x, .148, 1.08), (.09,.081,.192), 'iron')
        g.box(p(handle_x, .207, 1.08), (.034,.045,.129), 'aged')
        if pair:
            g.box(p(.023,.19,1.265), (.45,.054,.052), 'iron')
            for k in (-.12,.13):
                g.box(p(k,.17,1.265), (.038,.106,.109), 'iron')


def _hatch(g, side):
    # Gable hay-loading hatch with shutter pinned back against the siding.
    def p(u, v, z):
        return (side*(5.1+v), side*u, z)
    g.box(p(0, .051, 4.12), (.073,1.25,1.26), 'shadow')
    for sign in (-1,1):
        g.box(p(sign*.625,.106,4.12), (.152,.11,1.37), 'aged')
    g.box(p(0,.14,3.49), (.29,1.54,.105), 'oakLight')
    g.box(p(0,.116,4.768), (.17,1.49,.13), 'aged')
    for sign in ((1,) if side==1 else (-1,1)):
        u = sign*(1.01 if side==1 else .289)
        for j in range(1 if g.lod else 3):
            g.box(p(u+(.181*(j-1) if not g.lod else 0),.108,4.13),
                  (.072,.546 if g.lod else .179,1.16), 'oak')
        for z in (3.73,4.51):
            g.box(p(u,.161,z),(.045,.558,.088),'oakLight')
        if not g.lod:
            g.beam(p(u-.246,.155,3.77),p(u+.246,.155,4.47),.049,.065,'oakLight')
    if side==1:
        g.box(p(-.255, .09, 3.645), (.087, .58, .26), 'straw')
        if not g.lod:
            rng = Random(514)
            for i in range(10):
                y = rng.uniform(-.53,.014)
                g.beam(p(y,.116,3.698), p(y+rng.uniform(-.09,.09),rng.uniform(.20,.41),
                       rng.uniform(3.43,3.62)), .027, .022, 'straw')
        for sign in (-1,1):
            g.beam(p(-.17+sign*.242,1.12,0),p(-.17+sign*.242,.211,3.79),.076,.076,'aged')
        count = 12 if not g.lod else 6
        for i in range(count):
            t = (i+.78)/(count+.15)
            v, h = 1.12-.909*t, 3.79*t
            g.beam(p(-.421,v,h), p(.081,v,h),.057,.055,'oakLight')


def _sheaves(g, rng):
    for x,y,z,tilt in ((3.55,-3.60,1.20,.09),(3.13,-3.49,1.07,-.13),(3.39,-3.78,.88,.03)):
        a, b, c = (x,y,.01), (x+tilt*.5,y+.083,.54*z), (x+tilt,y+.17,z)
        g.cyl(a,b,.219,'straw',8,.089)
        g.cyl(b,c,.089,'straw',8,.192)
        if g.lod:
            continue
        g.cyl((b[0],b[1],b[2]-.045),(b[0],b[1],b[2]+.045),.117,'rope',10)
        for j in range(7):
            t = j*2*pi/7
            g.beam((b[0]+.094*cos(t),b[1]+.094*sin(t),b[2]+.043),
                   (c[0]+.18*cos(t),c[1]+.18*sin(t),z+rng.uniform(-.07,.15)),
                   .046,.047,'straw')


def english_barn(g):
    rng = Random(1713)
    g.group('Sills and stone')
    _plinth(g, 0, 10.2, 6.4, rng)
    g.group('Three bay shell')
    g.box((0,0,2.045), (10.174,6.374,3.63), 'redDark')
    # Solid gable core underneath vertical board skin.
    g.mesh([(x,y,z) for x in (-5.087,5.087) for y,z in ((-3.182,3.843),(3.182,3.843),(0,6.482))],
           [(0,2,1),(3,4,5),(0,1,4,3),(1,2,5,4),(2,0,3,5)],'redDark')
    g.hull((0,0,1.90), (10.23,6.43,3.86))
    g.hull((0,0,4.48), (10.21,3.26,1.33))
    g.group('Oxide boarding')
    palette = ('red',)*7 + ('redDark','redLight')
    for side in (-1,1):
        n = 9 if g.lod else 40
        for i in range(n):
            x = 10.2*((i+.5)/n-.5)
            g.box((x, side*(3.2+rng.uniform(-.005,.005)), 2.06),
                  (10.2/n-.007,.053,3.63),rng.choice(palette))
        n = 8 if g.lod else 26
        for i in range(n):
            y = 6.4*((i+.5)/n-.5)
            ztop = 6.51-.83125*abs(y)
            if g.lod:
                ztop -= .21
            g.box((side*(5.1+rng.uniform(-.005,.005)), y, (ztop+.24)*.5),
                  (.053,6.4/n-.007,ztop-.24),rng.choice(palette))
        for sign in (-1,1):
            g.box((side*5.095,sign*3.197,2.046),(.128,.123,3.66),'aged')
            g.beam((side*5.14,sign*3.24,3.78),(side*5.14,0,6.466),.118,.147,'oak')
        g.box((side*5.137,0,3.265),(.086,6.416,.106),'oakDark')
        for j in range(-1,2):
            g.box((side*5.153,j*.19,5.326),(.049,.081,.395-abs(j)*.085),'shadow')
        g.box((0,side*3.224,3.686),(10.37,.167,.151),'oakDark')
    g.group('Cedar roof')
    for side in (-1,1):
        _slope(g, Random(422+side), (0,0,6.61), (0,side), 10.82,3.52,2.926,17,.265)
        g.hull((0,side*1.743,5.08), (10.72,4.54,.18), (-side*atan2(2.926,3.52),0,0))
    g.box((0,0,6.616),(10.93,.184,.128),'aged')
    g.group('Wagon doors')
    for side in (-1,1):
        _hinged(g,0,3.23*side,side,.119,3.34,3.17,'oak',
                ('oak','aged','oak','oak','oakLight'),'oakLight',42+side)
        g.box((0,side*3.441,.067),(3.66,.565,.143),'aged')
    g.group('Stable and vents')
    _hinged(g,-3.455,-3.23,-1,.119,1.19,2.11,'redDark',('redDark','red'),'aged',437,False)
    for cx, side in ((3.324,-1),(-3.345,1),(3.354,1)):
        g.box((cx,side*3.257,1.91),(1.222,.069,.755),'shadow')
        for sign in (-1,1):
            g.box((cx+.641*sign,side*3.292,1.91),(.106,.126,.87),'aged')
            g.box((cx,side*3.316,1.91+.395*sign),(1.447,.171,.085),'oak')
        if not g.lod:
            for i in range(-3,4):
                g.box((cx+i*.155,side*3.313,1.91),(.064,.08,.71),'oak')
    g.group('Haymow and ladder')
    for side in (-1,1):
        _hatch(g, side)
    g.hull((5.762,-.17,1.851), (.123,.55,3.836), (0,-.235,0))
    g.group('Bound straw')
    _sheaves(g, rng)


def _shop(g, rng):
    x = -2.2
    g.group('Shop on stone')
    _plinth(g,x,4.2,5.0,rng)
    g.box((x,0,1.665),(4.18,4.98,2.88),'oakDark')
    g.mesh([(u,v,z) for v in (2.49,-2.49)
            for u,z in ((-4.28,3.10),(-.12,3.10),(x,4.988))],
           [(0,2,1),(3,4,5),(0,1,4,3),(1,2,5,4),(2,0,3,5)],'oakDark')
    g.hull((x,0,1.52),(4.25,5.05,3.12))
    g.hull((x,0,3.59),(2.10,5.05,1.02))
    g.group('Weatherboards')
    n = 5 if g.lod else 16
    for side in (-1,1):
        for i in range(n):
            step = 2.891/n
            z = .238+(i+.5)*step
            tint = rng.choice(('aged','oak','oak','oak','oak'))
            g.box((x,side*2.513,z),(4.204,.072,step+.009),tint,
                  (side*.086 if not g.lod else 0,0,0))
            g.box((x+side*2.113,0,z),(.072,5.015,step+.009),
                  rng.choice(('aged','oak','oak','oak')),(0,-side*.086 if not g.lod else 0,0))
        for k in (-1,1):
            g.box((x+k*2.086,side*2.483,1.62),(.165,.189,3.05),'oakDark')
            g.beam((x+k*2.18,side*2.549,3.016),(x,side*2.549,4.991),.122,.14,'aged')
        g.box((x,side*2.548,3.087),(4.38,.13,.174),'oakDark')
        count = 10 if not g.lod else 4
        for i in range(count):
            step = 1.836/count
            z = 3.103+(i+.5)*step
            g.box((x,side*2.516,z),(2*(5.0-z)/.89,.065,step+.004),
                  rng.choice(('oak','aged','oak')),(side*.071 if not g.lod else 0,0,0))
        g.box((x,2.558*side,4.196),(.683,.062,.452),'shadow')
        for j in range(4 if not g.lod else 2):
            g.box((x,2.601*side,4.037+j*(.101 if not g.lod else .23)),
                  (.729,.092,.052),'oakLight',(.32*side,0,0))
    g.group('Shop roof')
    for side in (-1,1):
        _slope(g, Random(748+side), (x,0,5.14), (side,0),5.73,2.46,2.19,14,.232,'shingleDark')
        g.hull((x+side*1.205,0,3.985),(3.26,5.67,.188),(0,side*atan2(2.19,2.46),0))
    g.box((x,0,5.145),(.18,5.82,.136),'aged')
    g.group('Casements and door')
    _hinged(g,-3.099,-2.557,-1,.152,1.13,2.124,'sage',('sage',),'aged',558,False)
    g.box((-3.10,-2.855,.056),(1.59,.73,.178),'stone')
    for y, side in ((-2.559,-1),(2.559,1)):
        u = -1.20 if side < 0 else -2.2
        g.box((u,y+side*.03,1.60),(1.15,.084,1.16),'shadow')
        g.box((u,y+side*.073,1.60),(1.031,.034,1.042),'glass')
        for sign in (-1,1):
            g.box((u+sign*.553,y+side*.091,1.60),(.103,.111,1.18),'oakLight')
            g.box((u,y+side*.108,1.60+sign*.569),(1.36,.174,.108),'oakLight')
            g.box((u+sign*.17,y+side*.107,1.60),(.036,.044,1.082),'aged')
        for j in range(-1,2):
            g.box((u,y+side*.111,1.6+j*.26),(1.043,.057,.047 if j==0 else .031),'aged')


def _shop_mark(g):
    """Board sign with a raised horseshoe, intentionally legible from the road."""
    g.group('Horseshoe sign')
    x = -2.2
    g.box((x,-2.64,3.442),(.808,.114,.808),'oakDark',(0,pi/4,0))
    g.box((x,-2.704,3.442),(.727,.052,.727),'sage',(0,pi/4,0))
    for sign in (-1,1):
        g.box((x+sign*.219,-2.758,3.559),(.082,.064,.242),'brass',(0,-sign*.125,0))
    n = 9 if not g.lod else 5
    for j in range(n):
        a,b = pi*j/n,pi*(j+1)/n
        g.beam((x+.234*cos(a),-2.758,3.445-.213*sin(a)),
               (x+.234*cos(b),-2.758,3.445-.213*sin(b)),.062,.085,'brass')
    if not g.lod:
        for sign in (-1,1):
            for i in range(2):
                u = x+sign*(.228-.013*i)
                g.cyl((u,-2.781,3.496+.109*i),(u,-2.796,3.496+.109*i),.017,'iron',7)


def _shed(g):
    g.group('Lean-to')
    _slope(g,Random(997),(.014,0,3.003),(1,0),5.57,4.648,.655,18,.244)
    g.hull((2.314,0,2.593),(4.62,5.525,.148),(0,atan2(.655,4.648),0))
    g.box((4.202,0,2.209),(.209,5.309,.208),'oakDark')
    g.box((.066,0,2.807),(.216,5.238,.186),'oakDark')
    for y in (-2.374,0,2.374):
        g.box((4.2,y,.09),(.335,.332,.248),'stone')
        g.box((4.2,y,1.173),(.186,.184,2.023),'oak')
        g.hull((4.2,y,1.085),(.226,.228,2.213))
        g.beam((.008,y,2.832),(4.456,y,2.208),.143,.16,'aged')
        g.beam((4.2,y,1.593),(3.26,y,2.366),.135,.136,'oak')
        for side in (-1,1):
            if abs(y+side*.66) < 2.39:
                g.beam((4.19,y,1.612),(4.19,y+side*.712,2.189),.132,.108,'oak')
        if not g.lod:
            for h in (1.683,2.014):
                g.cyl((4.268,y,h),(4.321,y,h),.027,'oakDark',8)
    for y in (-2.374,2.374):
        g.box((.056,y,1.44),(.174,.186,2.896),'oak')
        g.beam((.052,y,2.023),(.851,y,2.713),.127,.119,'aged')
    # Draught screen at back of the working bay.
    g.box((2.18,2.43,1.03),(4.177,.093,2.06),'oakDark')
    g.hull((2.17,2.43,1.047),(4.20,.127,2.10))
    g.box((2.179,2.425,2.045),(4.26,.157,.111),'aged')
    for j in range(5 if g.lod else 19):
        n = 5 if g.lod else 19
        g.box((.098+4.104*(j+.5)/n,2.425,1.044),(4.104/n-.013,.111,1.981),
              'oak' if j%4 else 'aged')


def _hearth(g,rng):
    x = 1.29
    g.group('Hearth')
    _taper(g,(x,-.136,-.033,1.75,1.728),(x,-.136,.783,1.59,1.62),'stoneDark')
    g.box((x,-.123,.831),(1.824,1.778,.148),'stone')
    g.box((x,.345,1.30),(1.54,.728,.965),'brickDark')
    g.hull((x,-.137,.432),(1.80,1.729,.921))
    g.hull((x,.31,1.34),(1.51,.766,.931))
    if not g.lod:
        for row in range(3):
            z = .127+row*.255
            off = (row%2)*.5
            for j in range(4+row%2):
                a,b = max(0,j-off),min(4,j+1-off)
                g.box((x+(a+b-4)*.205,-.993+.017*row,z),((b-a)*.41-.014,.104,.241),
                      rng.choice(('stone','stone','stoneLight','stoneDark')))
                for side in (-1,1):
                    g.box((x+side*(.846-.022*row),-.135+(a+b-4)*.198,z),
                          (.109,(b-a)*.396-.016,.24),rng.choice(('stone','stoneDark','stoneLight')))
    # Recessed soot backing, stone piers, hood and corbelled chimney cap.
    for side in (-1,1):
        g.box((x+.727*side,-.267,1.29),(.169,1.013,.838),'brick')
    g.box((x,-.042,1.275),(1.284,.081,.822),'coal')
    g.box((x,-.152,1.709),(1.9,1.803,.163),'brickDark')
    _taper(g,(x,-.152,1.773,1.835,1.723),(x,.048,2.721,.819,.73),'brick')
    g.box((x,-.15,1.683),(1.93,1.828,.067),'iron')
    g.hull((x,-.106,2.088),(1.629,1.454,.94))
    g.group('Chimney')
    g.box((x,.048,4.035),(.826,.733,2.723),'brickDark' if not g.lod else 'brick')
    if not g.lod:
        for k in range(21):
            z = 2.883+.115*k
            # Staggered exposed faces with occasional clinkers.
            for side in (-1,1):
                for axis in (0,1):
                    n = 3 if (k+axis)%2 else 4
                    w = .913 if not axis else .717
                    for j in range(n):
                        u = w*((j+.5)/n-.5)
                        v = side*((.417 if axis else .373)+rng.uniform(-.003,.003))
                        g.box((x+(v if axis else u),.048+(u if axis else v),z),
                              (.082,w/n-.008,.105) if axis else (w/n-.008,.082,.105),
                              'brick' if rng.random()>.143 else 'brickDark')
    for z,w,h in ((5.28,.987,.108),(5.398,1.078,.141),(5.49,.963,.077)):
        g.box((x,.048,z),(w,w-.091,h),'brickDark' if z==5.28 else 'brick')
    g.box((x,.048,5.532),(.715,.629,.019),'shadow')
    g.hull((x,.048,4.049),(.916,.815,2.928))
    g.group('Fire bed')
    g.cyl((x,-.561,.892),(x,-.561,.993),.391,'coal',12,.316)
    g.cyl((x,-.561,.976),(x,-.561,1.069),.277,'ember',10,.181)
    if not g.lod:
        for i in range(30):
            t=i*2*pi/30
            d = rng.uniform(.083,.337)
            g.box((x+d*cos(t),-.561+d*sin(t),1.154-.491*d),
                  (.115,.115,.105),'ember' if d<.167 else 'coal',(t*.6,t,t*.44))
        # Forged iron rail with two pairs of simple tongs.
        g.box((x,-1.072,.814),(1.733,.04,.038),'iron')
        for u in (x-.79,x+.79):
            g.box((u,-1.028,.814),(.039,.119,.044),'iron')
        for u in (x-.59,x-.375):
            for side in (-1,1):
                g.beam((u-.055*side,-1.107,.335),(u+.028*side,-1.107,.872),.017,.021,'iron')
                g.beam((u+.028*side,-1.105,.861),(u+.028*side,-1.034,.838),.018,.021,'iron')
            g.cyl((u,-1.093,.692),(u,-1.132,.692),.026,'iron',8)


def _equipment(g):
    g.group('Stump and anvil')
    x,y = 2.362,-1.859
    g.cyl((x,y,-.029),(x,y,.561),.269,'bark',10,.221)
    g.cyl((x,y,.518),(x,y,.568),.228,'iron',10)
    _taper(g,(x,y,.568,.391,.256),(x,y,.691,.203,.139),'iron')
    _taper(g,(x,y,.689,.206,.141),(x,y,.799,.39,.165),'iron')
    g.box((x-.033,y,.819),(.511,.174,.066),'iron')
    g.cyl((x+.139,y,.79),(x+.398,y,.808),.084,'iron',10,.008)
    g.hull((x,y,.41),(.547,.478,.87))
    if not g.lod:
        g.box((x-.068,y,.893),(.101,.194,.092),'iron')
        g.beam((x-.07,y,.89),(x+.293,y-.13,.846),.041,.033,'oakLight')
    g.group('Bellows and bench')
    # Paired wooden boards on leather bellows. A long lever spans the rear.
    x,y = 2.79,.384
    for u in (2.28,3.302):
        for v in (.139,.618):
            g.box((u,v,.543),(.071,.071,1.105),'aged')
    g.box((x,y,1.064),(1.424,.637,.097),'oak')
    g.cyl((2.059,y,1.257),(3.309,y,1.312),.102,'oakDark',8,.327)
    for side in (-1,1):
        g.beam((2.071,y,1.239+.107*side),(3.392,y,1.301+.314*side),.478,.054,'oakLight')
    g.cyl((1.954,y,1.236),(2.22,y,1.262),.061,'iron',7)
    g.beam((3.29,y,1.601),(3.29,y,1.928),.042,.04,'rope')
    g.beam((2.13,y,2.014),(3.834,y,1.881),.07,.06,'oakLight')
    g.beam((2.457,y,1.988),(2.457,y,2.579),.099,.106,'aged')
    g.hull((2.787,.383,.791),(1.431,.698,1.656))
    g.group('Quench tub')
    x,y=3.754,-1.402
    g.cyl((x,y,-.028),(x,y,.625),.312,'aged',12,.376)
    for z,r in ((.089,.338),(.519,.377),(.624,.392)):
        g.cyl((x,y,z-.022),(x,y,z+.022),r,'iron',12)
    g.cyl((x,y,.625),(x,y,.633),.338,'glass',12)
    g.hull((x,y,.322),(.707,.707,.661))
    if not g.lod:
        for i in range(12):
            a = (i+.5)*pi/6
            g.beam((x+.307*cos(a),y+.307*sin(a),.012),
                   (x+.371*cos(a),y+.371*sin(a),.611),.146,.021,'oak' if i%3 else 'aged')
        g.group('Stock rack')
        for u in (1.10,3.25):
            g.box((u,2.262,1.118),(.1,.174,1.638),'aged')
            for z in (.54,.961,1.383):
                g.box((u,2.164,z),(.078,.488,.069),'oak')
        for i in range(3):
            for j in range(3):
                g.box((2.178+.04*j,2.012+.073*j,.602+i*.421),
                      (3.373-.13*j-.153*i,.049,.064),'iron')


def village_smithy(g):
    rng = Random(3914)
    _shop(g, rng)
    _shop_mark(g)
    _shed(g)
    _hearth(g, rng)
    _equipment(g)


ASSETS = {'EnglishBarn': english_barn, 'VillageSmithy': village_smithy}

