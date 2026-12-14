"""Alder Brook • Massachusetts militia, 1775. Original procedural character."""
import bpy, bmesh, math, sys, json
from math import pi, tau, cos, sin, radians as rad
from mathutils import Vector as V, Matrix
from pathlib import Path
HERE=Path(__file__).resolve().parent
out=Path(sys.argv[sys.argv.index('--out')+1]).resolve() if '--out' in sys.argv else HERE/'build'
out.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.render.fps=24
col=dict(indigo='324b61', walnut='714633',linen='e1d5b3', buff='d7be92',brass='bf8845',felt='262223',shadow='211b19',ox='492d22',skin='c68461',blush='a75e47',hair='513025',curl='684130',cream='eee6d3',red='964536',sage='405749',slate='515b5c')
def start():
    global verts,faces,tiles,weights
    verts=[]; faces=[]; tiles=[]; weights=[]
lod=False
def shape(rings,m,b,close=True):
    if lod:
        extents=[max(axis)-min(axis) for axis in zip(*(v for ring in rings for v in ring))]
        if max(extents)<.082 and b not in ('head','hand_l','hand_r'):return
        if b=='head' and max(extents)<.045 and m not in ('shadow','hair','linen'):return
        n=len(rings[0])
        if n>=8 and n!=42 and n%2==0:
            rings=[r[::2] for r in rings]
        if len(rings)==7 and n<=12:rings=rings[::2]

    n=len(rings[0]); base=len(verts)
    for j,r in enumerate(rings):
        for p in r:
            verts.append(tuple(p))
            w=b(j,p) if callable(b) else b
            weights.append({w:1} if isinstance(w,str) else w)
        if j:
            a=base+(j-1)*n
            for i in range(n):
                k=(i+1)%n
                faces.append([a+i,a+k,a+k+n,a+i+n]); tiles.append(m)
    if close:
        faces.extend([list(range(base,base+n))[::-1],list(range(len(verts)-n,len(verts)))])
        tiles.extend([m,m])
def ring(x,y,z,w,d,n=16,power=1):
    f=lambda a:math.copysign(abs(a)**power,a)
    return [(x+w*f(sin(i*tau/n)),y-d*f(cos(i*tau/n)),z) for i in range(n)]
def loft(data,m,b,x=0,n=16,power=1):
    shape([ring(x+sum(dx),y,z,w,d,n,power) for z,w,d,y,*dx in data],m,b)
def oval(p,r,m,b,n=10,steps=6):
    x,y,z=p;w,d,h=r
    loft([(z+h*sin(t),w*cos(t),d*cos(t),y) for t in [-1.43+2.86*i/steps for i in range(steps+1)]],m,b,x,n)
def obj(name,data):
    o=bpy.data.objects.new(name,data);sc.collection.objects.link(o);return o

def blend(a,b,t):
    if t<=0:return a
    if t>=1:return b
    return {a:1-t,b:t}
def torso(j,p):
    h=p[2]
    if h<.95:
        side='_l' if p[0]>0 else '_r'
        return blend('pelvis','thigh'+side,min(.94,(.95-h)*6.6)*min(1,abs(p[0])/.115))
    if h<1.13:return blend('pelvis','spine_01',(h-.975)/.155)
    return blend('spine_01','spine_02',(h-1.13)/.16)
def hat():
    b='head'
    loft([(1.692,.102,.124,.004),(1.786,.097,.117,.006),(1.8,.091,.111,.006),(1.806,.079,.099,.006)],'felt',b,n=24)
    loft([(1.713,.104,.126,.004),(1.74,.103,.123,.004)],'shadow',b,n=24)
    def brim(u,h):
        pts=[]
        for i in range(48):
            t=i*tau/48; corner=(1+cos(3*t+.24))/2
            r=.099+u*(.025+.090*corner**2 if officer else .089+.009*sin(2*t))
            z=u**2*(.106-.071*corner**2 if officer else .012+.026*sin(2*t+.6))
            pts.append((sin(t)*r,.003-cos(t)*r*1.1,1.701+z+h))
        return pts
    shape([brim(u,h) for u,h in [(0,0),(.58,0),(.8,0),(1,0),(1,.008),(.8,.008),(.58,.008),(0,.008),(0,0)]],'felt',b,False)
    if officer:shape([brim(.995,0),brim(1.012,-.001),brim(1.012,.009),brim(.995,.009),brim(.995,0)],'slate',b,False)
def line(points,r,m,b,n=6):
    pts=list(map(V,points));rs=[]
    for i,p in enumerate(pts):
        v=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        ref=V((0,0,1)) if abs(pts[0].y-pts[-1].y)>.045 else V((0,1,0))
        a=v.cross(ref).normalized();d=v.cross(a)
        rs.append([p+r*(cos(t*tau/n)*a+sin(t*tau/n)*d) for t in range(n)])
    shape(rs,m,b)
def lock(points,widths,m,b='head',n=8):
    """Parallel transport keeps tapered strands smooth through tight curves."""
    pts=list(map(V,points));rs=[]
    for i,p in enumerate(pts):
        t=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized()
        a=t.orthogonal().normalized() if not i else (a-t*t.dot(a)).normalized()
        d=t.cross(a)
        if b=='head' and max(widths)>.009 and not lod:n=12
        rs.append([p+widths[i]*(cos(k*tau/n)*a+sin(k*tau/n)*d) for k in range(n)])
    shape(rs,m,b)

def waves():
    # Scalp, offset part, swept temple locks and layered nape.
    b='head'
    loft([(1.582,.051,.04,.076),(1.639,.086,.076,.044),(1.682,.093,.104,.012),
          (1.718,.095,.117,.008),(1.751,.081,.101,.007),(1.782,.046,.065,.005),
          (1.788,.018,.032,.0)],'hair',b,n=28)
    for s in (-1,1):
        if civilian:
            for j in range(7):
                t=j*.021
                lock([(-.033,-.091+t,1.718+.035*sin(j*.45)),
                      (s*.038,-.093+t,1.762+.017*sin(j*.56)),
                      (s*.079,-.070+t,1.741+.009*cos(j)),
                      (s*.09,-.043+t,1.701),(s*.078,-.035+t,1.667)],
                     [.012,.024,.025,.016,.005],'curl' if j in (1,4) else 'hair')
            if not lod and s>0:
                for j in range(4):
                    dx=.013*j
                    lock([(-.044+dx,-.099,1.743),(.023+dx,-.122,1.743-.008*j),
                          (.051+dx,-.091,1.704-.007*j),(.041+dx,-.09,1.677-.004*j)],
                          [.006,.012,.008,.001],'curl' if j==1 else 'hair')
        for j in range(8):
            t=1.12+j*.254
            def arc(u,h,r):
                return (s*.085*sin(u)*r,-.103*cos(u)*r,h)
            end=1.596-.012*j+.009*sin(j*3.1) if civilian else 1.608-.009*j
            lock([arc(t-.15,1.707,.92),arc(t-.09,1.66,1.04),arc(t+.11,1.638-.01*j,1.07),
                  arc(t+.29,end+.025,1.09),arc(t+.21,end,1.03)],
                 [.011,.018,.019,.015,.003],'hair' if j%3 else 'curl')
            if not lod:
                lock([arc(t-.09,1.663,1.18),arc(t+.09,1.63-.009*j,1.254),arc(t+.31,end+.017,1.18)],
                     [.001,.004,.001],'curl' if j%3 else 'hair',n=6)
        lock([(.073*s,-.055,1.679),(.082*s,-.044,1.637),(.077*s,-.034,1.593)],
             [.014,.012,.003],'hair')
    if not civilian:
        loft([(1.369,.021,.017,.17),(1.389,.033,.024,.173),(1.502,.02,.022,.112),(1.57,.056,.041,.084)],'hair',b)
        loft([(1.482,.025,.027,.124),(1.508,.026,.026,.11)],'felt',b)
        for s in [-1,1]:oval((s*.03,.14,1.493),(.035,.013,.018),'felt',b)
        hat()

def taper(points,widths,m,b='head',n=8):
    # Smooth wide locks in close shots and retain tapered tips at distance.
    if max(widths)<.009:
        return lock(points,widths,m,b,n)
    pts=[V(x) for x in points]
    end=pts[-1]
    widths=list(widths)
    pts.append(end+V((-end.x*.09,-end.y*.077,-.005)) if end.z>1.45 else end+V((.002,.004,-.018)))
    widths.append(.0005 if end.z>1.45 else .006)
    if lod:
        return lock(pts,widths,m,b,n)
    samples=[];diam=[]
    for i in range(len(pts)-1):
        a,u,c,d=pts[max(0,i-1)],pts[i],pts[i+1],pts[min(len(pts)-1,i+2)]
        samples.extend([u,(9*(u+c)-a-d)/16])
        diam.extend([widths[i],(widths[i]+widths[i+1])/2])
    lock(samples+[pts[-1]],diam+[widths[-1]],m,b,n)

def hairline(senior):
    # Comb around the high temple cuts on Pike, low swept fringe on Fiske.
    dark,light=('hair','slate') if senior else ('curl','walnut')
    def pt(u,v,depth=0):
        edge=(.80+.20*sin(2*u)**2+.46*(1-cos(u)) if senior else
              1.28+.11*sin(3*u+.4)+.26*(1-cos(u)))
        theta=.019+v*(edge-.019)
        d=sin(theta)*(1+depth)
        return (.095*d*sin(u),.007-.118*d*cos(u),1.648+.144*cos(theta)+.04*depth)
    shape([[pt(tau*k/40,v) for k in range(40)] for v in (1,.84,.66,.46,.26,.1,.01)],dark,'head')
    for j in range(27):
        u=tau*j/27
        strand=[pt(u-.39*(1-v),v,.024) for v in (.12,.42,.7,.89,.988+.026*sin(j*2.4))]
        taper(strand,[.003,.011,.014,.012,.003] if senior else [.007,.017,.02,.018,.006],
             light if abs(sin(u))>.75 and j%4==0 else dark)
        if not lod:
            taper([pt(u-.39*(1-v)+.035,v,.145) for v in (.44,.63,.8,.93)],
                [.001,.002,.002,.0004],dark if j%3 else 'hair',n=6)
    for side in [-1,1]:
        for j in range(9):
            u=1.22+.234*j
            def arc(t,h,r):return (.092*side*sin(t)*r,-.11*cos(t)*r,h)
            end=(1.602 if senior else 1.59)-.008*j+.01*sin(j*2)
            path=[arc(u-.15,1.707,.9),arc(u,1.677,1),arc(u+.11,1.635-.007*j,1.10),
                  arc(u+.37,end+.005,1.10),arc(u+.27,end,1.03)]
            taper(path,[.007,.018,.013,.01,.003] if senior else [.012,.023,.025,.018,.006],
                 light if senior and j<3 else dark)
            if not lod:taper([arc(u,1.68,1.15),arc(u+.08,1.65-.007*j,1.23),arc(u+.3,end+.008,1.19)],
                            [.001,.003,.0004], 'slate' if senior and j<2 else dark,n=6)
        if senior:
            taper([(.073*side,-.042,1.689),(.081*side,-.042,1.629),(.078*side,-.032,1.581)],
                 [.014,.011,.005],'slate')
    if senior:
        # Low tied nape.
        taper([(0,.083,1.607),(0,.116,1.558),(0,.144,1.504),(0,.161,1.422)],
             [.047,.037,.02,.022],'hair')
        loft([(1.492,.026,.028,.145),(1.516,.025,.027,.136)],'felt','head')
    else:
        for j in range(5):
            k=j*.011
            taper([(-.067+k,-.038,1.744),(-.044+k,-.084,1.76-k*.54),
                (.004+k,-.111+k*.34,1.72-k*.8),(.025+k,-.105+k*.59,1.692-k*.37),(.012+k,-.099+k*.48,1.662+k*.51)],
                [.004,.018,.015,.008,.001], 'walnut' if j==1 else 'curl')
        taper([(-.067,-.062,1.717),(-.065,-.097,1.69),(-.051,-.091,1.671)],
             [.011,.017,.003],'curl')

def accents(senior):
    hairline(senior)
    for s in (-1,1):
        if senior:
            taper([(.009*s,-.105,1.641),(.023*s,-.105,1.645),(.048*s,-.098,1.647),(.066*s,-.077,1.637)],
                 [.003,.007,.006,.001],'hair')
            if not lod:
                for i in range(2):
                    taper([(.016*s,-.102,1.612-i*.003),(.032*s,-.102,1.608-i*.003),(.052*s,-.096,1.611-i*.003)],
                         [.0002,.0008,.0002],'blush',n=6)
                taper([(.019*s,-.104,1.581),(.028*s,-.102,1.571),(.036*s,-.099,1.553)],
                     [.0003,.001,.0002],'blush',n=6)
        elif not lod:
            for i in range(8):
                x=.024+.004*i+.002*sin(i*17.3);z=1.601+.005*sin(9.28*i+s*.67)
                y=-.105+.015*(x/.06)**2.8
                oval((s*x,y,z),(.00091,.00055,.00067),'blush','head',6,4)

def head(resident):
    senior=resident=='EnochPike'

    b='head'
    loft([(1.439,.061,.064,.007),(1.535,.055,.062,.003),(1.585,.06,.067,.01)],'skin','neck')
    stock='cream' if officer else 'sage' if civilian else 'red'
    loft([(1.44,.082,.083,0),(1.474,.077,.079,0),(1.499,.069,.072,.004),(1.506,.067,.069,.004)],stock,'neck')
    loft([(1.461,.078,.082,-.004),(1.471,.077,.081,-.005),(1.485,.073,.077,-.002)],stock,'neck')
    oval((0,-.083,1.454),(.033,.027,.026),stock,'neck')
    if not officer:
        for s in [-1,1]:loft([(1.366,.012,.008,-.143,.038*s),(1.401,.022,.015,-.13,.023*s),(1.455,.014,.013,-.084,s*.004)],stock,'spine_02')
    if resident:
        jaw=.009 if senior else -.005
        chin=1.505 if senior else 1.514
        base=[(chin,.012,.014,-.066),(chin+.003,.027 if senior else .022,.026,-.068)]
        lift=-.002 if senior else .005
    else:
        jaw=.008 if officer else -.003 if civilian else .003
        chin=1.501 if officer else 1.513 if civilian else 1.507
        base=[(chin,.022,.029,-.067)]
        lift=.004 if civilian else -.001 if officer else .001
    skull=[]
    for z,w,d,y in base+[(1.519,.035+jaw,.041,-.064),
            (1.529,.049+jaw,.062,-.045),(1.541,.057+jaw,.073,-.029),
            (1.554,.064+jaw,.082,-.023),(1.567,.068+jaw,.086,-.019),
            (1.58,.072+jaw*.5,.09,-.014),(1.597,.078,.095,-.008),
            (1.608,.083,.098,-.006),(1.618,.083,.096,-.005),
            (1.63,.082,.094,-.005),(1.642,.082,.10,-.004),
            (1.652,.084,.103,-.003),(1.68,.086,.104,.001),
            (1.719,.084,.103,.006),(1.752,.072,.091,.009),(1.777,.043,.053,.01)]:
        def profile(x,y,z):
            # Raise the cheek arc under the lower lid, recess the eye socket.
            swell=lambda h,t,c,f:math.exp(-((z-h)/t)**2-((abs(x)-c)/f)**2)
            if y<-.04:
                y+=.005*swell(1.628,.012,.034,.023)-.006*swell(1.606,.015,.05,.02)
                y-=.003*swell(1.557,.012,.008,.021)
            return x,y,z
        skull.append([profile(*p) for p in ring(0,y,z,w,d,40,.76 if senior and z<1.592 else .83)])
    shape(skull,'skin',b)
    if resident:
        tip=-.122 if senior else -.111
        loft([(1.578,.007,.008,-.106),(1.58,.008,.01,tip+.004),(1.583,.011,.013,tip+.001),
              (1.588 if senior else 1.591,.012 if senior else .015,.016,tip),
              (1.594,.013,.015,tip+.001),(1.6,.012,.015,tip+.004),
              (1.612,.012,.014,-.113 if senior else -.103),(1.626,.011,.011,-.106),
              (1.65,.013,.009,-.097)],'skin',b,n=16)
    else:
        tip=-.12 if officer else -.112 if civilian else -.116
        loft([(1.578,.007,.008,-.106),(1.583,.011,.012,tip+.002),(1.59,.013,.016,tip),
              (1.597,.012,.016,tip+.002),(1.612,.01,.014,-.107),(1.629,.009,.012,-.102),
              (1.65,.013,.009,-.097)],'skin',b,n=16)
    for s in [-1,1]:
        oval((.012*s,-.111,1.587),(.009,.009,.006),'skin',b)
        oval((.012*s,-.117,1.584),(.004,.004,.002),'hair',b,8,4)
        oval((.083*s,0,1.603),(.016,.02,.034),'skin',b)
        oval((.093*s,-.007,1.606),(.007,.012,.021),'blush',b)
        oval((.033*s,-.093,1.626),(.016,.0068,.0056),'linen',b,12)
        oval((.032*s,-.099,1.626),(.0059,.002,.0056),'shadow',b)
        if not lod:
            oval((.032*s-.002,-.101,1.628),(.00125,.001,.00125),'cream',b,6,4)
            lock([(.015*s,-.099,1.624),(.03*s,-.099,1.62),(.043*s,-.095,1.621),(.052*s,-.089,1.626)],
                 [.001,.0028,.0026,.001],'skin')
            lock([(.016*s,-.1,1.626),(.029*s,-.1,1.632),(.04*s,-.098,1.631),(.052*s,-.088,1.626)],
                 [.001,.0018,.002,.0008],'hair')
        lock([(.012*s,-.105,1.641+lift),(.024*s,-.104,1.643+lift),(.043*s,-.098,1.648),(.055*s,-.09,1.646),(.068*s,-.074,1.64)],
             [.002,.005,.004,.003,.0008],'hair')
        lock([(.0003*s,-.107,1.558),(.009*s,-.108,1.56),(.019*s,-.105,1.558),(.027*s,-.1,1.556+lift)],
             [.003,.0038,.0029,.001],'blush')
        lock([(.0003*s,-.111,1.556),(.014*s,-.108,1.556),(.028*s,-.1,1.556+lift)],[.001,.0015,.0007],'hair')
    if not lod:oval((0,-.106,1.552),(.018,.0035,.004),'blush',b)
    if resident:accents(senior)
    else:waves()

def work_clothes():
    # Waistcoat over linen, tied apron with edge binding and a folded pocket.
    loft([(.887,.201,.147,.001),(.903,.199,.144,.001),(.97,.19,.137,-.004),(1.08,.154,.123,-.007),
          (1.166,.168,.127,-.006),(1.31,.203,.145,-.002),(1.396,.21,.117,.003),
          (1.443,.116,.083,.006),(1.456,.089,.069,.008)],cloth,torso,n=32)
    for s in [-1,1]:
        lock([(.004*s,-.153,1.29),(.048*s,-.132,1.36),(.092*s,-.077,1.433),(.078*s,.016,1.456)],
              [.005,.012,.019,.011],'linen','spine_02')
        lock([(.008*s,-.138,1.056),(.009*s,-.138,1.177),(.009*s,-.151,1.30)],
             [.003,.003,.003],'ox',torso)
    for j in range(6):
        oval((0,-.14-.013*(j/5)**2,1.08+j*.043),(.008,.006,.008),'brass',torso,8,4)
    loft([(1.004,.187,.145,-.004),(1.046,.17,.14,-.006)],'ox',torso,n=32)
    loft([(1.028,.176,.145,-.006),(1.042,.174,.143,-.006)],'buff',torso,n=32)
    # Follow leg weights only toward the hem. Leave the knees free.
    def bib(t,z,off):
        drop=(1.025-z)/.43
        x=t*(.146+.027*drop)
        y=-.155+.058*t*t-drop*(.023+.009*cos(t*15)+.004*sin(t*23))
        return (x,y+off,z+.012*drop*drop*cos(t*5))
    def piece(lo,hi,z0,z1,dye,offset):
        samples=[lo+(hi-lo)*i/16 for i in range(17)]
        shape([[bib(t,z,offset) for t in samples]+[bib(t,z,offset+.006) for t in samples[::-1]]
               for z in [z0,(z0+z1)*.5,z1]],dye,torso)
    piece(-1,1,.594,1.026,'buff',0)
    piece(-1,1,.598,.612,'ox',-.002)
    piece(-.83,-.08,.78,.905,'linen',-.009)
    piece(-.83,-.08,.891,.907,'buff',-.013)
    for s in (-1,1):
        oval((s*.039,.143,1.026),(.055,.019,.016),'buff',torso)
        lock([(0,.15,1.023),(.04*s,.16,.96),(.031*s,.149,.837)], [.012,.015,.009],'buff',torso)

def coat():
    vest='buff' if officer else 'sage'
    loft([(.864,.158,.119,-.006),(.957,.173,.13,-.005),(1.08,.15,.112,-.009),(1.166,.159,.119,-.005),(1.315,.193,.136,-.002),(1.396,.195,.114,.003),(1.448,.079,.069,.004)],vest,torso,n=24)
    for z,y in [(.947,-.135),(.998,-.132),(1.05,-.126),(1.102,-.123),(1.154,-.125),(1.206,-.13),(1.258,-.135),(1.31,-.139),(1.362,-.127),(1.41,-.107)]:
        oval((.004,y,z),(.008,.006,.008),'brass',torso,8,4)
    for s in [-1,1]:
        cuts=[(.555 if officer else .8,.252,.219,.032,1.16 if officer else .83),(.865,.216,.177,.009,.64),(.978,.188,.147,0,.31),(1.085,.165,.134,-.007,.207),(1.189,.181,.14,-.005,.22),(1.321,.213,.157,0,.35),(1.397,.219,.131,.006,.46),(1.462,.102,.093,.005,.54)]
        def at(c,u,d):
            z,w,r,y,start=c
            t=start+(pi+.001-start)*u
            fold=(.006+.007*cos(12*t))*max(0,1.1-z)*max(0,-cos(t))
            return (s*(w+d+fold)*sin(t),y-(r+d+fold)*cos(t),z)
        def panel(a,b,d,material,sections,n):
            rings=[]
            for c in sections:
                coords=[at(c,a+(b-a)*i/n,d) for i in range(n+1)]
                coords.extend(at(c,a+(b-a)*i/n,d-.009) for i in reversed(range(n+1)))
                rings.append(coords)
            shape(rings,material,torso)
        panel(0,1,0,cloth,cuts,20)
        panel(.001,.014,.003,'slate' if officer else 'ox',cuts,1)
        for a,c in zip(cuts[2:],cuts[3:]):
            for f in [0,.5]:
                ct=[(1-f)*i+f*j for i,j in zip(a,c)]
                if s==1:oval(at(ct,.047,.006),(.011,.008,.011),'brass',torso,10,4)
                else:line([at(ct,.028,.004),at(ct,.076,.004)],.0024,'shadow',torso)
        panel(.21,.441,.009,cloth,[(.927,.201,.152,.003,.461),(.976,.191,.148,.0,.317)],6)
        line([at((.927,.201,.152,.003,.461),.21+i*.038,.01) for i in range(7)],.003,'shadow',torso)
        for u in [.24,.326,.411]:oval(at((.952,.196,.15,.002,.39),u,.012),(.008,.008,.008),'brass',torso,8,4)
        oval((s*.067,.128,1.034),(.012,.009,.012),'brass',torso,10,4)
    loft([(1.409,.144,.108,.018),(1.461,.102,.089,.023),(1.483,.086,.078,.022)],cloth,'spine_02')

sides=[(1,'_l'),(-1,'_r')]
def limbs(s,suf):
    thigh,calf,foot,arm,fore,hand=[a+suf for a in ['thigh','calf','foot','upperarm','lowerarm','hand']]
    x=.091*s
    pants='buff' if officer else 'slate'
    def leg(j,p):
        if p[2]>.8:return blend(thigh,'pelvis',(p[2]-.805)/.126)
        return blend(calf,thigh,(p[2]-.458)/.097)
    loft([(.038,.033,.042,.0),(.124,.035,.048,.0),(.151,.037,.047,.003),(.221,.042,.052,.01),(.333,.055,.063,.015),(.382,.053,.062,.01),(.443,.046,.051,.0),(.51,.05,.058,-.008)],'linen',leg,x)
    loft([(.443,.053,.059,0),(.476,.055,.064,-.004),(.49,.064,.074,-.008),(.512,.061,.072,-.011),(.534,.066,.073,-.009),(.57,.061,.071,-.007),(.688,.081,.093,0),(.786,.088,.106,.002),(.854,.093,.112,.004),(.954,.09,.104,.005)],pants,leg,x)
    loft([(.444,.055,.061,0),(.471,.06,.068,-.004)],pants,leg,x)
    for i in range(4):
        oval((x+s*(.055+.003*i),-.015,.456+.022*i),(.005,.006,.006),'brass',leg,8,4)
    loft([(.0,.047,.058,.029),(.029,.052,.061,.029)],'shadow',foot,x,power=.61)
    loft([(.014,.06,.149,-.065),(.032,.061,.149,-.065)],'shadow',foot,x,power=.63)
    loft([(.03,.059,.147,-.065),(.058,.06,.145,-.065),(.073,.056,.137,-.059),(.078,.051,.095,-.02),(.116,.046,.066,.007)],'felt',foot,x,power=.72)
    loft([(.082,.034,.026,-.095),(.11,.032,.019,-.072)],'ox',foot,x,power=.44)
    line([(x+a,-.108+b*.77,.099+b) for a,b in [(-.025,-.012),(.025,-.012),(.025,.012),(-.025,.012),(-.025,-.012)]],.0037,'brass',foot)
    def sleeve(j,p):
        return blend(fore,arm,(p[2]-1.049)/.112)
    upper=[(1.072,.056,.058,0,s*.259),(1.095,.062,.063,.005,s*.256),(1.115,.057,.064,.005,s*.252),(1.2,.068,.076,.001,s*.236),(1.329,.078,.093,0,s*.213),(1.387,.076,.09,.002,s*.199),(1.422,.062,.074,.004,s*.176),(1.438,.033,.043,.005,s*.152)]
    if civilian:
        loft([(.81,.028,.032,-.075,s*.314),(.845,.03,.034,-.066,s*.308),(.923,.037,.042,-.049,s*.292),
              (.987,.046,.051,-.028,s*.277),(1.027,.047,.052,-.017,s*.269),(1.08,.042,.048,0,s*.261)],'skin',sleeve)
        loft([(1.012,.06,.064,-.021,s*.273),(1.033,.07,.072,-.013,s*.265),
              (1.059,.063,.067,-.008,s*.262)]+upper,'linen',sleeve)
        for j in range(3):
            z=1.007+.026*j
            loft([(z,.063,.065,-.021+j*.008,s*(.272-.006*j)),
                  (z+.013,.069+j*.003,.074,-.018+j*.008,s*(.27-.006*j)),
                  (z+.03,.065,.069,-.015+j*.008,s*(.267-.006*j))],'cream' if j==1 else 'linen',sleeve)
    else:
        loft([(.839,.04,.045,-.069,s*.307),(.923,.047,.053,-.049,s*.292),(1.02,.058,.062,-.018,s*.271)]+upper,cloth,sleeve)
        loft([(.829,.052,.054,-.069,s*.307),(.841,.053,.055,-.068,s*.306),(.918,.055,.06,-.049,s*.292),(.928,.051,.057,-.046,s*.29)],cloth,fore)
        loft([(.808,.037,.04,-.074,s*.311),(.833,.042,.048,-.069,s*.307)],'cream',fore)
        for i in range(3):oval((s*(.355-.004*i),-.071+.006*i,.848+.029*i),(.007,.007,.007),'brass',fore,8,4)
    loft([(.728,.018,.039,-.10,s*.331),(.757,.021,.045,-.096,s*.327),(.791,.024,.035,-.084,s*.318),(.833,.027,.03,-.071,s*.311)],'skin',hand,n=12)
    for i in range(4):
        y=-.13+.02*i
        z=(.71 if civilian else .688)+.004*(i-1)**2
        lock([(.333*s,y+.006,.754),(.335*s,y,.731),(.32*s,y-.003,z),(.298*s,y-.004,z+.002),
              (.286*s,y-.004,z+(.022 if civilian else .009))],[.011,.0115,.011,.01,.007],'skin',hand)
    lock([(.311*s,-.099,.787),(.297*s,-.12,.769),(.286*s,-.131,.747),(.287*s,-.121,.73)],
          [.016,.016,.014,.01],'skin',hand)
def activate(o):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=o;o.select_set(True)
def rig():
    a=obj('Armature',bpy.data.armatures.new('SKEL_RV_Militia'))
    activate(a);bpy.ops.object.mode_set(mode='EDIT')
    bones=a.data.edit_bones
    def bone(name,parent,p,q):
        b=bones.new(name); b.head=p;b.tail=q
        if parent:b.parent=bones[parent]
    bone('root',None,(0,0,0),(0,0,.15))
    for n,p,z,h in [('pelvis','root',.909,1.01),('spine_01','pelvis',1.01,1.195),('spine_02','spine_01',1.195,1.433),('neck','spine_02',1.433,1.533),('head','neck',1.533,1.769)]:
        bone(n,p,(0,0,z),(0,0,h))
    for s,l in sides:
        for parent,names,pts in [('spine_02',['clavicle','upperarm','lowerarm','hand'],[(.044,0,1.368),(.198,0,1.366),(.255,.005,1.104),(.312,-.073,.82),(.316,-.103,.717)]),('pelvis',['thigh','calf','foot','ball'],[(.091,0,.909),(.091,-.01,.51),(.091,0,.089),(.091,-.129,.046),(.091,-.206,.036)])]:
            for n,p,q in zip(names,pts,pts[1:]):
                bone(n+l,parent,(p[0]*s,*p[1:]),(q[0]*s,*q[1:]));parent=n+l
    bpy.ops.object.mode_set(mode='OBJECT')
    a.show_in_front=True;a.data.display_type='STICK'
    return a

def atlas():
    import numpy as np, zlib,struct
    size=256
    y,x=np.mgrid[:size,:size]
    rng=np.random.default_rng(1775)
    maps=[np.zeros((4*size,4*size,3),dtype='uint8') for i in range(2)]
    for i,(name,hexcode) in enumerate(col.items()):
        r,c=divmod(i,4)
        rgb=np.array(list(bytes.fromhex(hexcode)))
        knit=.037*np.cos(1.5*x)*np.sin(1.5*y) if name in ('indigo','walnut','linen','buff','cream','red','sage','slate') else 0
        noise=rng.normal(0,.032,x.shape)+knit
        for j,k in [(6,.033),(13,.028),(33,.025)]:
            noise+=k*np.sin(x/j+y/(j*.71)+np.sin(y/16)+rng.uniform(0,tau))*np.cos(y/j+np.sin(x/20))
        if name in ('skin','blush','brass'):noise*=.42
        sl=np.s_[r*size:r*size+size,c*size:c*size+size]
        maps[0][sl]=np.clip(rgb*(1+noise[:,:,None]),0,255)
        maps[1][sl]=np.stack([np.full_like(x,255),np.clip((94 if name=='brass' else 200)+noise*120,0,255),np.full_like(x,214 if name=='brass' else 0)],axis=2)
    mat=bpy.data.materials.new('M_RV_Militia');mat.use_nodes=True
    nt=mat.node_tree;link=nt.links.new;new=nt.nodes.new;bs=nt.nodes['Principled BSDF']
    def chunk(k,b):return struct.pack('!I',len(b))+k+b+struct.pack('!I',zlib.crc32(k+b))
    for j,kind in enumerate(['BC','ORM']):
        path=out/('T_RV_Militia_'+kind+'.png')
        path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!IIBBBBB',1024,1024,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+row.tobytes() for row in maps[j][::-1])))+chunk(b'IEND',b''))
        tex=new('ShaderNodeTexImage');tex.location=(-700,350-360*j);tex.image=bpy.data.images.load(str(path))
        tex.image.pack()
        if j:
            tex.image.colorspace_settings.name='Non-Color'
            split=new('ShaderNodeSeparateColor');split.location=(-320,-50);link(tex.outputs[0],split.inputs[0]);link(split.outputs[1],bs.inputs['Roughness']);link(split.outputs[2],bs.inputs['Metallic'])
        else:link(tex.outputs[0],bs.inputs['Base Color'])
    return mat
def character(isOfficer,a,material,isCivilian=False,resident=None):
    global cloth,officer,civilian
    civilian=isCivilian
    officer=isOfficer;cloth='indigo' if officer else 'walnut'
    start();head(resident)
    if civilian:work_clothes()
    else:coat()
    for s,l in sides:limbs(s,l)
    name='SK_RV_'+(resident or ('Officer' if officer else 'Civilian' if civilian else 'Militiaman'))+('_LOD1' if lod else '')
    me=bpy.data.meshes.new(name);me.from_pydata(verts,[],faces);me.update()
    assert not me.validate()
    o=obj(name,me);me.materials.append(material)
    for n in a.data.bones.keys():o.vertex_groups.new(name=n)
    for i,w in enumerate(weights):
        for k,v in w.items():o.vertex_groups[k].add([i],v,'REPLACE')
    uv=me.uv_layers.new(name='UV0')
    for poly,k in zip(me.polygons,tiles):
        idx=list(col).index(k); axis=max(range(3),key=lambda i:abs(poly.normal[i]))
        for i in poly.loop_indices:
            p=me.vertices[me.loops[i].vertex_index].co
            u,v=[(p.y+.28,p.z/2),(p.x+.5,p.z/2),(p.x+.5,p.y+.45)][axis]
            uv.data[i].uv=((idx%4+.04+.92*u)/4,(idx//4+.04+.92*v)/4)
    bm=bmesh.new();bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.000001)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    for f in bm.faces:f.smooth=True
    for e in bm.edges:e.smooth=e.calc_face_angle(pi)<rad(38)
    bm.to_mesh(me);bm.free();me.update()
    o.parent=a;mod=o.modifiers.new('Militia','ARMATURE');mod.object=a
    print(name,len(me.vertices),len(me.loop_triangles),o.dimensions[:])
    return o
def studio():
    sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=6;sc.cycles.max_bounces=3;sc.cycles.use_denoising=True
    sc.world=bpy.data.worlds.new('Morning');sc.world.color=(.31,.345,.41)
    bpy.ops.mesh.primitive_plane_add(size=200)
    floor=bpy.context.object;floor.name='Studio'
    m=bpy.data.materials.new('Studio');m.diffuse_color=(.145,.133,.115,1);floor.data.materials.append(m)
    for pos,power,color,size in [((-2.3,-3,4.3),350,(1,.84,.69),3),((2,-2,2.2),115,(.73,.84,1),2),((1,2,3.5),360,(1,.85,.66),1.7)]:
        light=bpy.data.lights.new('Softbox','AREA');light.energy=power;light.color=color;light.shape='DISK';light.size=size
        o=obj('Softbox',light);o.location=pos;o.rotation_euler=(V((0,0,1))-o.location).to_track_quat('-Z','Y').to_euler()
    cam=obj('Camera',bpy.data.cameras.new('Camera'));sc.camera=cam;cam.data.type='ORTHO'
    sc.view_settings.look='AgX - Medium High Contrast'
def shoot(name,w,h,span,xyz,focus):
    cam=sc.camera;cam.data.ortho_scale=span;cam.location=xyz;cam.rotation_euler=(V(focus)-cam.location).to_track_quat('-Z','Y').to_euler()
    sc.render.resolution_x=w;sc.render.resolution_y=h;sc.render.resolution_percentage=100
    sc.render.filepath=str(out/(name+'.png'));bpy.ops.render.render(write_still=True)
a=rig();material=atlas()
off=character(True,a,material);man=character(False,a,material)
civ=character(False,a,material,True)
def pose_clip(label,frames):
    action=bpy.data.actions.new('A_RV_'+label)
    action.use_fake_user=True
    a.animation_data_create();a.animation_data.action=action
    def turn(n,x=0,y=0,z=0):
        pb=a.pose.bones[n];rest=pb.bone.matrix_local.to_3x3()
        rot=Matrix.Rotation(rad(z),3,'Z') @ Matrix.Rotation(rad(y),3,'Y') @ Matrix.Rotation(rad(x),3,'X')
        pb.rotation_quaternion=(rest.transposed() @ rot @ rest).to_quaternion()
        pb.keyframe_insert('rotation_quaternion',frame=f)
    for f in range(1,frames+2):
        phase=(f-1)/frames;u=tau*phase;v=sin(u)
        walk=label=='Walk';ready=label=='ReloadReady'
        z=-.033-.015*cos(2*u) if walk else -.001
        pb=a.pose.bones['pelvis'];pb.location=pb.bone.matrix_local.to_3x3().transposed()@V((.019*v if walk else 0,0,z));pb.keyframe_insert('location',frame=f)
        turn('spine_01',4 if ready else 1.2+.45*v,z=4*cos(u) if walk else -3 if ready else 0)
        turn('spine_02',1.5 if ready else .65*v,z=1.7*cos(u) if walk else 0)
        turn('neck',-1.6)
        turn('head',9 if ready else -.5*v,z=-5.7*cos(u) if walk else 4*sin(u) if not ready else -4)
        for s,l in sides:
            t=(phase+(.5 if s<0 else 0))%1
            ty=0;tz=0
            if walk:
                if t<.5:ty=-.24+.96*t
                else:
                    h=2*t-1
                    ty=.24*cos(pi*h)+.24/pi*sin(tau*h)
                    tz=.068*sin(pi*h)**2
            a1=math.hypot(.399,.01);a2=math.hypot(.421,.01);dz=.82+z-tz
            dist=math.hypot(dz,ty)
            bend=math.acos(min(1,(a1*a1+dist*dist-a2*a2)/(2*a1*dist)))
            lean=math.atan2(ty,dz)
            alpha=math.degrees(lean-bend+math.atan2(.01,.399))
            beta=math.degrees(lean+math.asin(a1*sin(bend)/a2)-math.atan2(.01,.421))
            side=math.degrees(math.atan2(.019*v,.82+z)) if walk else 0
            turn('thigh'+l,alpha,side)
            turn('calf'+l,beta-alpha)
            turn('foot'+l,-beta,-side,0 if walk else 7*s)
            swing=-s*cos(u) if walk else 0
            turn('clavicle'+l,y=-s*(.8*v if not ready else 2))
            turn('upperarm'+l,(-24 if s>0 else -12) if ready else 5-15*swing,y=-s*(3 if ready else 1))
            turn('lowerarm'+l,(-63 if s>0 else -70) if ready else -6-4*swing,z=-s*27 if ready else -s*6)
            turn('hand'+l,10 if ready else 4,z=-s*7)
    for fc in action.fcurves:
        for kp in fc.keyframe_points:kp.interpolation='LINEAR'
    return action
def activate_clip(action,frame=1):
    a.animation_data.action=action;sc.frame_start=1;sc.frame_end=int(action.frame_range[1]);sc.frame_set(frame)
actions=[pose_clip(k,d) for k,d in [('Idle',72),('Walk',24),('ReloadReady',1)]]
activate_clip(actions[0])
def stats():
    for act in actions:
        for frame in ([1,4,7,10,13,19,25] if act==actions[1] else [1]):
            activate_clip(act,frame)
            co=lambda v:tuple(round(x,4) for x in v)
            print(act.name,frame,*(co(a.pose.bones[b].head) for b in ['foot_l','foot_r','hand_l','hand_r']))
            print('height',min(v.co.z for v in off.evaluated_get(bpy.context.evaluated_depsgraph_get()).data.vertices))
if 'stats' in sys.argv:stats()
def figure(o,pos,angle):
    deps=bpy.context.evaluated_depsgraph_get()
    geo=bpy.data.meshes.new_from_object(o.evaluated_get(deps))
    copy=obj('Study',geo);copy.location.x=pos;copy.rotation_euler.z=rad(angle)
    return copy
if 'check' in sys.argv:
    studio();off.hide_render=man.hide_render=civ.hide_render=True
    for index,(act,f) in enumerate([(actions[1],1),(actions[1],7),(actions[2],1)]):
        activate_clip(act,f)
        figures=[figure(o,x,r) for o,x,r in [(off,-.53,26),(man,.53,-78)]]
        shoot('fixed'+str(index),600,600,2.13,(0,-5,1.58),(0,0,.91))
        for copy in figures:bpy.data.objects.remove(copy,do_unlink=True)


residents=('EnochPike','ReubenFiske')
full=[off,man,civ]+[character(False,a,material,True,name) for name in residents]
lod=True
offlow=character(True,a,material);manlow=character(False,a,material)
reduced=[offlow,manlow,character(False,a,material,True)]+[character(False,a,material,True,name) for name in residents]
models=full+reduced
if 'neighbors' in sys.argv:
    studio()
    for m in models:m.hide_render=True
    for label,pair,angle in [('Household',full[-2:],21),('Profiles',full[-2:],75),('HouseholdLOD1',reduced[-2:],21)]:
        copies=[figure(m,side*.19,-angle*side) for side,m in zip((-1,1),pair)]
        shoot(label,1280,752,.8,(0,-3,1.641),(0,0,1.641))
        for m in copies:bpy.data.objects.remove(m,do_unlink=True)
if 'portrait' in sys.argv:
    studio()
    for m in models:m.hide_render=True
    copies=[figure(m,x,r) for m,x,r in [(civ,-.35,24),(off,.35,-18)]]
    shoot('Portrait',1024,720,1.39,(0,-5,1.66),(0,0,1.385))
    shoot('Wardrobe',768,896,2.26,(0,-5,1.50),(0,0,.93))
    for m in copies:bpy.data.objects.remove(m,do_unlink=True)
if 'beauty' in sys.argv:
    studio();sc.cycles.samples=12
    for m in models:m.hide_render=True
    def plate(n,poses,w,h,span,z=.91,height=1.56):
        copies=[]
        for m,x,r,i,f in poses:
            activate_clip(actions[i],f);copies.append(figure(m,x,r))
        shoot(n,w,h,span,(0,-5,height),(0,0,z))
        for m in copies:bpy.data.objects.remove(m,do_unlink=True)
    plate('AlderBrook',[(off,-.53,28,0,12),(man,.54,-33,1,3)],1440,1344,2.28)
    plate('Motion',[(off,-1.65,39,1,9),(off,-.55,91,1,1),(off,.55,-35,2,1),(off,1.65,203,0,15)],1920,896,4.46)
    plate('Distance',[(offlow,-.49,23,1,7),(manlow,.49,-21,0,22)],768,768,2.09)
def validate():
    info=[]
    for m in models:
        me=m.data
        assert all(0<len(v.groups)<=2 and abs(sum(g.weight for g in v.groups)-1)<.0001 for v in me.vertices)
        assert all(0<=min(d.uv) and max(d.uv)<=1 for d in me.uv_layers[0].data)
        assert all(t.area>1e-12 for t in me.loop_triangles),m.name
        bm=bmesh.new();bm.from_mesh(me)
        assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
        bm.free()
        uv=me.uv_layers[0].data
        for tri in me.loop_triangles:
            x,y,z=[uv[i].uv for i in tri.loops]
            assert abs((y-x).cross(z-x))>1e-12,(m.name,tuple(tri.vertices))
        info.append(dict(name=m.name,vertices=len(me.vertices),triangles=len(me.loop_triangles),
            dimensions_m=[round(max(v.co[k] for v in me.vertices)-min(v.co[k] for v in me.vertices),6) for k in range(3)],fbx=m.name+'.fbx'))
    contacts=[];slides=[]
    for ac in actions:
        for f in range(1,int(ac.frame_range[1])+1):
            activate_clip(ac,f)
            if f==1:basis=[b.matrix.copy() for b in a.pose.bones]
            if ac==actions[1]:
                deps=bpy.context.evaluated_depsgraph_get()
                for m in models:
                    contacts.append(min(v.co.z for v in m.evaluated_get(deps).data.vertices))
                foot=a.pose.bones['foot_l' if f<=13 else 'foot_r']
                slides.append(abs(foot.head.y-(-.24+.04*(f-1 if f<=13 else f-13))))
                if f==1:assert a.pose.bones['hand_l'].head.y>a.pose.bones['hand_r'].head.y
        assert max(abs(v) for b,r in zip(a.pose.bones,basis) for row in (b.matrix-r) for v in row)<1e-5
    print('Walk contact range',min(contacts),max(contacts),'lateral-axis-independent travel error',max(slides))
    assert max(map(abs,contacts))<.002 and max(slides)<.001
    manifest=dict(schema='revolutionary.militia.1',kit='AlderBrookMilitia',blender=bpy.app.version_string,units='m',up='+Z',front='-Y',cm_per_m=100,pivot='ground between ankles',fbx_units='cm',
        material_slots=[material.name],textures={k:'T_RV_Militia_'+k+'.png' for k in ['BC','ORM']},surface_grid_bottom_to_top=list(col),grid=[4,4],models=info,
        bones=[dict(name=b.name,parent=b.parent.name if b.parent else None,head_m=[round(x,5) for x in b.head_local]) for b in a.data.bones],
        fps=24,actions=[dict(fbx=ac.name+'.fbx',frames=list(ac.frame_range),loop=ac!=actions[2]) for ac in actions],
        locomotion=dict(root_motion=False,walk_cm_s=96),collision_proposal_cm=dict(capsule_radius=34,capsule_half_height=91,actor_mesh_z=-91),
        checks=dict(walk_all_lods_min_z_m=min(contacts),walk_all_lods_max_ground_z_m=max(contacts),max_ankle_forward_error_m=max(slides),max_influences=2,loops_closed=True,nonmanifold_edges=0,collapsed_uv_triangles=0))
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2))
def deliver():
    validate()
    activate_clip(actions[0])
    sc.render.fps=24
    for m in models[1:]:m.hide_set(True);m.hide_render=True
    activate(a);a.show_in_front=False
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.shading.color_type='TEXTURE';space.overlay.show_floor=False
                space.region_3d.view_distance=2.75;space.region_3d.view_location=(0,0,.91)
                space.region_3d.view_rotation=V((1,4,-.75)).to_track_quat('-Z','Y')
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'AlderBrook_Militia.blend'))
    for m in models:
        m.hide_set(False);m.hide_render=False
    for m in full:
        activate(a);m.select_set(True)
        result=bpy.ops.export_scene.gltf(filepath=str(out/(m.name+'.glb')),use_selection=True,export_format='GLB',export_animations=True,export_animation_mode='ACTIONS',export_frame_range=False,export_force_sampling=True,export_optimize_animation_size=False)
        assert 'FINISHED' in result
    # Work on a throwaway cm copy in memory. Source remains in metres.
    a.animation_data.action=None
    for pb in a.pose.bones:pb.matrix_basis=Matrix.Identity(4)
    sc.unit_settings.scale_length=.01
    a.data.transform(Matrix.Scale(100,4))
    for m in models:m.data.transform(Matrix.Scale(100,4))
    for action in actions:
        for fc in action.fcurves:
            if fc.data_path.endswith('location'):
                for kp in fc.keyframe_points:kp.co.y*=100
                fc.update()
    bpy.context.view_layer.update()
    def fbx(name,anim):
        r=bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Y',axis_up='Z',use_triangles=True,mesh_smooth_type='FACE',add_leaf_bones=False,path_mode='RELATIVE',bake_anim=anim,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0)
        assert 'FINISHED' in r
    for m in models:
        activate(a);m.select_set(True);fbx(m.name,False)
    activate(a)
    for action in actions:
        activate_clip(action);fbx(action.name,True)
if 'export' in sys.argv:deliver()
