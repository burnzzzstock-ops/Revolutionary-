#include "Domain/Story.h"
#include "Domain/Homestead.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d check %d: %s\n",__LINE__,checks,#x);std::exit(1);}}while(false)
struct Memory {
    std::string slots[2];
    disk::Record read(int i)const{return slots[i].empty()?disk::Record{}:disk::unpack(slots[i]);}
    bool write(int i,const std::string& value){slots[i]=value;return true;}
};
static Story ready() {
    Story s;s.orderedMarch=false;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
    CHECK(s.assignResident(73,1));s.step(s.resident(73)->journeyDuration);
    CHECK(s.residentWorking(73));return s;
}
static void check(const Village& s) {
    CHECK(s.validCare() && s.validResidents() && s.validHomestead() && s.validShift());
    std::set<int> ids(s.laborOrder.begin(),s.laborOrder.end());CHECK(ids.size()==136);
    int employed=0;for(int lot=0;lot<int(s.buildings.size());++lot) {
        employed+=s.handsAt(lot);CHECK(s.presentAt(lot)+s.enRouteAt(lot)==s.handsAt(lot));
    }
    CHECK(employed+s.idleWorkers()==s.workers());
    if(s.care.reserved())for(int id:{s.care.worker,s.care.relative}) {
        CHECK(s.careBusy(id) && s.workerLot(id)<0 && !s.residentWorking(id));
        CHECK(std::find(s.laborOrder.begin(),s.laborOrder.begin()+s.workers(),id)==s.laborOrder.begin()+s.workers());
    }
    Village copy;copy.orderedMarch=false;const auto bytes=s.Village::save();CHECK(copy.load(bytes) && copy.save()==bytes);
}
static void replay(Story& s) {
    check(s);const auto bytes=s.save();Story copy;copy.orderedMarch=false;CHECK(copy.load(bytes) && copy.save()==bytes);s=std::move(copy);
}
static void finish(Story& s) {
    for(int tick=0;s.care.active() && tick<10000;++tick) {s.step();if(tick%101==0)replay(s);}
    CHECK(s.care.phase==care::Phase::Complete);replay(s);
}
int main(int argc,char** argv) {
    auto base=ready();const auto old=base.save();
    CHECK(old.find("RV-VILLAGE 7 ")!=std::string::npos);
    for(int n=0;n<3;++n)CHECK(base.careRequestCandidate()==73 && base.careRequestProblem(73).empty());
    CHECK(base.save()==old && base.care.phase==care::Phase::None);
    CHECK(base.requestCare() && base.care.worker==73 && base.care.relative==74);
    CHECK(base.save().find("RV-VILLAGE 8 ")!=std::string::npos);replay(base);
    const auto opened=base.save();CHECK(!base.requestCare() && base.save()==opened);
    Memory memory;disk::StoryJournal<Memory> journal(memory);Story restored;restored.orderedMarch=false;
    CHECK(journal.save(base)==disk::Result::Saved);
    const int workers=base.workers(),support=base.support;const auto town=base.town;

    auto homeCase=base;CHECK(homeCase.chooseCare(care::Choice::Home));
    CHECK(homeCase.workers()==workers-2 && homeCase.town.food==town.food-2 && homeCase.town.funds==town.funds);
    CHECK(homeCase.handsAt(1)==2 && homeCase.presentAt(1)==2 && homeCase.care.remaining==care::HomeTicks);
    CHECK(homeCase.workReport().civilianFood==base.workReport().civilianFood);
    CHECK(!homeCase.enlistResident(73) && !homeCase.enlistResident(74));
    CHECK(!homeCase.assignResident(74,2));replay(homeCase);
    CHECK(journal.save(homeCase)==disk::Result::Saved);
    CHECK(journal.restore(restored,true)==disk::Result::Previous && restored.save()==opened);
    CHECK(journal.restore(restored)==disk::Result::Loaded && restored.save()==homeCase.save());
    const auto once=homeCase.save();CHECK(!homeCase.chooseCare(care::Choice::Home) && homeCase.save()==once);
    homeCase.paused=true;const auto pause=homeCase.save();homeCase.step(1000);CHECK(homeCase.save()==pause);homeCase.paused=false;
    homeCase.step(homeCase.resident(73)->journeyDuration);CHECK(homeCase.care.phase==care::Phase::AtHome);
    CHECK(homeCase.care.remaining==care::HomeTicks);homeCase.step(care::HomeTicks-1);CHECK(homeCase.care.remaining==1);
    replay(homeCase);homeCase.step();CHECK(homeCase.care.phase==care::Phase::Returning && homeCase.workers()==workers);
    CHECK(homeCase.handsAt(1)==3 && homeCase.presentAt(1)==2 && homeCase.enRouteAt(1)==1);
    finish(homeCase);CHECK(homeCase.support==support+3 && homeCase.presentAt(1)==3 && homeCase.residentWorking(73));
    const auto history=homeCase.resident(73)->history.size();homeCase.step(100);CHECK(homeCase.resident(73)->history.size()==history);
    CHECK(!homeCase.requestCare());

    // A return exactly on the economy boundary releases the cover and restores
    // two taxpayers before production, without granting an unwalked work tick.
    for(auto choice:{care::Choice::Home,care::Choice::Cover}) {
        auto aligned=base,probe=base;CHECK(probe.chooseCare(choice));
        const int travel=probe.resident(73)->journeyDuration;
        aligned.step((Hz-(aligned.ticks+travel)%Hz)%Hz);CHECK(aligned.chooseCare(choice));
        aligned.step(travel+care::HomeTicks-1);
        CHECK(aligned.care.phase==care::Phase::AtHome && aligned.care.remaining==1 && aligned.ticks%Hz==Hz-1);
        const auto bytes=aligned.save();const auto forecast=aligned.nextWorkReport();CHECK(aligned.save()==bytes);
        const auto stores=aligned.town;const auto fractions=aligned.carry;aligned.step();
        CHECK(1000LL*(aligned.town.food-stores.food)+aligned.carry.food-fractions.food==forecast.food);
        CHECK(1000LL*(aligned.town.funds-stores.funds)+aligned.carry.funds-fractions.funds==forecast.funds);
        CHECK(forecast.lots[1].assigned==aligned.handsAt(1) && forecast.lots[1].productive==aligned.productiveAt(1));
        CHECK(aligned.presentAt(1)==2 && aligned.enRouteAt(1)==1);replay(aligned);
    }

    auto paid=base;CHECK(paid.careCoverCandidate()==75 && paid.chooseCare(care::Choice::Cover));
    CHECK(paid.care.cover==75 && paid.town.food==town.food-2 && paid.town.funds==town.funds-8);
    CHECK(paid.workerLot(75)==1 && paid.handsAt(1)==3 && paid.presentAt(1)==2 && paid.enRouteAt(1)==1);
    CHECK(paid.resident(73)->journeyLot==-1 && paid.resident(75)->journeyLot==1);replay(paid);
    finish(paid);CHECK(paid.workers()==workers && paid.workerLot(73)==1 && paid.workerLot(75)<0 && paid.handsAt(1)==3);
    CHECK(paid.resident(75)->journeyLot==-1 && paid.resident(75)->history.size()>1);

    auto refusal=base;CHECK(refusal.chooseCare(care::Choice::Refuse));
    CHECK(refusal.workers()==workers && refusal.town.food==town.food && refusal.town.funds==town.funds && refusal.support==support-3);
    CHECK(refusal.residentWorking(73) && refusal.care.phase==care::Phase::Refused);replay(refusal);
    const auto noAgain=refusal.save();CHECK(!refusal.chooseCare(care::Choice::Refuse) && refusal.save()==noAgain);
    auto poor=base;poor.town.food=1;const auto poorSave=poor.save();CHECK(!poor.chooseCare(care::Choice::Home) && poor.save()==poorSave);
    poor=base;poor.town.funds=7;const auto unfunded=poor.save();CHECK(!poor.chooseCare(care::Choice::Cover) && poor.save()==unfunded);

    // The replacement can change jobs. The caregiver can request a new employer.
    auto moved=base;CHECK(moved.chooseCare(care::Choice::Cover));CHECK(moved.assignResident(75,2));
    CHECK(moved.assignResident(73,3) && moved.care.returnLot==3 && moved.workerLot(73)<0);
    CHECK(moved.setStaffing(3,3));finish(moved);
    CHECK(moved.workerLot(75)==2 && moved.workerLot(73)==3);replay(moved);
    auto closed=base;CHECK(closed.chooseCare(care::Choice::Home) && closed.setStaffing(1,0));finish(closed);
    CHECK(closed.workerLot(73)<0 && closed.staffingTarget(1)==0);

    // Existing relief, an active house, local enlistment and care share one register.
    Village mixed=base;CHECK(mixed.reserveHand(0,Duty::Shelter));CHECK(mixed.startHouse({28,15}));
    CHECK(mixed.chooseCare(care::Choice::Cover));check(mixed);
    CHECK(mixed.workReport().civilianFood==3LL*(mixed.workers()+5));
    CHECK(mixed.recruit(true));check(mixed);CHECK(mixed.releaseHand());check(mixed);
    for(int tick=0;tick<4000;++tick){mixed.step();if(tick%97==0)check(mixed);}
    CHECK(!mixed.site.active() && mixed.residents.size()==8 && mixed.care.phase==care::Phase::Complete);check(mixed);

    auto evacuation=base;CHECK(evacuation.chooseCare(care::Choice::Cover));evacuation.step(30);
    const auto at=evacuation.residentPosition(73);evacuation.evacuateCare();
    CHECK(evacuation.care.phase==care::Phase::Evacuated && evacuation.workers()==workers && evacuation.support==support);
    CHECK(std::hypot(at.x-evacuation.residentPosition(73).x,at.y-evacuation.residentPosition(73).y)<1e-9);replay(evacuation);
    evacuation.step(2000);CHECK(evacuation.support==support && !evacuation.requestCare());

    Village defense=base;CHECK(defense.chooseCare(care::Choice::Home));defense.step(11);
    const int walked=defense.resident(73)->journeyElapsed,remaining=defense.care.remaining;
    CHECK(defense.defend());defense.step(45*Hz);
    CHECK(defense.resident(73)->journeyElapsed==walked && defense.care.remaining==remaining);check(defense);
    defense.step();CHECK(defense.resident(73)->journeyElapsed==walked+1);

    // Actual chapter evacuation closes the case, preserves positions and prevents
    // remote choices while the company is in its occupied-village camp.
    auto occupation=base;
    CHECK(occupation.build(Kind::Farm) && occupation.choose(0,0) && occupation.recruit(false));
    CHECK(occupation.choose(1,0) && occupation.choose(2,0));occupation.step(haul::Leg+1);
    CHECK(occupation.choose(3,0));occupation.step(occupation.hold);
    CHECK(occupation.chooseCare(care::Choice::Cover));occupation.step(17);
    const auto beforeEvacuation=occupation.residentPosition(73);
    occupation.enableRecovery();CHECK(occupation.defend() && occupation.retreat(true));
    CHECK(occupation.occupied() && occupation.care.phase==care::Phase::Evacuated && !occupation.careBusy(73));
    CHECK(std::hypot(beforeEvacuation.x-occupation.residentPosition(73).x,beforeEvacuation.y-occupation.residentPosition(73).y)<1e-9);
    const auto occupiedSave=occupation.save();CHECK(!occupation.chooseCare(care::Choice::Home) && !occupation.requestCare());
    CHECK(occupation.save()==occupiedSave);replay(occupation);
    const auto frozenPath=occupation.resident(73)->journeyElapsed;occupation.step(60);
    CHECK(occupation.resident(73)->journeyElapsed==frozenPath);replay(occupation);

    // Reordering, scarcity and failed actions must not duplicate or release care hands.
    Village reordered=base;CHECK(reordered.chooseCare(care::Choice::Cover));
    unsigned random=177514;
    for(int n=0;n<160;++n) {
        random=random*1664525u+1013904223u;
        const auto before=reordered.save();bool result=true;
        switch(random%5) {
        case 0: result=reordered.setStaffing((random>>8)%4,(random>>16)%4);break;
        case 1: result=reordered.assignResident(73+(random>>12)%4,(random>>20)%4);break;
        case 2: result=reordered.recruit(true);break;
        case 3: result=reordered.enlistResident(73+(random>>12)%4);break;
        default: reordered.step(13);break;
        }
        if(!result)CHECK(reordered.save()==before);check(reordered);
    }

    // Exact malformed records are rejected without changing a good destination.
    Village bad=paid,good=paid;bad.care.worker=bad.care.relative;
    const auto goodSave=good.save();CHECK(!good.load(bad.save()) && good.save()==goodSave);
    bad=paid;bad.care.remaining=1;CHECK(!good.load(bad.save()) && good.save()==goodSave);
    bad=base;bad.care.choice=2;CHECK(!good.load(bad.save()) && good.save()==goodSave);
    bad=base;CHECK(bad.chooseCare(care::Choice::Home));
    for(auto& r:bad.residents)if(r.id==73)r.journeyElapsed=r.journeyDuration;
    CHECK(!good.load(bad.save()) && good.save()==goodSave);
    bad.care.phase=care::Phase::AtHome;
    for(auto& r:bad.residents)if(r.id==73)r.journey.clear();
    CHECK(!good.load(bad.save()) && good.save()==goodSave);
    bad=base;CHECK(bad.chooseCare(care::Choice::Home));bad.step(bad.resident(73)->journeyDuration);
    CHECK(bad.care.phase==care::Phase::AtHome);bad.care.remaining=1;
    CHECK(!good.load(bad.save()) && good.save()==goodSave);

    for(int i=1;i<argc;++i) {
        std::ifstream in(argv[i],std::ios::binary);CHECK(bool(in));
        const std::string bytes{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
        const auto raw=disk::unpack(bytes);CHECK(raw.status==disk::Status::Valid);Story oldState;oldState.orderedMarch=false;
        CHECK(disk::StoryCodec{}.decode(raw.body,oldState)==disk::Status::Valid && oldState.care.phase==care::Phase::None);
        replay(oldState);
    }
    std::printf("PASS %d care checks: choices, exact people, journeys, production, register interleaving and saves.\n",checks);
}
