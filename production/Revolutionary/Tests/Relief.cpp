#include "Domain/Relief.h"
#include "Domain/VillageCodec.h"
#include <cassert>
#include <iostream>

using namespace rev;
namespace {
using relief::Choice;
using relief::Phase;
using relief::Result;
int restores=0;

struct Visit {
    Village village;
    ranging::State patrol;
    relief::State courier;
    scouting::State scouts;
    Visit() {
        assert(village.commission(sawyer::Daniel));
        assert(scouting::prepare(scouts,village));
    }
    void replay() {
        const auto bytes=relief::save(courier);
        const auto saved=village.save();
        Village next;
        ranging::State restored;
        relief::State decoded;
        assert(disk::validVillage(village) && next.load(saved) && saved==next.save());
        assert(ranging::load(restored,next,ranging::save(patrol)));
        assert(relief::load(decoded,next,restored,bytes));
        assert(relief::save(decoded)==bytes);
        assert(relief::position(decoded,decoded.rider).x==relief::position(courier,courier.rider).x);
        assert(relief::position(decoded,decoded.rider).y==relief::position(courier,courier.rider).y);
        assert(!relief::load(decoded,next,patrol,bytes+" ") && relief::save(decoded)==bytes);
        village=std::move(next);
        patrol=std::move(restored);
        courier=decoded;
        ++restores;
    }
    void step(bool nearby=false) {
        village.step();
        ranging::step(patrol,village);
        relief::step(courier,patrol,village,nearby);
        assert(ranging::valid(patrol,village) && relief::valid(courier,village,patrol));
        if(village.ticks%113==0)replay();
    }
    void wait(Phase phase) {
        for(int i=0;i<4000 && courier.phase!=phase;++i)step();
        assert(courier.phase==phase);
        replay();
    }
    bool answer(Choice choice) {return relief::answer(courier,village,scouts,choice);}
    void battleOver() {
        for(int i=0;i<=ranging::Last && patrol.fight.active();++i)step();
        assert(!patrol.fight.active());
        replay();
    }
};

void routeAndDispatch() {
    Visit a;
    auto& s=a.courier;
    auto& v=a.village;
    auto& p=a.patrol;
    assert(!a.answer(Choice::Send));
    a.wait(Phase::Riding);
    const int rider=s.rider;
    assert(rider && rider==p.rider && rider!=sawyer::Daniel && relief::away(s,rider));
    assert(relief::moving(s) && relief::speed(s)>6. && !a.answer(Choice::Send));
    Point at=ranging::station(p);
    while(s.phase==Phase::Riding) {
        const auto here=relief::position(s,rider);
        assert(march::distance(at,here)<=6.25/Hz+1e-8);
        const Point dir=relief::heading(s);
        assert(std::abs(march::distance(dir,{})-1.)<1e-9);
        at=here;
        a.step();
    }
    assert(s.phase==Phase::Waiting && !relief::moving(s));
    assert(!march::distance(relief::position(s,rider),ranging::Hitch));
    assert(march::distance(ranging::Hitch,Depot)>3. && march::distance(ranging::Hitch,Depot)<5.);
    assert(v.message.find(v.find(rider)->name)!=std::string::npos);
    v.paused=true;
    const auto hold=relief::save(s);
    for(int i=0;i<20;++i)a.step();
    assert(hold==relief::save(s));
    a.replay();
    const auto candidates=relief::reserves(v,a.scouts);
    const auto before=v.town;
    const int count=v.count(),ammo=v.pack.ammunition;
    const int travel=relief::eta(s);
    assert(a.answer(Choice::Send) && !a.answer(Choice::Send) && !a.answer(Choice::Decline));
    assert(v.count()==count-2 && v.town.food==before.food-4 && v.town.ammunition==before.ammunition-24);
    assert(s.cargo==24+ammo-v.pack.ammunition && candidates==s.guards);
    for(int id:s.guards) {
        assert(relief::away(s,id) && !scouting::contains(a.scouts,id));
        assert(v.find(id)->force==sawyer::Daniel && !v.find(id)->issuedAmmo);
    }
    a.replay();
    v.paused=false;
    for(int n=travel;n>1;--n) {
        assert(!p.relieved && relief::eta(s)==n && p.rider==rider);
        a.step();
    }
    assert(relief::eta(s)==1);
    for(int i=0;i<5;++i) {
        auto bad=s;
        if(!i)bad.cargo--;
        if(i==1)bad.guards[1]=rider;
        if(i==2)bad.progress++;
        if(i==3)bad.rider=1;
        if(i==4)bad.phase=Phase::Waiting;
        const auto beforeLoad=relief::save(s);
        assert(!relief::load(s,v,p,relief::save(bad)) && beforeLoad==relief::save(s));
    }
    const int carried=s.cargo;
    const auto old=v.forces.front().stores;
    a.step();
    assert(v.forces.front().stores.ammunition==old.ammunition+carried);
    assert(!s.cargo && !p.rider && p.relieved && p.ids.size()==9 && s.result==Result::Relieved);
    assert(!relief::away(s,rider));
    for(int id:s.guards)assert(!relief::away(s,id) && std::count(p.ids.begin(),p.ids.end(),id)==1);
    assert(!a.answer(Choice::Send));
    a.replay();
    a.battleOver();
    assert(p.fight.outcome==skirmish::Outcome::Held);
    for(int i=0;i<8000 && p.sortie<3;++i)a.step();
    assert(p.sortie==3 && s.phase==Phase::Idle);
}

void late() {
    Visit a;
    auto& s=a.courier;
    auto& p=a.patrol;
    auto& v=a.village;
    a.wait(Phase::Waiting);
    while(ranging::remaining(p)>4*Hz)a.step();
    assert(a.answer(Choice::Send));
    const int cargo=s.cargo;
    a.battleOver();
    assert(s.result==Result::Late && !p.relieved && s.phase==Phase::Returning);
    assert(s.progress>0 && !a.answer(Choice::Send));
    const auto ammo=v.forces.front().stores.ammunition;
    while(s.progress)a.step();
    assert(s.cargo==cargo && v.forces.front().stores.ammunition==ammo && relief::away(s,s.rider));
    a.wait(Phase::Done);
    assert(!s.cargo && !p.rider && v.forces.front().stores.ammunition==ammo+cargo);
    for(int id:s.guards)assert(v.find(id)->force==sawyer::Daniel && !relief::away(s,id));
    a.step();
    assert(v.forces.front().stores.ammunition==ammo+cargo);
}

void otherAnswers() {
    Visit seed;
    seed.wait(Phase::Waiting);
    for(int n=0;n<4;++n) {
        auto a=seed;
        const int count=a.village.count();
        if(n)assert(a.answer(n==1?Choice::Decline:Choice::Lead));
        for(int i=0;i<7*Hz;++i)a.step();
        assert(!a.patrol.relieved);
        if(n==3)a.step(true);
        a.battleOver();
        const Result expected[]={Result::Unanswered,Result::Declined,Result::Late,Result::Led};
        assert(a.courier.result==expected[n] && a.patrol.relieved==(n==3));
        assert((a.patrol.fight.outcome==skirmish::Outcome::Held)==(n==3));
        assert(a.village.count()==count);
        a.wait(Phase::Done);
        assert(!a.answer(Choice::Lead));
    }
    Visit recall;
    recall.wait(Phase::Riding);
    recall.village.forces.front().stores.food=0;
    recall.step();
    assert(recall.courier.phase==Phase::Returning && !recall.answer(Choice::Send));
    recall.wait(Phase::Done);
    Visit flank;
    flank.wait(Phase::Riding);
    flank.patrol.fight.shots=flank.patrol.fight.hits=flank.patrol.helped=1;
    skirmish::stop(flank.patrol.fight.enemies[1],skirmish::Status::Down);
    flank.step();
    assert(flank.courier.result==Result::Led && !flank.answer(Choice::Send));
    flank.battleOver();
}
void refused() {
    Visit seed;
    seed.wait(Phase::Waiting);
    for(int n=0;n<5;++n) {
        auto a=seed;
        auto& v=a.village;
        if(n==0)v.town.food=3;
        if(n==1)v.town.ammunition=23;
        if(n==2)for(auto& m:v.people)if(company::personal(m))m.health=1;
        if(n==3)v.defense=Defense::Approaching;
        if(n==4)while(v.people.size()<40) {
            auto extra=company::makeMember(company::nextId(v),false,Depot);
            extra.force=sawyer::Daniel;
            v.people.push_back(extra);
        }
        const auto stock=v.town;
        assert(!a.answer(Choice::Send) && a.courier.phase==Phase::Waiting);
        assert(stock.food==v.town.food && stock.ammunition==v.town.ammunition);
        assert(a.answer(Choice::Lead));
    }
}
} // namespace
int main() {
    routeAndDispatch();
    late();
    otherAnswers();
    refused();
    std::cout<<"Relief passed "<<restores<<" restores, timely and late arrivals, refusal, silence and personal aid.\n";
}
