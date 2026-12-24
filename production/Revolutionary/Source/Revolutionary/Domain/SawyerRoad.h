#pragma once
#include "Skirmish.h"

// A tactical detachment of the commissioned force. Member records and the
// command's stores remain authoritative even while the player is elsewhere.
namespace rev::sawyer {
constexpr int Daniel=8, Opponents=5, First=4*Hz, Interval=6*Hz, Last=First+3*Interval, Exit=6*Hz;
// Between the smithy roof and the northern plots. Both ranks and their
// bullet targets use the same world-space centre.
inline constexpr Point ForkCentre{5.45,-19.25};
struct State {
    skirmish::State fight{};
    std::vector<int> ids;
    bool west=false;
    int flash=0, helped=0, kills=0, hurt=0, wounds=0, lastVolley=0, departing=0;
    Point aim{};
};
inline bool visible(const State& s) {
    return s.fight.outcome!=skirmish::Outcome::Idle && s.departing<Exit;
}
inline bool preparing(const State& s) {
    const int t=s.fight.elapsed;
    return s.fight.active() && t>=First-Hz && (t+Interval-First)%Interval>=Interval-Hz;
}

namespace detail {
inline Point station(bool west,int i,int tick) {
    // Two staggered ranks walk into the clearing from opposite sides.
    const double side=west?-1.:1.;
    const double approach=std::max(0,3*Hz-tick)*.08;
    return {ForkCentre.x+side*(5.5+1.125*(i/3)+approach),ForkCentre.y+1.5*((i%3)-1)+.75*(i/3)};
}
inline Force* command(Village& v) {
    for(auto& f:v.forces)if(f.leader==Daniel && f.strategy.leader==Daniel)return &f;
    return nullptr;
}
inline bool recalled(const Village& v,const Force& f) {
    // The tutorial also sets GuardRoute while its build menu is locked.
    // Only an actual defense or a promise to guard the crossing recalls
    // the detachment. A shortage still overrides the general's intentions.
    return v.defense==Defense::Approaching || v.defense==Defense::Lost ||
           (f.strategy.commitment && f.strategy.petition==generals::Petition::ProtectRoute) ||
           f.strategy.mission==generals::Mission::Recover || !f.stores.food;
}
inline bool fit(const Member* p) { return p && p->force==Daniel && p->health>=generals::MinHealth; }
inline bool contains(const State& s,int id) {
    return std::find(s.ids.begin(),s.ids.end(),id)!=s.ids.end();
}
inline void finish(State& s,Village& v,bool won) {
    s.fight.outcome=won?skirmish::Outcome::Held:skirmish::Outcome::Breached;
    for(auto& e:s.fight.enemies)if(e.alive())skirmish::stop(e,skirmish::Status::Through);
    auto& general=v.people[Daniel-1];
    if(!won) {
        general.loyalty=std::max(0,general.loyalty-2);
        company::recordEvent(general,"Withdrew from the fork to save my remaining volunteers.");
    } else if(s.helped) {
        general.loyalty=std::min(100,general.loyalty+4);
        company::recordEvent(general,"Mercer's scouts came through the trees and saved our flank.");
    } else {
        company::recordEvent(general,"Held the fork with my own company while the scouts were away.");
    }
}
} // namespace detail

inline Point position(const State& s,int id) {
    const auto at=std::find(s.ids.begin(),s.ids.end(),id);
    if(at==s.ids.end())return {};
    const int n=int(at-s.ids.begin());
    const double side=s.west?1.:-1.;
    const double approach=std::max(0,3*Hz-s.fight.elapsed)*.08;
    // Keep the scouting trail clear as both lines close. The advance guard
    // presses on after a win and falls back down its flank on withdrawal.
    const bool won=s.fight.outcome==skirmish::Outcome::Held;
    // The east file clears the smithy to its north even on withdrawal.
    const double drift=won?-.09:side>0.?-.015:.09;
    return {ForkCentre.x+side*(4.1+1.23*(n/4)+approach+.055*s.departing),
            ForkCentre.y+.9-1.25*(n%4)+.65*(n/4)+drift*s.departing};
}
inline void start(State& s,Village& v,bool west) {
    if(v.paused || visible(s))return;
    s={};
    const auto* force=detail::command(v);
    if(!force || !detail::fit(v.find(Daniel)) || detail::recalled(v,*force) || !force->stores.ammunition)return;
    s.ids.push_back(Daniel);
    for(const auto& p:v.people)
        if(p.id!=Daniel && detail::fit(&p) && s.ids.size()<company::PartySize)s.ids.push_back(p.id);
    if(s.ids.size()<2){s={};return;}
    s.west=west;
    s.fight.round=1;
    s.fight.outcome=skirmish::Outcome::Fighting;
    for(int i=0;i<Opponents;++i) {
        auto& enemy=s.fight.enemies[i];
        enemy.pos=detail::station(west,i,0);
        enemy.status=skirmish::Status::Advancing;
        enemy.cooldown=3*Hz+14*i;
    }
}
namespace detail {
inline void enemyFire(State& s,Village& v,int index) {
    auto& e=s.fight.enemies[index];
    if(!e.alive())return;
    e.pos=station(s.west,index,s.fight.elapsed);
    skirmish::tickDown(e.flash);
    skirmish::tickDown(e.cooldown);
    if(e.windup) {
        if(--e.windup)return;
        ++e.fired;
        e.flash=6;
        e.cooldown=7*Hz;
        auto& p=v.people[e.target-1];
        if(!fit(&p) || (index+e.fired)%3==0)return;
        company::setHealth(v,p.id,std::max(1,p.health-18));
        company::recordEvent(p,"Wounded holding the fork with Daniel Sawyer.");
        ++s.wounds;
        s.hurt=p.id;
    } else if(!e.cooldown) {
        // Sawyer rotates wounded volunteers out of the exposed file. Fit
        // replacements bear the brunt on later trips, even after a reload.
        const Member* exposed=nullptr;
        for(int j=0;j<int(s.ids.size());++j) {
            const int flank=s.west?2:0;
            const int id=s.ids[(index+1+2*e.fired+flank+j)%s.ids.size()];
            const auto* p=v.find(id);
            if(!fit(p))continue;
            if(!exposed || (id!=Daniel && (exposed->id==Daniel || exposed->health<p->health)))exposed=p;
        }
        if(exposed) {
            e.aim=position(s,exposed->id);
            e.target=exposed->id;
            e.windup=skirmish::Windup;
        }
    }
}
} // namespace detail
inline void step(State& s,Village& v) {
    if(v.paused || !visible(s))return;
    auto& f=s.fight;
    if(f.reload && !--f.reload)f.loaded=true;
    for(int* clock:{&f.volleyReload,&f.flash,&f.hitFlash,&f.volleyFlash,&s.flash})skirmish::tickDown(*clock);
    if(!f.active()) {++s.departing;return;}
    // The player's shot can drop the last opponent between simulation ticks.
    if(!skirmish::left(f)) {
        // A player finished the last opponent between two ticks. The clocks
        // above already advanced, so count this tick on the departure too.
        detail::finish(s,v,true);
        ++s.departing;
        return;
    }
    ++f.elapsed;
    for(int i=0;i<Opponents;++i)detail::enemyFire(s,v,i);
    auto* force=detail::command(v);
    if(!force || !detail::fit(v.find(Daniel)) || detail::recalled(v,*force)) {
        detail::finish(s,v,false);return;
    }
    const bool volley=f.elapsed>=First && (f.elapsed-First)%Interval==0;
    if(preparing(s) || volley)
        for(const auto& e:f.enemies)if(e.alive()) {s.aim=e.pos;break;}
    if(!volley)return;
    int ready=0;
    for(int id:s.ids)if(detail::fit(v.find(id)))++ready;
    const int shots=std::min(ready,force->stores.ammunition);
    if(shots<2) {detail::finish(s,v,false);return;}
    force->stores.ammunition-=shots;
    s.lastVolley=shots;
    s.flash=6;
    int hits=shots>=6 && f.elapsed==First?2:1;
    for(auto& e:f.enemies)if(hits && e.alive()) {
        skirmish::stop(e,skirmish::Status::Down);
        ++s.kills;
        --hits;
    }
    if(!skirmish::left(f))detail::finish(s,v,true);
    else if(f.elapsed==Last)detail::finish(s,v,false);
}

inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"SAWYER1 "<<s.west<<' '<<s.flash<<' '<<s.helped<<' '<<s.kills<<' '<<s.hurt<<' '
       <<s.wounds<<' '<<s.lastVolley<<' '<<s.departing<<' '<<std::setprecision(17)
       <<s.aim.x<<' '<<s.aim.y<<' '<<s.ids.size();
    for(int id:s.ids)out<<' '<<id;
    out<<' '<<skirmish::save(s.fight);
    return out.str();
}

// Validate against force membership and the fork's timetable, not the ten
// British patrol positions expected by the ordinary bridge-watch codec.
inline bool load(State& result,const Village& v,const std::string& data) {
    if(data.size()>4096)return false;
    if(data==save(State{})) {result={};return true;}
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    std::string tag;
    State s;
    int count=0,outcome=0;
    auto& f=s.fight;
    if(!(in>>tag>>s.west>>s.flash>>s.helped>>s.kills>>s.hurt>>s.wounds>>s.lastVolley>>
         s.departing>>s.aim.x>>s.aim.y>>count) || tag!="SAWYER1" || count<2 ||
       count>company::PartySize)return false;
    for(int i=0;i<count;++i) {
        int id=0;
        if(!(in>>id) || (!i && id!=Daniel) || (i>1 && id<=s.ids.back()) || detail::contains(s,id))return false;
        const auto* m=v.find(id);
        if(!m || m->force!=Daniel)return false;
        s.ids.push_back(id);
    }
    if(!(in>>tag>>outcome>>f.round>>f.elapsed>>f.reload>>f.volleyReload>>f.loaded
        >>f.hits>>f.shots>>f.volleyShots>>f.wounded>>f.losses>>f.breaches
        >>f.flash>>f.hitFlash>>f.hurtFlash>>f.volleyFlash) || tag!="WATCH1" ||
       outcome<1 || outcome>3 || f.round!=1)return false;
    f.outcome=static_cast<skirmish::Outcome>(outcome);
    const auto within=[](int n,int cap){return n>=0 && n<=cap;};
    if(!within(f.elapsed,Last) || (f.active() && f.elapsed==Last) ||
       !within(s.departing,f.active()?0:Exit) ||
       !within(f.reload,skirmish::Reload) || (f.loaded && f.reload) ||
       !within(f.volleyReload,skirmish::VolleyReload) ||
       !within(f.shots,1+f.elapsed/skirmish::Reload) || !within(f.hits,f.shots) ||
       !within(f.volleyShots,6*(1+f.elapsed/skirmish::VolleyReload)) ||
       !within(f.flash,5) || !within(f.hitFlash,10) || !within(f.volleyFlash,7) ||
       (!f.shots && (!f.loaded || f.flash)) || (!f.hits && f.hitFlash) ||
       (!f.volleyShots && (f.volleyFlash || f.volleyReload)) ||
       f.wounded || f.losses || f.breaches || f.hurtFlash ||
       !within(s.helped,Opponents) || !within(s.kills,Opponents) ||
       !within(s.lastVolley,count) || s.lastVolley==1 || !within(s.flash,6) ||
       (s.flash && !s.lastVolley) || (s.wounds ? !detail::contains(s,s.hurt) : s.hurt!=0))return false;
    int fired=0,down=0,through=0;
    bool aimed=false;
    for(int i=0;i<Opponents;++i) {
        auto& e=f.enemies[i];
        int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired)
           || status<1 || status>3)return false;
        e.status=static_cast<skirmish::Status>(status);
        const auto at=detail::station(s.west,i,f.elapsed);
        const auto origin=detail::station(s.west,i,0);
        const auto shooting=detail::station(s.west,i,3*Hz);
        const int firstShot=3*Hz+14*i+skirmish::Windup;
        const int maxFired=f.elapsed<firstShot?0:1+(f.elapsed-firstShot)/(7*Hz+skirmish::Windup);
        if(s.aim.x==shooting.x && s.aim.y==shooting.y)aimed=true;
        if(e.pos.y!=at.y || (e.alive() && std::abs(e.pos.x-at.x)>1.e-9) ||
           e.pos.x<std::min(at.x,origin.x)-1.e-9 || e.pos.x>std::max(at.x,origin.x)+1.e-9 ||
           !within(e.fired,maxFired) || !within(e.windup,skirmish::Windup) ||
           !within(e.cooldown,7*Hz) || !within(e.flash,6) ||
           (e.windup && e.cooldown) || (e.flash && (!e.fired || e.cooldown!=7*Hz-6+e.flash)) ||
           (e.target && (!detail::contains(s,e.target) || !e.alive() ||
              !inventory::nearby(e.aim,position(s,e.target),1.e-8))) ||
           (!e.target && (e.aim.x || e.aim.y || e.windup || e.flash)) ||
           (!e.alive() && e.cooldown))return false;
        fired+=e.fired;
        down+=e.status==skirmish::Status::Down;
        through+=e.status==skirmish::Status::Through;
    }
    const int volleys=f.elapsed<First?0:1+(f.elapsed-First)/Interval;
    if(!within(s.wounds,fired) || s.kills>volleys+1 || bool(s.kills)!=bool(s.lastVolley) ||
       (f.active() && s.kills<volleys) ||
       (s.flash && s.flash!=6-(f.elapsed-First)%Interval-s.departing) ||
       (!volleys && s.kills) || (!aimed && (s.aim.x || s.aim.y || s.kills)) ||
       down!=s.kills+s.helped || f.hits>s.helped || s.helped>f.hits+f.volleyShots/2 ||
       (f.outcome==skirmish::Outcome::Held && down!=Opponents) ||
       (f.outcome==skirmish::Outcome::Breached)!=(through>0) ||
       (!f.active() && skirmish::left(f)) || data!=save(s))return false;
    result=std::move(s);
    return true;
}
} // namespace rev::sawyer
