#include "Domain/WatchTrail.h"
#include <cassert>
#include <iostream>

using namespace rev;
using trail::Phase;
namespace {
void walkTo(Village& village,int number) {
    const Point destination=trail::Sites[number].pos;
    for(int i=0;i<60;++i) {
        const auto pos=village.find(village.officer)->pos;
        const double dx=destination.x-pos.x,dy=destination.y-pos.y;
        const double length=std::hypot(dx,dy);
        if(length<.01)return;
        const double ratio=std::min(1.,1./length);
        assert(village.walk({dx*ratio,dy*ratio}));
        village.step();
    }
    assert(false);
}
void resume(Village& v,trail::State& s) {
    Village restored;
    trail::State decoded;
    assert(restored.load(v.save()));
    assert(trail::decode(decoded,restored,trail::encode(s)));
    assert(trail::encode(decoded)==trail::encode(s));
    v=restored;s=decoded;
}
void run(bool family,Phase ending) {
    Village v;
    trail::State s;
    const auto initial=v.save();
    assert(!trail::interact(s,v,Phase::Before).empty() && v.save()==initial);
    assert(v.control(1));
    assert(trail::interact(s,v,Phase::Before,true).find("Isaac Ward")!=std::string::npos);
    const auto before=trail::encode(s);
    v.paused=true;
    trail::interact(s,v,Phase::Before);
    assert(before==trail::encode(s));
    v.paused=false;
    v.pack.food=3;
    trail::interact(s,v,Phase::Before);
    assert(before==trail::encode(s) && v.pack.food==3);
    v.pack.food=36;
    trail::interact(s,v,Phase::Before);
    assert(s.found==1 && v.pack.food==32 && trail::carried(s)==4);
    trail::interact(s,v,Phase::Fight);
    assert(s.found==1 && v.pack.food==32 && s.guide==2);
    resume(v,s);
    walkTo(v,1);
    trail::interact(s,v,Phase::Before);
    assert(s.found==3);
    resume(v,s);
    walkTo(v,2);
    trail::interact(s,v,Phase::Before,!family);
    assert(s.choice==(family?1:2) && s.found==7);
    assert(v.support==(family?70:65) && v.find(2)->loyalty==(family?90:84));
    resume(v,s);
    walkTo(v,3);
    assert(company::setHealth(v,1,62));
    trail::interact(s,v,Phase::Before);
    assert(!s.ending && v.find(1)->health==62);
    trail::interact(s,v,Phase::Fight);
    assert(!s.ending && v.find(1)->health==(family?62:87));
    assert(s.aid==(family?0:1) && !trail::carried(s));
    resume(v,s);
    trail::interact(s,v,ending);
    const auto done=v.save();
    assert(s.found==15 && s.ending==(ending==Phase::Won?1:2));
    trail::interact(s,v,ending);
    assert(v.save()==done);
    resume(v,s);
    const auto saved=trail::encode(s);
    for(const auto& bad:{"","T2 2 15 1 0 1 0","T1 2 4 0 0 0 1","T1 2 7 2 0 0 0",
                         "T1 2 7 1 1 0 0","T1 2 7 2 80 0 0","T1 2 1 0 0 0 80",
                         "T1 8 15 1 0 2 0 ","T1 9 0 0 0 0 0","T1 1 3 0 0 1 0"}) {
        assert(!trail::decode(s,v,bad) && saved==trail::encode(s));
    }
}
}
int main() {
    for(bool family:{true,false})for(auto result:{Phase::Won,Phase::Lost})run(family,result);
    Village v;
    trail::State s;
    assert(v.control(1));
    for(int expected:{2,8,4,11,12,2}) {
        trail::interact(s,v,Phase::Before,true);
        assert(s.guide==expected);
    }
    trail::interact(s,v,Phase::Before);
    assert(company::setHealth(v,1,0) && v.control(2));
    trail::interact(s,v,Phase::Fight);
    assert(s.carrier==2 && v.pack.food==32 && v.find(1)->health==0);
    resume(v,s);
    std::cout<<"WatchTrail passed both choices, both endings, officer loss and save validation.\n";
}
