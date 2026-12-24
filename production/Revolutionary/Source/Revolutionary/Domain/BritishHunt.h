#pragma once
#include "WagonAmbush.h"
#include "RaidCargo.h"

// A flying party follows the trace left by a looted convoy. The original
// escort remains captured. Only the officer's musket and volley clocks cross
// from that encounter into this one. Hits, casualties and pursuers are new.
namespace rev::hunt {
constexpr int ShakeTicks=3*Hz, MaxTicks=45*Hz, Refit=6*Hz;
struct State {
    skirmish::State fight{};
    Point lastSeen{};
    int lost=0;
    bool heavy=false;
    bool active() const {return fight.active();}
};
inline int strength(int raids) {return 2+std::clamp(raids,1,3);}
inline bool start(State& h,Village& v,const scouting::State& party,const ambush::State& op,
                  const spoils::State& loot,int raids) {
    auto& f=h.fight;
    if(f.outcome!=skirmish::Outcome::Idle || v.paused || !party.active || !op.captured() ||
       !spoils::loaded(loot) || raids<1 || raids>10000000 || !ambush::relief(v,party))return false;
    h.heavy=spoils::hauling(loot);
    h.lastSeen=op.wagon;
    f.round=raids;f.outcome=skirmish::Outcome::Fighting;
    f.loaded=op.fight.loaded;f.reload=op.fight.reload;f.volleyReload=op.fight.volleyReload;
    // Approach along the road behind the turning team. At the ends of the
    // map the patrol comes from the opposite direction, cutting off the fork.
    const double side=op.wagon.x< -25. || (op.wagon.x>=.35 && op.wagon.x<10.)?1.:-1.;
    for(int i=0;i<strength(raids);++i) {
        auto& e=f.enemies[i];
        e.status=skirmish::Status::Advancing;
        e.pos={op.wagon.x+side*(18.+1.5*(i/2)),op.wagon.y+(i%2?-1.:1.)};
        e.cooldown=2*Hz+9*i;
    }
    v.message=std::to_string(strength(raids))+" redcoats "+(side>0.?"east":"west")+
        (h.heavy?"! They can follow our wheel ruts. Keep the team moving.":"! Get off the track and hide or run for home.");
    return true;
}
inline void clearRoad(State& h,Village& v,const char* note) {
    h.fight.outcome=skirmish::Outcome::Held;
    v.message=note;
    if(auto* p=company::serving(v,v.officer))company::recordEvent(*p,note);
}
inline void reveal(State& h,Village& v) {
    h.lost=0;
    if(const auto* p=v.find(v.officer))h.lastSeen=p->pos;
    if(!skirmish::left(h.fight))clearRoad(h,v,"The last pursuer fell. Bring the load home.");
}
inline bool fire(State& h,Village& v,const scouting::State& party,Point aim,double pitch=0.) {
    if(!party.active || !scouting::contains(party,v.officer) ||
       !skirmish::fire(h.fight,v,aim,pitch,false))return false;
    reveal(h,v);
    return true;
}
inline bool reload(State& h,Village& v,const scouting::State& party) {
    return party.active && scouting::contains(party,v.officer) && skirmish::reload(h.fight,v);
}
inline bool volley(State& h,Village& v,const scouting::State& party) {
    if(!h.active() || v.paused || !party.active || !inventory::valid(v))return false;
    if(h.fight.volleyReload)return skirmish::refuse(v,"The scouts are still reloading.");
    // Use the same cartridge, distance and pair rules as the ambush. The
    // pursuers already heard the shooting, so there is no surprise bonus.
    ambush::State line;
    line.fight=h.fight;line.revealed=true;
    const int shots=ambush::fireParty(line,v,party);
    if(!shots)return skirmish::refuse(v,"Bring armed scouts within 32 m of the pursuers.");
    h.fight=line.fight;
    v.message=std::to_string(shots)+" scouts fired back. "+std::to_string(skirmish::left(h.fight))+" still following.";
    reveal(h,v);
    return true;
}

namespace detail {
inline void wound(State& h,Village& v,const scouting::State& party,const spoils::State& loot,
                  const skirmish::Enemy& e) {
    auto* m=company::serving(v,e.target);
    if(!scouting::ready(m) || !scouting::contains(party,e.target))return;
    // A moving file can dodge a ball. The broad, slower team can still
    // catch a graze. Waiting on the road gives the hunters a clean shot.
    const double moved=march::distance(e.aim,m->pos);
    if(moved>(h.heavy?3.25:.85))return;
    const bool graze=moved>.85 || ambush::cover(m->pos);
    int hands=0,officers=0;
    for(int id:party.ids)if(const auto* p=v.find(id);scouting::ready(p)) {
        ++hands;
        if(company::fieldOffice(p->role))++officers;
    }
    // An injured last officer can still give orders. Keep the minimum crew
    // walking wounded so that a full load never becomes impossible to unload.
    const bool needed=hands<=spoils::used(loot) || (company::fieldOffice(m->role) && officers==1);
    const int health=std::max((needed || graze)?generals::MinHealth:1,m->health-(graze?6:32));
    if(health>=m->health)return;
    const bool controlled=m->id==v.officer;
    company::setHealth(v,m->id,health);
    ++h.fight.wounded;
    if(controlled)h.fight.hurtFlash=12;
    v.message=m->name+(graze?" caught a graze on the way home.":skirmish::fit(*m)?
        " was hit by the pursuit. Keep moving!":" fell wounded on the way home.");
    company::recordEvent(*m,v.message);
    if(skirmish::fit(*m))return;
    ++h.fight.losses;
    if(controlled) {
        const int next=ambush::relief(v,party);
        if(next && v.control(next))v.message+=" "+v.find(next)->name+" takes command.";
    }
}
inline void follow(State& h,skirmish::Enemy& e,int i) {
    const double distance=march::distance(e.pos,h.lastSeen);
    if(distance<5.)return;
    const double pace=(h.heavy?3.8:h.lost?1.8:2.9)/Hz;
    const Point to{e.pos.x+pace*(h.lastSeen.x-e.pos.x)/distance,
                   e.pos.y+pace*(h.lastSeen.y-e.pos.y)/distance};
    // Close in files without piling into a man who stopped to fire.
    for(int j=0;j<strength(h.fight.round);++j)if(j!=i) {
        const auto& other=h.fight.enemies[j];
        if(other.alive() && inventory::nearby(other.pos,to,.98))return;
    }
    e.pos=to;
}
} // namespace detail

inline void step(State& h,Village& v,const scouting::State& party,const spoils::State& loot) {
    if(!h.active() || v.paused || !party.active)return;
    auto& f=h.fight;
    const auto* lead=v.find(v.officer?v.officer:ambush::relief(v,party));
    if(!lead || !spoils::loaded(loot))return;
    ++f.elapsed;
    if(f.reload && !--f.reload)f.loaded=true;
    skirmish::tickDown(f.volleyReload);skirmish::tickDown(f.volleyFlash);
    skirmish::tickDown(f.flash);skirmish::tickDown(f.hitFlash);skirmish::tickDown(f.hurtFlash);
    if(lead->pos.y>=-10.) {
        h.lastSeen=lead->pos;
        clearRoad(h,v,"The redcoats turned back at the village pickets. Make for the depot.");return;
    }
    if(f.elapsed>=MaxTicks) {
        clearRoad(h,v,"A recall from the road. The British have broken off the hunt.");return;
    }
    h.heavy=spoils::hauling(loot);
    bool seen=h.heavy || f.flash || f.volleyFlash;
    for(const auto& e:f.enemies)if(e.alive() && scouting::near(party,v,e.pos,party.hidden?9.:23.))seen=true;
    if(seen) {h.lost=0;h.lastSeen=lead->pos;}
    else if(++h.lost>=ShakeTicks) {
        clearRoad(h,v,"We lost them in the birches. Take the packs home.");return;
    } else if(h.lost==1)v.message="They lost sight of us. Stay clear and hold fire.";
    for(int i=0;i<strength(f.round);++i) {
        auto& e=f.enemies[i];
        if(!e.alive())continue;
        skirmish::tickDown(e.flash);skirmish::tickDown(e.cooldown);
        if(e.windup) {
            if(!--e.windup) {
                ++e.fired;e.flash=6;e.cooldown=Refit;
                detail::wound(h,v,party,loot,e);
            }
            continue;
        }
        if(seen && !e.cooldown && e.fired<4) {
            const auto* p=ambush::targetFor(v,party,e,i);
            if(p && inventory::nearby(p->pos,e.pos,h.heavy?20.:14.)) {
                e.target=p->id;e.aim=p->pos;e.windup=skirmish::Windup;
                if(e.target==v.officer)v.message="A redcoat is aiming at you. Break away!";
                continue;
            }
        }
        detail::follow(h,e,i);
    }
}

inline std::string save(const State& h) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"HUNT1 "<<h.heavy<<' '<<h.lost<<' '<<std::setprecision(17)<<h.lastSeen.x<<' '<<h.lastSeen.y<<' '
       <<skirmish::save(h.fight);
    return out.str();
}
inline bool load(State& result,const Village& v,const scouting::State& party,const std::string& bytes) {
    if(bytes.empty() || bytes.size()>4096)return false;
    if(bytes==save(State{})){result={};return true;}
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    State h;
    auto& f=h.fight;
    int outcome=0;
    std::string tag;
    if(!(in>>tag>>h.heavy>>h.lost>>h.lastSeen.x>>h.lastSeen.y) || tag!="HUNT1" ||
       !(in>>tag>>outcome>>f.round>>f.elapsed>>f.reload>>f.volleyReload>>f.loaded
         >>f.hits>>f.shots>>f.volleyShots>>f.wounded>>f.losses>>f.breaches
         >>f.flash>>f.hitFlash>>f.hurtFlash>>f.volleyFlash) || tag!="WATCH1" ||
       (outcome!=int(skirmish::Outcome::Fighting) && outcome!=int(skirmish::Outcome::Held)))return false;
    f.outcome=static_cast<skirmish::Outcome>(outcome);
    const auto valid=[](int n,int cap){return n>=0 && n<=cap;};
    const auto point=[](Point p){return p.x>=-48. && p.x<=mill::End && std::abs(p.y)<=40.;};
    if(!party.active || !ambush::relief(v,party) || f.round<1 || f.round>10000000 ||
       !valid(f.elapsed,MaxTicks) || !valid(h.lost,std::min(f.elapsed,ShakeTicks)) || !point(h.lastSeen) ||
       (h.heavy && h.lost) || f.breaches || !valid(f.reload,skirmish::Reload) || (f.loaded && f.reload) ||
       !valid(f.volleyReload,skirmish::VolleyReload) || !valid(f.shots,1+f.elapsed/skirmish::Reload) ||
       !valid(f.hits,f.shots) || !valid(f.volleyShots,6*(1+f.elapsed/skirmish::VolleyReload)) ||
       !valid(f.wounded,20) || !valid(f.losses,f.wounded) ||
       !valid(f.flash,5) || !valid(f.hitFlash,10) || !valid(f.hurtFlash,12) || !valid(f.volleyFlash,7) ||
       (f.flash && (!f.shots || f.loaded)) || (f.hitFlash && !f.hits) || (f.hurtFlash && !f.wounded) ||
       (f.volleyFlash && !f.volleyShots))return false;
    int down=0,fired=0;
    for(int i=0;i<strength(f.round);++i) {
        auto& e=f.enemies[i];
        int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired) ||
           (status!=int(skirmish::Status::Advancing) && status!=int(skirmish::Status::Down)))return false;
        e.status=static_cast<skirmish::Status>(status);
        const int first=2*Hz+9*i+skirmish::Windup;
        const int possible=f.elapsed<first?0:1+(f.elapsed-first)/(skirmish::Windup+Refit);
        if(!point(e.pos) || !point(e.aim) || !valid(e.windup,skirmish::Windup) ||
           !valid(e.fired,std::min(4,possible)) || !valid(e.flash,6) || !valid(e.cooldown,Refit) ||
           (e.target && (!v.find(e.target) || !scouting::contains(party,e.target))) ||
           (!e.target && (e.aim.x || e.aim.y || e.windup || e.flash || (e.alive() && e.fired))) ||
           (e.windup && (e.cooldown || e.fired==4 || !inventory::nearby(e.aim,e.pos,20.))) ||
           (e.flash && (!e.fired || e.cooldown!=Refit-6+e.flash)) ||
           (!e.alive() && (e.cooldown || e.target)))return false;
        fired+=e.fired;
        down+=!e.alive();
    }
    const bool settled=h.lost==ShakeTicks || f.elapsed>=MaxTicks || down==strength(f.round);
    if(f.wounded>fired || f.hits>down || down>f.hits+f.volleyShots/2 ||
       (f.active()?settled:(!settled && h.lastSeen.y< -10.)) || save(h)!=bytes)return false;
    result=h;return true;
}
} // namespace rev::hunt
