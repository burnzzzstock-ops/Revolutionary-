#pragma once
#include "DraftMotion.h"
#include "WorkMotion.h"

// Rider space is in metres with the horse's back beneath the origin.
// The mount, reins, boots and hands come from one deterministic sample.
namespace rev::cast::courier {
using draft::V;
struct Seat {
    V root;
    craft::Hands hands;
};
inline V boot(double side) {return {.025,.451*side,.290};}
inline craft::V palm(double side) {return {.405,.168*side,1.143};}

// Keep each hoof fixed during stance on a straight run. Change from a
// diagonal trot with the escort to a three-beat canter when riding alone.
inline V hoof(double cycle,double stride,double side,int front,bool canter) {
    const double offset=canter?(front?(side<0.?.50:.25):(side<0.?0.:.50)):
        ((side<0.)!=bool(front)?.5:0.);
    const double phase=cycle+offset-std::floor(cycle+offset);
    const double stance=canter?.305:.435;
    const double u=std::max(0.,phase-stance)/(1.-stance);
    const double reach=stride*(stance*.5-std::min(stance,phase)+stance*u*u*(3.-2.*u));
    return {(front?.569:-.572)+reach,.211*side,stride*.076*std::sin(3.141592653589793*u)};
}

template<class Emit>
Seat sample(int tick,double speed,Emit emit) {
    constexpr unsigned coat=0x99432a,blue=0x135271,gold=0xf1bc57,leather=0x552b18,brass=0xc49950;
    const bool canter=speed>4.5, moving=speed>0.;
    const double seconds=tick/double(Hz);
    const double pace=canter?2.25:1.8;
    const double cycle=seconds*pace;
    const double breath=std::sin(seconds*1.86+2.7);
    const double wave=cycle*6.283185307179586;
    const double bob=moving?(canter?.047*std::cos(wave-.5):.026*std::cos(2.*wave)):.007*breath;
    const double nod=moving?.047*std::sin(wave-.5):.024*std::sin(seconds*1.1);
    const double sway=moving?.018*std::sin(wave):.006*breath;
    const auto p=[&](double x,double y,double z){return V{x,y+sway,z+bob};};
    const auto head=[&](double x,double y,double z){return p(x-.5*nod,y,z+nod);};
    const auto hair=[&](V v){
        if(moving)v=v+V{-.38*(1.55-v.z),0.,.14*(1.55-v.z)};
        return v;
    };
    draft::body(emit,1,coat,seconds,breath,bob,p,head,hair);
    const auto beam=[&](V a,V b,double width,double depth,unsigned tint,draft::Shape form=draft::Shape::Block) {
        emit(draft::Part{form,tint,a,b,width,depth});
    };
    const auto bar=[&](V a,V b,double d,unsigned tint){beam(a,b,d,d,tint,draft::Shape::Bar);};
    beam(p(-.49,0.,1.645),p(.29,0.,1.645),.58,.17,blue,draft::Shape::Oval);
    beam(p(-.42,0.,1.712),p(.225,0.,1.712),.47,.123,leather,draft::Shape::Oval);
    bar(p(-.51,-.30,1.755),p(-.51,.30,1.755),.153,0xe4cb9e);
    Seat seat;
    seat.root=p(-.09,0.,.898);
    seat.hands.left=palm(-1.);
    seat.hands.right=palm(1.);
    seat.hands.tip={1.,0.,1.};
    seat.hands.tail={0.,0.,1.2};
    seat.hands.bend=moving?(canter?18.:10.)+1.9*std::sin(wave):4.;
    seat.hands.nod=-.45*seat.hands.bend;
    for(double side:{-1.,1.}) {
        const auto at=[&](double x,double y,double z){return p(x,y*side,z);};
        const V bit=draft::bridle(emit,1,coat,seconds,breath,side,head);
        const auto grip=palm(side);
        const std::array<V,4> controls={bit,head(.977,.249*side,1.619),
            at(.642,.247,1.876),seat.root+V{grip.x,grip.y,grip.z}};
        V prev=bit;
        for(int i=1;i<=draft::ReinSegments;++i) {
            const auto next=draft::reinPoint(controls,3.*i/draft::ReinSegments);
            bar(prev,next,.018,leather);
            prev=next;
        }
        // A rolled blanket, blue saddlecloth, courier's leather pouch
        // and a folded letter closed with a single red wax seal.
        bar(at(-.51,.19,1.753),at(-.51,.23,1.753),.16,leather);
        beam(at(-.13,.326,1.32),at(-.13,.164,1.67),.077,.95,blue);
        beam(at(-.13,.402,1.108),at(-.13,.38,1.464),.045,.95,blue);
        beam(at(-.13,.428,1.125),at(-.13,.425,1.16),.012,.95,gold);
        beam(at(-.386,.424,1.19),at(-.386,.405,1.475),.115,.328,leather);
        beam(at(-.386,.487,1.285),at(-.386,.476,1.43),.022,.22,0xf9e9bf);
        bar(at(-.386,.495,1.355),at(-.386,.51,1.355),.049,0xb12a1f);
        // Stirrups are attached to the leather, not the animated feet.
        const V iron=seat.root+boot(side)+V{.11,0.,-.078};
        bar(at(.02,.24,1.66),at(.103,.414,1.47),.035,leather);
        for(double edge:{-1.,1.})
            bar(at(.103,.414,1.47),iron+V{0.,.078*edge,0.},.023,brass);
        bar(iron-V{0.,.078,0.},iron+V{0.,.078,0.},.027,brass);
        for(int front=0;front<2;++front) {
            const V foot=hoof(cycle,speed/pace,side,front,canter);
            draft::leg(emit,1,coat,side,front,foot,foot.z,p);
        }
    }
    return seat;
}
} // namespace rev::cast::courier
