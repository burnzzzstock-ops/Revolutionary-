#include "Ranging.h"
#include "GeneralBridge.h"
#include <cstdlib>
#include <cassert>
#include <cstdio>
using namespace rev;
namespace {
using Patrol=ranging::State;
using Stage=ranging::Phase;
int checkpoints=0;
Village commission() {
    Village v;
    v.people[7].loyalty=76;
    assert(v.commission(8));
    return v;
}
void replay(Patrol& s,const Village& v) {
    const auto blob=ranging::save(s);
    Patrol t;
    if(!ranging::load(t,v,blob)) {
        std::fprintf(stderr,"Ranging checkpoint failed at tick %d: %s\n",v.ticks,blob.c_str());
        std::abort();
    }
    assert(ranging::save(t)==blob);
    s=std::move(t);
    ++checkpoints;
}
void advance(Patrol& s,Village& v,int ticks=1) {
    while(ticks--) {
        v.step();
        ranging::step(s,v);
        replay(s,v);
    }
}
void patrol() {
    Village empty;
    Patrol s;
    advance(s,empty,20);
    assert(!ranging::visible(s));
    auto v=commission();
    const int personal=v.count();
    const int ammo=v.forces.front().stores.ammunition;
    advance(s,v);
    assert(ranging::visible(s) && s.ids.size()==7 && s.ids.front()==8);
    const auto roster=s.ids;
    const auto start=ranging::centre(s);
    int dispatch=0;
    for(int tick=0;tick<60*Hz && !s.rider;++tick) {
        const auto previous=ranging::centre(s);
        advance(s,v);
        assert(inventory::nearby(previous,ranging::centre(s),.071));
        for(int id:s.ids) {
            assert(v.find(id)->force==8 && id!=v.officer);
            const auto p=ranging::position(s,id);
            assert(!mill::inside(mill::Roadside[0],p.x,p.y,.25));
            assert(!mill::inside(mill::House{"smithy",15.,-12.,4.1,4.1},p.x,p.y,.75));
        }
        if(s.rider)dispatch=v.ticks;
    }
    assert(dispatch>30*Hz && dispatch<38*Hz && s.rider!=8);
    assert(s.phase==Stage::Fight && s.fight.active() && s.fight.elapsed==ranging::Dispatch);
    assert(ranging::remaining(s)==45*Hz && s.wounds && v.find(s.hurt)->health<100);
    assert(v.find(s.rider)->force==8 && s.ids==roster);
    assert(!inventory::nearby(start,ranging::centre(s),18.));
    assert(v.forces.front().stores.ammunition==ammo-7 && s.kills==1);
    v.paused=true;
    const auto before=ranging::save(s);
    advance(s,v,4*Hz);
    assert(before==ranging::save(s));
    v.paused=false;
    const int riderHealth=v.find(s.rider)->health;
    auto scopy=s;
    Village vcopy;
    assert(vcopy.load(v.save()));
    advance(s,v,ranging::remaining(s));
    advance(scopy,vcopy,ranging::remaining(scopy));
    assert(s.phase==Stage::Return && s.fight.outcome==skirmish::Outcome::Breached);
    assert(s.kills==5 && !s.helped && !s.relieved && !skirmish::left(s.fight));
    assert(v.find(s.rider)->health==riderHealth);
    assert(ranging::save(s)==ranging::save(scopy) && v.save()==vcopy.save());
    assert(v.count()==personal && v.find(8)->loyalty<76);
    assert(v.forces.front().stores.ammunition<=ammo-31+generals::Price.ammunition);
    advance(s,v,s.stride-1);
    for(bool funded:{false,true}) {
        auto trial=s;
        auto town=v;
        auto& force=town.forces.front();
        force.funded=funded;
        town.town.ammunition=73;town.town.food=63;
        force.stores.ammunition=1;force.stores.food=11;
        ranging::step(trial,town);
        assert(town.town.food==(funded?60:63) && town.town.ammunition==(funded?60:73));
        assert(force.stores.ammunition==(funded?14:1) && force.stores.food==(funded?13:10));
        const int food=force.stores.food;
        town.town.food=100;
        for(int i=0;i<Hz*20;++i)ranging::step(trial,town);
        assert(town.town.food==100 && force.stores.food==food);
    }
    advance(s,v);
    assert(s.phase==Stage::Rest && !s.rider && s.rest==ranging::RestTime);
    assert(inventory::nearby(ranging::centre(s),ranging::Hitch,.01));
    advance(s,v,ranging::RestTime);
    assert(s.phase==Stage::March && s.sortie==2 && s.route==1);
    advance(s,v,ranging::detail::duration(s)+43*Hz);
    assert(s.phase==Stage::Return && s.fight.outcome==skirmish::Outcome::Held && !s.rider);
    advance(s,v,s.stride+ranging::RestTime);
    assert(s.phase==Stage::March && s.sortie==3 && s.route==2);
    advance(s,v,ranging::detail::duration(s)+ranging::Dispatch);
    assert(s.rider && ranging::centre(s).x< -12.);
}
void relief() {
    for(bool personal:{false,true}) {
        auto v=commission();
        Patrol s;
        advance(s,v,35*Hz);
        assert(s.rider && s.fight.active());
        if(personal) {
            assert(v.control(v.officerId(Role::Lieutenant)));
            assert(skirmish::fire(s.fight,v,s.fight.enemies[1].pos,0.,false));
            assert(s.fight.hits==1 && skirmish::reload(s.fight,v));
            ++s.helped;
        } else {
            s.relieved=true;
            s.rider=0;
        }
        replay(s,v);
        advance(s,v,ranging::remaining(s));
        assert(s.phase==Stage::Return && s.fight.outcome==skirmish::Outcome::Held);
        assert(s.kills+s.helped==6 && v.find(8)->loyalty>76);
        if(!personal)assert(s.fight.elapsed<ranging::Last);
    }
}
void recall() {
    auto v=commission();
    Patrol s;
    advance(s,v,8*Hz);
    const auto ammo=v.forces.front().stores.ammunition;
    v.forces.front().stores.food=0;
    advance(s,v);
    assert(s.phase==Stage::Return && !s.fight.round);
    advance(s,v,s.stride+ranging::RestTime+10);
    assert(s.phase==Stage::Rest && !s.rest && !s.rider && v.forces.front().stores.ammunition==ammo);
}
void corrupt() {
    auto v=commission();
    Patrol s;
    advance(s,v,35*Hz);
    const auto original=ranging::save(s);
    auto reject=[&](const Patrol& bad) {
        assert(!ranging::load(s,v,ranging::save(bad)) && ranging::save(s)==original);
    };
    auto t=s;t.ids[2]=t.ids[3];reject(t);
    t=s;t.ids.back()=v.officerId(Role::Sergeant);reject(t);
    t=s;t.rider=8;reject(t);
    // The shortcut generator and the game can differ by a rounding unit.
    t=s;
    auto& side=t.fight.enemies[4].pos.y;
    side=std::nextafter(side,0.);
    t.aim.y=std::nextafter(t.aim.y,0.);
    Patrol copy;
    const auto portable=ranging::save(t);
    assert(ranging::load(copy,v,portable) && ranging::save(copy)==portable);
    t=s;t.fight.enemies[1].pos.y+=.1;reject(t);
    t=s;t.fight.enemies[9].status=skirmish::Status::Advancing;reject(t);
    t=s;++t.stride;reject(t);
    t=s;t.sortie=-1;reject(t);
    t=s;t.kills=6;reject(t);
    t=s;t.phase=Stage::Rest;reject(t);
    assert(!ranging::load(s,v,original+" ") && !ranging::load(s,v,original.substr(0,100)));
    assert(original==ranging::save(s));
}
}
int main() {
    patrol();relief();recall();corrupt();
    std::printf("Ranging PASS: %d checkpoints across three routes, wounds, rescue and retreat.\n",checkpoints);
}
