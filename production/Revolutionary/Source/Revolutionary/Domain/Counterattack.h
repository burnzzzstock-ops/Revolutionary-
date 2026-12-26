#pragma once
#include "WagonAmbush.h"
#include "Ranging.h"

// Hold the captured stores. The returning column is still simulated by
// ranging. Only its ammunition and the participating men's memories change.
namespace rev::counter {
constexpr int Strength=5, Last=24*Hz, Salvo=4*Hz, Refit=8*Hz;
struct State {
    skirmish::State fight{};
    Point centre{},alliedAim{};
    std::array<int,3> allies{};
    int hurt=0,volleyHits=0,alliedShots=0,alliedHits=0,alliedFlash=0;
    bool active() const {return fight.active();}
    bool won() const {return fight.outcome==skirmish::Outcome::Held;}
};
inline int remaining(const State& s) {return s.active()?Last-s.fight.elapsed:0;}
inline bool cover(const State& s,Point p) {
    return std::abs(p.x-s.centre.x)<=2.5 && std::abs(p.y-s.centre.y)<=1.6;
}

namespace detail {
inline int first(int i) {return 4*Hz+13*i;}
inline Point station(Point c,int i,int walking) {
    const double range=std::max(4.5,21.-1.4*walking/Hz);
    return {c.x+(i<3?-range:range),c.y+1.5*(i<3?i-1:i-3.5)};
}
inline void finish(State& s,Village& v,bool won) {
    auto& f=s.fight;
    f.outcome=won?skirmish::Outcome::Held:skirmish::Outcome::Breached;
    for(auto& e:f.enemies)if(e.alive()) {
        skirmish::stop(e,skirmish::Status::Through);
        ++f.breaches;
    }
    v.message=won?"The last redcoat fell. The stores are ours.":"We gave up the stores. Get our people home.";
    if(auto* m=company::serving(v,v.officer))
        company::recordEvent(*m,won?"We held the stores against fire from both sides.":
            "I called the retreat and left the stores on the road.");
}
inline void resolve(State& s,Village& v) {
    if(!skirmish::left(s.fight))finish(s,v,true);
}
inline skirmish::Enemy* nearest(State& s,Point from) {
    skirmish::Enemy* best=nullptr;
    double reach=32.;
    for(auto& e:s.fight.enemies)if(e.alive() && inventory::nearby(e.pos,from,reach)) {
        best=&e;
        reach=std::hypot(e.pos.x-from.x,e.pos.y-from.y);
    }
    return best;
}
inline void assist(State& s,Village& v,const ranging::State& patrol) {
    if(patrol.phase!=ranging::Phase::Return || patrol.sortie!=s.fight.round ||
       !inventory::nearby(ranging::centre(patrol),s.centre,18.))return;
    auto* force=sawyer::detail::command(v);
    auto* foe=nearest(s,ranging::centre(patrol));
    if(!force || force->stores.ammunition<3 || !foe)return;
    std::array<int,3> ids{};
    int count=0;
    for(int id:patrol.ids) {
        if(id==patrol.rider || !ranging::detail::fit(v,id) ||
           !inventory::nearby(ranging::position(patrol,id),foe->pos,32.))continue;
        ids[count++]=id;
        if(count==3)break;
    }
    if(count!=3)return;
    s.allies=ids;s.alliedShots=count;s.alliedHits=1;s.alliedFlash=6;s.alliedAim=foe->pos;
    force->stores.ammunition-=count;
    skirmish::stop(*foe,skirmish::Status::Down);
    for(int id:ids)company::recordEvent(v.people[id-1],"Turned back to cover the scouts at the stores.");
    v.message="Sawyer's rear guard turned and fired. One redcoat down!";
    resolve(s,v);
}
inline void wound(State& s,Village& v,const scouting::State& party,const skirmish::Enemy& e) {
    auto* m=company::serving(v,e.target);
    if(!scouting::ready(m) || !scouting::contains(party,e.target))return;
    if(!inventory::nearby(m->pos,e.aim,.85)) {
        if(m->id==v.officer)v.message="Their ball went wide.";
        return;
    }
    const bool sheltered=cover(s,m->pos),controlled=m->id==v.officer;
    // The last officer and two bearers can limp home with both chests.
    // Preserve their ability to reach the depot as on the wagon pursuit.
    int hands=0,officers=0;
    for(int id:party.ids)if(const auto* p=v.find(id);scouting::ready(p)) {
        ++hands;
        if(company::fieldOffice(p->role))++officers;
    }
    const bool needed=hands<=3 || (officers==1 && company::fieldOffice(m->role));
    const int hp=std::max(needed?generals::MinHealth:1,m->health-(sheltered?7:34));
    if(hp>=m->health)return;
    company::setHealth(v,m->id,hp);
    ++s.fight.wounded;s.hurt=m->id;
    if(controlled)s.fight.hurtFlash=12;
    const bool down=!scouting::ready(m);
    v.message=m->name+(down?" fell defending the stores.":sheltered?
        " caught a splinter behind the logs.":" was hit in the open. Get behind the logs!");
    company::recordEvent(*m,v.message);
    if(!down)return;
    ++s.fight.losses;
    if(controlled) {
        const int id=ambush::relief(v,party);
        if(id && v.control(id))v.message+=" "+v.find(id)->name+" takes command.";
    }
}
inline int walking(int elapsed,const skirmish::Enemy& e) {
    return elapsed-e.fired*skirmish::Windup-(e.windup?skirmish::Windup-e.windup:0);
}
inline void advance(State& s,Village& v,const scouting::State& party,int i) {
    auto& e=s.fight.enemies[i];
    if(!e.alive())return;
    skirmish::tickDown(e.flash);skirmish::tickDown(e.cooldown);
    if(e.windup) {
        if(!--e.windup) {
            ++e.fired;e.flash=6;e.cooldown=Refit;
            wound(s,v,party,e);
        }
        return;
    }
    e.pos=station(s.centre,i,walking(s.fight.elapsed,e));
    if(!e.cooldown)if(const auto* m=ambush::targetFor(v,party,e,i)) {
        e.aim=m->pos;e.target=m->id;e.windup=skirmish::Windup;
        if(m->id==v.officer)v.message=i<3?"Aiming from the west! Sidestep!":"Aiming from the east! Sidestep!";
    }
}
} // namespace detail

inline bool start(State& s,Village& v,const scouting::State& party,const ranging::State& patrol) {
    if(s.active() || !party.active || !ambush::relief(v,party) ||
       patrol.fight.outcome!=skirmish::Outcome::Held || patrol.sortie<=s.fight.round ||
       patrol.fight.round!=patrol.sortie || patrol.route!=(patrol.sortie-1)%3)return false;
    s=State{};
    s.centre=ranging::station(patrol);
    auto& f=s.fight;
    f.outcome=skirmish::Outcome::Fighting;f.round=patrol.sortie;
    f.loaded=patrol.fight.loaded;f.reload=patrol.fight.reload;f.volleyReload=patrol.fight.volleyReload;
    for(int i=0;i<Strength;++i) {
        auto& e=f.enemies[i];
        e.status=skirmish::Status::Advancing;
        e.pos=detail::station(s.centre,i,0);e.cooldown=detail::first(i);
    }
    v.message="Three west, two east! Take cover between the logs. Hold fire to 16 m.";
    return true;
}
inline bool withdraw(State& s,Village& v) {
    if(!s.active())return false;
    detail::finish(s,v,false);
    return true;
}
inline bool fire(State& s,Village& v,const scouting::State& party,Point aim,double pitch=0.) {
    if(!party.active || !scouting::contains(party,v.officer) ||
       !skirmish::fire(s.fight,v,aim,pitch,false))return false;
    detail::resolve(s,v);
    return true;
}
inline bool reload(State& s,Village& v,const scouting::State& party) {
    return party.active && scouting::contains(party,v.officer) && skirmish::reload(s.fight,v);
}
inline bool volley(State& s,Village& v,const scouting::State& party) {
    auto& f=s.fight;
    if(!s.active() || v.paused || !party.active || !inventory::valid(v))return false;
    if(f.volleyReload)return skirmish::refuse(v,"The scouts are still reloading.");
    int shots=0,hits=0,credit=0;
    for(int id:party.ids) {
        auto* m=company::serving(v,id);
        if(!scouting::ready(m) || company::fieldOffice(m->role) || !m->issuedAmmo)continue;
        auto* foe=detail::nearest(s,m->pos);
        if(!foe)continue;
        --m->issuedAmmo;--v.pack.ammunition;++shots;
        credit+=inventory::nearby(m->pos,foe->pos,16.)?2:1;
        if(credit>=4) {
            skirmish::stop(*foe,skirmish::Status::Down);
            credit-=4;++hits;
        }
    }
    if(!shots)return skirmish::refuse(v,"Bring armed scouts within 32 m of the counterattack.");
    f.volleyShots+=shots;f.volleyReload=skirmish::VolleyReload;f.volleyFlash=7;
    s.volleyHits+=hits;
    v.message=std::to_string(shots)+" scouts fired. "+std::to_string(hits)+" redcoats down.";
    detail::resolve(s,v);
    return true;
}
inline void step(State& s,Village& v,const scouting::State& party,const ranging::State& patrol) {
    if(!s.active() || v.paused || !party.active)return;
    auto& f=s.fight;
    ++f.elapsed;
    if(f.reload && !--f.reload)f.loaded=true;
    for(int* n:{&f.volleyReload,&f.flash,&f.hitFlash,&f.hurtFlash,&f.volleyFlash,&s.alliedFlash})
        skirmish::tickDown(*n);
    for(int i=0;i<Strength;++i)detail::advance(s,v,party,i);
    if(f.elapsed==Salvo)detail::assist(s,v,patrol);
    if(f.elapsed==Last)withdraw(s,v);
}

inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(17)<<"COUNTER1 "<<s.centre.x<<' '<<s.centre.y<<' '<<s.hurt<<' '<<s.volleyHits
       <<' '<<s.alliedShots<<' '<<s.alliedHits<<' '<<s.alliedFlash<<' '<<s.alliedAim.x<<' '<<s.alliedAim.y;
    for(int id:s.allies)out<<' '<<id;
    out<<' '<<skirmish::save(s.fight);
    return out.str();
}
inline bool valid(const State& s,const Village& v,const scouting::State& party) {
    const auto& f=s.fight;
    if(f.outcome==skirmish::Outcome::Idle)return save(s)==save(State{});
    if(!party.active || f.outcome<skirmish::Outcome::Fighting || f.outcome>skirmish::Outcome::Breached ||
       f.round<1 || f.round>10000000 || f.elapsed<0 || f.elapsed>Last ||
       (f.elapsed==Last && f.outcome!=skirmish::Outcome::Breached))return false;
    ranging::State route;
    route.route=(f.round-1)%3;
    const auto site=ranging::station(route);
    const auto within=[](int n,int cap){return n>=0 && n<=cap;};
    if(s.centre.x!=site.x || s.centre.y!=site.y ||
       !within(f.reload,skirmish::Reload) || (f.loaded && f.reload) ||
       !within(f.volleyReload,skirmish::VolleyReload) ||
       !within(f.shots,(f.elapsed+f.reload)/skirmish::Reload+int(!f.loaded && !f.reload)) ||
       !within(f.hits,f.shots) ||
       !within(f.volleyShots,6*((f.elapsed+f.volleyReload)/skirmish::VolleyReload)) ||
       !within(s.volleyHits,f.volleyShots/2) || !within(f.flash,f.shots?5:0) ||
       !within(f.hitFlash,f.hits?10:0) || !within(f.hurtFlash,f.wounded?12:0) ||
       !within(f.volleyFlash,f.volleyShots?7:0) ||
       (f.flash && (f.loaded || (f.reload && f.reload<skirmish::Reload-5+f.flash))) ||
       (f.volleyShots && f.volleyFlash!=std::max(0,7+f.volleyReload-skirmish::VolleyReload)) ||
       (f.wounded?(!v.find(s.hurt) || !scouting::contains(party,s.hurt)):s.hurt!=0))return false;
    if(s.alliedHits) {
        if(s.alliedHits!=1 || s.alliedShots!=3 || f.elapsed<Salvo ||
           s.alliedFlash!=std::max(0,6+Salvo-f.elapsed))return false;
        bool matched=false;
        for(int i=0;i<Strength;++i)
            if(inventory::nearby(detail::station(site,i,Salvo),s.alliedAim,1.e-8) &&
               f.enemies[i].status==skirmish::Status::Down &&
               inventory::nearby(f.enemies[i].pos,s.alliedAim,1.e-8))matched=true;
        if(!matched)return false;
        for(int id:s.allies) {
            const auto* m=v.find(id);
            if(!m || m->force!=sawyer::Daniel || std::count(s.allies.begin(),s.allies.end(),id)!=1)return false;
        }
    } else if(s.alliedShots || s.alliedFlash || s.alliedAim.x || s.alliedAim.y ||
              s.allies[0] || s.allies[1] || s.allies[2])return false;
    int down=0,through=0,fired=0;
    for(int i=0;i<int(f.enemies.size());++i) {
        const auto& e=f.enemies[i];
        if(i>=Strength) {
            if(e.status!=skirmish::Status::Absent || e.pos.x || e.pos.y || e.aim.x || e.aim.y ||
               e.windup || e.flash || e.target || e.cooldown || e.fired)return false;
            continue;
        }
        const int first=detail::first(i)+skirmish::Windup;
        const int maximum=f.elapsed<first?0:1+(f.elapsed-first)/(Refit+skirmish::Windup);
        if(e.status<skirmish::Status::Advancing || e.status>skirmish::Status::Through ||
           !within(e.fired,maximum) || !within(e.cooldown,Refit) || !within(e.windup,skirmish::Windup) ||
           !within(e.flash,6) || (e.flash && (!e.fired || e.cooldown!=Refit-6+e.flash)) ||
           (e.alive() && !e.fired && e.cooldown!=std::max(0,detail::first(i)-f.elapsed)) ||
           (e.windup && (e.cooldown || f.elapsed<first-e.windup+e.fired*(Refit+skirmish::Windup))) ||
           (!e.target && (e.aim.x || e.aim.y || e.windup || e.flash || (e.alive() && e.fired))) ||
           (e.target && (!e.alive() || (!e.windup && !e.fired) || !v.find(e.target) ||
              !scouting::contains(party,e.target) || !(std::abs(e.aim.x)<=112.) ||
              !(std::abs(e.aim.y)<=40.) || (e.windup && !inventory::nearby(e.pos,e.aim,27.000001)))) ||
           (!e.alive() && e.cooldown))return false;
        const auto from=detail::station(site,i,0);
        const auto at=detail::station(site,i,detail::walking(f.elapsed,e));
        if(!(std::abs(e.pos.y-at.y)<=1.e-8) || (e.alive() && !(std::abs(e.pos.x-at.x)<=1.e-8)) ||
           !(e.pos.x>=std::min(from.x,at.x)-1.e-8 && e.pos.x<=std::max(from.x,at.x)+1.e-8))return false;
        down+=e.status==skirmish::Status::Down;
        through+=e.status==skirmish::Status::Through;
        fired+=e.fired;
    }
    return through==f.breaches && down==f.hits+s.volleyHits+s.alliedHits &&
        within(f.wounded,fired) && within(f.losses,f.wounded) &&
        s.active()==(skirmish::left(f)>0) && s.won()==(down==Strength) &&
        (f.outcome==skirmish::Outcome::Breached)==(through>0);
}
inline bool load(State& result,const Village& v,const scouting::State& party,const std::string& bytes) {
    if(bytes.size()>4096)return false;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    State s;
    std::string tag;
    if(!(in>>tag>>s.centre.x>>s.centre.y>>s.hurt>>s.volleyHits>>s.alliedShots>>s.alliedHits>>
         s.alliedFlash>>s.alliedAim.x>>s.alliedAim.y) || tag!="COUNTER1")return false;
    for(int& id:s.allies)if(!(in>>id))return false;
    auto& f=s.fight;
    int outcome=0;
    if(!(in>>tag>>outcome>>f.round>>f.elapsed>>f.reload>>f.volleyReload>>f.loaded>>f.hits>>f.shots>>
         f.volleyShots>>f.wounded>>f.losses>>f.breaches>>f.flash>>f.hitFlash>>f.hurtFlash>>f.volleyFlash) ||
       tag!="WATCH1" || outcome<0 || outcome>3)return false;
    f.outcome=static_cast<skirmish::Outcome>(outcome);
    for(auto& e:f.enemies) {
        int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired)
           || status<0 || status>3)return false;
        e.status=static_cast<skirmish::Status>(status);
    }
    if(!valid(s,v,party) || save(s)!=bytes)return false;
    result=std::move(s);
    return true;
}
} // namespace rev::counter
