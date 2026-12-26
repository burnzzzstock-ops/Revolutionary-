#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;
namespace {
using relief::Choice;
using relief::Phase;
using relief::Result;
int restored=0;
void roundTrip(Story& s) {
    Story direct, journal;
    const auto data=s.save();
    const auto body=disk::StoryCodec{}.encode(s);
    if(!direct.load(data) || disk::StoryCodec{}.decode(body,journal)!=disk::Status::Valid) {
        std::cerr<<"Failed at "<<s.ticks<<" phase "<<int(s.courier.phase)<<" outcome "<<int(s.courier.result)
            <<" line "<<int(s.rangingPatrol.phase)<<" elapsed "<<s.rangingPatrol.fight.elapsed
            <<" leg "<<s.leg<<" bytes "<<body.size()<<" valid "<<ranging::valid(s.rangingPatrol,s)
            <<" relief "<<relief::valid(s.courier,s,s.rangingPatrol)<<"\n";
        assert(false);
    }
    assert(journal.save()==data && direct.save()==data);
    s=std::move(journal);
    ++restored;
}
void travel(Story& s,int duration) {
    for(int i=0;i<duration;++i) {
        const auto phase=s.courier.phase;
        s.step();
        if(phase!=s.courier.phase || i%71==0)roundTrip(s);
    }
    roundTrip(s);
}
}
int main() {
    Story s;
    assert(s.commission(8));
    roundTrip(s);
    s.step(5*Hz);
    assert(!s.onWatch && !s.party.active && s.hasRangers());
    const auto leaving=ranging::centre(s.rangingPatrol);
    travel(s,7*Hz);
    assert(march::distance(leaving,ranging::centre(s.rangingPatrol))>5.);
    for(int i=0;i<60*Hz && s.courier.phase!=Phase::Waiting;++i) {
        s.step();
        if(i%19==0)roundTrip(s);
    }
    assert(s.courier.phase==Phase::Waiting && !s.party.active && !s.onWatch);
    assert(s.find(s.courier.rider)->force==8 && !s.answerRider(Choice(99)));
    s.paused=true;
    roundTrip(s);
    auto saved=s.save();
    s.step(20*Hz);
    assert(saved==s.save());
    auto bad=disk::unpack(saved).body;
    bad.replace(8,7,"RIDER-2");
    assert(disk::StoryCodec{}.decode(bad,s)==disk::Status::Unsupported && s.save()==saved);
    bad=disk::unpack(saved).body;
    bad[bad.find("RANGE1")]='?';
    assert(!s.load(disk::pack(1,bad)) && s.save()==saved);
    const int remaining=ranging::remaining(s.rangingPatrol), trip=relief::eta(s.courier);
    assert(remaining>trip);
    for(int choice=0;choice<5;++choice) {
        auto test=s;
        const int stock=test.town.ammunition;
        if(choice==3) {
            test.paused=false;
            travel(test,remaining-trip+1);
        }
        if(choice!=4) {
            assert(test.answerRider(choice==1?Choice::Lead:choice==2?Choice::Decline:Choice::Send));
            const auto once=test.save();
            assert(!test.answerRider(Choice::Send) && once==test.save());
        }
        if(choice==0)assert(test.town.ammunition==stock-relief::Rounds);
        test.paused=false;
        roundTrip(test);
        if(choice==1) {
            assert(test.party.active && test.onWatch && test.reliefTrip && test.leg>=12 && !sawyer::visible(test.detachment));
            travel(test,12*Hz);
            assert(test.courier.result==Result::Led && test.roadTarget() && test.supportVolley());
            roundTrip(test);
        }
        travel(test,remaining+2*Hz);
        const auto expected=choice==0?Result::Relieved:choice==1?Result::Led:choice==2?Result::Declined:
            choice==3?Result::Late:Result::Unanswered;
        assert(test.courier.result==expected);
        assert((test.rangingPatrol.fight.outcome==skirmish::Outcome::Held)==(choice<2));
        if(choice==1) {
            test.followTrail(true);
            travel(test,19*Hz);
            assert(test.endRaid() && !test.reliefTrip);
            auto next=test;
            scouting::State roll;
            assert(scouting::prepare(roll,next) && next.leaveBrook(roll) && !next.reliefTrip);
            next.followTrail(next.reliefTrip);
            travel(next,13*Hz);
            assert(next.op.active() && next.scoutPosition().y< -20.);
        }
        travel(test,75*Hz);
        assert(test.rangingPatrol.sortie>=2 && test.rangingPatrol.route!=s.rangingPatrol.route);
    }
    std::cout<<"PASS independent patrol, depot, aid, refusal, personal volley, timeout, late arrival and regroup across "<<restored<<" restores.\n";
}
