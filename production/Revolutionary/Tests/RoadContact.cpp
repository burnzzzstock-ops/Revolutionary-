#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;
namespace {
int checks=0;
void replay(Story& s) {
    const auto body=disk::StoryCodec{}.encode(s);
    Story next;
    assert(!body.empty() && disk::StoryCodec{}.decode(body,next)==disk::Status::Valid);
    assert(next.save()==s.save());
    s=std::move(next);
    ++checks;
}
void journey(Story& s) {
    for(int n=0;n<1250 && s.leg;++n) {
        s.step();
        if(n%41==0)replay(s);
    }
    assert(!s.leg);
    s.step(2*Hz);
}
void broken(const Story& s,const char* tag) {
    auto body=disk::StoryCodec{}.encode(s);
    const auto at=body.find(tag);
    assert(at!=std::string::npos);
    body[at]='?';
    auto old=s;
    assert(disk::StoryCodec{}.decode(body,old)!=disk::Status::Valid && old.save()==s.save());
}
void capture(Story& s) {
    s.followTrail(false);
    journey(s);
    assert(scouting::conceal(s.party,s));
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>15.)s.step();
    for(int j=0;j<4 && s.op.active();++j) {
        if(j)s.step(s.op.fight.volleyReload+Hz);
        assert(ambush::volley(s.op,s,s.party));
    }
    assert(s.op.captured() && !s.pursuit.active());
    s.party.hidden=false;s.leg=9;s.rally=s.op.wagon;
    journey(s);
}
void run(bool west) {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    scouting::State group;
    assert(scouting::prepare(group,s) && s.leaveBrook(group,west));
    assert(!s.supportVolley() && !s.aiding() && !s.roadTarget());
    capture(s);
    assert(s.plundered==0 && s.save().find("BIRCH-1")!=std::string::npos);
    auto light=s;
    assert(light.takePlunder(1) && light.takePlunder(3));
    assert(light.plundered==1 && scouting::conceal(light.party,light));
    light.step(hunt::ShakeTicks-1);
    assert(light.pursuit.active());replay(light);
    light.step();
    assert(!light.pursuit.active());
    replay(light);
    assert(s.takePlunder(5) && s.plundered==1 && s.roadTarget() && skirmish::left(s.fieldFight())==3);
    assert(s.save().find("BIRCH-2")!=std::string::npos);
    s.paused=true;
    const auto frozen=s.save();
    s.step(90);
    assert(frozen==s.save());
    replay(s);
    s.paused=false;
    broken(s,"HUNT1");
    auto defend=s;
    defend.step(defend.fieldFight().volleyReload);
    assert(hunt::volley(defend.pursuit,defend,defend.party));
    replay(defend);
    s.followTrail(true);journey(s);s.step(5*Hz);
    assert(!s.pursuit.active() && s.endRaid() && s.control(0));
    assert(homefront::answer(s,s.sorties,1) && s.signSawyer());
    replay(s);
    scouting::State next;
    assert(scouting::prepare(next,s) && s.leaveBrook(next,!west));
    assert(s.aiding() && s.detachment.ids.size()==7);
    auto approach=s;
    for(int tick=0;tick<=sawyer::First;++tick) {
        const auto clearOfSmithy=[&](Point at){
            return !mill::inside(mill::House{"smithy",15.,-12.,4.1,4.1},at.x,at.y,.75);
        };
        for(int id:approach.detachment.ids)
            assert(clearOfSmithy(sawyer::position(approach.detachment,id)));
        for(const auto& man:approach.detachment.fight.enemies)
            if(man.alive())assert(clearOfSmithy(man.pos));
        approach.step();
    }
    for(int id:s.detachment.ids)assert(!scouting::contains(s.party,id) && s.find(id)->force==8);
    auto away=s;
    away.leg=9;away.rally={1.65,-.5};
    journey(away);
    away.step(2*Hz);
    assert(away.aiding() && away.endRaid());
    away.step(sawyer::Last+1);
    assert(!away.party.active && away.detachment.fight.outcome==skirmish::Outcome::Held);
    replay(away);
    s.followTrail(false);
    s.step(sawyer::First+1);
    replay(s);
    broken(s,"SAWYER1");
    const int loyalty=s.find(8)->loyalty;
    const int rounds=s.pack.ammunition;
    assert(s.supportVolley() && s.detachment.helped==2);
    replay(s);
    assert(s.roadTarget() && s.supportShot(s.roadTarget()->pos));
    assert(s.pack.ammunition==rounds-5);
    replay(s);
    s.step();
    assert(s.detachment.helped==3 && s.detachment.kills==2 && s.detachment.wounds==0);
    assert(s.find(8)->loyalty==loyalty+4 && away.detachment.wounds>s.detachment.wounds);
    assert(away.forces.front().stores.ammunition<s.forces.front().stores.ammunition);
    s.step(2);
    replay(s);
    capture(s);
    assert(s.takePlunder(1) && s.takePlunder(5));
    assert(s.plundered==2 && skirmish::left(s.fieldFight())==4);
    replay(s);
    s.followTrail(true);journey(s);s.step(6*Hz);
    assert(s.endRaid() && s.loot.delivered && !s.endRaid() && !s.pursuit.active());
    replay(s);
}
}
int main() {
    run(false);run(true);
    std::cout<<"Road contact passed "<<checks<<" restores, both trails and consecutive raids.\n";
}
