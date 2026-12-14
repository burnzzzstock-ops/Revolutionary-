#include "Characters/DraftMotion.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace rev::draft;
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
    std::printf("PASS both legs, harness, driver, deck, stance, idle and freeze. %zu parts, %zu groups\n",layout.size(),groups.size());
}
