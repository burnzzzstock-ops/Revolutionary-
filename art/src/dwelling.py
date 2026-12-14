"""Three-bay clapboard dwelling. A compact fictional Massachusetts home."""
from math import pi,cos,sin,atan
from random import Random
from outbuildings import _slope
from crossing import _stone,_course

def sash(g,angle,radius,offset,z,w,h,shutters):
    def place(u,d,v,x,y,t,mat,b=0):
        a=offset+u
        g.box((cos(angle)*a+sin(angle)*(radius+d),sin(angle)*a-cos(angle)*(radius+d),z+v),
              (x,y,t),mat,(0,0,angle),b)
    place(0,.073,0,w+.17,.097,h+.17,'oakDark')
    place(0,.137,0,w,.038,h,'glass')
    for s in (-1,1):
        place(s*(w/2+.046),.14,0,.09,.125,h+.16,'cream',.008)
        place(0,.146,s*(h/2+.045),w,.105,.09,'cream',.008)
        if shutters:
            a=s*(w*.75+.133)
            place(a,.101,0,w*.49,.074,h+.11,'sage',.012)
            if not g.lod:
                for i in (-1,1):
                    place(a+i*(w*.245-.032),.147,0,.062,.035,h+.105,'sage')
                for v in (-.4,0,.4):
                    place(a,.145,h*v,w*.47,.041,.083,'sage')
                    if v:place(a-s*.119,.171,h*v,.19,.015,.027,'iron')
                for u in (-.17,0,.17):
                    place(a+w*u,.137,0,.008,.008,h+.07,'oakDark')
    place(0,.207,-h/2-.102,w+.31,.24,.063,'cream',.008)
    place(0,.169,h/2+.105,w+.27,.18,.054,'cream',.008)
    place(0,.18,0,w+.02,.063,.049,'cream')
    if not g.lod:
        for i in (-1,1):
            place(i*w/6,.162,0,.023,.04,h,'cream')
            for j in (1,2):
                place(0,.16,i*j*h/6,w,.034,.019,'cream')
    else:place(0,.168,0,.033,.035,h,'cream')

def house(g):
    rng=Random(1767)
    g.group('Fieldstone and sill')
    g.box((0,0,.13),(7.78,5.52,.41),'stoneDark')
    g.box((0,0,.355),(7.87,5.65,.11),'oakDark')
    if not g.lod:
        for s in (-1,1):
            for j in range(2):
                for x,w in _course(rng,7.82,17-j):
                    _stone(g,rng,x-3.91,s*2.76,-.072+j*.19,w+.017,.22,.205,rng.choice(('stone','stoneLight','stoneDark')))
                for y,w in _course(rng,5.48,13-j):
                    _stone(g,rng,s*3.85,y-2.74,-.072+j*.19,.24,w+.019,.207,rng.choice(('stone','stoneLight')))
    g.hull((0,0,1.52),(7.85,5.66,3.23))
    for i in range(3):
        g.box((0,-3.62+i*.317,.067+i*.0695),(1.84-i*.11,.346,(i+1)*.139),'stoneLight' if i==2 else 'stone',bevel=.025)
    g.hull((0,-3.263,.154),(1.76,.92,.308))
    g.group('Clapboard shell')
    # Longitudinal gable prism, enclosed for an economical exterior.
    profile=[(-2.8,.36),(2.8,.36),(2.8,3.13),(0,5.47),(-2.8,3.13)]
    g.mesh([(x,y,z) for x in (-3.9,3.9) for y,z in profile],
           [(4,3,2,1,0),(5,6,7,8,9)]+[(i,(i+1)%5,(i+1)%5+5,i+5) for i in range(5)],'siding')
    palette=['siding']*5+['sidingB']*2+['sidingC']
    for s in (-1,1):
        if not g.lod:
            for j in range(33):
                z=.457+j*.152
                if j<18:
                    g.box((0,s*2.824,z),(7.803,.046,.174),rng.choice(palette),(s*.149,0,0))
                width=min(5.59,(5.47-z)*2/.836)
                if width>.03:
                    g.box((s*3.924,0,z),(.046,width,.174),rng.choice(palette),(0,-s*.149,0))
        for q in (-1,1):
            g.box((3.889*s,2.787*q,1.716),(.174,.17,2.802),'cream',bevel=.009)
        g.box((0,s*2.865,2.923),(7.89,.145,.148),'cream')
        g.box((0,s*2.88,2.844),(7.92,.125,.04),'aged')
        g.box((s*3.97,0,3.005),(.105,5.73,.118),'cream')
    g.group('Six over six sashes')
    for k in range(2):
        for s in (-1,1):
            sash(g,k*pi,2.8,s*2.24,1.827,.935,1.412,not k)
            sash(g,pi/2+k*pi,3.9,s*1.259,1.796,.84,1.33,False)
        sash(g,pi/2+k*pi,3.9,0,4.016,.71,.969,False)
    g.group('Threshold and strapwork')
    g.box((0,-2.893,1.493),(1.29,.108,2.217),'shadow')
    g.box((0,-2.961,1.465),(1.087,.063,2.11),'redDark')
    for s in (-1,1):
        g.box((s*.623,-2.99,1.485),(.138,.184,2.205),'cream',bevel=.009)
        g.box((s*.551,-3.008,1.465),(.025,.131,2.135),'oakDark')
    for j in range(6):
        g.box((-.4475+j*.179,-3.005,1.456),(.175,.055,2.086),('red','redDark','red','red','redLight','red')[j],bevel=.005)
    for i in (-1,1):
        g.box((-.304,-3.052,1.462+i*.683),(.522,.033,.058),'iron')
        if not g.lod:
            for j in range(3):
                x=-.48+j*.193
                g.cyl((x,-3.069,1.462+i*.683),(x,-3.086,1.462+i*.683),.014,'iron',8)
            g.box((-.053,-3.055,1.462+i*.683),(.075,.035,.075),'iron',(0,pi/4,0))
    g.box((.394,-3.049,1.38),(.072,.033,.214),'iron')
    g.cyl((.393,-3.049,1.432),(.393,-3.138,1.432),.046,'brass',10,.052)
    g.box((0,-3.005,2.591),(1.434,.19,.174),'cream',bevel=.009)
    g.box((0,-3.063,2.695),(1.593,.363,.079),'cream',bevel=.011)
    g.box((0,-3.068,.436),(1.322,.27,.087),'aged',bevel=.012)
    g.group('Cedar roof')
    for s in (-1,1):
        _slope(g,rng,(0,0,5.633),(0,s),8.273,3.11,2.6,19,.251,'shingle')
        g.hull((0,s*1.56,4.252),(8.24,4.046,.16),(-s*atan(2.6/3.11),0,0))
        g.box((0,s*.059,5.628),(8.334,.169,.085),'shingleDark',(-s*.684,0,0))
        for q in (-1,1):
            g.beam((q*4.113,0,5.618),(q*4.113,s*3.163,2.978),.108,.196,'cream',.007)
    g.group('Bonded brick stack')
    g.box((-.53,.114,5.659),(1.17,.818,1.964),'brick' if g.lod else 'mortar')
    if not g.lod:
        for j in range(17):
            z=5.134+j*.09
            def bricks(span,n):
                xx=-span/2
                for q in range(n+j%2):
                    w=span/n*(.5 if j%2 and q in (0,n) else 1)
                    yield xx+w/2,w-.012
                    xx+=w
            for s in (-1,1):
                for x,w in bricks(1.241,5):
                    g.box((x-.53,.114+s*.409,z),(w,.067,.079),rng.choice(['brick']*3+['brickDark']))
                for y,d in bricks(.824,4):
                    g.box((-.53+s*.586,y+.114,z),(.065,d,.079),rng.choice(['brick']*3+['brickDark']))
    g.box((-.53,.114,6.668),(1.303,.967,.103),'brickDark',bevel=.011)
    g.box((-.53,.114,6.752),(1.363,1.003,.096),'brick',bevel=.01)
    g.box((-.53,.114,6.804),(1.094,.735,.02),'shadow')
    for s in (-1,1):
        g.box((-.53+s*.576,.114,6.842),(.132,.935,.111),'brick')
        g.box((-.53,.114+s*.389,6.842),(1.063,.152,.111),'brickDark')
    g.box((-.53,.114,6.834),(.135,.811,.079),'brick')
    g.hull((-.53,.114,6.085),(1.242,.885,1.617))

ASSETS={'TimberDwelling':house}

