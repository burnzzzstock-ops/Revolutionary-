#pragma once
#include "Company.h"
#include "MillRoad.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

// The Long Watch. One optional encounter, using the same members, health,
// stores and movement as Village. Time ratios and hit radii are gameplay tuning.
namespace rev::skirmish {
constexpr int Reload=4*Hz, VolleyReload=9*Hz, Windup=30, BreachLimit=3;
constexpr double Line=31.;
enum class Outcome { Idle, Fighting, Held, Breached };
enum class Status { Absent, Advancing, Down, Through };
struct Enemy {
    Point pos{},aim{};
    Status status=Status::Absent;
    int windup=0,flash=0,target=0,cooldown=0,fired=0;
    bool alive() const {return status==Status::Advancing;}
};
struct State {
    Outcome outcome=Outcome::Idle;
    int round=0,elapsed=0,reload=0,volleyReload=0;
    bool loaded=true;
    int hits=0,shots=0,volleyShots=0,wounded=0,losses=0,breaches=0;
    int flash=0,hitFlash=0,hurtFlash=0,volleyFlash=0;
    std::array<Enemy,18> enemies{};
    bool active() const {return outcome==Outcome::Fighting;}
};
inline int left(const State& s) {
    return int(std::count_if(s.enemies.begin(),s.enemies.end(),[](const Enemy& e){return e.alive();}));
}
inline bool fit(const Member& p) {
    return company::personal(p) && p.health>=generals::MinHealth;
}
inline bool refuse(Village& v,const char* reason) {
    v.message=reason;return false;
}
inline int sizeFor(int round) {return 10+2*std::clamp(round-1,0,4);}
inline double startX(int i) {return 54.+3.5*(i/2)+1.25*(i%2);}
inline double lane(int i,double x) {
    // Stay out of the camp and its crates. Funnel two files onto the deck.
    const double spread=(i%2?.8:1.8)+.15*((i/2)%3);
    return (i%2?1.:-1.)*(.90+spread*std::clamp((x-44.)/9.,0.,1.));
}
inline bool start(State& s,Village& v) {
    if(s.active() || v.paused)return false;
    if(v.defense==Defense::Approaching || v.away())
        return refuse(v,"Finish the defense and recall the company to Alder Brook first.");
    if(std::none_of(v.people.begin(),v.people.end(),fit))
        return refuse(v,"No one is fit for the watch. Rest or recruit first.");
    if(v.officer && !fit(*v.find(v.officer)))v.control(0);
    if(!v.officer && !v.order({30,0}))return false;
    const int wave=std::min(s.round+1,100000);
    s=State{};
    s.round=wave;s.outcome=Outcome::Fighting;
    for(int i=0;i<sizeFor(wave);++i) {
        auto& e=s.enemies[i];
        e.status=Status::Advancing;
        e.pos={startX(i),lane(i,startX(i))};
        e.cooldown=Hz*(2+i/2)+i%2*14;
    }
    v.message="British patrol on the east road. Stop them before three reach the west bank.";
    return true;
}

inline void resolve(State& s,Village& v) {
    if(!s.active())return;
    if(s.breaches>=BreachLimit) {
        s.outcome=Outcome::Breached;
        v.support=std::max(0,v.support-6);
        v.message="The British reached the village. Support fell by 6. Regroup for another watch.";
    } else if(!left(s)) {
        s.outcome=Outcome::Held;
        v.support=std::min(100,v.support+4);
        v.town.funds=std::min(1000000000,v.town.funds+12);
        v.message="Alder Brook held. The council awards 12 funds and 4 support.";
    }
}
inline void stop(Enemy& e,Status result) {
    e.status=result;
    e.windup=e.flash=e.target=e.cooldown=0;
    e.aim={};
}
inline bool ready(const Village& v) {
    const Member* p=v.find(v.officer);
    return p && fit(*p) && company::fieldOffice(p->role);
}
inline bool reload(State& s,Village& v) {
    if(!s.active() || v.paused || s.loaded || s.reload || !ready(v))return false;
    if(!v.find(v.officer)->issuedAmmo)
        return refuse(v,"No cartridges. Rejoin the company to collect any spare rounds.");
    s.reload=Reload;
    v.message="Loading. Keep moving or shelter behind a rail.";
    return true;
}
// The camera supplies a point on the aiming line. The nearest intersected
// enemy takes the shot, even if the player aimed at a farther rank.
inline const Enemy* sight(const State& s,Point origin,Point aim,double pitchDegrees=0.) {
    const double dx=aim.x-origin.x,dy=aim.y-origin.y,len=std::hypot(dx,dy);
    if(!std::isfinite(len) || len<1.e-6 || !(std::abs(pitchDegrees)<90.))return nullptr;
    const double slope=std::tan(pitchDegrees*.017453292519943295);
    const Enemy* hit=nullptr;
    double nearest=0.;
    for(const auto& e:s.enemies)if(e.alive()) {
        const double x=e.pos.x-origin.x,y=e.pos.y-origin.y;
        const double along=x*(dx/len)+y*(dy/len);
        const double across=std::abs(x*(dy/len)-y*(dx/len));
        const double height=1.66+mill::height(origin.x,origin.y)+along*slope-mill::height(e.pos.x,e.pos.y);
        if(along>0 && across<=.53 && height>=.05 && height<=1.95 && (!hit || along<nearest)) {
            nearest=along;hit=&e;
        }
    }
    return hit;
}
inline bool fire(State& s,Village& v,Point aimWorld,double pitchDegrees=0.,bool resolveWatch=true) {
    if(!s.active() || v.paused || !ready(v))return false;
    if(!s.loaded)return refuse(v,s.reload?"Still loading.":"Reload your musket first.");
    auto& officer=*company::serving(v,v.officer);
    const double distance=std::hypot(aimWorld.x-officer.pos.x,aimWorld.y-officer.pos.y);
    if(!std::isfinite(distance) || distance<1.e-6 || !std::isfinite(pitchDegrees))return false;
    if(!officer.issuedAmmo || !inventory::valid(v))
        return refuse(v,"Out of cartridges. Rejoin the company for supplies.");
    --officer.issuedAmmo;--v.pack.ammunition;
    s.loaded=false;s.flash=5;++s.shots;
    const auto* hit=sight(s,officer.pos,aimWorld,pitchDegrees);
    if(hit) {
        stop(s.enemies[hit-s.enemies.data()],Status::Down);
        s.hitFlash=10;++s.hits;
        v.message="Hit. Reload or call for a volley.";
    } else v.message="Miss. Reload before the next rank closes.";
    if(resolveWatch)resolve(s,v);
    return true;
}

// Take a nearby six-person firing party. Each soldier contributes one shot
// against an enemy in range. Waiting until they close doubles the effect.
inline Enemy* foremost(State& s,Point from,double reach) {
    Enemy* result=nullptr;
    for(auto& e:s.enemies)if(e.alive() && inventory::nearby(from,e.pos,reach) &&
        (!result || e.pos.x<result->pos.x))result=&e;
    return result;
}
inline bool volley(State& s,Village& v) {
    if(!s.active() || v.paused || !inventory::valid(v))return false;
    if(s.volleyReload)return refuse(v,"The firing party is still loading.");
    int count=0,dropped=0;
    const auto* officer=v.find(v.officer);
    // Only companions join the firing party. Switching officers cannot
    // spend the same loaded shot through both the squad and personal views.
    for(auto& p:v.people) {
        if(!fit(p) || company::fieldOffice(p.role) || !p.issuedAmmo ||
           !inventory::nearby(p.pos,v.band,9.) ||
           (officer && !inventory::nearby(p.pos,officer->pos,15.)))continue;
        Enemy* target=foremost(s,p.pos,36.);
        if(!target)continue;
        --p.issuedAmmo;--v.pack.ammunition;++count;
        if(count==6 || (count==3 && inventory::nearby(p.pos,target->pos,22.))) {
            stop(*target,Status::Down);++dropped;
        }
        if(count==6)break;
    }
    if(!count)return refuse(v,"Bring armed companions close. Volley range is 36 metres.");
    s.volleyShots+=count;s.volleyReload=VolleyReload;s.volleyFlash=7;
    v.message="Volley. "+std::to_string(count)+" fired, "+std::to_string(dropped)+" British down.";
    resolve(s,v);
    return true;
}

inline void wound(State& s,Village& v,Member& p,bool sheltered) {
    const bool controlled=p.id==v.officer;
    const int remaining=std::max(1,p.health-(sheltered?9:35));
    company::setHealth(v,p.id,remaining);
    ++s.wounded;
    if(controlled)s.hurtFlash=12;
    const bool down=!fit(p);
    const std::string result=down?" fell wounded at Alder Brook.":
        sheltered?" took a graze behind the rail.":" was hit on the Long Watch.";
    company::recordEvent(p,"Watch "+std::to_string(s.round)+". "+p.name+result);
    v.message=p.name+result;
    if(!down)return;
    ++s.losses;
    if(!controlled)return;
    v.control(0);
    for(const auto& replacement:v.people)if(fit(replacement) && company::fieldOffice(replacement.role)
        && v.control(replacement.id)) {
        v.message+=" "+replacement.name+" takes command.";
        return;
    }
    v.message+=" Direct the company from above.";
}
inline const Member* choose(const Village& v,const Enemy& e,int index) {
    // Alternate pressure on the possessed officer and the leading ranks.
    // Preserve each target and aim point throughout the warning.
    const Member* best=nullptr;
    double score=0;
    for(const auto& p:v.people)if(fit(p) && inventory::nearby(p.pos,e.pos,27.)) {
        if(p.id==v.officer && (index+e.fired)%3==0)return &p;
        const double range=std::hypot(p.pos.x-e.pos.x,p.pos.y-e.pos.y);
        const double cost=range+.8*((p.id+index+e.fired)%6);
        if(!best || cost<score){best=&p;score=cost;}
    }
    return best;
}
inline void tickDown(int& n) {if(n)--n;}

// Run once per simulation tick after Village::step. No rendering state or
// wall-clock time participates. The caller supplies completed fieldworks.
template<class Cover>
inline void step(State& s,Village& v,const Cover& covered,bool lookout=false) {
    if(!s.active() || v.paused)return;
    ++s.elapsed;
    if(s.reload && !--s.reload)s.loaded=true;
    tickDown(s.volleyReload);tickDown(s.flash);tickDown(s.volleyFlash);
    tickDown(s.hitFlash);tickDown(s.hurtFlash);
    for(int i=0;i<int(s.enemies.size());++i) {
        auto& e=s.enemies[i];
        if(!e.alive())continue;
        tickDown(e.flash);tickDown(e.cooldown);
        if(e.windup) {
            if(!--e.windup) {
                ++e.fired;e.flash=6;e.cooldown=8*Hz;
                Member* target=company::serving(v,e.target);
                if(target && fit(*target) && inventory::nearby(target->pos,e.aim,.85))
                    wound(s,v,*target,covered(target->pos));
                else if(e.target==v.officer)v.message="Their shot went wide.";
            }
            continue;
        }
        if(!e.cooldown && e.fired<2 && e.pos.x>34.) {
            if(const Member* target=choose(v,e,i)) {
                e.aim=target->pos;e.target=target->id;
                e.windup=Windup+(lookout?15:0);
                if(e.target==v.officer)v.message="They have you in their sights. Sidestep now!";
                continue;
            }
        }
        // Keep the second rank behind a file mate who has stopped to aim.
        double next=e.pos.x-.06;
        for(int j=i-2;j>=0;j-=2)if(s.enemies[j].alive()) {
            next=std::max(next,s.enemies[j].pos.x+1.05);break;
        }
        e.pos={std::max(Line,next),lane(i,next)};
        if(e.pos.x<=Line) {
            stop(e,Status::Through);
            ++s.breaches;
            v.message="Through the line! "+std::to_string(BreachLimit-s.breaches)+" more and the road falls.";
            resolve(s,v);
            if(!s.active())return;
        }
    }
}
inline void step(State& s,Village& v) {step(s,v,[](Point){return false;});}

#include "SkirmishSave.inl"
} // namespace rev::skirmish
