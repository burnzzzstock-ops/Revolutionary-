// Reproduce the timing window in the scouting simulation without rendering.
// Each run takes the same trail, waits for the HUD range and fires from cover.
// The officer in the last column aims at the leading guard.
#include "Interface/StoryJournal.h"
#include <cassert>
#ifdef NDEBUG
#error This playtest must be built with assertions enabled.
#endif
#include <iostream>
using namespace rev;
namespace {
bool attempt(int people,int metres,int delay,bool personal) {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State roll;
    assert(scouting::prepare(roll,s));
    if(people>=7)assert(scouting::toggle(roll,s,9));
    if(people>=8)assert(scouting::toggle(roll,s,10));
    assert(s.leaveBrook(roll));
    s.followTrail(false);
    for(int n=0;n<1100 && s.leg;++n)s.step();
    s.step(3*Hz);
    assert(!s.leg && s.op.active() && scouting::conceal(s.party,s));
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>metres)s.step();
    assert(s.op.active() && !s.op.revealed);
    auto& f=s.op.fight;
    int nextVolley=0,nextShot=0;
    for(int n=0;s.op.active() && n<ambush::MaxTicks;++n) {
        if(personal && f.loaded && n>=nextShot) {
            if(auto* e=skirmish::foremost(f,s.scoutPosition(),50.)) {
                ambush::fire(s.op,s,s.party,e->pos);
                nextShot=n+skirmish::Reload+delay;
            }
        }
        if(!f.volleyReload && n>=nextVolley)ambush::volley(s.op,s,s.party);
        if(f.volleyReload==skirmish::VolleyReload)nextVolley=n+skirmish::VolleyReload+delay;
        if(personal && !f.loaded && !f.reload)ambush::reload(s.op,s,s.party);
        s.step();
    }
    assert(s.op.captured() || s.op.phase==ambush::Phase::Escaped);
    return s.op.captured();
}
}
int main() {
    std::cout<<"party  range(m)  volleys  volleys+1s  officer+volleys+1s\n";
    for(int people:{6,7,8})for(int metres:{24,20,18,17,16,15,14,12,9}) {
        std::cout<<people<<"  "<<metres;
        for(int style=0;style<3;++style) {
            const bool won=attempt(people,metres,style?Hz:0,style==2);
            if(people==8 || style==2)assert(won);
            if(people==6 && metres==15 && style==0)assert(won);
            if(people==6 && metres==24 && style==0)assert(!won);
            std::cout<<"  "<<(won?"captured":"escaped");
        }
        std::cout<<'\n';
    }
}
