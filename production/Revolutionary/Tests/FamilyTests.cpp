#include "Family.h"
#include <iostream>
#include <cstdlib>
using namespace rev;
using namespace rev::family;
int checks=0;
#define CHECK(x) do{++checks; if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";std::exit(1);}}while(0)
static Member member(int id) {
    Member p;
    p.id=id;
    if(id==1) p.role=Role::Lieutenant;
    if(id==2) p.role=Role::Sergeant;
    return p;
}
static std::vector<Member> crew(int n=5) {
    std::vector<Member> people;
    for (int i=n;i>0;--i) people.push_back(member(i));
    return people;
}
static bool act(Household& h,Act a,int id,Time value=0) {
    return h.apply(h.next(),{a,id,value});
}
static void replay(Household& h) {
    Household copy;
    CHECK(copy.restore(h.snapshot()));
    CHECK(copy.next()==h.next() && copy.time()==h.time() && copy.control()==h.control());
    CHECK(copy.leader()==h.leader() && copy.holder()==h.holder() && copy.rule()==h.rule());
    CHECK(copy.inField()==h.inField() && copy.slots()==h.slots() && copy.careDemand()==h.careDemand());
    for (int i=Elias;i<=5;++i) {
        auto a=copy.find(i), b=h.find(i);
        CHECK(bool(a)==bool(b));
        if (a) CHECK(a->condition==b->condition && a->role==b->role && a->force==b->force &&
                     a->readyAt==b->readyAt && a->evacuated==b->evacuated && a->working==b->working &&
                     a->cause==b->cause && a->deathAt==b->deathAt);
    }
}
int main() {
    Household h;
    CHECK(h.begin(crew(),Nathaniel));
    CHECK(h.rule()==Rule::Founder && !h.inField() && !h.canControl(Elias));
    CHECK(!act(h,Act::AcceptExposure,Elias));
    CHECK(!act(h,Act::Death,Elias,int(Cause::Encounter)));
    CHECK(!act(h,Act::Incapacitate,Elias,1));
    CHECK(act(h,Act::AcceptExposure,Elias,1));
    CHECK(!act(h,Act::AcceptExposure,Elias,1));
    CHECK(act(h,Act::Recall,Elias));
    CHECK(!act(h,Act::Recall,Elias));
    CHECK(act(h,Act::AcceptExposure,Elias,1));
    replay(h);
    CHECK(act(h,Act::Incapacitate,Elias,300));
    CHECK(h.rule()==Rule::Regent && h.leader()==1 && h.control()==2);
    CHECK(!act(h,Act::AssignWork,1) && !act(h,Act::Control,1) && !act(h,Act::Independent,2,2));
    CHECK(h.careDemand()==1 && !h.inField());
    CHECK(act(h,Act::Evacuate,Elias));
    CHECK(!act(h,Act::LostUnrescued,Elias));
    CHECK(h.advanceTo(299) && h.advanceTo(299) && h.leader()==1 && !h.advanceTo(90));
    replay(h);
    CHECK(h.advanceTo(300) && h.leader()==Elias && h.careDemand()==0 && !h.inField());
    CHECK(act(h,Act::Incapacitate,2,360));
    CHECK(h.control()==1 && h.careDemand()==1 && !h.available(2));
    CHECK(act(h,Act::LostUnrescued,2) && h.slots()==5 && h.careDemand()==0);
    CHECK(!act(h,Act::AssignWork,2) && !act(h,Act::Appoint,2,int(Role::Lieutenant)));
    CHECK(!act(h,Act::Control,2) && !act(h,Act::Independent,2,2));
    CHECK(!act(h,Act::LostUnrescued,2) && !act(h,Act::Evacuate,2));
    replay(h);
    CHECK(act(h,Act::Exchange,2) && h.find(2)->condition==Condition::Wounded);
    CHECK(!act(h,Act::Release,2) && !act(h,Act::LostUnrescued,2));
    CHECK(h.advanceTo(660) && h.canControl(2));
    CHECK(act(h,Act::Incapacitate,1,10) && act(h,Act::LostUnrescued,1));
    CHECK(h.advanceTo(700) && h.find(1)->condition==Condition::Prisoner);
    CHECK(act(h,Act::AcceptExposure,Elias,1));
    CHECK(act(h,Act::Death,Elias,int(Cause::Encounter)) && h.leader()==2 && h.control()==0);
    CHECK(h.rule()==Rule::Successor && h.find(Elias)->deathAt==700);
    CHECK(act(h,Act::Release,1) && h.available(1) && h.leader()==2);
    CHECK(!act(h,Act::Death,Elias,int(Cause::Encounter)));
    replay(h);
    CHECK(h.begin(crew()) && act(h,Act::AssignWork,1));
    CHECK(!act(h,Act::AssignWork,1) && !act(h,Act::Control,1));
    CHECK(act(h,Act::Independent,2,2) && !act(h,Act::Control,2));
    CHECK(act(h,Act::AcceptExposure,Elias,1) && act(h,Act::Incapacitate,Elias,20));
    CHECK(h.rule()==Rule::CouncilOnly && h.slots()==4);
    CHECK(act(h,Act::Appoint,3,int(Role::Sergeant)) && h.leader()==3);
    CHECK(!act(h,Act::Appoint,4,int(Role::Sergeant)));
    CHECK(act(h,Act::FinishWork,1) && h.leader()==1);
    CHECK(h.advanceTo(20) && h.leader()==Elias && h.find(2)->force==2);
    CHECK(act(h,Act::Independent,1,2) && !act(h,Act::Independent,1,2));
    CHECK(act(h,Act::AcceptExposure,Elias,1) && act(h,Act::Death,Elias,int(Cause::Encounter)));
    CHECK(h.leader()==3 && h.find(1)->force==2);
    replay(h);
    CHECK(h.begin(crew(),1));
    CHECK(act(h,Act::Incapacitate,1,200) && act(h,Act::Incapacitate,2,100));
    CHECK(h.control()==0 && act(h,Act::AcceptExposure,Elias,1));
    CHECK(act(h,Act::Death,Elias,int(Cause::Encounter)) && h.rule()==Rule::CouncilOnly);
    Household split;
    CHECK(split.restore(h.snapshot()));
    CHECK(split.advanceTo(100) && split.leader()==2 && split.advanceTo(200));
    CHECK(h.advanceTo(200) && h.leader()==2 && split.leader()==h.leader());
    CHECK(act(h,Act::Incapacitate,2,120) && h.leader()==1);
    CHECK(act(h,Act::Death,2,int(Cause::Complications)) && h.holder()==1);
    replay(h);
    CHECK(h.begin(crew(100)) && h.slots()==100 && !act(h,Act::Enlist,101,1));
    CHECK(act(h,Act::Incapacitate,3,60) && act(h,Act::LostUnrescued,3));
    CHECK(!act(h,Act::Enlist,101,1) && !act(h,Act::Death,3,int(Cause::Encounter)));
    CHECK(act(h,Act::Death,3,int(Cause::Captivity)) && !act(h,Act::Release,3));
    CHECK(!act(h,Act::Enlist,3,1) && act(h,Act::Enlist,101,1));
    CHECK(!h.apply(1,{Act::AssignWork,4,0}) && !h.apply(h.next()+1,{Act::AssignWork,4,0}));
    auto bad=h.snapshot(); bad.history.push_back(bad.history.front());
    CHECK(!h.restore(bad) && h.find(101) && h.find(3)->condition==Condition::Dead);
    bad=h.snapshot(); bad.history[1].at=-1;
    CHECK(!h.restore(bad));
    bad=h.snapshot(); bad.initial.push_back(bad.initial.back());
    CHECK(!h.restore(bad));
    bad=h.snapshot(); bad.history[1].change={Act::Release,3,0};
    CHECK(!h.restore(bad));
    bad=h.snapshot(); bad.version=42;
    CHECK(!h.restore(bad));
    auto legacy=crew(); legacy.back().health=0;
    CHECK(h.begin(legacy) && h.find(1)->cause==Cause::LegacyFallen);
    CHECK(!act(h,Act::Release,1) && !act(h,Act::Control,1));
    CHECK(act(h,Act::AcceptExposure,Elias,1) && act(h,Act::Death,Elias,int(Cause::Encounter)) && h.holder()==2);
    legacy.push_back(member(1));
    CHECK(!h.begin(legacy) && !h.begin(crew(101)) && h.holder()==2);
    replay(h);
    std::cout<<"Family domain: "<<checks<<" checks passed\n";
}
