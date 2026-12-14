#include "Characters/DraftMotion.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
using namespace rev::draft;
int main() {
    std::set<unsigned> groups;
    std::vector<unsigned> layout;
    for(int i=0;i<2*rev::haul::Leg;++i) {
        const double sign=i<rev::haul::Leg?1.:-1.;
        const double x=rev::haul::position(i).x;
        const double next=rev::haul::position((i+1)%(2*rev::haul::Leg)).x;
        assert((next-x)*sign>0);
        int feet=0,contact=0;
        std::vector<unsigned> keys;
        build(x,sign,i,i,true,[&](const Part& p){
            const auto d=p.b-p.a;
            assert(d.x*d.x+d.y*d.y+d.z*d.z>1.e-7 && p.width>0 && p.depth>0);
            for(auto v:{p.a,p.b}) {
                assert(v.x>.9 && v.x<4.6 && v.z>=.014 && v.z<2.32 && std::abs(v.y)<1.17);
            }
            const auto key=(unsigned(p.shape)<<24)|p.rgb;
            groups.insert(key); keys.push_back(key);
            if(p.rgb==0x312820) {
                ++feet;
                const double lift=p.a.z-deck(x+sign*p.a.x);
                assert(lift>=0 && lift<.159 && std::abs(p.a.y)>.24);
                assert(p.a.x>1.79 && p.a.x<4.02);
                contact+=lift<1.e-7;
            }
        });
        assert(feet==8 && contact>=4);
        if(!i) layout=keys;
        assert(keys==layout);
    }
    std::vector<V> first;
    for(int i=0;i<3;++i) {
        unsigned index=0;
        int changed=0;
        build(0,1,i<2?28:33,0,false,[&](const Part& p){
            if(!i) first.push_back(p.a);
            const auto delta=p.a-first[index++];
            changed+=std::abs(delta.z)+std::abs(delta.y)>1.e-7;
            if(p.rgb==0x312820) assert(p.a.z==.015);
        });
        assert((changed>0)==(i==2));
    }
    for(int i=0;i<100;++i) {
        const double t=i*.005;
        assert(std::abs(step(t).reach-step(t+.005).reach-.005*Stride)<1.e-10);
    }
    std::printf("DraftTeam passed both legs, bridge, hoof clearance, stance, idle and freeze. %zu parts, %zu groups\n",layout.size(),groups.size());
}
