#include "Characters/DraftMotion.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace rev::draft;
static double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static double length(V a){return std::sqrt(dot(a,a));}
// Exact closest distance between two finite centreline segments.
static double gap(V a,V b,V c,V d) {
    const V u=b-a,v=d-c,w=a-c;
    const double aa=dot(u,u),bb=dot(u,v),cc=dot(v,v),dd=dot(u,w),ee=dot(v,w),den=aa*cc-bb*bb;
    double sn=den,sd=den,tn=den,td=den;
    if(den<1.e-12){sn=0;sd=1;tn=ee;td=cc;}
    else {sn=bb*ee-cc*dd;tn=aa*ee-bb*dd;if(sn<0){sn=0;tn=ee;td=cc;}else if(sn>sd){sn=sd;tn=ee+bb;td=cc;}}
    if(tn<0){tn=0;if(-dd<0)sn=0;else if(-dd>aa)sn=sd;else{sn=-dd;sd=aa;}}
    else if(tn>td){tn=td;if(-dd+bb<0)sn=0;else if(-dd+bb>aa)sn=sd;else{sn=-dd+bb;sd=aa;}}
    return length(w+u*(std::abs(sn)<1.e-12?0:sn/sd)-v*(std::abs(tn)<1.e-12?0:tn/td));
}
int main() {
    std::set<unsigned> groups;
    std::vector<unsigned> layout;
    double maxSlip=0.,minFoot=100.,maxReach=0.;
    int planted=0;
    for(int i=0;i<Lap;++i) {
        int feet=0,contact=0,grips=0;
        std::vector<unsigned> keys;
        const auto& q=cartPose(i);
        std::vector<V> points;
        build(i,i,1.,[&](const Part& p){
            const auto d=p.b-p.a;
            assert(d.x*d.x+d.y*d.y+d.z*d.z>1.e-7 && p.width>0 && p.depth>0);
            for(auto v:{p.a,p.b}) {
                assert(v.x>.9 && v.x<4.65 && v.z>=-.011 && v.z<2.35 && std::abs(v.y)<1.55);
            }
            const auto key=(unsigned(p.shape)<<24)|p.rgb;
            groups.insert(key); keys.push_back(key);
            if(p.b.x==1.84 && std::abs(p.b.y)==.16 && p.b.z==q.z+1.98) ++grips;
            if(p.shape==Shape::Oval && p.rgb==0x241914 && (p.width==.19 || p.width==.149) && p.b.x<2.1) {
                // Inside tail clears the teamster footboard, including its radius.
                assert(std::abs(p.b.y)-p.width*.5>.25);
            }
            if(p.rgb==0x312820) {
                ++feet;
                const auto at=q.world(p.a.x,p.a.y);
                const double lift=p.a.z-deck(at.x,at.y);
                assert(lift>=-1.e-7 && lift<.159 && std::abs(p.a.y)>.125);
                for(auto v:points) {
                    const auto dv=v-p.a;
                    minFoot=std::min(minFoot,std::sqrt(dv.x*dv.x+dv.y*dv.y+dv.z*dv.z));
                }
                points.push_back(p.a);
                contact+=lift<1.e-7;
            }
        });
        assert(feet==8 && contact>=4 && grips==4);
        if(!i) layout=keys;
        assert(keys==layout);
        for(int n=0;n<2;++n)for(double side:{-1.,1.})for(int front=0;front<2;++front){
            auto a=hoof(i,n,front,side,1.), b=hoof(i+1,n,front,side,1.);
            const auto first=q.world(a.x,a.y),second=cartPose(i+1).world(b.x,b.y);
            maxReach=std::max(maxReach,std::hypot(a.x-Lead-(front?.569:-.572),a.y-(n?Track:-Track)-side*.211));
            if(a.z==deck(first.x,first.y) && b.z==deck(second.x,second.y)){
                ++planted;
                maxSlip=std::max(maxSlip,std::hypot(first.x-second.x,first.y-second.y));
            }
        }
    }
    std::vector<V> first;
    for(int i=0;i<3;++i) {
        unsigned index=0;
        int changed=0;
        build(i<2?28:33,0,0.,[&](const Part& p){
            if(!i) first.push_back(p.a);
            const auto delta=p.a-first[index++];
            changed+=std::abs(delta.z)+std::abs(delta.y)>1.e-7;
            if(p.rgb==0x312820){
                const auto at=cartPose(0).world(p.a.x,p.a.y);
                assert(p.a.z==deck(at.x,at.y));
            }
        });
        assert((changed>0)==(i==2));
    }
    std::printf("Hooves: %d stance intervals, slip %.4f m, min gap %.4f m, longest reach %.3f m\n",planted,maxSlip,minFoot,maxReach);
    std::fflush(stdout);
    assert(minFoot>.19 && maxReach<.60 && maxSlip<.000001 && planted>3000);
    double minShaft=100.,minHoofShaft=100.,minCrossbar=100.,maxReinAngle=0.,maxReinLength=0.,maxApron=0.;
    int poseChecks=0;
    // Both full route legs and movement/stop blends; authoritative positions
    // and hand anchors are checked independently of idle pose time.
    for(int t=0;t<Lap;++t)for(int blendStep=0;blendStep<=20;++blendStep) {
        // Runtime changes Blend by .35 or .20 per tick: the complete .05
        // lattice includes every reachable start/stop interpolation amount.
        const double blend=blendStep*.05;
        const auto& cart=cartPose(t);
        const V poleA{.825,0,cart.z+.506},poleB{3.584,0,cart.z+.79};
        std::vector<Part> reins;
        build(t+177,t,blend,[&](const Part& p){
            if(p.shape==Shape::Bar && p.rgb==0x48281a && p.width==.017)reins.push_back(p);
            if(p.shape==Shape::Bar && (p.width==.096 || p.width==.104 || p.width==.111)) {
                minShaft=std::min(minShaft,gap(p.a,p.b,poleA,poleB)-p.width*.5-.071);
                minCrossbar=std::min(minCrossbar,gap(p.a,p.b,{1.606,-.895,cart.z+.664},{1.606,.895,cart.z+.664})-p.width*.5-.0235);
            }
            if(p.rgb==0x312820) {
                minHoofShaft=std::min(minHoofShaft,gap(p.a,p.b,poleA,poleB)-.1025-.071);
                const auto at=cart.world(p.a.x,p.a.y);
                if(std::abs(at.y)>=2.)maxApron=std::max(maxApron,std::hypot((at.x-(at.x<28?2.2:53.8))*.79,at.y-(at.x<28?2.1:-2.1)));
            }
        });
        assert(reins.size()==4*ReinSegments);
        for(int rope=0;rope<4;++rope) {
            const auto grip=hand(rope/2,cart.z);
            assert(length(reins[(rope+1)*ReinSegments-1].b-grip)==0.);
            for(int k=0;k<ReinSegments;++k) {
                const auto& p=reins[rope*ReinSegments+k];
                const V delta=p.b-p.a;
                maxReinLength=std::max(maxReinLength,length(delta));
                if(k) {
                    const auto& prior=reins[rope*ReinSegments+k-1];
                    assert(length(p.a-prior.b)==0.);
                    const V before=prior.b-prior.a;
                    maxReinAngle=std::max(maxReinAngle,std::acos(std::clamp(dot(delta,before)/(length(delta)*length(before)),-1.,1.)));
                }
            }
        }
        ++poseChecks;
    }
    std::printf("Clearance: lower-leg/shaft %.4f m, hoof/shaft %.4f m, leg/crossbar %.4f m; rein joint %.2f deg, piece %.3f m; apron %.3f m; %d poses\n",minShaft,minHoofShaft,minCrossbar,maxReinAngle/Radians,maxReinLength,maxApron,poseChecks);
    std::fflush(stdout);
    assert(minShaft>.005 && minHoofShaft>.02 && minCrossbar>.02 && maxReinAngle<30.*Radians && maxReinLength<.22);
    // Material apron is solid clay through radius 4.85, including maximum
    // positive noise (.47 m) and the hoof perimeter (.103 m).
    assert(maxApron+.47+.103<4.85);
    std::printf("PASS both legs, harness, driver, deck, stance, idle and freeze. %zu parts, %zu groups\n",layout.size(),groups.size());
}
