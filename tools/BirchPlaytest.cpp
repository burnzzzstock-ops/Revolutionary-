// Reproduce the timing window in the scouting simulation without rendering.
// Each run follows the selected trail, waits for the HUD range and fires from cover.
// The officer in the last column aims at the leading guard.
#include "Interface/StoryJournal.h"
#include <cassert>
#ifdef NDEBUG
#error This playtest must be built with assertions enabled.
#endif
#include <iostream>
using namespace rev;
namespace {
bool attempt(int people,int metres,int delay,bool personal,bool west) {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State roll;
    assert(scouting::prepare(roll,s));
    if(people>=7)assert(scouting::toggle(roll,s,9));
    if(people>=8)assert(scouting::toggle(roll,s,10));
    assert(s.leaveBrook(roll,west));
    s.followTrail(false);
    for(int n=0;n<1100 && s.leg;++n)s.step();
    s.step(3*Hz);
    assert(!s.leg && s.op.active() && scouting::conceal(s.party,s));
    assert(march::distance(s.scoutPosition(),s.op.wagon)>metres);
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>metres)s.step();
    assert(s.op.active() && !s.op.revealed);
    assert(ambush::drilled(s.op,s,s.party)==(metres<=18));
    auto& f=s.op.fight;
    int nextVolley=0,nextShot=0;
    for(int n=0;s.op.active() && n<ambush::MaxTicks;++n) {
        const int previousShots=f.volleyShots;
        if(personal && f.loaded && n>=nextShot) {
            if(auto* e=skirmish::foremost(f,s.scoutPosition(),50.)) {
                ambush::fire(s.op,s,s.party,e->pos);
                nextShot=n+skirmish::Reload+delay;
            }
        }
        if(!f.volleyReload && n>=nextVolley)ambush::volley(s.op,s,s.party);
        if(f.volleyShots>previousShots)nextVolley=n+f.volleyReload+delay;
        if(personal && !f.loaded && !f.reload)ambush::reload(s.op,s,s.party);
        s.step();
    }
    assert(s.op.captured() || s.op.phase==ambush::Phase::Escaped);
    return s.op.captured();
}
}
int main() {
    std::cout<<"party  range(m)  volleys  volleys+1s  officer+volleys+1s\n";
    for(bool west:{false,true}) {
      std::cout<<(west?"West Hollow\n":"Birch Bend\n");
      for(int people:{6,7,8})for(int metres:{24,20,18,17,16,15,14,12,9}) {
        if(west && metres==24)continue; // The party arrives closer than 24 m.
        std::cout<<people<<"  "<<metres;
        for(int style=0;style<3;++style) {
            const bool won=attempt(people,metres,style?Hz:0,style==2,west);
            if(people==8 || style==2 || (metres>=14 && metres<=17))assert(won);
            if(!west && people==6 && metres>=20 && style<=1)assert(!won);
            std::cout<<"  "<<(won?"captured":"escaped");
        }
        std::cout<<'\n';
      }
    }
}
