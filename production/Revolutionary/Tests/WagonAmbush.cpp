#include "Domain/WagonAmbush.h"
#include "Domain/RaidCargo.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
using namespace rev::ambush;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

struct Outing {
    Village v;
    scouting::State party;
    State op;
    Outing() {
        CHECK(scouting::depart(party,v));
        CHECK(party.ids.size()==6 && v.officer==1);
        int i=0;
        for(int id:party.ids) {
            company::serving(v,id)->pos={Logs[0].x+1.1*(i%3-1),Logs[0].y+1.1*(i/3)};
            ++i;
        }
        CHECK(scouting::conceal(party,v));
        CHECK(start(op,v,party) && !start(op,v,party));
    }
    void roundtrip() const {
        State loaded;
        const auto data=save(op);
        CHECK(load(loaded,v,party,data));
        CHECK(save(loaded)==data);
    }
    void advance(int ticks) {
        for(int i=0;i<ticks && op.active();++i) {
            step(op,v,party);
            roundtrip();
        }
    }
};
static void passing() {
    Outing a;
    auto& op=a.op;
    auto& v=a.v;
    auto& party=a.party;
    State empty;
    CHECK(load(empty,v,party,save(empty)));
    // A non-scout on the road cannot reveal or join the party.
    v.people[2].pos={-34,-33};
    for(int id:party.ids)company::serving(v,id)->issuedAmmo=0;
    CHECK(!volley(op,v,party));
    a.advance(MaxTicks);
    CHECK(op.phase==Phase::Escaped && op.wagon.x==Exit.x && !op.revealed);
    CHECK(!op.fight.wounded && !op.fight.shots && !op.fight.volleyShots);
    CHECK(!fire(op,v,party,op.wagon) && !volley(op,v,party) && !start(op,v,party));
    CHECK(v.pack.ammunition==288 && v.support==65 && v.town.funds==260);
}
static void capture(bool personal) {
    Outing a;
    auto& op=a.op;
    auto& v=a.v;
    auto& party=a.party;
    const auto& f=op.fight;
    a.advance(268);
    CHECK(!op.revealed && skirmish::left(f)==Guards);
    if(personal) {
        CHECK(fire(op,v,party,f.enemies[1].pos) && f.hits==1);
        CHECK(reload(op,v,party) && !reload(op,v,party));
    } else {
        CHECK(v.control(0) && volley(op,v,party));
        CHECK(!fire(op,v,party,f.enemies[1].pos) && !reload(op,v,party));
    }
    CHECK(op.revealed && !volley(op,v,party) && f.volleyShots==4 && skirmish::left(f)==(personal?2:3));
    CHECK(f.volleyReload==PreparedReload && !drilled(op,v,party));
    a.advance(12);
    v.paused=true;
    const auto frozen=save(op);
    step(op,v,party);
    CHECK(!volley(op,v,party) && !fire(op,v,party,op.wagon) && !reload(op,v,party));
    CHECK(save(op)==frozen);
    v.paused=false;
    if(personal) {
        Village restored;
        State copy;
        scouting::State scouts;
        CHECK(restored.load(v.save()) && scouting::decode(scouts,restored,scouting::encode(party)));
        CHECK(load(copy,restored,scouts,frozen));
        for(int t=12;t<skirmish::Reload;++t) {
            step(copy,restored,scouts);
            a.advance(1);
            CHECK(save(copy)==save(op) && restored.save()==v.save());
        }
        CHECK(f.loaded && !f.reload);
    }
    while(op.active()) {
        if(personal) {
            const auto* e=skirmish::foremost(op.fight,v.find(v.officer)->pos,40.);
            CHECK(e && fire(op,v,party,e->pos));
            if(op.active())CHECK(reload(op,v,party));
        } else if(!f.volleyReload)CHECK(volley(op,v,party));
        a.advance(1);
        if(personal)a.advance(skirmish::Reload-1);
    }
    CHECK(op.captured() && f.outcome==skirmish::Outcome::Held && !skirmish::left(f));
    CHECK(v.pack.ammunition==288-f.shots-f.volleyShots && inventory::valid(v));
    CHECK(v.people[2].issuedAmmo==12 && v.people[1].issuedAmmo==12);
    CHECK(v.support==65 && v.town.funds==260);
    a.roundtrip();
    const auto finalState=save(op);
    step(op,v,party);
    CHECK(save(op)==finalState && !start(op,v,party));
    spoils::State cargo;
    CHECK(!spoils::take(cargo,v,Depot,op.wagon,op.captured(),6,5));
    CHECK(spoils::take(cargo,v,op.wagon,op.wagon,op.captured(),6,5));
    CHECK(!spoils::deliver(cargo,v,op.wagon,6) && v.town.funds==260);
    CHECK(spoils::deliver(cargo,v,Depot,6) && v.town.funds==260+spoils::Shipment.funds);
    CHECK(!spoils::deliver(cargo,v,Depot,6));
    std::printf("%s capture at tick %d, %d shots, %d scout rounds, %d wounds\n",
        personal?"Personal":"Overhead",f.elapsed,f.shots,f.volleyShots,f.wounded);
}
static void drill() {
    Outing a;
    auto& op=a.op;
    auto& v=a.v;
    auto& party=a.party;
    a.advance(100);
    CHECK(!drilled(op,v,party));
    Outing early=a;
    CHECK(volley(early.op,early.v,early.party) && early.op.fight.volleyReload==skirmish::VolleyReload);
    early.roundtrip();
    a.advance(95);
    CHECK(drilled(op,v,party));
    Outing alone=a;
    alone.v.people[1].pos=Depot;
    CHECK(!drilled(alone.op,alone.v,alone.party));
    CHECK(volley(alone.op,alone.v,alone.party) && alone.op.fight.volleyReload==skirmish::VolleyReload);
    CHECK(scouting::conceal(party,v) && !drilled(op,v,party));
    CHECK(scouting::conceal(party,v) && drilled(op,v,party));
    CHECK(volley(op,v,party) && op.fight.volleyReload==6*Hz);
    Outing low=a;
    auto& front=*company::serving(low.v,low.party.ids[2]);
    front.pos={Logs[0].x,Logs[0].y+3.25};
    const int health=front.health;
    wound(low.op,low.v,low.party,front);
    CHECK(front.health==health-9);
    CHECK(scouting::conceal(low.party,low.v));
    wound(low.op,low.v,low.party,front);
    CHECK(front.health==health-9-35);
    a.advance(PreparedReload-1);
    CHECK(!volley(op,v,party) && op.fight.volleyShots==4);
    State invalid=op;
    invalid.fight.volleyShots=5;
    CHECK(!load(op,v,party,save(invalid)));
    a.advance(1);
    CHECK(volley(op,v,party) && op.fight.volleyReload==skirmish::VolleyReload);
    CHECK(op.fight.volleyShots==8 && v.pack.ammunition==280 && inventory::valid(v));
    a.roundtrip();
    // A previous version's normal reload must finish on its own schedule.
    alone.advance(PreparedReload);
    CHECK(alone.op.fight.volleyReload==skirmish::VolleyReload-PreparedReload);
}
static void exposed() {
    Outing a;
    auto& op=a.op;
    auto& v=a.v;
    auto& party=a.party;
    for(int id:party.ids)company::serving(v,id)->pos=Depot;
    v.people[0].pos={-24,-28};
    v.people[1].pos={-23,-28};
    v.people[2].pos={-24,-33};
    CHECK(company::setHealth(v,1,55) && company::setHealth(v,2,55));
    CHECK(scouting::conceal(party,v));
    auto& guard=op.fight.enemies[0];
    while(op.active() && !guard.windup)a.advance(1);
    CHECK(op.revealed && guard.target==1 && guard.windup==skirmish::Windup);
    const auto good=save(op);
    State bad=op;
    bad.fight.enemies[0].target=3;
    CHECK(!load(op,v,party,save(bad)) && save(op)==good);
    bad=op;bad.wagon.x+=1.;
    CHECK(!load(op,v,party,save(bad)));
    bad=op;bad.fight.enemies[1].pos.y=0;
    CHECK(!load(op,v,party,save(bad)));
    bad=op;bad.phase=Phase::Captured;
    CHECK(!load(op,v,party,save(bad)));
    bad=op;bad.fight.hits=9;
    CHECK(!load(op,v,party,save(bad)));
    CHECK(!load(op,v,party,good+"0") && !load(op,v,party,good.substr(0,good.size()-1)));
    CHECK(save(op)==good);
    Outing dodge=a;
    dodge.v.people[0].pos.y+=1.1;
    dodge.advance(skirmish::Windup);
    CHECK(dodge.v.people[0].health==55);
    a.advance(skirmish::Windup);
    CHECK(v.officer==2 && v.people[0].health==20 && op.fight.losses==1);
    CHECK(v.people[0].history.back().find("north track")!=std::string::npos);
    a.advance(MaxTicks);
    CHECK(op.phase==Phase::Defeated && !v.officer && op.fight.losses==2);
    CHECK(v.people[2].health==100 && op.wagon.x<Exit.x);
}
int main() {
    passing();
    capture(true);
    capture(false);
    drill();
    exposed();
    std::printf("%d wagon ambush checks passed\n",checks);
}
