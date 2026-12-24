#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;

namespace {
int checked=0,restores=0;
void roundTrip(Story& s) {
    const auto bytes=s.save();
    Story restored;
    assert(!bytes.empty() && restored.load(bytes));
    assert(restored.save()==bytes);
    restored.step();
    s.step();
    assert(restored.save()==s.save());
    ++restores;
}
void walk(Story& s) {
    for(int n=0;n<800 && s.leg;++n)s.step();
    assert(!s.leg);
    s.step(60);
}
void escortTrip(bool west,int size,int mode) {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State roll;
    assert(scouting::prepare(roll,s));
    for(int n=6;n<size;++n)assert(scouting::toggle(roll,s,n+3));
    assert(s.leaveBrook(roll,west));
    s.followTrail(false);
    walk(s);
    assert(scouting::conceal(s.party,s));
    const auto signal=west?-23.:-6.;
    while(s.op.active() && s.op.wagon.x<signal)s.step();
    for(int n=0;n<800 && s.op.active();++n) {
        auto& f=s.op.fight;
        if(!f.volleyReload)ambush::volley(s.op,s,s.party);
        if(auto* e=skirmish::foremost(f,s.scoutPosition(),40.);e && f.loaded)
            ambush::fire(s.op,s,s.party,e->pos);
        if(!f.loaded && !f.reload)ambush::reload(s.op,s,s.party);
        s.step();
    }
    assert(s.op.captured());
    if(s.party.hidden)assert(scouting::conceal(s.party,s));
    s.leg=9;
    s.rally=s.op.wagon;
    walk(s);
    assert(s.takePlunder(5));
    s.followTrail(true);
    if(mode==1)company::setHealth(s,11,23);
    for(int tick=0;tick<900 && s.leg;++tick) {
        if(mode==2 && tick==125) {
            assert(s.watchOfficer(Role::Sergeant));
            s.followTrail(true);
        }
        if(mode==3 && tick==90) {
            s.leg=0;
            for(int j=0;j<10;++j) {
                s.scoutWalk({0,.1});
                s.step();
            }
            s.followTrail(true);
        }
        if(tick==70 || tick==168)roundTrip(s);
        else s.step();
        // Check a conservative wheel and harness rectangle in local metres.
        // The officer can move freely while the 3.6 m lead line hangs slack.
        const double angle=s.towYaw*.017453292519943295;
        for(int id:s.party.ids)if(id!=s.officer || march::distance(s.scoutPosition(),s.tow)>3.599999) {
            auto p=s.find(id)->pos;
            const double dx=p.x-s.tow.x,dy=p.y-s.tow.y;
            const double x=dx*std::cos(angle)+dy*std::sin(angle);
            const double y=dy*std::cos(angle)-dx*std::sin(angle);
            assert(x<=-2. || x>=4.8 || std::abs(y)>=1.33);
            ++checked;
        }
    }
    assert(!s.leg && inventory::nearby(s.scoutPosition(),Depot));
    s.step(45);
    assert(s.endRaid() && s.loot.delivered);
    if(mode==1)assert(s.find(11)->health==23);
}
}
int main() {
    for(bool west:{false,true})for(int size:{6,7,8})for(int mode:{0,1,2,3})escortTrip(west,size,mode);
    std::cout<<"Convoy passed 24 deliveries, "<<checked<<" escort positions and "<<restores<<" restores\n";
}
