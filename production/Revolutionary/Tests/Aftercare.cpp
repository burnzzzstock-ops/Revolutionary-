#include "Domain/Aftercare.h"
#include "Domain/Homestead.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace rev;
namespace {
using aftercare::Choice;
using aftercare::Phase;
using relief::Result;
int restored=0;

struct Visit {
    Village v;
    ranging::State p;
    relief::State c;
    scouting::State scouts;
    aftercare::State s;
    bool clinic=false;

    explicit Visit(bool build=false) {
        if(build) {
            assert(v.startHouse({-11,-12}));
            v.step(home::Duration);
            assert(v.residents.size()==4);
        }
        assert(v.commission(sawyer::Daniel));
        assert(scouting::prepare(scouts,v));
    }
    void replay() {
        const auto bytes=aftercare::save(s);
        Village next;
        ranging::State patrol;
        relief::State courier;
        aftercare::State room;
        assert(next.load(v.save()));
        assert(ranging::load(patrol,next,ranging::save(p)));
        assert(relief::load(courier,next,patrol,relief::save(c)));
        assert(aftercare::load(room,next,patrol,courier,bytes));
        assert(aftercare::save(room)==bytes && next.save()==v.save());
        s=room;
        v=std::move(next);
        p=std::move(patrol);
        c=courier;
        ++restored;
    }
    void tick(bool nearby=false) {
        v.step();
        ranging::step(p,v);
        relief::step(c,p,v,nearby);
        aftercare::step(s,v,p,c,clinic);
        assert(aftercare::valid(s,v,p,c));
    }
    void home(Result expected) {
        for(int i=0;i<5000 && c.phase!=relief::Phase::Waiting;++i)tick();
        assert(c.phase==relief::Phase::Waiting);
        if(expected==Result::Late)while(ranging::remaining(p)>4*Hz)tick();
        if(expected!=Result::Unanswered)assert(relief::answer(c,v,scouts,
            expected==Result::Led?relief::Choice::Lead:expected==Result::Declined?
            relief::Choice::Decline:relief::Choice::Send));
        for(int i=0;i<5000 && p.phase!=ranging::Phase::Rest;++i)tick(expected==Result::Led);
        assert(c.result==expected && s.response==expected);
        assert(s.phase==Phase::Request && s.remaining==aftercare::RequestTime && s.patient==p.hurt);
        assert(s.host && v.find(s.patient)->force==sawyer::Daniel);
        assert(aftercare::household(s,v).find(v.civilianName(s.host))!=std::string::npos);
        assert(aftercare::reply(s,v).find("surgeon")!=std::string::npos);
        replay();
    }
    void reject(const std::string& bytes) {
        const auto before=aftercare::save(s);
        assert(!aftercare::load(s,v,p,c,bytes) && before==aftercare::save(s));
    }
    void resolve() {
        for(int i=0;i<ranging::RestTime && s.phase!=Phase::Resolved;++i)tick();
        assert(s.phase==Phase::Resolved && !s.remaining);
        replay();
    }
};

void decision() {
    Visit seed;
    seed.replay();
    seed.home(Result::Relieved);
    for(Choice choice:{Choice::Treat,Choice::Provide,Choice::Conserve,Choice::None}) {
        auto a=seed;
        auto& v=a.v;
        auto& s=a.s;
        const int id=s.patient, health=v.find(id)->health, loyalty=v.find(id)->loyalty, support=v.support;
        const auto before=v.town;
        v.paused=true;
        a.tick();
        assert(s.remaining==aftercare::RequestTime);
        if(choice!=Choice::None) {
            assert(!aftercare::option(choice).empty() && aftercare::problem(s,v,choice).empty());
            assert(aftercare::answer(s,v,choice) && !aftercare::answer(s,v,choice));
            auto stale=seed.s;
            assert(!aftercare::answer(stale,v,choice));
            a.reject(aftercare::save(stale));
            assert(v.town.food==before.food-(choice==Choice::Treat?2:choice==Choice::Provide?6:0));
            assert(v.town.funds==before.funds-(choice==Choice::Treat?8:0));
            a.tick();
            assert(s.remaining==aftercare::RecoveryTime);
            a.replay();
        }
        v.paused=false;
        while(s.phase==Phase::Request || s.remaining>1)a.tick();
        assert(s.phase==Phase::Recovering && s.choice==choice && v.find(id)->health==health);
        assert(v.find(id)->loyalty==loyalty && v.support==support);
        const auto unpaid=aftercare::save(s);
        a.replay();
        a.resolve();
        a.reject(unpaid);
        assert(!aftercare::answer(s,v,Choice::Treat));
        const int healed=choice==Choice::Treat?30:choice==Choice::Provide?8:0;
        const int trust=choice==Choice::Treat?4:choice==Choice::Conserve?-2:choice==Choice::None?-3:0;
        assert(v.find(id)->health==std::min(100,health+healed));
        assert(v.find(id)->loyalty==loyalty+trust && v.support==support+(choice==Choice::Provide?3:0));
        const int now=v.find(id)->health;
        while(a.p.rest)a.tick();
        assert(a.p.sortie==2 && s.phase==Phase::Idle && v.find(id)->health==now);
        a.replay();
    }
}

void householdAndRider() {
    std::set<std::string> voices;
    for(auto outcome:{Result::Led,Result::Late,Result::Relieved,Result::Declined,Result::Unanswered}) {
        Visit a(true);
        a.home(outcome);
        auto& s=a.s;
        auto& v=a.v;
        assert(voices.insert(aftercare::voice(s,v)).second);
        assert(v.resident(s.host) && aftercare::household(s,v).find(v.resident(s.host)->family)!=std::string::npos);
        assert(aftercare::answer(s,v,Choice::Conserve));
        a.clinic=true;
        const int before=v.find(s.patient)->health;
        a.resolve();
        assert(v.find(s.patient)->health==std::min(100,before+10));
        assert(v.resident(s.host)->history.back().find(v.find(s.patient)->name)!=std::string::npos);
    }
}
void limits() {
    Visit a;
    a.home(Result::Declined);
    auto& v=a.v;
    auto& s=a.s;
    a.reject(aftercare::save(s)+" ");
    a.reject(aftercare::save({}));
    a.reject("VISIT1 2 23 1 1 7 1 9999");
    for(int i=0;i<6;++i) {
        auto bad=s;
        if(!i)++bad.sortie;
        if(i==1)++bad.patient;
        if(i==2)++bad.host;
        if(i==3)bad.response=Result::Relieved;
        if(i==4)--bad.remaining;
        if(i==5)bad.choice=Choice::Treat;
        a.reject(aftercare::save(bad));
    }
    v.town.food=5;v.town.funds=7;
    assert(!aftercare::answer(s,v,Choice::Treat) && !aftercare::answer(s,v,Choice::Provide));
    assert(v.town.food==5 && v.town.funds==7 && s.phase==Phase::Request);
    v.town.food=1;v.town.funds=8;
    assert(!aftercare::answer(s,v,Choice::Treat));
    v.town.food=6;
    auto occupied=v;
    occupied.defense=Defense::Lost;
    assert(!aftercare::answer(s,occupied,Choice::Treat));
    assert(aftercare::answer(s,v,Choice::Treat));
    assert(!v.town.funds && v.town.food==4);
    auto bad=s;
    bad.choice=Choice::Provide;
    a.reject(aftercare::save(bad));
    assert(company::setHealth(v,s.patient,0));
    a.resolve();
    assert(!v.find(s.patient)->health);
}
void nextWatch() {
    Visit seed;
    seed.home(Result::Declined);
    const int id=seed.s.patient;
    // Two hits leave the volunteer behind fitter reserves. Successful
    // treatment changes the actual lineup selected for Sawyer's next patrol.
    assert(company::setHealth(seed.v,id,66));
    for(auto choice:{Choice::Treat,Choice::Conserve}) {
        auto a=seed;
        while(a.s.remaining>1)a.tick();
        assert(aftercare::answer(a.s,a.v,choice));
        a.resolve();
        assert(a.p.rest==1);
        a.tick();
        assert(a.p.sortie==2 && a.s.phase==Phase::Idle);
        assert(ranging::detail::contains(a.p,id)==(choice==Choice::Treat));
    }
}
}
int main() {
    decision();
    householdAndRider();
    limits();
    nextWatch();
    std::cout<<"Aftercare passed, "<<restored<<" save round trips\n";
}
