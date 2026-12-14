#include "GeneralCompany.h"
#include "GeneralSave.h"
#include "Haul.h"
#include "VillageCodec.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::generals;

static int checks = 0;
#define VERIFY(x) do { ++checks; if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while(false)
static Village setup() {
    Village v;
    VERIFY(v.commission(2) && v.count() == 17 && v.forces[0].strategy.force == 2);
    return v;
}
static Report tick(Village& v, Request ask = {}, bool applicant = true) {
    v.ticks += Hz;
    Force& f = v.forces[0];
    Report r = stepCompany(v,f,f.strategy,ask,applicant);
    VERIFY(r.advanced);
    return r;
}
static bool same(Stock a, Stock b) {
    return a.funds==b.funds && a.food==b.food && a.ammunition==b.ammunition &&
           a.arms==b.arms && a.timber==b.timber;
}

static void politics() {
    auto v = setup();
    auto& f = v.forces.front();
    auto& s = f.strategy;
    VERIFY(!bindCommission(v,f,s) && !v.control(2));
    VERIFY(!advance(v,f,s).advanced);
    v.paused = true;
    v.step(Hz*10);
    VERIFY(v.ticks==0 && !stepCompany(v,f,s,{1,Petition::ProtectRoute}).advanced);
    v.paused = false;
    v.people[1].loyalty = 59;
    VERIFY(tick(v,{1,Petition::ProtectRoute}).response==Reply::LowTrust && s.mission==Mission::Patrol);
    v.people[1].loyalty = 60;
    VERIFY(tick(v,{2,Petition::ProtectRoute}).response==Reply::Agreed && s.mission==Mission::GuardRoute);
    VERIFY(tick(v,{2,Petition::ProtectRoute}).response==Reply::None && s.commitment==23);
    VERIFY(!advance(v,f,s).advanced);
    for(int i=4; i<=18; ++i) VERIFY(!tick(v).guarding);
    VERIFY(tick(v).guarding==7 && s.metres==38);
    for(int i=20; i<=26; ++i) VERIFY(tick(v).guarding==7);
    VERIFY(!tick(v).guarding && s.metres==36);
    VERIFY(tick(v,{3,Petition::PatrolRoad}).response==Reply::Agreed);
    v.blocked=true;
    VERIFY(tick(v).guarding==0 && s.mission==Mission::GuardRoute && !s.commitment);
    VERIFY(tick(v,{4,Petition::PatrolRoad}).response==Reply::Danger);
    VERIFY(s.metres==38 && !v.control(2) && v.officer==0 && v.delay==0);
    std::puts("PASS  Patrol, arrival, time-limited agreement, refusal, interruption, replay, pause and control");
}

static void relief() {
    auto v=setup();
    auto& f=v.forces[0];
    auto& s=f.strategy;
    for(int i=0;i<8;++i) tick(v);
    f.stores.food=0;
    auto report=tick(v,{1,Petition::ProtectRoute});
    VERIFY(report.dispatch==Need::Provisions && report.response==Reply::Shortage && s.mission==Mission::Recover);
    auto supply=[&]() {
        return haul::resupply({1,1,Depot,v.town,{1000,2000}},
            {5,1,{double(s.metres),0},f.stores,{40,200}},{10,0}).food;
    };
    VERIFY(!supply());
    for(int i=0;i<7;++i) VERIFY(tick(v).dispatch==Need::None);
    int before=v.town.food;
    VERIFY(!s.metres && supply()==10 && v.town.food==before-10 && f.stores.food==10);
    tick(v);
    VERIFY(s.need==Need::None && s.mission==Mission::Patrol);
    for(auto& m:v.people) if(m.force) m.health=20;
    VERIFY(tick(v).dispatch==Need::Reinforcements && s.mission==Mission::Recover);
    std::puts("PASS  Food shortage, one dispatch, distant supply rejected, accounted depot relief and wounds");
}

static void funding() {
    auto v=setup();
    for(int i=0;i<59;++i) tick(v);
    VERIFY(v.people.size()==24 && v.forces[0].stores.food==27);
    for(int mode=0; mode<8; ++mode) {
        Village a=v;
        if(mode==0) a.town.food=1;
        if(mode==1) a.town.arms=0;
        if(mode==2) a.town.ammunition=5;
        if(mode==3) a.town.funds=11;
        if(mode==4) VERIFY(a.fund(2,false));
        if(mode==5) a.defense=Defense::Lost;
        if(mode==6) a.blocked=true;
        const Stock town=a.town;
        auto r=tick(a,{},mode!=7);
        if(mode<4) VERIFY(r.hiring==Hire::Unaffordable && r.dispatch==Need::RecruitKit);
        if(mode==4) VERIFY(r.hiring==Hire::Suspended && r.dispatch==Need::Sponsorship);
        if(mode==5 || mode==6) VERIFY(r.hiring==Hire::Unsafe);
        if(mode==7) VERIFY(r.hiring==Hire::NoCandidate);
        for(int i=0;i<30;++i) tick(a,{},mode!=7);
        VERIFY(same(a.town,town) && a.people.size()==24 && a.forces.front().stores.ammunition==126);
    }
    Village a=v;
    a.ticks+=Hz;
    auto& af=a.forces.front();
    Member repeat=company::makeMember(2,false,Depot);
    VERIFY(advance(a,af,af.strategy,{},&repeat).hiring==Hire::NoCandidate);
    const Stock town=v.town;
    const int workers=v.workers();
    int spent=0, joins=0;
    for(int i=60;i<=100;++i) {
        auto r=tick(v);
        spent+=r.consumed;
        if (r.joined) {
            ++joins;
            VERIFY(v.forces[0].strategy.metres==0 && r.joined==25 && v.find(25)->force==2);
        }
    }
    VERIFY(joins==1 && v.count()==17 && v.workers()==workers && !v.control(25) && !v.find(25)->local);
    VERIFY(v.town.funds==town.funds-12 && v.town.food==town.food-2 &&
           v.town.arms==town.arms-1 && v.town.ammunition==town.ammunition-6 &&
           v.forces[0].stores.food==27+2-spent && v.forces[0].stores.ammunition==132);
    std::puts("PASS  Four budget failures, suspended funding, loss, blocked route, duplicate, absent and paid recruits");
}

static void competition() {
    auto v=setup();
    VERIFY(v.commission(1));
    v.town=Price;
    v.ticks=59*Hz;
    for (auto& f : v.forces) {
        f.strategy.lastTick=v.ticks;
        f.strategy.hireClock=59;
    }
    v.ticks+=Hz;
    const auto first=stepCompany(v,v.forces[0],v.forces[0].strategy);
    const auto second=stepCompany(v,v.forces[1],v.forces[1].strategy);
    VERIFY(first.joined==25 && !second.joined && second.hiring==Hire::Unaffordable);
    VERIFY(same(v.town,{}) && v.people.size()==25 && v.find(25)->force==2);
    VERIFY(v.forces[0].stores.food==30 && v.forces[1].stores.food==28);
    VERIFY(!stepCompany(v,v.forces[0],v.forces[0].strategy).advanced);
    VERIFY(company::validRoster(v) && v.count()==10);
    std::puts("PASS  Two simultaneous claims for the final recruiting budget yield one hire");
}

static void succession() {
    auto v=setup();
    for(auto& m:v.people) if(m.force) m.loyalty=75;
    v.people[2].health=22;
    v.people[2].loyalty=100;
    VERIFY(company::setHealth(v,2,0));
    auto r=tick(v);
    VERIFY(r.successor==4 && r.ready==5 && r.living==6 && company::validRoster(v));
    VERIFY(!v.control(4) && v.find(2)->health==0 && v.find(3)->health==22);
    VERIFY(company::setHealth(v,4,0));
    VERIFY(tick(v).successor==5 && v.forces[0].leader==2 && v.find(5)->force==2);
    for(auto& m:v.people) if(m.force) m.health=0;
    auto before=v.town;
    VERIFY(tick(v,{1,Petition::ProtectRoute}).response==Reply::NoSurvivors);
    for(int i=0;i<90;++i) tick(v);
    VERIFY(v.forces[0].strategy.mission==Mission::Disbanded && same(before,v.town) && v.people.size()==24);
    VERIFY(!encode(v).empty());
    std::puts("PASS  Fit successor, stable tie-break, second succession, unchanged wounds, no resurrection");
}

static void nativeSaves() {
    auto v = setup();
    const disk::VillageCodec codec;
    const auto roundTrip = [&]() {
        VERIFY(disk::validVillage(v));
        const auto bytes = codec.encode(v);
        Village loaded;
        VERIFY(!bytes.empty() && codec.decode(bytes,loaded)==disk::Status::Valid);
        VERIFY(loaded.save()==v.save() && encode(loaded)==encode(v));
    };
    roundTrip();
    v.paused=true;
    VERIFY(deliver(v,2,{1,Petition::ProtectRoute})==Reply::Agreed);
    VERIFY(deliver(v,2,{1,Petition::ProtectRoute})==Reply::None);
    VERIFY(deliver(v,99,{2,Petition::PatrolRoad})==Reply::None);
    VERIFY(v.ticks==0 && v.forces[0].strategy.metres==0 && !v.delay);
    roundTrip();
    v.paused=false;
    v.step(Hz*19+7);
    VERIFY(v.forces[0].strategy.metres==38 && v.forces[0].strategy.commitment==6);
    roundTrip();
    VERIFY(company::setHealth(v,2,0));
    VERIFY(deliver(v,2,{2,Petition::PatrolRoad})==Reply::None);
    roundTrip(); // election pending
    v.step(Hz);
    VERIFY(v.forces[0].strategy.leader!=2 && !v.forces[0].strategy.commitment);
    v.blocked=true;
    VERIFY(deliver(v,2,{2,Petition::PatrolRoad})==Reply::Danger);
    roundTrip();
    v.blocked=false;
    v.step(Hz*80);
    VERIFY(v.people.size()==25 && v.find(25)->force==2);
    roundTrip();
    auto invalid=v;
    invalid.forces[0].strategy.leader=1;
    auto original=v.save();
    VERIFY(!v.load(invalid.save()) && original==v.save());
    invalid=v;
    invalid.forces[0].strategy.petition=Petition(50);
    VERIFY(!v.load(invalid.save()) && original==v.save());
    invalid=v;
    invalid.forces[0].strategy.commitment=25;
    VERIFY(!v.load(invalid.save()) && original==v.save());
    for(auto& m : v.people) if(m.force) m.health=0;
    v.step(Hz);
    VERIFY(v.forces[0].strategy.mission==Mission::Disbanded);
    roundTrip();
    std::puts("PASS  Full village saves, council and election boundaries, funded hire, loss and atomic invalid-state rejection");
}

static void replay() {
    Village a=setup();
    VERIFY(a.commission(1));
    a.step(Hz*12);
    VERIFY(company::setHealth(a,2,0));
    a.step(Hz*5+7);
    VERIFY(a.forces[0].strategy.leader!=2 && a.forces[1].strategy.leader==1);
    auto bytes=encode(a);
    VERIFY(!bytes.empty());
    auto record=disk::pack(1,bytes);
    auto restored=disk::unpack(record);
    VERIFY(restored.status==disk::Status::Valid);
    record.back()^=1;
    VERIFY(disk::unpack(record).status==disk::Status::Invalid);
    Village b;
    VERIFY(b.load(a.save()) && b.save()==a.save());
    for(auto& f:b.forces) f.strategy={};
    VERIFY(restore(b,restored.body) && encode(b)==bytes);
    auto corrupt=bytes;
    corrupt[4]='1';
    auto badLeader=bytes;
    badLeader[6]='1';
    for(auto& bad : {bytes+"x",bytes.substr(0,bytes.size()-2),std::string("RG9\n"),corrupt,badLeader,
                     std::string("RG1\n2147483648 1\n")}) {
        VERIFY(!restore(b,bad) && encode(b)==bytes);
    }
    for(int i=0;i<150;++i) {
        if(i==3) { VERIFY(a.defend() && b.defend()); }
        if(i==70) a.blocked=b.blocked=false;
        a.step(Hz);
        for(int j=0;j<Hz;++j) b.step();
        VERIFY(a.save()==b.save() && !encode(a).empty() && encode(a)==encode(b) && a.people.size()==b.people.size() &&
               same(a.town,b.town) && same(a.forces[0].stores,b.forces[0].stores) &&
               same(a.forces[1].stores,b.forces[1].stores));
    }
    std::puts("PASS  Two forces, strategy record checksum, atomic rejection and 150 seconds of deterministic Village steps");
}
int main() {
    politics(); relief(); funding(); competition(); succession(); nativeSaves(); replay();
    std::printf("PASS  %d assertions\n",checks);
}
