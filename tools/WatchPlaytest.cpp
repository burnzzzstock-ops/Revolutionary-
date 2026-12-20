// A scripted balance comparison at Alder Brook, separate from the Unreal renderer.
// The column levels are no field works, a rail, and a rail with a lookout.
// Play styles are idle, volleys, volley plus imperfect aim, and all hits.
#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;
int main() {
  int restores=0;
  int unprotectedDamage=0;
  std::cout<<"works style outcome damage down hits ammo time (s)\n";
  for(int level=0;level<3;++level) for(int style=0;style<4;++style) {
    Story g;
    g.enableRecovery();
    assert(g.switchWatch());
    g.message=trail::interact(g.scouts,g,g.watchPhase(),true);
    assert(g.scouts.guide);
    g.message=trail::interact(g.scouts,g,g.watchPhase());
    assert(g.scouts.carrier);
    assert(g.control(0));
    if(level>0) {
      assert(frontier::build(g.works,g,{}));
      g.step(4*Hz);
      if(level==2) {
        assert(frontier::build(g.works,g,{frontier::Kind::Lookout,{26,-6},0}));
        g.step(8*Hz);
      }
    }
    assert(skirmish::start(g.patrol,g));
    const int ammo=g.pack.ammunition;
    int next=0;
    for(int tick=0;tick<2000 && g.patrol.active();++tick) {
      if(tick==135 && style>=2)assert(g.watchOfficer(Role::Lieutenant));
      if(tick>=135 && style && !g.patrol.volleyReload)skirmish::volley(g.patrol,g);
      if(style>=2 && g.officer) {
        auto* target=skirmish::foremost(g.patrol,g.find(g.officer)->pos,90);
        if(target && g.patrol.loaded && tick>=next) {
          skirmish::fire(g.patrol,g,target->pos,style==2 && g.patrol.shots%3==1?10.:0.);
          next=tick+86;
        }
        if(!g.patrol.loaded && !g.patrol.reload)skirmish::reload(g.patrol,g);
      }
      g.step();
      if(tick%7==0 || !g.patrol.active()) {
        Story copy;
        if(disk::StoryCodec{}.decode(disk::StoryCodec{}.encode(g),copy)!=disk::Status::Valid) {
          std::cerr<<"FAIL "<<style<<" "<<level<<" tick "<<tick<<"\n";return 1;
        }
        assert(copy.save()==g.save());++restores;
      }
    }
    assert(!g.patrol.active());
    int damage=0;
    for(const auto& m:g.people)damage+=100-m.health;
    assert((g.patrol.outcome==skirmish::Outcome::Held)==(style!=0));
    if(style==1 && level==0)unprotectedDamage=damage;
    if(style==1 && level==1)assert(damage<unprotectedDamage && g.patrol.losses==0);
    assert(ammo-g.pack.ammunition==g.patrol.shots+g.patrol.volleyShots);
    std::cout<<level<<" "<<style<<" "<<(g.patrol.outcome==skirmish::Outcome::Held?"held":"lost")<<" hp="<<damage
        <<" down="<<g.patrol.losses<<" hits="<<g.patrol.hits<<" ammo="<<ammo-g.pack.ammunition<<" time="<<g.patrol.elapsed*.05<<"\n";
    assert(g.switchWatch() && !g.onWatch);
    assert(g.switchWatch() && g.onWatch);
  }
  std::cout<<"validated "<<restores<<" saves\n";
}
