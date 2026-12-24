#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;
namespace {
int restored=0;
void reload(Story& s) {
    auto bytes=s.save();
    Story copy;
    assert(!bytes.empty() && copy.load(bytes) && copy.save()==bytes);
    assert(copy.westTrail==s.westTrail && copy.leg==s.leg);
    assert(copy.load(bytes) && copy.save()==bytes);
    ++restored;
    s=std::move(copy);
}
void marchTrail(Story& s) {
    for(int n=0;n<1300 && s.leg;++n) {
        const auto leg=s.leg;
        s.step();
        if(leg!=s.leg || n%173==0)reload(s);
    }
    assert(!s.leg);
    s.step(2*Hz);
}
// The rear file used to take a diagonal through the standing reserves.
// Reproduce the exact arrival tick of an eight-person command-only party.
void clearReserve() {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State roll;
    assert(scouting::prepare(roll,s));
    for(int id:{9,10})assert(scouting::toggle(roll,s,id));
    assert(s.leaveBrook(roll));
    auto travel=[&]() {
        for(int n=0;n<1100 && s.leg;++n)s.step();
        assert(!s.leg);s.step(3*Hz);
    };
    s.followTrail(false);
    travel();
    assert(scouting::conceal(s.party,s));
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>16.)s.step();
    for(int n=0;n<710 && s.op.active();++n) {
        if(!s.op.fight.volleyReload)assert(ambush::volley(s.op,s,s.party));
        s.step();
    }
    assert(s.op.captured());
    s.party.hidden=false;s.leg=9;s.rally=s.op.wagon;
    travel();
    assert(s.takePlunder(5));
    s.followTrail(true);
    travel();
    for(int n=0;n<40 && !s.endRaid();++n)s.step(10);
    assert(s.loot.delivered && !s.party.active);
}
void run(bool west) {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State roll;
    assert(scouting::prepare(roll,s) && s.leaveBrook(roll,west));
    assert(!s.sawyerReady());
    s.followTrail(false);
    marchTrail(s);
    assert(march::distance(s.scoutPosition(),s.lookout())<.39);
    assert(s.op.active() && !s.op.revealed && ambush::cover(s.scoutPosition()));
    assert(scouting::conceal(s.party,s));
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>15.)s.step();
    assert(ambush::drilled(s.op,s,s.party));
    assert(ambush::volley(s.op,s,s.party));
    assert(s.op.fight.volleyReload==6*Hz);
    reload(s);
    for(int n=0;n<4 && s.op.active();++n) {
        s.step(s.op.fight.volleyReload+Hz);
        assert(ambush::volley(s.op,s,s.party));
    }
    assert(s.op.captured());
    s.party.hidden=false;s.leg=9;s.rally=s.op.wagon;
    marchTrail(s);
    assert(s.takePlunder(5));
    s.followTrail(true);
    marchTrail(s);
    s.step(6*Hz);
    assert(s.endRaid() && !s.endRaid());
    assert(s.control(0));
    reload(s);
    assert(homefront::speaker(s,s.sorties)==8 && !s.sawyerReady());
    for(int choice:{1,2,3}) {
        Story branch=s;
        assert(homefront::answer(branch,branch.sorties,choice));
        reload(branch);
        assert(!homefront::answer(branch,branch.sorties,choice));
        if(choice!=1)continue;
        assert(branch.sawyerReady());
        const int count=branch.count(),funds=branch.town.funds;
        assert(branch.signSawyer());
        reload(branch);
        assert(!branch.signSawyer() && branch.count()==count-7 && branch.town.funds==funds-57);
        assert(branch.find(8)->force==8 && !branch.forces.empty());
        scouting::State next;
        assert(scouting::prepare(next,branch) && !scouting::contains(next,8));
        branch.step(8*Hz);
        reload(branch);
    }
}
}
int main() {
    clearReserve();run(false);run(true);
    std::cout<<"Passed two bends, delayed volleys, convoy, all depot choices and independent command. "
             <<restored<<" restores.\n";
}
