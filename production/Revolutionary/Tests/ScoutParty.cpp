#include "Domain/ScoutParty.h"
#include "Domain/Homestead.h"
#include <cassert>
#include <iostream>
using namespace rev;

namespace {
struct Trip {
    Village v;
    scouting::State party;
    void tick(int count=1,double speed=1.) {
        while(count--) {
            const auto poses=scouting::capture(party,v);
            v.stepScouting({},0,party.ids);
            scouting::step(party,v,poses,speed);
            for(const auto& pose:poses.members) {
                const Point now=v.find(pose.first)->pos;
                const auto distance=march::distance(pose.second,now);
                assert(distance<=6.6*speed/Hz+1e-9);
                if(!scouting::contains(party,pose.first))assert(distance==0);
                if(distance>0)assert(scouting::detail::clear(v,pose.second,now));
                for(const auto& other:poses.members)if(other.first>pose.first)
                    assert(march::distance(now,v.find(other.first)->pos)>=march::Gap-1e-8);
            }
        }
    }
    void walk(Point target,double speed=1.) {
        for(int i=0;i<500;++i) {
            const Point p=v.find(v.officer)->pos;
            const double d=march::distance(p,target);
            if(d<.03)return;
            const double ratio=std::min(1.,.175*speed/d);
            assert(v.walk({(target.x-p.x)*ratio,(target.y-p.y)*ratio}));
            tick(1,speed);
        }
        assert(false);
    }
    Trip restore() const {
        Trip copy;
        assert(copy.v.load(v.save()));
        assert(scouting::decode(copy.party,copy.v,scouting::encode(party)));
        assert(copy.v.save()==v.save());
        return copy;
    }
    void assembled(Point target) {
        for(int id:party.ids) {
            const auto* m=v.find(id);
            if(m->health && !inventory::nearby(target,m->pos,7.))
                std::cerr<<id<<" left at "<<m->pos.x<<", "<<m->pos.y<<'\n';
            assert(!m->health || inventory::nearby(target,m->pos,7.));
        }
    }
};

void trip(bool east,bool lost) {
    Trip t;
    auto& v=t.v;
    auto& s=t.party;
    if(east) {
        for(int i=6;i<16;++i)v.buildings.push_back({Kind::House,home::Lots[i]});
        assert(scouting::prepare(s,v));
        assert(scouting::toggle(s,v,17) && scouting::toggle(s,v,21));
    }
    assert(v.order({30,0}));
    assert(scouting::depart(s,v));
    const Point home=v.band;
    assert(v.officer==1 && !v.delay && !scouting::disband(s,v));
    assert(scouting::talk(s,v,1).find("quail")!=std::string::npos);
    t.walk({6.,-5.});t.walk({6.,-18.});t.walk({1.,-21.});t.walk({1.,-31.});
    const Point hide{east?5.:-14.,-31.};
    t.walk(hide);t.tick(60);t.assembled(hide);
    assert(scouting::near(s,v,hide,7.)==int(s.ids.size()));
    assert(scouting::talk(s,v,1).find("command")!=std::string::npos && s.speaker==8);
    assert(scouting::conceal(s,v));
    const auto at=v.find(8)->pos;
    t.walk({hide.x,-34.});t.tick(20);
    assert(march::distance(at,v.find(8)->pos)==0);
    assert(march::distance(home,v.band)==0);
    auto replay=t.restore();
    v.paused=true;
    const auto frozen=v.save();
    t.tick(3);
    assert(frozen==v.save() && !scouting::conceal(s,v));
    v.paused=false;
    for(auto* attempt:{&t,&replay}) {
        auto& world=attempt->v;
        company::setHealth(world,1,24);
        if(lost) {
            company::setHealth(world,2,25);
            attempt->tick(650);
            assert(!world.officer && !attempt->party.hidden);
        } else {
            assert(world.control(2));
            assert(scouting::conceal(attempt->party,world));
            attempt->walk({1.,-31.},.6);attempt->walk({1.,-21.},.6);
            attempt->walk({6.,-18.},.6);attempt->walk({6.,0.},.6);attempt->walk(Depot,.6);
            attempt->tick(400);
        }
        attempt->assembled(Depot);
        assert(scouting::disband(attempt->party,world));
        assert(!attempt->party.active && world.find(1)->health==24);
        assert(world.find(1)->history.back().find("wounded")!=std::string::npos);
    }
    assert(v.save()==replay.v.save());
}
}
int main() {
    Trip t;
    auto& s=t.party;
    auto& v=t.v;
    assert(scouting::prepare(s,v) && s.ids.size()==6);
    assert(!scouting::toggle(s,v,1) && !scouting::toggle(s,v,2));
    assert(scouting::toggle(s,v,8) && !scouting::depart(s,v));
    assert(scouting::toggle(s,v,3) && scouting::toggle(s,v,5) && scouting::toggle(s,v,6));
    assert(!scouting::toggle(s,v,7));
    assert(scouting::depart(s,v) && !scouting::toggle(s,v,8));
    assert(v.pack.food==36 && v.pack.ammunition==288);
    const auto saved=scouting::encode(s);
    for(const auto& corrupt:{"P1 1 0 1 2 2 1 2 1 12 -3","P1 0 1 0 0 0 0",
        "P1 1 0 1 2 6 1 2 3 4 5 5 1 12 -3","P1 1 0 1 2 6 1 2 3 4 5 77 1 12 -3",
        "P1 1 0 1 2 6 2 1 3 4 5 6 1 12 -3","P1 1 0 1 2 6 1 2 3 4 5 6 1 40 -3",
        "P1 0 0 0 0 -5","P1 0 0 0 0 0 9999999","P1 0 0 0 0 0 0 "}) {
        assert(!scouting::decode(s,v,corrupt) && saved==scouting::encode(s));
    }
    for(bool east:{false,true})for(bool lost:{false,true})trip(east,lost);
    std::cout<<"ScoutParty passed selection, both routes, held positions, returns, wounds and restore.\n";
}
