#pragma once
#include "SawyerRoad.h"

// The strategic force still recruits and eats through Village. The local
// detachment borrows real identities from it, never detached copies of men.
namespace rev::ranging {
enum class Phase { Idle, March, Fight, Return, Rest };
constexpr int First=6*Hz, Interval=12*Hz, Dispatch=10*Hz, Last=55*Hz, RestTime=35*Hz;
constexpr int Maximum=company::PartySize+2;
struct State {
    Phase phase=Phase::Idle;
    int sortie=0, route=0, stride=0, rest=0;
    std::vector<int> ids;
    int rider=0, hurt=0, wounds=0, kills=0, helped=0, flash=0, lastVolley=0;
    bool relieved=false;
    Point aim{};
    skirmish::State fight{};
};

inline bool visible(const State& s) { return s.phase!=Phase::Idle; }
inline Point station(const State& s) { return {s.route==0?0.:s.route==1?14.:-13.,-19.25}; }
// The freight wagon owns the depot's centre. Form up in the open yard
// beside the store, clear of its wheels and both draft horses.
constexpr Point Hitch{2.5,3.5};
constexpr double Corner=6.25-Hitch.x, Bend=Corner+Hitch.y+19.25;
inline std::array<Point,4> path(const State& s) {
    return {{Hitch,{6.25,Hitch.y},{6.25,-19.25},station(s)}};
}
inline const char* site(const State& s) {
    return s.route==0?"Birch Fork":s.route==1?"Smithy Ridge":"West Hollow";
}
inline int remaining(const State& s) { return s.fight.active()?Last-s.fight.elapsed:0; }
inline bool preparing(const State& s) {
    return s.fight.active() && (s.fight.elapsed+Interval-First)%Interval>=Interval-Hz;
}

namespace detail {
constexpr double Pace=1.4/Hz;
inline double length(const State& s) {return Bend+std::abs(station(s).x-6.25);}
inline int duration(const State& s) {return int(std::ceil(length(s)/Pace));}
inline double direction(const State& s) {return s.route==1?1.:-1.;}
// Fillet both right angles over the last metre. Successive ranks take
// their own turns along the same path, without pivoting the entire file.
inline double bend(double d) {
    return d<=-1.?0.:d>=1.?d:(d+1.)*(d+1.)*.25;
}
inline Point sample(const State& s,double d) {
    const double first=bend(d-Corner), second=bend(d-Bend);
    return {Hitch.x+d-first+direction(s)*second,Hitch.y+second-first};
}
inline Point tangent(const State& s,double d) {
    const auto a=sample(s,d-.1), b=sample(s,d+.1);
    const double dx=b.x-a.x,dy=b.y-a.y,n=std::hypot(dx,dy);
    return {dx/n,dy/n};
}
inline double distance(const State& s) {return std::min(length(s),Pace*s.stride);}
inline int opponents(const State& s) {return s.route==1?4:6;}
inline bool contains(const State& s,int id) {
    return std::find(s.ids.begin(),s.ids.end(),id)!=s.ids.end();
}
inline bool fit(const Village& v,int id) {return sawyer::detail::fit(v.find(id));}
inline int hands(const State& s,const Village& v) {
    int n=0;
    for(int id:s.ids)if(id!=s.rider && fit(v,id))++n;
    return n;
}
} // namespace detail

inline Point centre(const State& s) {return detail::sample(s,detail::distance(s));}
inline Point heading(const State& s) {
    auto f=detail::tangent(s,detail::distance(s));
    if(s.phase==Phase::Return)return {-f.x,-f.y};
    return f;
}
inline Point position(const State& s,int id) {
    const auto at=std::find(s.ids.begin(),s.ids.end(),id);
    if(at==s.ids.end())return {};
    const int n=int(at-s.ids.begin());
    const double d=detail::distance(s);
    // Two files peel out into three ranks facing the contact. Keep the
    // rally point at the head of the column for a rider approaching it.
    const double spread=mill::feather(1.-(detail::length(s)-d)/4.);
    const double lag=(1.-spread)*1.2*((n+1)/2)+spread*1.25*(n/3);
    const double lateral=(1.-spread)*(n==0?0.:n%2?-.53:.53)
                        +spread*(n%3==0?0.:n%3==1?-1.24:1.24);
    const auto p=detail::sample(s,d-lag), f=detail::tangent(s,d-lag);
    return {p.x-lateral*f.y,p.y+lateral*f.x};
}

namespace detail {
inline void depart(State& s,Village& v,const Force& f) {
    if(!fit(v,sawyer::Daniel) || sawyer::detail::recalled(v,f))return;
    State next;
    next.ids.push_back(sawyer::Daniel);
    // Let fresher volunteers take the next watch. Equal fitness rotates
    // the starting place, including any reserves who joined on the road.
    std::vector<int> volunteers;
    for(const auto& m:v.people)
        if(m.id!=sawyer::Daniel && sawyer::detail::fit(&m))volunteers.push_back(m.id);
    if(volunteers.empty())return;
    std::rotate(volunteers.begin(),volunteers.begin()+s.sortie%volunteers.size(),volunteers.end());
    std::stable_sort(volunteers.begin(),volunteers.end(),[&](int a,int b) {
        return v.people[a-1].health>v.people[b-1].health;
    });
    for(int id:volunteers)if(next.ids.size()<company::PartySize)next.ids.push_back(id);
    next.phase=Phase::March;
    next.sortie=s.sortie+1;
    next.route=s.sortie?(s.route+1)%3:0;
    s=std::move(next);
}
inline void regroup(State& s,Village& v,Force* f) {
    s.phase=Phase::Rest;s.rest=RestTime;s.rider=0;
    if(!f || !s.fight.round || v.defense==Defense::Lost)return;
    // Exactly one stop per completed outing. Food and ammunition have
    // real costs, even when the player is on another part of the map.
    if(f->funded) {
        const int rounds=std::max(0,std::min(15-f->stores.ammunition,v.town.ammunition-60));
        const int food=std::max(0,std::min({6,company::Grant.food-f->stores.food,v.town.food-60}));
        v.town.ammunition-=rounds;f->stores.ammunition+=rounds;
        v.town.food-=food;f->stores.food+=food;
    }
    int patient=0;
    for(int id:s.ids) {
        const int hp=v.people[id-1].health;
        if(hp>0 && hp<100 && (!patient || hp<v.people[patient-1].health))patient=id;
    }
    if(patient && f->stores.food>int(s.ids.size())) {
        --f->stores.food;
        company::setHealth(v,patient,std::min(100,v.people[patient-1].health+8));
    }
}
inline Point redcoat(const State& s,int i,int time) {
    const auto p=station(s);
    return {p.x+direction(s)*(10.25+1.16*(i/3)+.07*std::max(0,3*Hz-time)),
            p.y+1.35*((i%3)-1)+.55*(i/3)};
}
inline void contact(State& s) {
    s.phase=Phase::Fight;
    s.fight.round=s.sortie;s.fight.outcome=skirmish::Outcome::Fighting;
    for(int i=0;i<opponents(s);++i) {
        auto& e=s.fight.enemies[i];
        e.status=skirmish::Status::Advancing;
        e.pos=redcoat(s,i,0);e.cooldown=3*Hz+14*i;
    }
}
inline void finish(State& s,Village& v,bool won) {
    s.phase=Phase::Return;s.flash=0;
    s.fight.outcome=won?skirmish::Outcome::Held:skirmish::Outcome::Breached;
    for(auto& e:s.fight.enemies)if(e.alive())skirmish::stop(e,skirmish::Status::Through);
    auto& daniel=v.people[sawyer::Daniel-1];
    const std::string place=site(s);
    if(!won) {
        daniel.loyalty=std::max(0,daniel.loyalty-1);
        company::recordEvent(daniel,"I brought the wounded home from "+place+". We had to yield the road.");
    } else if(s.relieved || s.helped) {
        daniel.loyalty=std::min(100,daniel.loyalty+2);
        company::recordEvent(daniel,"We held "+place+" together. I remember who came.");
    } else company::recordEvent(daniel,"We cleared "+place+" with our own muskets.");
}
inline void enemyFire(State& s,Village& v,int i) {
    auto& e=s.fight.enemies[i];
    if(!e.alive())return;
    e.pos=redcoat(s,i,s.fight.elapsed);
    skirmish::tickDown(e.flash);skirmish::tickDown(e.cooldown);
    if(e.windup) {
        if(--e.windup)return;
        ++e.fired;e.flash=6;e.cooldown=11*Hz;
        if(e.target==s.rider || !fit(v,e.target) || (i+e.fired-1)%3)return;
        auto& m=v.people[e.target-1];
        company::setHealth(v,m.id,std::max(1,m.health-17));
        company::recordEvent(m,std::string("Hit at ")+site(s)+" on Sawyer's patrol.");
        ++s.wounds;s.hurt=m.id;
    } else if(!e.cooldown) {
        int target=0;
        for(size_t j=0;j<s.ids.size();++j) {
            const int id=s.ids[(1+i+e.fired+j)%s.ids.size()];
            if(id==s.rider || !fit(v,id) || id==sawyer::Daniel)continue;
            if(!target || v.people[id-1].health>v.people[target-1].health)target=id;
        }
        if(target) {
            e.target=target;e.aim=position(s,target);e.windup=skirmish::Windup;
        }
    }
}
inline void fight(State& s,Village& v,Force& f) {
    auto& battle=s.fight;
    if(!skirmish::left(battle)){finish(s,v,true);return;}
    ++battle.elapsed;
    for(int i=0;i<opponents(s);++i)enemyFire(s,v,i);
    const int ready=hands(s,v);
    if(ready<2){finish(s,v,false);return;}
    // A message is a decision at first roll call, never a repeating timer.
    if(battle.elapsed==Dispatch && (f.stores.ammunition<ready*2 ||
       (s.wounds && skirmish::left(battle)>=4) || ready<4)) {
        for(int id:s.ids)if(id!=sawyer::Daniel && fit(v,id) &&
           (!s.rider || v.people[id-1].health>=v.people[s.rider-1].health))s.rider=id;
        if(s.rider)company::recordEvent(v.people[s.rider-1],
            std::string("Took Sawyer's appeal to Alder Brook from ")+site(s)+".");
    }
    const bool volley=(battle.elapsed+Interval-First)%Interval==0;
    if(preparing(s) || volley)for(const auto& e:battle.enemies)if(e.alive()){s.aim=e.pos;break;}
    if(volley || (battle.elapsed==Last && s.relieved)) {
        const int shots=std::min(hands(s,v),f.stores.ammunition);
        if(shots) {
            f.stores.ammunition-=shots;s.flash=6;s.lastVolley=shots;
            int hits=shots<2?0:s.relieved && shots>=4?2:1;
            for(auto& e:battle.enemies)if(hits && e.alive()) {
                skirmish::stop(e,skirmish::Status::Down);
                --hits;++s.kills;
            }
        }
    }
    if(!skirmish::left(battle))finish(s,v,true);
    else if(battle.elapsed==Last)finish(s,v,false);
}
} // namespace detail

inline void step(State& s,Village& v) {
    if(v.paused)return;
    auto* f=sawyer::detail::command(v);
    if(s.phase==Phase::Rest && s.rest)--s.rest;
    if(s.phase==Phase::Idle || s.phase==Phase::Rest) {
        if(f && !s.rest)detail::depart(s,v,*f);
        return;
    }
    auto& battle=s.fight;
    if(battle.reload && !--battle.reload)battle.loaded=true;
    for(int* clock:{&battle.volleyReload,&battle.flash,&battle.hitFlash,&battle.volleyFlash,&s.flash})
        skirmish::tickDown(*clock);
    if(s.phase==Phase::Return) {
        if(s.stride)--s.stride;
        if(!s.stride)detail::regroup(s,v,f);
    } else if(!f || !detail::fit(v,sawyer::Daniel) || sawyer::detail::recalled(v,*f)) {
        if(s.phase==Phase::Fight)detail::finish(s,v,!skirmish::left(battle));
        else s.phase=Phase::Return;
    } else if(s.phase==Phase::March) {
        if(++s.stride==detail::duration(s))detail::contact(s);
    } else detail::fight(s,v,*f);
}

inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"RANGE1 "<<int(s.phase)<<' '<<s.sortie<<' '<<s.route<<' '<<s.stride<<' '<<s.rest<<' '
       <<s.rider<<' '<<s.hurt<<' '<<s.wounds<<' '<<s.kills<<' '<<s.helped<<' '<<s.flash<<' '
       <<s.lastVolley<<' '<<s.relieved<<' '<<std::setprecision(17)<<s.aim.x<<' '<<s.aim.y<<' '<<s.ids.size();
    for(int id:s.ids)out<<' '<<id;
    out<<' '<<skirmish::save(s.fight);
    return out.str();
}

inline bool valid(const State& s,const Village& v) {
    if(s.phase==Phase::Idle)return save(s)==save(State{});
    const auto within=[](int n,int cap){return n>=0 && n<=cap;};
    if(s.phase<Phase::March || s.phase>Phase::Rest || s.sortie<1 || s.sortie>10000000 ||
       s.route!=(s.sortie-1)%3 || !within(s.stride,detail::duration(s)) ||
       !within(s.rest,s.phase==Phase::Rest?RestTime:0) || (s.phase==Phase::Rest && (s.stride || s.rider)) ||
       (s.phase==Phase::March && s.stride==detail::duration(s)) ||
       s.ids.size()<2 || s.ids.size()>(s.relieved?Maximum:company::PartySize) ||
       s.ids.front()!=sawyer::Daniel || s.rider==sawyer::Daniel ||
       (s.rider && !detail::contains(s,s.rider)) ||
       (s.wounds?!detail::contains(s,s.hurt):s.hurt!=0))return false;
    for(int id:s.ids) {
        const auto* m=v.find(id);
        if(!m || m->force!=sawyer::Daniel || std::count(s.ids.begin(),s.ids.end(),id)!=1)return false;
    }
    const auto& f=s.fight;
    if(!f.round)return s.phase!=Phase::Fight && s.stride<detail::duration(s) &&
        !s.rider && !s.relieved && !s.hurt && !s.wounds && !s.kills && !s.helped &&
        !s.flash && !s.lastVolley && !s.aim.x && !s.aim.y && skirmish::save(f)==skirmish::save({});
    const int count=detail::opponents(s);
    const int volleys=f.elapsed>=First && f.elapsed<=Last?1+(f.elapsed-First)/Interval:0;
    if(s.phase==Phase::March || f.round!=s.sortie || f.outcome==skirmish::Outcome::Idle ||
       f.active()!=(s.phase==Phase::Fight) || (f.active() && s.stride!=detail::duration(s)) ||
       !within(f.elapsed,Last-int(f.active())) || ((s.rider || s.relieved) && f.elapsed<Dispatch) ||
       !within(s.kills,count) || !within(s.helped,count) || s.kills>volleys*(s.relieved?2:1)+int(f.elapsed==Last && s.relieved) ||
       !within(s.flash,f.active()?6:0) || !within(s.lastVolley,volleys?int(s.ids.size()):0) ||
       ((s.flash || s.kills) && !s.lastVolley) || (s.flash && s.flash!=6-(f.elapsed-First)%Interval) ||
       !within(f.reload,skirmish::Reload) || (f.loaded && f.reload) ||
       !within(f.volleyReload,skirmish::VolleyReload) || !within(f.shots,1+f.elapsed/skirmish::Reload) ||
       !within(f.hits,f.shots) || !within(f.volleyShots,6*(1+f.elapsed/skirmish::VolleyReload)) ||
       !within(f.flash,5) || !within(f.hitFlash,10) || !within(f.volleyFlash,7) ||
       (!f.shots && (!f.loaded || f.flash)) || (!f.hits && f.hitFlash) ||
       (!f.volleyShots && (f.volleyFlash || f.volleyReload)) ||
       f.hurtFlash || f.wounded || f.losses || f.breaches ||
       f.hits>s.helped || s.helped>f.hits+f.volleyShots/2)return false;
    int down=0,through=0,fired=0;
    bool aimed=false;
    for(int i=0;i<int(f.enemies.size());++i) {
        const auto& e=f.enemies[i];
        if(i>=count) {
            if(e.status!=skirmish::Status::Absent || e.pos.x || e.pos.y || e.aim.x || e.aim.y ||
               e.target || e.flash || e.cooldown || e.fired || e.windup)return false;
            continue;
        }
        const auto at=detail::redcoat(s,i,f.elapsed),start=detail::redcoat(s,i,0);
        const auto line=detail::redcoat(s,i,3*Hz);
        if(std::abs(s.aim.x-line.x)<=1.e-9 && std::abs(s.aim.y-line.y)<=1.e-9)aimed=true;
        const int first=3*Hz+14*i+skirmish::Windup;
        const int maximum=f.elapsed<first?0:1+(f.elapsed-first)/(11*Hz+skirmish::Windup);
        // A soldier leaving the encounter has no outstanding hostile target.
        if(e.status<skirmish::Status::Advancing || e.status>skirmish::Status::Through ||
           // Unreal can reassociate the two lateral offsets under /fp:fast.
           // Match the longitudinal tolerance when reading a portable save.
           std::abs(e.pos.y-at.y)>1.e-9 || (e.alive() && std::abs(e.pos.x-at.x)>1.e-9) || e.pos.x<std::min(start.x,at.x)-1.e-9 ||
           e.pos.x>std::max(start.x,at.x)+1.e-9 || !within(e.fired,maximum) ||
           !within(e.cooldown,11*Hz) || !within(e.flash,6) || !within(e.windup,skirmish::Windup) ||
           (e.flash && (!e.fired || e.cooldown!=11*Hz-6+e.flash)) || (e.windup && e.cooldown) ||
           (!e.target && (e.aim.x || e.aim.y || e.flash || e.windup)) ||
           (e.target && (!detail::contains(s,e.target) || e.target==sawyer::Daniel || !e.alive() ||
              !inventory::nearby(e.aim,position(s,e.target),1.e-8))) ||
           (!e.alive() && e.cooldown))return false;
        fired+=e.fired;
        down+=e.status==skirmish::Status::Down;
        through+=e.status==skirmish::Status::Through;
    }
    return within(s.wounds,fired) && down==s.kills+s.helped &&
        (aimed || (!s.aim.x && !s.aim.y && !s.lastVolley)) &&
        (f.outcome!=skirmish::Outcome::Held || down==count) &&
        (f.outcome==skirmish::Outcome::Breached)==(through>0) && (f.active() || !skirmish::left(f));
}

inline bool load(State& result,const Village& v,const std::string& bytes) {
    if(bytes.size()>4096)return false;
    State s;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    std::string tag;
    int phase=0,n=0,outcome=0;
    if(!(in>>tag>>phase>>s.sortie>>s.route>>s.stride>>s.rest>>s.rider>>s.hurt>>s.wounds>>s.kills>>
         s.helped>>s.flash>>s.lastVolley>>s.relieved>>s.aim.x>>s.aim.y>>n) || tag!="RANGE1" ||
       phase<0 || phase>int(Phase::Rest) || n<0 || n>Maximum)return false;
    s.phase=static_cast<Phase>(phase);
    s.ids.resize(n);
    for(int& id:s.ids)if(!(in>>id))return false;
    auto& f=s.fight;
    if(!(in>>tag>>outcome>>f.round>>f.elapsed>>f.reload>>f.volleyReload>>f.loaded
        >>f.hits>>f.shots>>f.volleyShots>>f.wounded>>f.losses>>f.breaches
        >>f.flash>>f.hitFlash>>f.hurtFlash>>f.volleyFlash) ||
       tag!="WATCH1" || outcome<0 || outcome>3)return false;
    f.outcome=static_cast<skirmish::Outcome>(outcome);
    for(auto& e:f.enemies) {
        int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired)
           || status<0 || status>3)return false;
        e.status=static_cast<skirmish::Status>(status);
    }
    if(!valid(s,v) || save(s)!=bytes)return false;
    result=std::move(s);
    return true;
}
} // namespace rev::ranging
