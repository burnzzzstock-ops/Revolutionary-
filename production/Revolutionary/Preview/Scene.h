// Original low-poly village built from a deterministic mesh. Domain units are metres.
#pragma once
#if defined(PREVIEW_KIT)
#include <Kit.h>
#define HAS_ALDER_BROOK 1
#elif __has_include("Generated/Kit.h") && !defined(PREVIEW_BLOCKOUT)
#include "Generated/Kit.h"
#define HAS_ALDER_BROOK 1
#endif
namespace scene {
using rev::Point;
using rev::Kind;
using rev::Village;
using std::sin;
using std::cos;
constexpr double pi = 3.141592653589793;
using Color = unsigned;
constexpr Color plank=0x946641, oak=0x65452e, straw=0xe5b259, soot=0x352f2c,
    linen=0xf8e6bb, stone=0x827568, glass=0x274049, blue=0x2f526c, brick=0x9f4c36;
struct V {
    double x,y,z;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double k) const { return {k*x,k*y,k*z}; }
    double dot(V b) const { return x*b.x+y*b.y+z*b.z; }
    V cross(V b) const { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
    V unit() const { return (*this)*(1.0/std::sqrt(1e-20+dot(*this))); }
};
V at(Point p,double z=0) { return {p.x,p.y,z}; }
V zed(double z){ return {0,0,z}; }
V across(double a){ return {cos(a),sin(a),0}; }
struct View {
    V right, up, forward, eye;
    double scale, aspect;
    bool first;
    int w,h;
    void set(int width,int height,V origin,double yaw,double pitch,double span,bool officer) {
        w=width; h=height; first=officer;
        right=across(yaw+pi/2);
        forward=across(yaw)*cos(pitch)+zed(sin(pitch));
        up=forward.cross(right);
        eye=officer ? origin : origin-forward*115;
        aspect=double(w)/h;
        scale=first ? .606 : span*.5/std::min(aspect,1.95);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        if (first) glFrustum(-.07*scale*aspect,.07*scale*aspect,-.07*scale,.07*scale,.07,310);
        else glOrtho(-scale*aspect,scale*aspect,-scale,scale,.1,380);
        double matrix[]={right.x,up.x,-forward.x,0,right.y,up.y,-forward.y,0,right.z,up.z,-forward.z,0,
                         -eye.dot(right),-eye.dot(up),eye.dot(forward),1};
        glMatrixMode(GL_MODELVIEW); glLoadMatrixd(matrix);
    }
    Point screen(V a) const {
        a=a-eye; double f=.5*h / (scale*(first ? std::max(.01,forward.dot(a)) : 1.));
        return {w*.5+right.dot(a)*f,h*.5-up.dot(a)*f};
    }
    Point pick(double x,double y) const {
        V r=eye+right*((2*x-w)*scale/h)+up*((h-2*y)*scale/h);
        V hit=r-forward*(r.z/forward.z);
        return {hit.x,hit.y};
    }
};

struct RNG {
    unsigned s=71309;
    double f(double lo=0,double hi=1) {
        s=1664525U*s+1013904223U;
        return lo+(hi-lo)*(s>>8)/16777216.;
    }
    int n(int m) { return int(f(0,m)); }
};
struct Vertex { float x,y,z; unsigned char r,g,b,a; };
struct Mesh {
    std::vector<Vertex> data;
    double tint=1;
    void put(V a,Color c,double light=1) {
        auto ch=[&](int b){return (unsigned char)std::clamp(((c>>b)&255)*tint*light,0.,255.);};
        data.push_back({float(a.x),float(a.y),float(a.z),ch(16),ch(8),ch(0),255});
    }
    void tri(V a,V b,V c,Color col,double light=1) {
        put(a,col,light);put(b,col,light);put(c,col,light);
    }
    void quad(V a,V b,V c,V d,Color col,double light=1) {
        tri(a,b,c,col,light);tri(c,d,a,col,light);
    }
    double shade(V normal) const {
        return .77+.27*normal.z+.34*std::max(0.,normal.dot({-.56,.65,.52}));
    }
    void box(V p,V d,Color col,double ang=0) {
        V x=across(ang)*(.5*d.x),y=across(ang+pi/2)*(.5*d.y),z=zed(d.z*.5);
        V a=p-x-y-z,b=p+x-y-z,c=p+x+y-z,e=p-x+y-z;
        z=z*2;
        quad(a,b,b+z,a+z,col,shade(y.unit()*-1));
        quad(b,c,c+z,b+z,col,shade(x.unit()));
        quad(c,e,e+z,c+z,col,shade(y.unit()));
        quad(e,a,a+z,e+z,col,shade(x.unit()*-1));
        quad(a+z,b+z,c+z,e+z,col,1.11);
        quad(a,b,c,e,col,.58);
    }
    void tube(V a,V b,double r,double end,Color col,int sides=6){
        V w=(b-a).unit();
        V u=w.cross(std::abs(w.z)>.85 ? V{1,0,0}:zed(1)).unit(),v=w.cross(u);
        V last=u;
        for(int i=1;i<=sides;i++){
            V n=u*cos(i*2*pi/sides)+v*sin(i*2*pi/sides);
            quad(a+last*r,a+n*r,b+n*end,b+last*end,col,shade((n+last).unit()));
            if(end>0)tri(b,b+last*end,b+n*end,col,shade(w));
            last=n;
        }
    }
    void blob(V center,double w,double h,Color c,int sides=7) {
        V top=center+zed(.52*h),bottom=center-zed(.49*h);
        for(int i=0;i<sides;i++){
            V a=across(i*2*pi/sides),b=across((i+1)*2*pi/sides);
            V aa=center+a*w-zed(.2*h),bb=center+b*w-zed(.2*h);
            V cc=center+b*(w*.74)+zed(.26*h),dd=center+a*(w*.74)+zed(.26*h);
            double k=shade((a+b).unit());
            tri(bottom,aa,bb,c,k*.74);
            quad(aa,bb,cc,dd,c,k*1.04);
            tri(dd,cc,top,c,.84+.32*k);
        }
    }
    void disc(V p,double sx,double sy,Color color,int n=12) {
        auto pts=[&](int i){return p+V{sx*cos(2*pi*i/n),sy*sin(2*pi*i/n),0};};
        for(int i=0;i<n;i++)tri(p,pts(i),pts(i+1),color);
    }
    void ring(V p,double radius,Color c,double width=.09) {
        for(int i=0;i<48;i++) {
            V a=across(i*pi/24.),b=across((i+1)*pi/24.);
            quad(p+a*radius,p+b*radius,p+b*(radius+width),p+a*(radius+width),c);
        }
    }
    void draw() const {
        if(data.empty())return;
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);
        glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&data[0].x);
        glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),&data[0].r);
        glDrawArrays(GL_TRIANGLES,0,GLsizei(data.size()));
        glDisableClientState(GL_COLOR_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);
    }
};

#if HAS_ALDER_BROOK
// FBX has been decoded to Blender-space metres. Rotate the asset's -Y front
// around its grade pivot. Authored normals are reconstructed per triangle.
template<size_t N>
void kit(Mesh& m,V p,const alder::Tri (&mesh)[N],double ang=0.) {
    V right=across(ang), back=across(ang+pi*.5);
    auto local=[&](double x,double y,double z){return p+right*x+back*y+zed(z);};
    for(const auto& t:mesh) {
        V a=local(t.x,t.y,t.z), b=local(t.X,t.Y,t.Z), c=local(t.u,t.v,t.w);
        V n=(b-a).cross(c-a).unit();
        m.tri(a,b,c,t.color,m.shade(n));
    }
}
#endif

void tree(Mesh& m,RNG& r,V p,double size, bool distant=false) {
    constexpr Color leaves[]={0xb76431,0xd59236,0x967938,0xb3a042,0x7d8034,0x587035,0x86913d,0xb84325,0x697537};
    Color c=leaves[r.n(9)];
    m.tint=r.f(.85,1.09);
    m.tube(p,p+zed(size*.78),size*.045,size*.02,oak,5);
    if(!distant) m.disc(p+V{size*.15,-size*.13,.025},size*.34,size*.26,0x5d6a38,8);
    if(r.f()<.24) {
        double w=size*.23;
        for(int j=0;j<3;j++)m.tube(p+zed(size*(.22+.18*j)),p+zed(size*(.77+.14*j)),w*(1-.2*j),0,j==0?0x26483b:0x386049,7);
    } else {
        m.blob(p+zed(size*.73),size*.29,size*.62,c,7);
        if(!distant)for(int j=0;j<3;j++) {
            V a=across(r.f(-.6,.6)+j*2.08)*(size*.19)+p+zed(size*r.f(.47,.77));
            m.tube(p+zed(size*.29),a,size*.022,.05,oak,4);
            m.tint=r.f(.74,1.15);
            m.blob(a,size*.183,size*.39,c,6);
        }
    }
    m.tint=1;
}
void fence(Mesh& m,V a,V b,int n) {
    V step=(b-a)*(1./n);
    for(int i=0;i<=n;i++)m.box(a+step*i+zed(.54),{.12,.13,1.08},plank);
    for(double z:{.34,.83})m.tube(a+zed(z),b+zed(z),.07,.07,oak,4);
}

void house(Mesh& m,V p,Kind kind,bool depot=false) {
    bool farm=kind==Kind::Farm, mill=kind==Kind::Lumber,work=kind==Kind::Workshop;
#if HAS_ALDER_BROOK
    if(!depot&&!mill) {
        double heading=p.y>0?0.:pi;
        double span=farm?5.35:3.94;
        m.quad(p+V{-span,-2.9,.027},p+V{span+2.2,-5.1,.027},p+V{span+2.2,.9,.027},p+V{-span,2.9,.027},0x666932);
        if(farm)kit(m,p,alder::EnglishBarn,heading);
        else if(work)kit(m,p,alder::VillageSmithy,heading);
        else kit(m,p,alder::TimberDwelling,heading);
        return;
    }
#endif
    Color walls=depot?0xc09b62:farm?0xb85438:mill?0xb38c5d:work?0xc7ac88:0xeee4cc;
    Color roof=depot?0x47535b:farm?0x5e5043:work?0x783d2a:0x555258;
    double face=p.y>0?-1:1;
    double w=depot?3.6:farm?2.9:2.72,d=farm?2.1:2.24,h=depot?4.6:mill?2.38:farm?3.0:3.24;
    double crest=h+(mill?1.35:1.97);
    auto q=[&](double x,double y,double z){return p+V{x,y*face,z};};
    m.quad(p+V{-w,-d,.027},p+V{w+2.7,-d-2.2,.027},p+V{w+2.7,d-2.2,.027},p+V{-w,d,.027},0x646633);
    m.box(p+zed(.16),{2*w+.18,2*d+.2,.32},stone);
    m.box(p+zed(h*.5+.13),{2*w,2*d,h-.26},walls);
    for(double a:{-1.,1.}) {
        m.tri(q(a*w,-d,h),q(a*w,d,h),q(a*w,0,crest),walls,.83);
        m.quad(q(-w-.24,a*(d+.33),h-.13),q(w+.24,a*(d+.33),h-.13),q(w+.24,0,crest+.14),q(-w-.24,0,crest+.14),roof,a*face>0?1.17:.82);
        for(double b:{-1.,1.}) {
            m.tube(q(b*(w+.24),a*(d+.33),h-.14),q(b*(w+.24),0,crest+.13),.112,.112,linen,4);
            m.box(q(b*(w-.05),a*d,h*.5),{.125,.12,h},linen);
        }
        m.box(q(0,a*(d+.32),h-.17),{2*w+.5,.1,.19},linen);
    }
    m.box(q(0,0,crest+.14),{2*w+.54,.17,.12},oak);
    double doorW=farm||depot?2.08:1.05;
    m.box(q(0,d+.05,1.25),{doorW+.27,.1,2.4},linen);
    m.box(q(0,d+.135,1.18),{doorW,.09,2.24},depot?0x45634f:oak);
    m.box(q(0,d+.44,.14),{doorW+.45,.77,.28},stone);
    if(farm||depot)for(double a:{-1.,1.})m.tube(q(-.92*a,d+.21,.27),q(.92*a,d+.21,2.14),.068,.068,linen,4);
    for(double a:{-1.,1.}) {
        for(double side:{-1.,1.}) {
            double x=a*(w-.91);
            m.box(q(x,side*(d+.06),1.66),{.98,.09,1.37},linen);
            m.box(q(x,side*(d+.116),1.66),{.81,.05,1.18},glass);
            m.box(q(x,side*(d+.156),1.66),{.055,.04,1.17},linen);
            m.box(q(x,side*(d+.156),1.66),{.83,.04,.074},linen);
            if(!farm&&!mill)for(double sx:{-.65,.65})m.box(q(x+sx,side*(d+.08),1.66),{.24,.11,1.26},0x3c594c);
        }
        m.box(q(a*(w+.04),0,1.63),{.1,1.04,1.24},linen);
        m.box(q(a*(w+.108),0,1.63),{.05,.87,1.05},glass);
        m.box(q(a*(w+.15),0,1.63),{.04,.06,1.05},linen);
        m.box(q(a*(w+.15),0,1.63),{.04,.87,.06},linen);
    }
    if(depot) {
        for(double x:{-2.,0.,2.})m.box(q(x,d+.07,3.55),{.88,.1,.92},glass);
        m.box(p+zed(crest+.44),{1.5,1.5,1.46},linen);
        for(double a:{-1.,1.}) {
            m.box(q(.76*a,0,crest+.63),{.1,.92,.81},soot);
            m.box(q(0,.76*a,crest+.63),{.92,.1,.81},soot);
        }
        m.tube(p+zed(crest+1.14),p+zed(crest+2.83),1.33,0,roof,8);
        m.tube(p+zed(crest+2.8),p+zed(crest+3.65),.046,.046,straw);
        m.blob(p+zed(crest+3.3),.18,.37,straw);
    } else if(!farm && !mill) {
        m.box(p+V{-1.73,0,crest-.44},{.64,.7,2.85},brick);
        m.box(p+V{-1.73,0,crest+.96},{.8,.85,.22},0x91412e);
    }
    if(mill)for(int i=0;i<6;i++)m.tube(q(-2,(2.65+i%3*.42),.24+i/3*.36),q(1,(2.65+i%3*.42),.24+i/3*.36),.206,.206,oak,9);
    if(farm)for(int i=0;i<3;i++)m.tube(q(-2+i*.44,2.9,.04),q(-2+i*.44,2.9,.72),.31,.29,straw,8);
    if(work || depot)for(int i=0;i<3;i++)m.box(q(2+i*.55,2.96,.31),{.54,.56,.62},plank,.1*i);
}


void terrain(Mesh& m) {
    RNG r;
    auto strip=[&](double x,double y,double w,double d,double z,Color c) {
        m.quad({x,y,z},{x+w,y,z},{x+w,y+d,z},{x,y+d,z},c);
    };
    strip(-180,-174,360,348,-.04,0x899549);
    for(int i=-13;i<18;i++)for(int j=-12;j<12;j++){
        m.tint=r.f(.985,1.015);
        strip(i*6,j*6,6,6,0,0x929d51);
    }
    m.tint=1;
    // Low hummocks and grass interrupt rectangular field edges.
    for(int i=0;i<220;i++){
        double x=r.f(-56,92), y=r.f(-41,41);
        m.disc({x,y,.004},r.f(.3,3.47),r.f(.23,2.18),i%3?0x879849:0x99a450,8);
    }
    for(int i=0;i<2320;i++){
        V p{r.f(-58,93),r.f(-53,53),.006};
        m.disc(p,r.f(.08,1),r.f(.06,.64),i%2?0xa4a54e:0x818f47,6);
        if(std::abs(p.y)<4||std::abs(p.x-38)<5||i%3)continue;
        for(int j=-1;j<2;j++)m.tri(p+V{-.035+.078*j,0,0},p+V{.035+.078*j,0,0},p+V{.16*j,.08,r.f(.12,.44)},0xe6be55);
    }
    // Two strips of tilled land west of the barns, with stubble and split rails.
    for(int a:{-1,1}) {
        double y=12*a;
        strip(-45,y-7,16,14,.018,0x9e6a36);
        for(int i=0;i<16;i++) {
            strip(-44.92+i,y-7,.72,14,.024,i%2?0xd49538:0xb58830);
            for(int j=0;j<26;j++){
                V p{-44.56+i,y-6.85+j*.53,.03};
                m.tube(p,p+zed(r.f(.3,.78)),.19,.05,j%3?straw:0xbeb043,4);
            }
        }
        fence(m,{-45,y-7.3,0},{-29,y-7.3,0},8);
        fence(m,{-45,y+7.3,0},{-29,y+7.3,0},8);
        fence(m,{-45,y-7.3,0},{-45,y+7.3,0},7);
    }
    for(int i=0;i<3;i++){
        double x=i==0?-23:i==1?-3:14;
        strip(x-1.38,-33,2.76,66,.021,0xb99859);
    }
    strip(-108,-2.35,236,4.7,.033,0xbf935f);
    strip(-108,-1.94,236,3.88,.037,0xdeb677);
    for(double y:{-1.1,1.1})strip(-108,y-.16,236,.32,.04,0xbf9459);
    for(int i=0;i<550;i++){
        double x=r.f(-67,104),y=r.f(-2.6,2.6);
        m.disc({x,y,.047},r.f(.04,.58),r.f(.04,.16),i%2?0xe3bc85:0xb58b5a,5);
    }
    strip(33.66,-128,8.68,256,.053,0xb1a06d);
    strip(34.5,-128,7,256,.061,0x408287);
    strip(35.24,-128,5.52,256,.064,0x39747e);
    for(int i=0;i<120;i++){
        double y=r.f(-75,75);
        if(std::abs(y)>5.4)m.blob({38+(i%2?-3.6:3.6),y,.13},r.f(.12,.66),r.f(.23,.69),stone,5);
    }
#if HAS_ALDER_BROOK && defined(PREVIEW_TIMBER_BRIDGE)
    kit(m,{38,0,.12},alder::TimberBridge,pi*.5);
#else
    for(int i=0;i<20;i++)m.box({33.25+i*.5,0,.04},{.49,3.,.16},i%3?plank:0xa97b46);
#endif
    for(int s:{-1,1}){
#if !defined(PREVIEW_TIMBER_BRIDGE)
        fence(m,{33,s*1.5,.12},{43,s*1.5,.12},6);
#endif
        fence(m,{19,s*5.,0},{30,s*5.,0},5);
        fence(m,{-20,s*4.,0},{-7,s*4.,0},6);
        fence(m,{47,s*5.,0},{57,s*5.,0},5);
        for(int i=0;i<4;i++) {
            V p{49+i*4.4,s*10.,.02};
            m.disc(p,2.6,2.6,0x727939);
            for(double a:{-1.,1.}) {
                m.quad(p+V{a*1.75,-2,0},p+V{a*1.75,2,0},p+V{0,2,2.45},p+V{0,-2,2.45},linen,a<0?1.:.76);
                m.tri(p+V{-1.75,a*2,0},p+V{1.75,a*2,0},p+V{0,a*2,2.45},0xae9463);
            }
            m.tri(p+V{-.58,-s*2.02,0},p+V{.58,-s*2.02,0},p+V{0,-s*2.02,2},soot);
        }
    }
    for(int i=0;i<64;i++) {
        V base=across(2*pi*i/64)*r.f(116,184);
        m.blob(base-zed(10),r.f(36,54),r.f(47,98),i%3?0x63796c:0x4d6d65,8);
    }
    for(int i=0;i<460;i++) {
        V p{r.f(-94,112),r.f(-84,84),0};
        if(std::abs(p.y)<4.2 || std::abs(p.x-38)<5)continue;
        if(std::abs(p.y)<34&&p.x>-48&&p.x<69)continue;
        tree(m,r,p,r.f(5.1,13.6),std::abs(p.y)>48||std::abs(p.x)>71);
    }
    V trees[]={{-30,2.8,0},{-26,-6,0},{-28,8,0},{-16,-10,0},{-16,16,0},{-12,-17,0},{-8,-7,0},
               {6,-11,0},{9,11,0},{21,8,0},{22,-14,0},{26,16,0},{27,-8,0},{31,21,0},{26,-22,0},
               {30,31,0},{28,-33,0},{45,-16,0},{46,21,0},{48,28,0},{49,-21,0},{60,-17,0},{57,16,0},
               {65,-6,0},{71,4,0},{69,18,0},{65,27,0},{63,-29,0},{52,25,0}};
    for(V p:trees)tree(m,r,p,r.f(4.3,9.1));
    house(m,{0,-6,0},Kind::House,true);
#if HAS_ALDER_BROOK
    kit(m,{-4.15,-3.12,.03},alder::Barrel);
    kit(m,{-4.58,-3.55,.03},alder::Barrel);
    kit(m,{-3.5,-2.98,.03},alder::GrainSack);
    kit(m,{3.78,-3.08,.03},alder::Crate,.2);
    for(int i=0;i<3;i++){
        kit(m,{-28.+i*3,-18.7,.015},alder::FieldstoneWall);
        kit(m,{-27.+i*3.,18.51,.01},alder::SplitRail);
    }
    kit(m,{-18.,18.51,.01},alder::FieldGate);
    kit(m,{-15.,18.51,.01},alder::FenceEnd);
#endif
}

void person(Mesh& m,V p,double ang,Color coat,double gait,bool officer=false) {
    V f=across(ang),r=across(ang+pi/2);
    m.disc(p+V{.24,-.16,.066},.54,.31,std::abs(p.y)>2.35?0x59682b:0x896537,8);
    for(int s:{-1,1}){
        V foot=p+r*(.11*s)+f*(s*gait*.23)+zed(.19);
        m.tube(foot,p+zed(.89)+r*(s*.09),.079,.109,0xddc89d,5);
        m.box(foot+f*.038-zed(.041),{.26,.154,.19},soot,ang);
        V shoulder=p+r*(s*.213)+zed(1.29);
        V hand=p+r*(s*.277)+f*(.04-s*gait*.147)+zed(.858);
        m.tube(hand,shoulder,.075,.115,coat,6);
        m.blob(hand,.083,.21,0xcc9062,5);
    }
    m.tube(p+zed(.71),p+zed(1.39),.252,.218,coat,7);
    m.tube(p+zed(.918),p+zed(.996),.25,.25,oak,7);
    m.tube(p+zed(1.31),p+zed(1.43),.197,.168,officer?straw:linen);
    m.tube(p+r*.156+f*.14+zed(1.345),p-r*.16+f*.184+zed(.93),.049,.049,linen,4);
    m.blob(p+zed(1.565),.171,.394,0xb97a51,7);
    m.blob(p-f*.067+zed(1.60),.168,.306,oak);
    m.tube(p+zed(1.697),p+zed(1.761),.356,.346,soot,officer?3:8);
    m.tube(p+zed(1.748),p+zed(1.88),.198,.158,soot);
    if(officer)m.blob(p+r*.17+zed(1.82),.052,.136,straw);
}

void wagon(Mesh& m,V p,double forward,bool loaded) {
    m.disc(p+zed(.068),1.86,.89,0x826136);
#if HAS_ALDER_BROOK
    if(loaded)kit(m,p+zed(.055),alder::SupplyWagon,forward*pi/2.);
    else kit(m,p+zed(.055),alder::SupplyWagonEmpty,forward*pi/2.);
#else
    if(loaded)for(int i=0;i<3;i++)m.box(p+V{-.76+i*.74,0,1.28},{.68,1.24,.76},straw);
    m.box(p+zed(.79),{2.7,1.5,.21},oak);
    for(int a:{-1,1}) {
        for(int j=0;j<3;j++)m.box(p+V{0,.715*a,.99+j*.206},{2.7,.104,.168},plank);
        m.box(p+V{1.31*a,0,1.17},{.103,1.5,.61},plank);
        for(int b:{-1,1}) {
            V axle=p+V{.93*a,.821*b,.621};
            for(int i=0;i<12;i++){
                auto rim=[&](double q){return axle+V{cos(q*pi/6)*.53,0,sin(q*pi/6)*.53};};
                m.tube(rim(i),rim(i+1),.074,.074,soot,5);
                m.tube(axle,rim(i),.034,.03,oak,4);
            }
            m.tube(axle,axle+V{0,b*.13,0},.126,.133,brick);
        }
    }
#endif
    // Small bay draft horse and traces.
    V h=p+V{2.46*forward,0,0};
    m.blob(h+zed(1.16),.69,.77,0x71422a,8);
    m.tube(h+V{.31*forward,0,1.29},h+V{.68*forward,0,1.92},.302,.178,0x6e3d29);
    m.tube(h+V{.627*forward,0,1.86},h+V{1.04*forward,0,1.644},.213,.128,oak);
    for(int a:{-1,1}){
        m.tube(h+V{.637*forward,a*.102,1.93},h+V{.67*forward,a*.139,2.204},.075,.015,oak,5);
        m.tube(p+V{1.*forward,.6*a,.91},h+V{.31*forward,.54*a,1.16},.042,.042,oak);
        for(int b:{-1,1})m.tube(h+V{.43*a,.244*b,.07},h+V{.36*a,.231*b,1.1},.068,.136,0x583729,6);
    }
}

void moving(Mesh& m,const Village& v,double anim,bool occupied=false) {
    m.data.clear();
    for(int i=0;i<144;i++) {
        double x=35.+(i*71%127)*.046, y=std::fmod(i*18.571+anim*1.3,112.)-56;
        m.quad({x,y,.071},{x+.056,y,.071},{x+.08,y+.27+i%4*.293,.071},{x,y+.41+i%4*.293,.071},i%4?0x74acaa:0xe2d3ab);
    }
    for(V base: {V{33,-4.9,.3},V{43,4.9,.3},V{56,-4.9,0}}) {
        V high=base+zed(4.7);
        Color c=v.blocked?brick:blue;
        m.tube(base,high,.063,.044,oak);
        m.blob(high,.111,.25,straw);
        for(int i=0;i<5;i++) {
            auto end=[&](int a) { return high+V{a*.3,.18*sin(a*1.56-anim*2),-.19-a*.026}; };
            m.quad(end(i),end(i+1),end(i+1)-zed(.94),end(i)-zed(.94),c,.9+.14*sin(i+anim*2));
            m.quad(end(i)-zed(.724),end(i+1)-zed(.724),end(i+1)-zed(.81),end(i)-zed(.81),linen);
        }
    }
    // Discard only the visual proxy inside the close camera envelope.
    // The shared member and their actual simulation position remain intact.
    const auto* eyes=v.find(v.officer);
    auto clear=[&](Point p,double radius) {
        return !eyes||std::hypot(eyes->pos.x-p.x,eyes->pos.y-p.y)>radius;
    };
    int j=0;
    rev::economy::Staffing workers{v.workers()};
    for(const auto& b:v.buildings) {
        if((b.kind==Kind::Workshop&&!occupied)||b.kind==Kind::House)
            for(int i=0;i<4;i++){
                double f=std::fmod(anim*.23+i*.25,1.);
#if HAS_ALDER_BROOK
                double side=b.pos.y>0?1.:-1.;
                V chimney=b.kind==Kind::Workshop ? V{1.29*side,.048*side,5.57} : V{-.53*side,.114*side,6.93};
#else
                V chimney={-1.73,0,6.23};
#endif
                m.blob(at(b.pos)+chimney+V{1.38*f,-.62*f,f*2.28},.28+.34*f,.58+f*.37,0xc9c3b4,6);
            }
        ++j;
        if(occupied)continue;
        if(rev::economy::assign(workers,b.kind)<=0)continue;
        double t=std::fmod(anim*.052+j*.28,2.);
        V start=at(b.pos)+V{0,b.pos.y>0?-3.6:3.6,0};
        V end={b.pos.x,b.pos.y>0?3.1:-3.1,0};
        V p=start+(end-start)*(1-std::abs(t-1));
        double a=(b.pos.y>0?-1.:1.)*(t<1?1:-1)*pi/2;
        if(!clear({p.x,p.y},1.05))continue;
        person(m,p,a,j%2?0x987549:0x65724c,sin(anim*6+j));
        if(t<1)m.box(p+across(a)*.34+zed(1.06),{.41,.48,.42},plank);
    }
    auto ground=[](Point q) { return at(q,(std::abs(q.x-38)<=5&&std::abs(q.y)<=1.5)?.12:.0); };
    V cart=ground(v.wagonPosition());
    if(!eyes||std::abs(eyes->pos.x-cart.x)>3.65||std::abs(eyes->pos.y-cart.y)>1.18)
        wagon(m,cart,v.wagon<440?1.:-1.,v.cargo.food||v.cargo.ammunition);
    bool marching=std::hypot(v.destination.x-v.band.x,v.destination.y-v.band.y)>.3;
    double heading=marching?std::atan2(v.destination.y-v.band.y,v.destination.x-v.band.x):0;
    for(const auto& u:v.people)if(!u.force && u.health>0 && u.id!=v.officer && clear(u.pos,1.04)) {
        V p=ground(u.pos);
        bool officer=u.role!=rev::Role::Companion;
        person(m,p,heading,officer?0x284671:(u.id%3?0x3b6277:0x735f4d),marching?sin(anim*6+u.id):0,officer);
        if(!v.officer&&officer)m.ring(p+zed(.103),.61,0xffd375,.114);
    }
    if(v.defense==rev::Defense::Approaching)for(int i=0;i<24;i++) {
        Point p{v.enemyX()+i/8*1.24,(i%8-3.5)*1.02};
        if(!clear(p,1.04))continue;
        person(m,ground(p),pi,0xb83829,sin(anim*6+i));
    }
    if(!v.officer&&(v.delay||marching)) {
        V p=ground(v.delay?v.pending:v.destination)+zed(.096);
        Color c=v.delay?0xffc875:0xffefce;
        m.ring(p,1.3+.14*sin(anim*4),c,.16);
        m.ring(p,.34,c,.14);
    }
}
} // namespace scene
