#pragma once
#include "Domain/Haul.h"
#include <cmath>

// Stage-local metres. Forward is the Blender tongue (-Y), imported as Unreal +X.
// Keep the profile procedural so both the packed and editor builds use identical art.
namespace rev::draft {
constexpr double Lead=2.96, Track=.555, Stride=1.64;
struct V {
    double x,y,z;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double s) const { return {x*s,y*s,z*s}; }
};
inline double deck(double x) { return x>=33.01 && x<=43.015 ? .07 : .015; }
inline double distance(int wagon) {
    return wagon*std::hypot(Camp.x-Depot.x,Camp.y-Depot.y)/haul::Leg;
}
struct Step {double reach,lift;};
inline Step step(double cycles) {
    const double t=cycles-std::floor(cycles);
    constexpr double stance=.58;
    if(t<=stance) return {Stride*(stance*.5-t),0};
    const double f=(t-stance)/(1-stance);
    return {Stride*stance*(f*f*(3-2*f)-.5),.158*std::sin(f*3.141592653589793)};
}
enum class Shape {Oval, Bar, Block, Pointed};
struct Part {Shape shape; unsigned rgb; V a,b; double width,depth;};

// Principal diameter runs from a to b. Width is transverse, depth is dorsoventral.
template<class Emit>
void build(double x,double headingCos,int ticks,int wagon,bool walking,Emit emit) {
    constexpr unsigned ink=0x241914, tack=0x48281a, brass=0xc49950, flax=0xe3cfad;
    auto bar=[&](V a,V b,double d,unsigned c){emit(Part{Shape::Bar,c,a,b,d,d});};
    auto oval=[&](V a,V b,double w,double h,unsigned c){emit(Part{Shape::Oval,c,a,b,w,h});};
    auto bead=[&](V p,double d,unsigned c){oval(p-V{0,0,d*.5},p+V{0,0,d*.5},d,d,c);};
    // Coupling ring at 3.634 m and equalizer at 1.574 m on both wagon loads.
    bar({3.59,0,.79},{3.87,0,.82},.073,ink);
    bar({3.855,-.694,.82},{3.855,.694,.82},.059,0x83502c);
    for(int n=0;n<2;++n) {
        const double y=n ? Track : -Track;
        const unsigned coat=n ? 0x995234 : 0x64311f;
        const double time=double(ticks)/Hz, phase=distance(wagon)/Stride+n*.43;
        const double cycle=phase*6.283185307179586, breath=std::sin(time*1.86+n*2.7);
        const double bob=walking?.019*std::cos(2*cycle):.005*breath;
        const double nod=walking?.042*std::sin(2*cycle):.022*std::sin(time*1.12+n*3.);
        const double sway=walking?.019*std::sin(cycle):.009*breath;
        const double ground=deck(x+headingCos*Lead);
        const V base{Lead,y+sway,ground+bob};
        auto p=[&](double a,double b,double h){return base+V{a,b,h};};
        auto head=[&](double a,double b,double h){return p(a-.3*nod,b,h+nod);};
        oval(p(-.92,0,1.25),p(.88,0,1.26),.79,.81,coat);
        oval(p(-.98,0,1.33),p(-.05,0,1.36),.78,.73,coat);
        oval(p(.01,0,1.30),p(.94,0,1.23),.76,.79,coat);
        oval(p(.28,0,1.17),head(.98,0,1.97),.525,.606,coat);
        oval(p(.49,0,1.42),head(1.01,0,2.03),.399,.433,coat);
        oval(p(.18,0,1.58),head(.92,0,2.048),.178,.203,ink);
        for(int k=0;k<8;++k) {
            const double f=k/8.;
            const V root=p(.25,0,1.64)*(1-f)+head(.88,0,1.993)*f;
            oval(root,root+V{-.11,-.205,.0-.214-.035*(k%2)},.127,.096,ink);
        }
        oval(head(.79,0,1.995),head(1.255,0,1.588),.36,.398,coat);
        oval(head(.98,0,1.917),head(1.408,0,1.456),.279,.285,coat);
        oval(head(1.207,0,1.62),head(1.426,0,1.411),.27,.225,ink);
        if(n) oval(head(1.126,0,1.97),head(1.407,0,1.596),.074,.042,flax);
        oval(head(.887,0,2.003),head(1.151,-.018,1.93),.153,.122,ink);
        const double flick=.096*std::sin(time*2.6+n)*(.72+.59*breath);
        const V rump=p(-.87,0,1.51), tail=p(-1.102,flick,1.014);
        oval(rump+V{.09,0,.073},tail-V{.03,0,.17},.19,.18,ink);
        oval(tail+V{.04,0,.235},p(-1.15,2*flick,.36+bob),.149,.157,ink);
        bar({1.606,y-.34,.664},{1.606,y+.34,.664},.047,0x83502c);
        for(double side:{-1.,1.}) {
            const V ear=head(.889,.098*side,1.94);
            emit(Part{Shape::Pointed,coat,ear,ear+V{.039+.023*breath,.042*side,.225},.096,.105});
            bead(head(1.084,.158*side,1.841),.063,0x140f0c);
            bead(head(1.095,.184*side,1.851),.012,flax);
            bead(head(1.365,.115*side,1.527),.043,0x140f0c);
            const V bit=head(1.267,.128*side,1.506), cheek=head(.966,.188*side,1.843);
            bar(head(.863,0,1.997),cheek,.032,tack);
            bar(cheek,bit,.029,tack);
            bar(head(1.391,0,1.636),head(1.294,.139*side,1.57),.038,tack);
            bar(head(1.294,.139*side,1.57),bit,.03,tack);
            bead(bit,.052,brass);
            const V top=p(.395,0,1.815), shoulder=p(.638,.38*side,1.32);
            const V tug=p(.755,.345*side,1.095), bottom=p(.85,0,.889);
            bar(top,p(.46,.288*side,1.636),.096,tack);
            bar(p(.46,.288*side,1.636),shoulder,.108,tack);
            bar(shoulder,tug,.118,tack);
            bar(tug,bottom,.103,tack);
            bar(shoulder+V{.017,.045*side,.091},tug+V{.019,.05*side,-.043},.034,brass);
            bead(tug,.132,tack);
            bar(tug,{3.855,y+.093*side,.82},.032,tack);
            const V girth=p(.012,.409*side,1.247);
            bar(p(.015,0,1.69),p(.013,.332*side,1.555),.065,tack);
            bar(p(.013,.332*side,1.555),girth,.068,tack);
            bar(girth,p(.01,.337*side,.991),.062,tack);
            bar(p(.01,.337*side,.991),p(.01,0,.84),.061,tack);
            const V ring=p(.019,.429*side,1.081);
            bar(girth,ring,.031,tack);
            bead(ring,.067,brass);
            bar(tug,ring,.034,tack);
            bar(ring,{1.606,y+.319*side,.664},.032,tack);
            const V rein=p(.434,.345*side,1.551);
            bar(bit,rein,.017,tack);
            bar(rein,p(-.56,.294*side,1.646),.018,tack);
            bar(p(-.56,.294*side,1.646),{1.02,y*.60+.093*side,1.375},.017,tack);
            for(int front=0;front<2;++front) {
                const Step s=walking?step(phase+(side>0?.5:0)+front*.25):Step{.047*side,0};
                const double lateral=.211*side;
                const double xf=Lead+(front?.569:-.572)+s.reach;
                const V foot{xf,y+lateral,deck(x+headingCos*xf)+s.lift};
                const V ankle=foot+V{-.055,0,.194};
                const V knee=p((front?.52:-.704)+s.reach*.48+(front?1.:-.44)*s.lift,
                               lateral,.599+s.lift*.68);
                const V upper=p(front?.499:-.565,lateral,1.293);
                const V elbow=p((front?.375:-.358)+s.reach*.22,lateral,.917+s.lift*.4);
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
        }
    }
}
}
