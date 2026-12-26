#pragma once
#include "CartPath.h"
#include <algorithm>
#include <cmath>

// Stage-local metres. Forward is the Blender tongue (-Y), imported as Unreal +X.
// Keep the profile procedural so both the packed and editor builds use identical art.
namespace rev::draft {

struct V {
    double x,y,z;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double s) const { return {x*s,y*s,z*s}; }
};
constexpr int ReinSegments=20;
inline V hand(int horse,double deckHeight) { return {1.84,horse?.16:-.16,deckHeight+1.98}; }
// One continuous curve through bit, shoulder guide and rear guide. Endpoints
// are exact so a stopped/reloaded wagon never detaches the reins from the grip.
inline V reinPoint(const std::array<V,4>& controls,double u,double flutter=0.) {
    if(u<=0.) return controls.front();
    if(u>=3.) return controls.back();
    const int k=std::min(2,int(u));
    const double t=u-k;
    const V a=controls[std::max(0,k-1)],b=controls[k],c=controls[k+1],d=controls[std::min(3,k+2)];
    V p=(b*2.+(c-a)*t+(a*2.-b*5.+c*4.-d)*(t*t)+(a*-1.+b*3.-c*3.+d)*(t*t*t))*.5;
    p.z-=(.022+flutter)*std::sin(u*3.141592653589793/3.);
    return p;
}
// Find the world-space centre of a stance. Each hoof remains at its own
// contact point until liftoff, even while the pole swings around a bend.
inline Point anchor(int n,double cycle,double fore,double lateral) {
    const auto& d=path::table().progress[n];
    const double lapCycles=std::round(d.back()/Stride);
    const double frac=(cycle-n*.43)/lapCycles;
    const double target=(frac-std::floor(frac))*d.back();
    const int j=std::clamp(int(std::lower_bound(d.begin(),d.end(),target)-d.begin()),1,Lap);
    auto resting=[&](int t) {
        const auto& q=cartPose(t);
        const double c=std::cos(q.steer),s=std::sin(q.steer);
        return q.world(Lead+c*fore-s*lateral,(n?1.:-1.)*(Track+.55*std::abs(s))+.25*s*fore+c*lateral);
    };
    const auto a=resting(j-1),b=resting(j);
    const double f=(target-d[j-1])/(d[j]-d[j-1]);
    return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};
}

inline V hoof(int wagon,int n,int front,double side,double blend) {
    const auto& cart=cartPose(wagon);
    const double phase=horseCycles(wagon,n), offset=(side>0?.5:0)+front*.25;
    const double start=std::floor(phase+offset)-offset;
    constexpr double stance=.58;
    const double fore=front?.569:-.572, lateral=.211*side;
    const auto a=anchor(n,start+stance*.5,fore,lateral);
    const double swing=std::clamp((phase-start-stance)/(1.-stance),0.,1.);
    const auto b=swing>0?anchor(n,start+1.+stance*.5,fore,lateral):a;
    const double f=swing*swing*(3.-2.*swing);
    const double dx=a.x+(b.x-a.x)*f-cart.at.x,dy=a.y+(b.y-a.y)*f-cart.at.y;
    const double c=std::cos(cart.steer),s=std::sin(cart.steer);
    const double restX=Lead+c*fore-s*lateral+.047*side;
    const double restY=(n?Track:-Track)+s*fore+c*lateral;
    const double x=restX+blend*(cart.c*dx+cart.s*dy-restX);
    const double sign=n?1.:-1.;
    const double y=restY+blend*(sign*std::max(.126,sign*(-cart.s*dx+cart.c*dy))-restY);
    const auto spot=cart.world(x,y);
    return {x,y,deck(spot.x,spot.y)+blend*.158*std::sin(swing*180.*Radians)};
}
enum class Shape {Oval, Bar, Block, Pointed};
struct Part {Shape shape; unsigned rgb; V a,b; double width,depth;};

// Both harness and saddle horses use these profile, bridle and leg pieces.
// Callers supply a local frame, hoof contact and tack for their own gait.
template<class Emit,class Frame,class Head,class Hair>
void body(Emit emit,int n,unsigned coat,double time,double breath,double bob,
          Frame p,Head head,Hair hair) {
    constexpr unsigned ink=0x241914,flax=0xe3cfad;
    auto oval=[&](V a,V b,double w,double h,unsigned c){emit(Part{Shape::Oval,c,a,b,w,h});};
    oval(p(-.92,0,1.25),p(.88,0,1.26),.79*(1.+.006*breath),.81,coat);
    oval(p(-.98,0,1.33),p(-.05,0,1.36),.78,.73,coat);
    oval(p(.01,0,1.30),p(.94,0,1.23),.76,.79,coat);
    oval(p(.28,0,1.17),head(.98,0,1.97),.525,.606,coat);
    oval(p(.49,0,1.42),head(1.01,0,2.03),.399,.433,coat);
    oval(p(.18,0,1.58),head(.92,0,2.048),.178,.203,ink);
    for(int k=0;k<8;++k) {
        const double f=k/8.;
        const V root=p(.25,0,1.64)*(1-f)+head(.88,0,1.993)*f;
        oval(root,root+V{-.11,-.205,-.214-.035*(k%2)},.127,.096,ink);
    }
    oval(head(.79,0,1.995),head(1.255,0,1.588),.36,.398,coat);
    oval(head(.98,0,1.917),head(1.408,0,1.456),.279,.285,coat);
    oval(head(1.207,0,1.62),head(1.426,0,1.411),.27,.225,ink);
    if(n) oval(head(1.126,0,1.97),head(1.407,0,1.596),.074,.042,flax);
    oval(head(.887,0,2.003),head(1.151,-.018,1.93),.153,.122,ink);
    const double flick=.096*std::sin(time*2.6+n)*(.72+.59*breath);
    const V rump=hair(p(-.87,0,1.51)), tail=hair(p(-1.102,flick,1.014));
    oval(rump+V{.09,0,.073},tail-V{.03,0,.17},.19,.18,ink);
    oval(tail+V{.04,0,.235},hair(p(-1.15,2*flick,.36+bob)),.149,.157,ink);
}
template<class Emit,class Head>
V bridle(Emit emit,int n,unsigned coat,double time,double breath,double side,Head head) {
    constexpr unsigned tack=0x48281a,brass=0xc49950,flax=0xe3cfad;
    auto bar=[&](V a,V b,double d,unsigned c){emit(Part{Shape::Bar,c,a,b,d,d});};
    auto oval=[&](V a,V b,double w,double h,unsigned c){emit(Part{Shape::Oval,c,a,b,w,h});};
    auto bead=[&](V p,double d,unsigned c){oval(p-V{0,0,d*.5},p+V{0,0,d*.5},d,d,c);};
    const V ear=head(.889,.098*side,1.94);
    const double listen=.012*std::sin(time*1.37+n*2.1+side*.8);
    emit(Part{Shape::Pointed,coat,ear,ear+V{.039+.018*breath+listen,.042*side+listen,.225},.096,.105});
    bead(head(1.084,.158*side,1.841),.063,0x140f0c);
    bead(head(1.095,.184*side,1.851),.012,flax);
    bead(head(1.365,.115*side,1.527),.043,0x140f0c);
    const V bit=head(1.267,.128*side,1.506), cheek=head(.966,.188*side,1.843);
    bar(head(.863,0,1.997),cheek,.032,tack);
    bar(cheek,bit,.029,tack);
    bar(head(1.391,0,1.636),head(1.294,.139*side,1.57),.038,tack);
    bar(head(1.294,.139*side,1.57),bit,.03,tack);
    bead(bit,.052,brass);
    return bit;
}
template<class Emit,class Frame>
void leg(Emit emit,int n,unsigned coat,double side,int front,V foot,double lift,Frame p) {
    constexpr unsigned ink=0x241914,flax=0xe3cfad;
    auto bar=[&](V a,V b,double d,unsigned c){emit(Part{Shape::Bar,c,a,b,d,d});};
    auto oval=[&](V a,V b,double w,double h,unsigned c){emit(Part{Shape::Oval,c,a,b,w,h});};
    auto bead=[&](V p,double d,unsigned c){oval(p-V{0,0,d*.5},p+V{0,0,d*.5},d,d,c);};
    const double lateral=.211*side;
    const V ankle=foot+V{-.055,0,.194};
    const V rest=p(front?.569:-.572,lateral,0);
    const double reach=foot.x-rest.x;
    const V knee=p(front?.52:-.704,lateral,.599+lift*.68)
        +V{reach*.48+(front?1.:-.44)*lift,(foot.y-rest.y)*.56,0};
    const V upper=p(front?.499:-.565,lateral,1.293);
    const V elbow=p((front?.375:-.358)+reach*.22,lateral,.917+lift*.4);
    oval(upper+V{0,0,.204},elbow-V{0,0,.143},.324,.458,coat);
    oval(elbow+V{0,0,.143},knee-V{0,0,.093},.19,.229,coat);
    bead(knee,.145,ink);
    const unsigned sock=(front==n && side<0) || (n && side>0)?flax:ink;
    bar(knee,ankle,.096,ink);
    bar(ankle,(knee+ankle)*.5,.104,sock);
    bead(ankle,.134,sock);
    bar(ankle,foot+V{0,0,.079},.111,sock);
    oval(foot,foot+V{0,0,.139},.155,.205,0x312820);
}

// Principal diameter runs from a to b. Width is transverse, depth is dorsoventral.
template<class Emit>
void build(int ticks,int wagon,double blend,Emit emit) {
    const auto& cart=cartPose(wagon);
    const double turn=cart.steer,cs=std::cos(turn),sn=std::sin(turn);
    const double z=cart.z;
    constexpr unsigned ink=0x241914, tack=0x48281a, brass=0xc49950;
    auto bar=[&](V a,V b,double d,unsigned c){emit(Part{Shape::Bar,c,a,b,d,d});};
    auto oval=[&](V a,V b,double w,double h,unsigned c){emit(Part{Shape::Oval,c,a,b,w,h});};
    auto bead=[&](V p,double d,unsigned c){oval(p-V{0,0,d*.5},p+V{0,0,d*.5},d,d,c);};
    // Coupling ring at 3.634 m and equalizer at 1.574 m on both wagon loads.
    bar({3.59,0,z+.79},{3.87,0,z+.82},.073,ink);
    bar({3.855,-.694,z+.82},{3.855,.694,z+.82},.059,0x83502c);
    for(int n=0;n<2;++n) {
        const double y=n ? Track : -Track;
        const unsigned coat=n ? 0x995234 : 0x64311f;
        const double time=double(ticks)/Hz, phase=horseCycles(wagon,n);
        const double cycle=phase*6.283185307179586, breath=std::sin(time*1.86+n*2.7);
        const double bob=blend*(.016*std::cos(2*cycle)+.003*std::sin(cycle+n))+(1.-blend)*.005*breath;
        const double nod=blend*(.035*std::sin(2*cycle-.28)+.006*std::sin(cycle))+(1.-blend)*.022*std::sin(time*1.12+n*3.);
        const double sway=blend*.019*std::sin(cycle)+(1.-blend)*.009*breath;
        const auto groundPoint=cart.world(Lead,y);
        const double ground=deck(groundPoint.x,groundPoint.y);
        const V base{Lead,y+sway,ground+bob};
        auto p=[&](double a,double b,double h){return base+V{cs*a-sn*b,sn*a+cs*b,h};};
        auto head=[&](double a,double b,double h){return p(a-.3*nod,b+turn*.28,h+nod);};
        // The iron footboard spans +/- .25 m. Deflect the inside tail away
        // from the driver's boots when the team leans into a turn.
        auto hair=[&](V v) {v.y=n?std::max(.385,v.y):std::min(-.385,v.y);return v;};
        body(emit,n,coat,time,breath,bob,p,head,hair);
        bar({1.606,y-.34,z+.664},{1.606,y+.34,z+.664},.047,0x83502c);
        for(double side:{-1.,1.}) {
            const V bit=bridle(emit,n,coat,time,breath,side,head);
            const V top=p(.395,0,1.815), shoulder=p(.638,.38*side,1.32);
            const V tug=p(.755,.345*side,1.095), bottom=p(.85,0,.889);
            bar(top,p(.46,.288*side,1.636),.096,tack);
            bar(p(.46,.288*side,1.636),shoulder,.108,tack);
            bar(shoulder,tug,.118,tack);
            bar(tug,bottom,.103,tack);
            bar(shoulder+V{.017,.045*side,.091},tug+V{.019,.05*side,-.043},.034,brass);
            bead(tug,.132,tack);
            bar(tug,{3.855,y+.093*side,z+.82},.032,tack);
            const V girth=p(.012,.409*side,1.247);
            bar(p(.015,0,1.69),p(.013,.332*side,1.555),.065,tack);
            bar(p(.013,.332*side,1.555),girth,.068,tack);
            bar(girth,p(.01,.337*side,.991),.062,tack);
            bar(p(.01,.337*side,.991),p(.01,0,.84),.061,tack);
            const V ring=p(.019,.429*side,1.081);
            bar(girth,ring,.031,tack);
            bead(ring,.067,brass);
            bar(tug,ring,.034,tack);
            bar(ring,{1.606,y+.319*side,z+.664},.032,tack);
            const V rein=p(.434,.345*side,1.551);
            const V guide=p(-.37,.246*side,1.76);
            const std::array<V,4> controls={bit,rein,guide,hand(n,z)};
            V previous=controls.front();
            for(int piece=1;piece<=ReinSegments;++piece) {
                const V next=reinPoint(controls,3.*piece/ReinSegments,.0025*std::sin(time*1.9+n+side));
                bar(previous,next,.017,tack);
                previous=next;
            }
            for(int front=0;front<2;++front) {
                const V foot=hoof(wagon,n,front,side,blend);
                const auto spot=cart.world(foot.x,foot.y);
                const double lift=foot.z-deck(spot.x,spot.y);
                leg(emit,n,coat,side,front,foot,lift,p);
            }
        }
    }
}
}
