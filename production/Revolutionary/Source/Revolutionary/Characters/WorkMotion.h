#pragma once
#include "WorkPaths.h"
#include <algorithm>

// A single sample describes both the grip targets and the things being held.
// Worker space is metres, X forward, Y to the right, feet at ground height.
namespace rev::craft {
struct V {
    double x=0,y=0,z=0;
    V operator+(V b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(double f) const {return {x*f,y*f,z*f};}
};
inline double length(V p) {return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
inline double smooth(double u) {
    u=std::clamp(u,0.,1.);
    return u*u*(3.-2.*u);
}
struct Cue {
    Kind job=Kind::House;
    double phase=0,weight=0;
    bool equipped() const {return job!=Kind::House;}
    bool active() const {return equipped() && weight>0.;}
};
// Stops belong to the route rather than the frame rate. Named residents stay
// at a saved station, so take short individual breaks between repeated sets.
inline Cue atBench(Kind kind,int id,int elapsed,int duration) {
    if(kind==Kind::House || elapsed<0 || elapsed>=duration)return {};
    const int strokes=kind==Kind::Farm?2:kind==Kind::Lumber?3:4;
    const int work=duration-20;
    if(work<=0 || elapsed<=14 || elapsed>=duration-6)return {};
    const double u=(elapsed-14)/double(work);
    return {kind,std::fmod(strokes*u,1.),smooth((elapsed-14)/6.)*smooth((duration-6-elapsed)/6.)*
        (.975+.025*((id%5)/4.))};
}
inline Cue station(Kind kind,int id,int tick) {
    const int period=119+(id*11)%19;
    const int t=(tick%period+id*17)%period;
    const auto stroke=atBench(kind,id,t,period);
    // Phase zero is the shared endpoint of every tool's stroke. Hold that
    // point while straightening the spine. No bench disappears between sets.
    return stroke.active()?stroke:Cue{kind,0.,0.};
}
// Bed ends face back into the furrow. Other stops face down their own
// lane, never across the next worker's place or through a wall.
inline double facing(const cast::WorkPose& pose,Kind,int id) {
    if(pose.stop<0)return pose.yaw;
    const double turn=smooth(pose.stop/13.);
    const double side=id%2?1.:-1.;
    // Stay parallel to the planting rows through the entire rake stroke.
    // Turning at the end of the path takes place before picking up a tool.
    return pose.yaw+side*180.*turn;
}
struct Hands {
    V left,right,tip,tail;
    double bend=0,twist=0,nod=0;
};
inline Hands sample(const Cue& cue) {
    constexpr double tau=6.283185307179586;
    const double t=cue.phase, c=std::cos(tau*t), s=std::sin(tau*t);
    Hands h;
    if(cue.job==Kind::Farm) {
        // Pull the teeth towards the toes, then lift before pushing out.
        const double air=std::max(0.,-s);
        h.tip={.841+.181*c,-.094,.057+.142*air*air};
        h.tail={.203+.071*c,.113,1.262+.048*air};
        h.tail=h.tip+(h.tail-h.tip)*(1.365/length(h.tail-h.tip));
        h.left=h.tail+(h.tip-h.tail)*.288;
        h.right=h.tail+(h.tip-h.tail)*.114;
        h.bend=24.+5.*c-2.*air;
        h.twist=5.*s;
    } else if(cue.job==Kind::Lumber) {
        // A smoothing plane travels over the grain and skims back unloaded.
        const double lift=.028*std::max(0.,-s);
        h.tip={.408-.104*c,0,.914+lift};
        h.tail=h.tip-V{.19,0,0};
        h.left=h.tip+V{.035,-.043,.075};
        h.right=h.tail+V{.052,.042,.102};
        h.bend=18.-5.*c;h.twist=-4.*s;
    } else if(cue.job==Kind::Workshop) {
        // A short lift, a faster tap and a little wrist rebound. The other
        // palm remains on the far end of the board throughout the stroke.
        const double lift=t<.68?smooth(t/.68):1.-smooth((t-.68)/.32);
        const double angle=1.06*lift-.22;
        h.left={.374,-.123,.967};
        h.right={.327-.053*lift,.128,1.033+.155*lift};
        const V axis{std::cos(angle),0,std::sin(angle)};
        h.tip=h.right+axis*.197;h.tail=h.right-axis*.075;
        h.bend=17.-6.*lift;h.twist=4.*lift;
    }
    h.nod=3.+2.*s;
    return h;
}

// Emit a small shared palette of solids. The renderer batches by tint and
// primitive, independent of the number of people on shift.
enum class Form { Timber, Round };
struct Piece { V a,b; double depth,width; unsigned tint; Form shape; };
template<class Emit>
void pieces(const Cue& cue,const Hands& h,Emit emit) {
    if(!cue.equipped())return;
    constexpr unsigned ash=0xb68049,heart=0x734429,end=0xd6aa6a,iron=0x4b514d;
    auto beam=[&](V a,V b,double d,double w,unsigned tint,Form form=Form::Timber) {
        emit(Piece{a,b,d,w,tint,form});
    };
    if(cue.job==Kind::Farm) {
        beam(h.tail,h.tip,.036,.036,ash,Form::Round);
        beam(h.tip-V{0,.173,0},h.tip+V{0,.173,0},.043,.049,heart);
        for(int j=-3;j<=3;++j) {
            const auto p=h.tip+V{0,j*.048,0};
            beam(p,p+V{-.018,0,-.055},.014,.014,end);
        }
        return;
    }
    if(cue.job==Kind::Lumber) {
        for(double x:{.255,.505}){
            for(double side:{-1.,1.})
                beam({x,.165*side,0},{x,.058*side,.795},.063,.064,heart);
            beam({x,-.169,.764},{x,.169,.764},.068,.077,ash);
        }
        beam({.118,0,.842},{.678,0,.842},.084,.173,end);
        beam(h.tail,h.tip+V{.077,0,0},.059,.109,heart);
        beam(h.tail+V{.025,0,0},h.right+V{.015,0,.015},.047,.046,ash,Form::Round);
        beam(h.tip,h.left+V{0,0,.022},.051,.051,ash,Form::Round);
        beam(h.tip-V{.075,0,-.022},h.tip+V{-.114,0,.091},.019,.079,iron);
        return;
    }
    beam({.431,0,0},{.431,0,.843},.394,.394,heart,Form::Round);
    beam({.431,0,.843},{.431,0,.877},.383,.383,end,Form::Round);
    beam({.431,0,.742},{.431,0,.784},.403,.403,iron,Form::Round);
    beam({.432,-.259,.904},{.432,.261,.904},.054,.235,ash);
    beam(h.tail,h.tip,.036,.036,heart,Form::Round);
    const V axis=h.tip-h.right;
    const V across=V{-axis.z,0,axis.x}*(.061/.197);
    beam(h.tip-across,h.tip+across,.082,.091,end);
}
} // namespace rev::craft
