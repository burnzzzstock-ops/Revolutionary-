#include "Counterattack.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace rev;

namespace {
int checkpoints=0;
struct Line {
    Village village;
    scouting::State scouts;
    ranging::State patrol;
    counter::State battle;
    explicit Line(int route=0) {
        village.people[7].loyalty=76;
        assert(village.commission(8));
        assert(scouting::prepare(scouts,village) && scouting::depart(scouts,village));
        ranging::step(patrol,village);
        patrol.route=route;patrol.sortie=route+1;
        while(patrol.phase==ranging::Phase::March)ranging::step(patrol,village);
        while(patrol.fight.elapsed<ranging::Dispatch)ranging::step(patrol,village);
        patrol.relieved=true;
        // The scouts have already taken down the survivors. Let the patrol
        // settle that fight and start marching away before the decision.
        for(auto& foe:patrol.fight.enemies)if(foe.alive()) {
            skirmish::stop(foe,skirmish::Status::Down);
            ++patrol.helped;
        }
        patrol.fight.volleyShots=std::min(6,2*(patrol.helped-1));
        patrol.fight.hits=patrol.fight.shots=patrol.helped-patrol.fight.volleyShots/2;
        ranging::step(patrol,village);
        assert(ranging::valid(patrol,village));
        assert(patrol.fight.outcome==skirmish::Outcome::Held);
        for(int id:scouts.ids)village.people[id-1].pos=ranging::station(patrol);
        scouts.track={ranging::station(patrol)};
    }
    void check() {
        const auto data=counter::save(battle);
        counter::State restored;
        if(!counter::load(restored,village,scouts,data)) {
            std::fprintf(stderr,"Bad checkpoint at %d: %s\n",battle.fight.elapsed,data.c_str());
            std::abort();
        }
        assert(counter::save(restored)==data && inventory::valid(village));
        battle=restored;
        ++checkpoints;
    }
    void begin() {
        assert(counter::start(battle,village,scouts,patrol));
        assert(!counter::start(battle,village,scouts,patrol));
        check();
    }
    void run(int ticks) {
        while(ticks--) {
            ranging::step(patrol,village);
            counter::step(battle,village,scouts,patrol);
            check();
        }
    }
};
void hold(int route) {
    Line line(route);
    auto& s=line.battle;
    auto& v=line.village;
    auto& p=line.scouts;
    const int initial=v.pack.ammunition, rounds=v.forces.front().stores.ammunition;
    line.check();
    line.begin();
    assert(counter::cover(s,s.centre));
    assert(!counter::cover(s,{s.centre.x+2.51,s.centre.y}));
    assert(!counter::cover(s,{s.centre.x,s.centre.y+1.61}));
    assert(counter::remaining(s)==24*Hz);
    v.paused=true;
    const auto before=counter::save(s);
    assert(!counter::volley(s,v,p) && !counter::fire(s,v,p,s.fight.enemies[0].pos));
    line.run(20);
    assert(counter::save(s)==before);
    v.paused=false;
    assert(counter::fire(s,v,p,s.fight.enemies[0].pos));
    assert(!counter::fire(s,v,p,s.fight.enemies[1].pos));
    assert(counter::reload(s,v,p) && !counter::reload(s,v,p));
    line.check();
    line.run(counter::Salvo-1);
    Line other;
    assert(other.village.load(v.save()));
    assert(scouting::decode(other.scouts,other.village,scouting::encode(p)));
    assert(ranging::load(other.patrol,other.village,ranging::save(line.patrol)));
    assert(counter::load(other.battle,other.village,other.scouts,counter::save(s)));
    line.run(1);
    assert(s.alliedHits==1 && s.alliedShots==3 && s.alliedFlash==6 && s.fight.loaded);
    assert(v.forces.front().stores.ammunition==rounds-3);
    for(int id:s.allies)assert(id && id!=line.patrol.rider && v.find(id)->force==8);
    other.run(1);
    assert(counter::save(s)==counter::save(other.battle) && v.save()==other.village.save());
    assert(counter::volley(s,v,p) && !counter::volley(s,v,p));
    assert(s.volleyHits==2 && s.fight.volleyShots==4 && skirmish::left(s.fight)==1);
    line.check();
    for(const auto& e:s.fight.enemies)if(e.alive())assert(counter::fire(s,v,p,e.pos));
    assert(s.won() && !s.active() && s.fight.hits==2 && v.pack.ammunition==initial-6);
    line.check();
    const auto result=counter::save(s);
    assert(!counter::withdraw(s,v) && !counter::start(s,v,p,line.patrol));
    assert(!counter::volley(s,v,p) && !counter::reload(s,v,p));
    line.run(20);
    assert(result==counter::save(s) && v.forces.front().stores.ammunition==rounds-3);
}
void tactics() {
    Line line;
    auto& s=line.battle;
    auto& v=line.village;
    auto& p=line.scouts;
    line.begin();
    assert(counter::volley(s,v,p) && s.volleyHits==1);
    assert(!counter::volley(s,v,p));
    line.run(skirmish::VolleyReload);
    assert(counter::volley(s,v,p) && s.volleyHits==3);
    assert(skirmish::left(s.fight)==1);
    assert(counter::withdraw(s,v) && !counter::withdraw(s,v));
    assert(!s.active() && !s.won() && s.fight.breaches==1);
    line.check();

    Line late;
    late.run(25*Hz);
    assert(late.patrol.phase==ranging::Phase::Rest);
    late.begin();
    late.run(counter::Last);
    assert(!late.battle.active() && !late.battle.won() && !late.battle.alliedShots);
    assert(late.battle.fight.breaches==5 && late.battle.fight.wounded>0);
    assert(!counter::start(late.battle,late.village,late.scouts,late.patrol));
}
void pressure() {
    Line line;
    auto& s=line.battle;
    auto& v=line.village;
    auto& p=line.scouts;
    line.patrol.fight.loaded=false;
    line.patrol.fight.reload=17;
    line.patrol.fight.volleyReload=51;
    v.forces.front().stores.ammunition=2;
    const int first=v.officer;
    line.begin();
    assert(!counter::volley(s,v,p) && !counter::fire(s,v,p,s.fight.enemies[0].pos));
    line.run(17);
    assert(s.fight.loaded && s.fight.volleyReload==34);
    line.run(counter::Salvo-17);
    assert(s.fight.enemies[0].target==first && s.fight.enemies[0].windup==skirmish::Windup);
    assert(!s.alliedHits && v.forces.front().stores.ammunition==2);
    auto moved=line;
    moved.village.people[first-1].pos.x+=1.;
    moved.run(skirmish::Windup);
    assert(!moved.battle.fight.wounded);
    line.run(skirmish::Windup);
    assert(s.hurt==first && v.find(first)->health==93 && s.fight.hurtFlash==12);
    line.run(counter::Last-s.fight.elapsed);
    assert(s.fight.wounded>5 && s.fight.breaches==5);
    Line exposed;
    exposed.village.forces.front().stores.ammunition=0;
    exposed.village.people[first-1].pos.y+=2.;
    company::setHealth(exposed.village,first,50);
    exposed.begin();
    exposed.run(counter::Salvo+skirmish::Windup);
    assert(exposed.village.find(first)->health==16 && exposed.village.officer!=first);
    assert(exposed.battle.fight.losses==1 && exposed.village.officer==exposed.scouts.ids[1]);
    Line hurt;
    for(int id:hurt.scouts.ids)company::setHealth(hurt.village,id,generals::MinHealth);
    hurt.begin();
    hurt.run(counter::Last);
    assert(ambush::relief(hurt.village,hurt.scouts));
    assert(scouting::near(hurt.scouts,hurt.village,hurt.battle.centre,3.)==3);
}
void malformed() {
    Line line;
    line.begin();
    line.run(counter::Salvo);
    auto& s=line.battle;
    const auto good=counter::save(s);
    auto reject=[&](const std::string& bytes) {
        assert(!counter::load(s,line.village,line.scouts,bytes) && counter::save(s)==good);
    };
    reject(good+" ");reject(good.substr(0,good.size()-2));reject(std::string(5000,'a'));
    auto bad=s;bad.allies[1]=bad.allies[0];reject(counter::save(bad));
    bad=s;bad.alliedShots=0;reject(counter::save(bad));
    bad=s;bad.centre.x+=1.;reject(counter::save(bad));
    bad=s;bad.fight.enemies[2].pos.y+=1.;reject(counter::save(bad));
    bad=s;bad.fight.enemies[7].windup=1;reject(counter::save(bad));
    bad=s;bad.fight.volleyShots=4;reject(counter::save(bad));
    bad=s;bad.fight.shots=2;reject(counter::save(bad));
    bad=s;bad.fight.wounded=1;reject(counter::save(bad));
    bad=s;bad.fight.elapsed=counter::Last;reject(counter::save(bad));
    bad=s;bad.fight.outcome=skirmish::Outcome::Held;reject(counter::save(bad));
}
} // namespace
int main() {
    for(int route=0;route<3;++route)hold(route);
    tactics();pressure();malformed();
    std::printf("Counterattack passed, %d checkpoints\n",checkpoints);
}
