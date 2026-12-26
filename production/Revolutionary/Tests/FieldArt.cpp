#include "Characters/FieldArt.h"
#include "Characters/RoadCast.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
namespace art=rev::cast::field;
namespace {
void valid(art::Part p) {
    for(double v:{p.x,p.y,p.z,p.w,p.d,p.h,p.pitch,p.yaw,p.roll})assert(std::isfinite(v));
    assert(p.w>0. && p.d>0. && p.h>0. && p.tint && p.tint<=0xffffff);
}
void stores() {
    for(bool inField:{false,true})for(int grade:{0,1,2}) {
        std::vector<art::Part> parts;
        art::cache([&](auto p) {valid(p);parts.push_back(p);},grade,inField);
        if(!grade) {assert(parts.empty());continue;}
        // The renderer uses the first plank as a stable anchor after load.
        assert(parts.front().x==(grade==1?0.:-.556));
        assert(parts.front().y==(inField?-1.:0.));
        int east=0,west=0,clasps=0;
        for(auto p:parts) {
            if(p.tint==art::Brass)++clasps;
            if(std::abs(p.x)>2.) {
                assert(inField && std::abs(p.x)<2.9);
                if(p.shape==art::Round && p.h>2.6 && p.roll==90.)
                    ++(p.x>0?east:west);
            } else {
                assert(std::abs(p.x)<1.2);
                if(inField)assert(p.y<-.6);
            }
        }
        assert(east==(inField?3:0) && west==east && clasps==2*grade);
        assert(parts.size()<130);
    }
    int beds=0,flag=0;
    art::clinic([&](auto p) {
        valid(p);
        assert(std::abs(p.x)<=2. && std::abs(p.y)<=1.6);
        if(p.shape==art::Oval && p.tint!=art::Brass)++beds;
        if(p.tint==0x395b4c && p.z>3.)++flag;
    });
    assert(beds==2 && flag==1);
}
void rearGuard() {
    using namespace rev;
    Story s;
    s.people[7].loyalty=76;
    assert(s.commission(8));
    s.step();
    auto& patrol=s.rangingPatrol;
    if(patrol.ids.empty())ranging::step(patrol,s);
    assert(patrol.ids.size()>=4);
    patrol.phase=ranging::Phase::Return;
    patrol.fight.outcome=skirmish::Outcome::Held;
    patrol.fight.round=patrol.sortie;
    patrol.stride=ranging::detail::duration(patrol);
    s.party.active=true;
    s.party.ids={1,2};
    s.officer=1;
    auto& stand=s.counterattack;
    assert(counter::start(stand,s,s.party,patrol));
    auto line=cast::road::sample(s);
    assert(line.engaged && line.count==int(patrol.ids.size())+counter::Strength);
    for(int i=1;i<=counter::Strength;++i) {
        const auto* red=line.find(cast::road::CounterBase+i);
        assert(red && red->roaming && red->british());
        assert((red->foot.x<stand.centre.x)==(i<=3));
    }
    for(int i=0;i<counter::Salvo;++i)counter::step(stand,s,s.party,patrol);
    assert(stand.alliedFlash && stand.alliedShots==3);
    line=cast::road::sample(s);
    std::set<int> keys;
    int firing=0;
    for(int i=0;i<line.count;++i) {
        const auto& row=line.ranks[i];
        assert(keys.insert(row.key).second);
        if(row.british() || !row.flash)continue;
        ++firing;
        assert(row.roaming && row.raised==1. && row.flash==stand.alliedFlash);
        assert(row.aim.x==stand.alliedAim.x && row.aim.y==stand.alliedAim.y);
    }
    assert(firing==3);
    assert(line.count==int(patrol.ids.size())+counter::Strength-1);
}
void firing() {
    for(int duration:{5,6,7}) {
        std::array<art::Part,6> layout{};
        for(int remaining=duration;remaining>=0;--remaining) {
            std::size_t i=0;
            int active=0;
            art::powder([&](auto p,bool show) {
                valid(p);
                assert(i<layout.size());
                if(remaining==duration)layout[i]=p;
                assert(layout[i].shape==p.shape && layout[i].tint==p.tint);
                if(show)++active;
                if(!i)assert(p.shape==art::Form::Cone && show==(remaining>=duration-1));
                ++i;
            },remaining,duration,8);
            assert(remaining?active>=3:active==0);
            assert(i==layout.size());
        }
    }
}
}
int main() {
    stores();firing();rearGuard();
    std::set<int> dyes;
    for(int id=1;id<=9;++id) {
        const auto swatch=art::dye(id);
        assert(swatch>=3 && swatch<=13 && swatch!=4 && swatch!=5);
        dyes.insert(swatch);
    }
    assert(dyes.size()==9);
    std::puts("FieldArt PASS: nine dyes, firing clocks, captured cargo, log cover, clinic.");
}
