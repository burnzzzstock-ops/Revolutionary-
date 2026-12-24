#include "SawyerRoad.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
namespace {
int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"SawyerRoad:%d failed: %s\n",__LINE__,#x);std::exit(1);}}while(false)
using Detachment=sawyer::State;
Village commissioned() {
    Village v;
    v.people[7].loyalty=75;
    CHECK(v.commission(8));
    CHECK(v.forces.size()==1 && !v.control(8));
    return v;
}
void snapshot(Detachment& s,const Village& v) {
    const auto data=sawyer::save(s);
    Detachment next;
    if(!sawyer::load(next,v,data)) {
        std::fprintf(stderr,"Invalid snapshot at %d: %s\n",s.fight.elapsed,data.c_str());
        std::exit(2);
    }
    CHECK(sawyer::save(next)==data);
    s=std::move(next);
}
void advance(Detachment& s,Village& v,int ticks) {
    while(ticks--) {
        v.step();
        sawyer::step(s,v);
        snapshot(s,v);
    }
}
void autonomous(bool west) {
    auto v=commissioned();
    Detachment s;
    sawyer::start(s,v,west);
    CHECK(sawyer::visible(s) && s.fight.active() && s.ids.front()==8 && s.ids.size()==7);
    CHECK(skirmish::left(s.fight)==5 && s.west==west);
    const auto first=sawyer::position(s,8);
    for(int id:s.ids)CHECK(v.find(id)->force==8 && !v.find(id)->issuedAmmo);
    const auto pack=v.pack.ammunition,stores=v.forces[0].stores.ammunition;
    advance(s,v,3*Hz);
    CHECK(sawyer::preparing(s) && !inventory::nearby(first,sawyer::position(s,8),3.));
    const auto moving=sawyer::save(s);
    sawyer::start(s,v,!west);
    CHECK(sawyer::save(s)==moving);
    v.paused=true;
    advance(s,v,Hz);
    CHECK(sawyer::save(s)==moving);
    v.paused=false;
    advance(s,v,Hz);
    CHECK(s.flash && s.kills==2 && s.lastVolley==7 && skirmish::left(s.fight)==3);
    CHECK(v.forces[0].stores.ammunition==stores-7 && v.pack.ammunition==pack);
    advance(s,v,4*Hz);
    CHECK(s.hurt && s.wounds>0 && v.find(s.hurt)->health==82);
    CHECK(v.find(s.hurt)->history.back().find("Daniel Sawyer")!=std::string::npos);
    const auto bytes=sawyer::save(s);
    Village restored;
    CHECK(restored.load(v.save()) && restored.save()==v.save());
    Detachment other;
    CHECK(sawyer::load(other,restored,bytes));
    advance(s,v,14*Hz);
    advance(other,restored,14*Hz);
    CHECK(sawyer::save(s)==sawyer::save(other) && restored.save()==v.save());
    CHECK(s.fight.outcome==skirmish::Outcome::Held && s.kills==5 && !s.helped);
    CHECK(v.find(8)->loyalty==75 && v.pack.ammunition==pack && v.forces[0].stores.ammunition==stores-28);
    CHECK(sawyer::visible(s));
    const auto at=sawyer::position(s,8);
    advance(s,v,6*Hz);
    CHECK(!sawyer::visible(s) && !inventory::nearby(at,sawyer::position(s,8),6.));
    const auto settled=v.find(8)->history;
    advance(s,v,3*Hz);
    CHECK(settled==v.find(8)->history);
}
void assisted() {
    auto v=commissioned();
    CHECK(v.control(v.officerId(Role::Lieutenant)));
    Detachment s;
    sawyer::start(s,v,false);
    const int pack=v.pack.ammunition,stores=v.forces[0].stores.ammunition;
    advance(s,v,4*Hz);
    auto& f=s.fight;
    CHECK(skirmish::fire(f,v,f.enemies[2].pos,0.,false));
    CHECK(f.hits==1 && skirmish::reload(f,v));
    ++s.helped;
    advance(s,v,Hz);
    CHECK(f.reload==3*Hz && !f.loaded);
    for(auto& e:f.enemies)if(e.alive()) {
        skirmish::stop(e,skirmish::Status::Down);
        ++s.helped;
        f.volleyShots+=2;
    }
    f.volleyFlash=7;
    f.volleyReload=skirmish::VolleyReload;
    CHECK(f.active() && !skirmish::left(f));
    snapshot(s,v); // Between controller fire and simulation resolution.
    advance(s,v,1);
    CHECK(f.outcome==skirmish::Outcome::Held && s.helped==3 && !s.wounds);
    CHECK(v.find(8)->loyalty==79 && v.forces[0].stores.ammunition==stores-7);
    CHECK(v.pack.ammunition==pack-1);
    advance(s,v,7*Hz);
    CHECK(f.loaded && !f.reload && !f.volleyFlash && !s.flash && !sawyer::visible(s));
    CHECK(v.find(8)->loyalty==79);
}
void shortfalls() {
    Village before;
    Detachment s;
    sawyer::start(s,before,false);
    snapshot(s,before);
    CHECK(!sawyer::visible(s));
    auto v=commissioned();
    auto& force=v.forces[0];
    force.stores.ammunition=7;
    sawyer::start(s,v,true);
    const auto data=sawyer::save(s);
    CHECK(!sawyer::load(s,before,data));
    auto bad=s;
    bad.ids.back()=bad.ids[1];
    CHECK(!sawyer::load(s,v,sawyer::save(bad)));
    bad=s;
    ++bad.helped;
    CHECK(!sawyer::load(s,v,sawyer::save(bad)));
    bad=s;
    bad.fight.enemies[0].pos.y=0.;
    CHECK(!sawyer::load(s,v,sawyer::save(bad)));
    CHECK(!sawyer::load(s,v,data+" ") && !sawyer::load(s,v,data.substr(0,data.size()-2)));
    CHECK(data==sawyer::save(s));
    advance(s,v,10*Hz);
    CHECK(s.fight.outcome==skirmish::Outcome::Breached && s.kills==2 && !force.stores.ammunition);
    CHECK(v.find(8)->loyalty==73);
    advance(s,v,8*Hz);
    sawyer::start(s,v,false);
    CHECK(!sawyer::visible(s));
    force.stores.ammunition=100;
    v.people[7].health=25;
    sawyer::start(s,v,false);
    CHECK(!sawyer::visible(s));
    v.people[7].health=100;
    force.strategy.mission=generals::Mission::GuardRoute;
    force.strategy.commitment=1;
    force.strategy.petition=generals::Petition::ProtectRoute;
    sawyer::start(s,v,true);
    CHECK(!sawyer::visible(s));
    force.strategy.commitment=0;
    force.strategy.petition=generals::Petition::None;
    force.strategy.mission=generals::Mission::Patrol;
    v.people[2].health=12;
    sawyer::start(s,v,false);
    CHECK(s.ids.size()==6);
    advance(s,v,Hz);
    force.stores.food=0;
    advance(s,v,1);
    CHECK(s.fight.outcome==skirmish::Outcome::Breached);
}
void tutorialRoad() {
    auto v=commissioned();
    Detachment s;
    // Early story pages suppress village construction via blocked. A menu
    // lock alone must never recall the men to a nonexistent bridge battle.
    v.blocked=true;
    int rounds=v.forces.front().stores.ammunition;
    for(bool west:{false,true}) {
        sawyer::start(s,v,west);
        CHECK(s.fight.active() && s.west==west);
        advance(s,v,28*Hz);
        CHECK(s.fight.outcome==skirmish::Outcome::Held && s.wounds==3);
        CHECK(v.forces.front().strategy.mission==generals::Mission::GuardRoute);
        rounds-=28;
        CHECK(v.forces.front().stores.ammunition==rounds);
    }
    sawyer::start(s,v,true);
    advance(s,v,Hz);
    v.defense=Defense::Approaching;
    sawyer::step(s,v);
    snapshot(s,v);
    CHECK(s.fight.outcome==skirmish::Outcome::Breached);
}
}
int main() {
    autonomous(false);
    autonomous(true);
    assisted();
    shortfalls();
    tutorialRoad();
    std::printf("Sawyer Road: %d checks passed\n",checks);
}
