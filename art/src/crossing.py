"""Revolutionary | working landscape. All distances in metres.

Bridge occupies Y = -5..5, flush at Z = 0. Fence pieces own the post at
their origin. Rotate the next piece around its origin for a corner. Fit
FenceEnd at the last socket. FieldGate is a fixed, closed assembly.
"""

from math import sin, cos
from random import Random


def _loft(g, rings, mat):
    """Closed, outward-wound skin through parallel CCW sections.

    All sections are convex at the caps. Split the twisted sides explicitly.
    """
    n = len(rings[0])
    verts = [v for ring in rings for v in ring]
    faces = [tuple(reversed(range(n))), tuple(range(len(verts)-n, len(verts)))]
    for layer in range(len(rings)-1):
        for i in range(n):
            a, b = layer*n+i, layer*n+(i+1)%n
            faces.extend(((a, b, b+n), (a, b+n, a+n)))
    g.mesh(verts, faces, mat)


def _stone(g, rng, x, y, z, w, d, h, mat):
    """Knocked corners and a modest, pitched bedding face on a glacial stone."""
    u = rng.uniform
    a, b, c, e = (u(.20, .68) for _ in range(4))
    outline = ((-1+a, -1), (1-b, -1), (1, -1+b), (1, 1-c),
               (1-c, 1), (-1+e, 1), (-1, 1-e), (-1, -1+a))
    roll, pitch = u(-.08, .08), u(-.10, .10)
    rings = []
    for k, (fraction, width) in enumerate(((0, u(.66, .88)), (u(.19,.41), 1),
                                         (u(.61, .81), u(.90, 1)), (1, u(.58, .85)))):
        points = []
        for px, py in outline:
            q = width * (u(.91, 1.06) if k in (1, 2) else 1.)
            level = fraction + px*roll + py*pitch
            points.append((x+px*q*w*.5, y+py*q*d*.5, z+h*level))
        rings.append(points)
    _loft(g, rings, mat)


def _course(rng, length, count):
    """Irregular but exactly repeatable spacing along a measured run."""
    steps = [rng.uniform(.60, 1.40) for _ in range(count)]
    scale = length/sum(steps)
    start = 0
    for step in steps:
        width = scale*step
        yield start + width*.5, width
        start += width


def fieldstone(g):
    rng = Random(118)
    hues = ('stone', 'stoneDark', 'stoneLight')
    # Progressively narrower lifts, uneven top and a buried toe to mask terrain seams.
    courses = ((-.085, .24, .64, 6), (.13, .20, .61, 7),
               (.30, .23, .54, 5), (.50, .15, .50, 9),
               (.62, .19, .46, 7), (.78, .135, .43, 8))
    for j, (z, h, d, count) in enumerate(courses):
        g.group('Lift %02d' % (j+1))
        if g.lod:
            for i, (x, w) in enumerate(_course(rng, 3, count//2)):
                g.box((x, rng.uniform(-.02,.02), z+h*.5),
                      (w, d, h+rng.uniform(.003, .035)), hues[(j+i)%3])
            continue
        for i, (x, w) in enumerate(_course(rng, 3, count)):
            mat = hues[i%3] if not j else rng.choice(('stone', 'stone')+hues)
            high = h*rng.uniform(.97, 1.13 if j < 5 else 1.47)
            _stone(g, rng, x, rng.uniform(-.045, .045), z,
                   w*1.08, d*rng.uniform(.92, 1.08), high, mat)
    if not g.lod:
        g.group('Scattered chinking')
        for i in range(19):
            j = rng.randrange(1, 6)
            z, h, d, _ = courses[j]
            _stone(g, rng, rng.uniform(.14, 2.86), rng.choice((-1, 1))*d*.41,
                   z-.044, rng.uniform(.10, .24), .155, .09, rng.choice(hues))
    g.hull((1.50, 0, .415), (3, .545, .975))


def _post(g, thick=.19, height=1.27):
    g.group('Gatepost' if thick > .2 else 'Mortise post')
    if g.lod:
        g.box((0, 0, height*.5-.10), (thick, thick, height+.20), 'aged')
        return
    points = ((-.40,-.50), (.29,-.50), (.50,-.32), (.49,.40),
              (.36,.50), (-.35,.50), (-.50,.33), (-.50,-.37))
    rings = []
    for z, width, offset, cut in ((-.20, 1.05, 0, 0), (.10, 1, 0, 0),
                                  (height-.10, .95, .008, 0), (height, .75, .005, -.064)):
        rings.append([(x*width*thick+offset, y*width*thick, z+cut*y)
                      for x, y in points])
    _loft(g, rings, 'aged')


def fence_end(g):
    _post(g)
    g.hull((0, 0, .56), (.19, .19, 1.42))


def split_rail(g):
    _post(g)
    rng = Random(722)
    # Flattened and reduced ends tuck into the post. The broad faces twist
    # slightly between them to avoid the look of milled dimensional timber.
    shape = ((-.54,-.38), (.31,-.58), (.49,-.30), (.32,.45), (-.27,.52), (-.52,.26))
    for index, (z, mat) in enumerate(((.29, 'oak'), (.645, 'aged'), (1., 'oakDark'))):
        g.group('Riven rail %02d' % (index+1))
        if g.lod:
            g.box((1.5, 0, z), (2.91, .102, .129), mat)
            continue
        sag = rng.uniform(-.042, .025)
        rings = []
        for x, scale, t in ((.045, .56, 0), (.185, 1, .1), (1.26, 1.15, 1),
                            (2.56, .97, .4), (2.855, .94, .12), (2.955, .51, 0)):
            points = []
            twist = rng.uniform(-.23, .23)
            bow = rng.uniform(-.024, .024)*t
            for v, w in shape:
                dy = .11*scale*(v*cos(twist)-w*sin(twist))
                dz = .138*scale*(w*cos(twist)+v*sin(twist))
                points.append((x, dy+bow, z+dz+sag*t))
            rings.append(points)
        _loft(g, rings, mat)
    g.hull((1.46, 0, .575), (3.08, .205, 1.17))


def field_gate(g):
    _post(g, .242, 1.40)
    bevel = 0 if g.lod else .008
    g.group('Leaf | stiles and rails')
    for x in (.21, 2.785):
        g.box((x, 0, .697), (.127, .097, 1.112), 'oak', bevel=bevel)
    for i, z in enumerate((1.113, .825, .537, .249)):
        g.box((1.497, 0, z), (2.52, .062, .115 if i in (0,3) else .076),
              'oakDark' if i == 0 else 'oak', bevel=bevel)
    g.group('Leaf | compression brace')
    g.beam((.209,.068,.245), (2.79,.068,1.117), .052, .108, 'aged', bevel=bevel)
    g.box((1.51, -.051, .68), (.065,.049,.997), 'aged', bevel=bevel)
    g.group('Hanging irons')
    for z in (.249, 1.113):
        g.box((.472,-.053,z), (.698,.02,.056), 'iron', bevel=bevel*.4)
        g.box((.092,-.101,z-.037), (.108,.071,.028), 'iron', bevel=bevel*.4)
        if not g.lod:
            g.cyl((.129,-.08,z-.08), (.129,-.08,z+.062), .021, 'iron', 9)
            g.cyl((.129,-.08,z-.026), (.129,-.08,z+.032), .033, 'iron', 9)
            for x in (.214, .387, .734):
                g.cyl((x, -.059, z), (x, -.073, z), .016, 'iron', 6)
    g.group('Lift latch')
    g.box((2.65,-.099,.889), (.638,.037,.055), 'oakDark', rot=(0,-.114,0),
          bevel=bevel)
    g.box((2.542,-.066,.834), (.072,.105,.052), 'iron')
    g.box((2.78,-.086,.882), (.035,.102,.132), 'iron')
    if not g.lod:
        for z in (.249,.537,.825,1.113):
            g.cyl((1.51,-.07,z), (1.51,-.082,z), .013, 'iron', 7)
        g.cyl((2.54,-.110,.875), (2.54,-.134,.875), .022, 'iron', 7)
    g.hull((1.432, 0, .60), (3.09, .244, 1.245))


def _abutment(g, side):
    rng = Random(198+side)
    g.group('Bank seat %s' % ('A' if side < 0 else 'B'))
    for j, count in enumerate((5, 6, 5)):
        z = -1.56+j*.32
        d = .813-.071*j
        if g.lod:
            g.box((0, side*4.505, z+.16), (3.78, d, .32),
                  'stone' if j%2 == 0 else 'stoneDark')
        else:
            for i, (x, w) in enumerate(_course(rng, 3.74, count)):
                _stone(g, rng, x-1.87, side*4.505+rng.uniform(-.025,.025),
                       z-.022, w*1.034, d, .362, 'stone' if (i+j)%3 != 1 else 'stoneDark')
    # Bearing sill spans the stonework.
    g.box((0, side*4.585,-.494), (3.72,.353,.214), 'oakDark', bevel=.014 if not g.lod else 0)
    g.hull((0, side*4.545, -.97), (3.71, .755, 1.175))


def _bent(g, side):
    y = 1.625 * side
    g.group('Trestle %s' % ('A' if side < 0 else 'B'))
    bevel = 0 if g.lod else .012
    g.box((0, y,-.499), (3.74,.332,.231), 'oakDark', bevel=bevel)
    for x in (-1.482, 0, 1.482):
        g.cyl((x*1.046,y,-2.20), (x,y,-.572), .192, 'oakDark',
              n=6 if g.lod else 10, r2=.152)
        g.hull((x*1.023,y,-1.39), (.35,.34,1.62))
    for sign in (-1, 1):
        x = sign*1.48
        g.beam((x,y+.155*side,-1.58), (sign*.215,y+.155*side,-.55),
               .116, .175, 'aged', bevel=bevel)
        if not g.lod:
            for direction in (-1, 1):
                g.beam((x,y,-1.355), (x,y+direction*.967,-.346),
                       .145, .157, 'oak', bevel=.009)
            for px, z in ((x,-1.56), (sign*.255,-.594)):
                g.cyl((px,y+side*.19,z), (px,y+side*.247,z), .028, 'oakDark', 7)


def _deck(g):
    g.group('Longitudinal girders')
    if g.lod:
        for x in (-1.48, 0, 1.48):
            g.box((x, 0,-.242), (.219,9.94,.298), 'oakDark')
    else:
        for x in (-1.48,-.74, 0, .74, 1.48):
            for a, b in ((-4.975, -1.625), (-1.625,1.625), (1.625,4.975)):
                g.box((x, (a+b)/2,-.242), (.219,b-a,.298), 'oakDark', bevel=.011)
    g.group('Cross-laid boards')
    rng = Random(1775)
    count = 14 if g.lod else 41
    for i, (y, w) in enumerate(_course(rng, 10, count)):
        # Keep exact approach lips and vary the interior joints by millimetres.
        y -= 5
        lip = i in (0, count-1)
        step = 0 if lip or g.lod else rng.uniform(-.004, .004)
        inset = .0025 if lip else .005
        y += -inset if i == 0 else inset if i == count-1 else 0
        length = 3.8 if i == 0 else rng.uniform(3.697,3.784)
        material = ('oak', 'aged', 'aged', 'oak', 'aged')[i%5]
        g.box((rng.uniform(-.015, .015) if i else 0, y, step-.049),
              (length, w-2*inset, .098), material, bevel=0 if g.lod else .006)
    g.hull((0, 0,-.193), (3.76,10,.386))


def _rail(g, side):
    x = 1.719 * side
    g.group('Parapet %s' % ('West' if side < 0 else 'East'))
    bevel = 0 if g.lod else .011
    g.box((x-.15*side, 0, .071), (.135, 9.90, .155), 'oakDark', bevel=bevel)
    # A rough single upper rail, with short raking stays at either bank.
    stations = (-4.757,-2.995,-1.011,1.011,2.995,4.757)
    for i, y in enumerate(stations):
        g.box((x,y,.42), (.184,.193,1.304), 'oak', bevel=bevel)
        if not g.lod:
            g.box((x,y,1.091), (.138,.143,.062), 'oak', rot=(.048,0,.018), bevel=.01)
            for z in (.90, .06):
                g.cyl((x+side*.075,y,z), (x+side*.112,y,z), .027, 'oakDark', 8)
    if g.lod:
        g.box((x-.071*side, 0, .904), (.122,9.97,.135), 'aged')
    else:
        for a, b in ((-4.985,-1.011), (-1.011,2.995), (2.995,4.985)):
            g.box((x-.071*side, (a+b)/2, .904), (.122,b-a,.135), 'aged', bevel=.012)
    for sign in (-1, 1):
        g.beam((x,sign*3.814,.067), (x,sign*4.742,.878), .124, .125,
               'aged', bevel=bevel)
    g.hull((1.663*side, 0, .49), (.322, 9.97,.98))


def bridge(g):
    _deck(g)
    for side in (-1, 1):
        _abutment(g, side)
        _bent(g, side)
        _rail(g, side)


ASSETS = {'TimberBridge': bridge, 'SplitRail': split_rail, 'FenceEnd': fence_end,
          'FieldGate': field_gate, 'FieldstoneWall': fieldstone}
