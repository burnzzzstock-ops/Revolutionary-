#pragma once
#include "ScoutParty.h"
#include "Skirmish.h"

// Optional northern road encounter. All distances are local metres and all
// clocks are Village ticks. Only the haulers can move captured cargo into town.
namespace rev::ambush {
inline constexpr Point Entry{-44,-35}, Exit{28,-35};
inline constexpr std::array<Point,2> Logs{{{-14,-31},{5,-31}}};
constexpr int Guards=6, MaxTicks=48*Hz, GuardReload=8*Hz;
constexpr int PreparedReload=6*Hz;
enum class Phase {Idle, Escort, Captured, Escaped, Defeated};
struct State {
    Phase phase=Phase::Idle;
    skirmish::State fight{};
    Point wagon=Entry;
    bool revealed=false;
    int alertTicks=0;
    bool active() const {return phase==Phase::Escort;}
    bool captured() const {return phase==Phase::Captured;}
};
inline bool cover(Point p,double shelter=3.) {
    return inventory::nearby(p,Logs[0],shelter) || inventory::nearby(p,Logs[1],shelter);
}
inline Point station(Point wagon,int i) {
    return {wagon.x+4.-3.5*(i/2), wagon.y+(i%2?2.:-2.)};
}
// 1.5 m/s at a walk, 2 m/s when the team bolts. Use integer counts to
// recover the exact travelled distance after any number of saves.
inline double position(const State& op) {
    return Entry.x+(3*op.fight.elapsed+op.alertTicks)/40.;
}
inline int relief(const Village& v,const scouting::State& party) {
    for(int id:party.ids) {
        const auto* p=v.find(id);
        if(p && skirmish::fit(*p) && company::fieldOffice(p->role))return id;
    }
    return 0;
}
inline bool start(State& op,Village& v,const scouting::State& party) {
    if(op.phase!=Phase::Idle || v.paused || !party.active || !relief(v,party) ||
       v.defense==Defense::Approaching || (v.officer && !scouting::contains(party,v.officer)))return false;
    op=State{};
    op.phase=Phase::Escort;
    op.fight.outcome=skirmish::Outcome::Fighting;
    op.fight.round=1;
    for(int i=0;i<Guards;++i) {
        auto& e=op.fight.enemies[i];
        e.status=skirmish::Status::Advancing;
        e.pos=station(op.wagon,i);
    }
    v.message="Six redcoats on the north track. Hide near the logs. Let them come within 18 m.";
    return true;
}
inline void alarm(State& op) {
    if(op.revealed)return;
    op.revealed=true;
    for(int i=0;i<Guards;++i) {
        auto& e=op.fight.enemies[i];
        if(e.alive())e.cooldown=6+10*i;
    }
}
inline void resolve(State& op,Village& v) {
    if(!skirmish::left(op.fight)) {
        op.phase=Phase::Captured;
        op.fight.outcome=skirmish::Outcome::Held;
        v.message="The escort is down. Come within 3 m of the wagon to take supplies.";
    }
}
inline bool reload(State& op,Village& v,const scouting::State& party) {
    return op.active() && party.active && scouting::contains(party,v.officer) &&
        skirmish::reload(op.fight,v);
}

// Behind a log the two officers can stage a second set of cartridges.
// The opening volley still spends real rounds. Only its reload is quicker.
inline bool drilled(const State& op,const Village& v,const scouting::State& party) {
    if(!op.active() || op.revealed || !party.active || !party.hidden || party.ids.size()<2)return false;
    const auto* lead=v.find(party.leader);
    if(!scouting::ready(lead) || !cover(lead->pos) || !inventory::nearby(lead->pos,op.wagon,18.))return false;
    const auto* deputy=v.find(party.ids[party.leader==party.ids[0]?1:0]);
    return scouting::ready(deputy) && inventory::nearby(lead->pos,deputy->pos,6.);
}

// Companions fire in pairs. Surprise gives the first pair a second hit.
// Officers keep their own cartridges for aimed fire in either view.
inline int fireParty(State& op,Village& v,const scouting::State& party) {
    auto& f=op.fight;
    if(f.volleyReload)return 0;
    int shots=0,credit=0;
    const bool surprise=party.hidden && !op.revealed;
    for(int id:party.ids) {
        auto* p=company::serving(v,id);
        if(!p || !skirmish::fit(*p) || company::fieldOffice(p->role) || !p->issuedAmmo)continue;
        skirmish::Enemy* target=nullptr;
        double distance=32.;
        for(auto& e:f.enemies)if(e.alive() && inventory::nearby(e.pos,p->pos,distance)) {
            target=&e;
            distance=std::hypot(e.pos.x-p->pos.x,e.pos.y-p->pos.y);
        }
        if(!target)continue;
        --p->issuedAmmo;--v.pack.ammunition;++shots;
        credit+=distance<=24.?2:1;
        if(surprise && shots==1 && distance<=18.)credit+=4;
        if(credit>=4) {
            skirmish::stop(*target,skirmish::Status::Down);
            credit-=4;
        }
    }
    if(shots) {
        f.volleyShots+=shots;
        f.volleyReload=drilled(op,v,party)?PreparedReload:skirmish::VolleyReload;
        f.volleyFlash=7;
    }
    return shots;
}
inline bool volley(State& op,Village& v,const scouting::State& party) {
    if(!op.active() || !party.active || v.paused || !inventory::valid(v))return false;
    if(op.fight.volleyReload)return skirmish::refuse(v,"The scouts are still reloading.");
    const int before=skirmish::left(op.fight);
    const int shots=fireParty(op,v,party);
    if(!shots)return skirmish::refuse(v,"Bring armed scouts within 32 m of an escort.");
    alarm(op);
    v.message=std::to_string(shots)+" scouts fired. "+std::to_string(before-skirmish::left(op.fight))+" guards down.";
    if(op.fight.volleyReload==PreparedReload)v.message+=" Cartridges laid out. Reload in six seconds.";
    resolve(op,v);
    return true;
}
inline bool fire(State& op,Village& v,const scouting::State& party,Point aim,double pitch=0.) {
    auto& f=op.fight;
    const int before=f.hits;
    if(!op.active() || !party.active || !scouting::contains(party,v.officer) ||
       !skirmish::fire(f,v,aim,pitch,false))return false;
    const int support=(!op.revealed && party.hidden)?fireParty(op,v,party):0;
    alarm(op);
    v.message=f.hits>before?"Hit. ":"Miss. ";
    if(support)v.message+=std::to_string(support)+" scouts fired with you. ";
    v.message+=(support && f.volleyReload==PreparedReload)?
        "Reload now. The scouts need six seconds.":"Reload before the wagon gets away.";
    resolve(op,v);
    return true;
}

inline const Member* targetFor(const Village& v,const scouting::State& party,const skirmish::Enemy& e,int index) {
    const Member* best=nullptr;
    double score=0.;
    for(int id:party.ids) {
        const auto* p=v.find(id);
        if(!p || !skirmish::fit(*p) || !inventory::nearby(p->pos,e.pos,27.))continue;
        if(id==v.officer && (index+e.fired)%3==0)return p;
        const double cost=std::hypot(p->pos.x-e.pos.x,p->pos.y-e.pos.y)+.8*((id+index+e.fired)%6);
        if(!best || cost<score){best=p;score=cost;}
    }
    return best;
}
inline void wound(State& op,Village& v,const scouting::State& party,Member& p) {
    auto& f=op.fight;
    // During the prepared reload the front file stoops to collect cartridges.
    // The running countdown and alarm clock also survive a mid-volley save.
    const bool stooping=party.hidden && f.volleyReload && f.volleyReload+op.alertTicks==PreparedReload &&
                        !company::fieldOffice(p.role);
    const bool sheltered=cover(p.pos,stooping?3.5:3.),controlled=p.id==v.officer;
    company::setHealth(v,p.id,std::max(1,p.health-(sheltered?9:35)));
    ++f.wounded;
    if(controlled)f.hurtFlash=12;
    const bool down=!skirmish::fit(p);
    v.message=p.name+(down?" fell wounded on the north track.":
        sheltered?" was grazed behind the logs.":" was hit at the supply wagon.");
    company::recordEvent(p,v.message);
    if(!down)return;
    ++f.losses;
    const int next=relief(v,party);
    if(controlled) {
        v.control(next);
        if(next)v.message+=" "+v.find(next)->name+" takes command.";
    }
    if(!next) {
        op.phase=Phase::Defeated;
        f.outcome=skirmish::Outcome::Breached;
        v.message+=" No officer left standing. Fall back to Alder Brook.";
    }
}
inline void step(State& op,Village& v,const scouting::State& party) {
    if(!op.active() || v.paused || !party.active)return;
    auto& f=op.fight;
    ++f.elapsed;
    if(f.reload && !--f.reload)f.loaded=true;
    skirmish::tickDown(f.volleyReload);skirmish::tickDown(f.volleyFlash);
    skirmish::tickDown(f.flash);skirmish::tickDown(f.hitFlash);skirmish::tickDown(f.hurtFlash);
    if(op.revealed)++op.alertTicks;
    op.wagon.x=std::min(Exit.x,position(op));
    if(op.wagon.x==Exit.x) {
        op.phase=Phase::Escaped;
        f.outcome=skirmish::Outcome::Breached;
        v.message="The British wagon reached the crossing. No supplies recovered.";
        return;
    }
    for(int i=0;i<Guards;++i) {
        auto& e=f.enemies[i];
        if(!e.alive())continue;
        skirmish::tickDown(e.flash);skirmish::tickDown(e.cooldown);
        if(e.windup) {
            if(!--e.windup) {
                ++e.fired;e.flash=6;e.cooldown=GuardReload;
                auto* target=company::serving(v,e.target);
                if(target && scouting::contains(party,e.target) && skirmish::fit(*target) &&
                   inventory::nearby(target->pos,e.aim,.85))wound(op,v,party,*target);
                else if(e.target==v.officer)v.message="Their shot went wide.";
                if(!op.active())return;
            }
            continue;
        }
        // Halt to aim, then catch up without overtaking the man in front.
        double next=std::min(station(op.wagon,i).x,e.pos.x+.16);
        for(int j=i-2;j>=0;j-=2)if(f.enemies[j].alive()) {
            next=std::min(next,f.enemies[j].pos.x-1.);break;
        }
        e.pos.x=next;
        if(!op.revealed || e.cooldown)continue;
        if(const auto* target=targetFor(v,party,e,i)) {
            e.aim=target->pos;e.target=target->id;e.windup=skirmish::Windup;
            if(e.target==v.officer)v.message="They have you in their sights. Sidestep now!";
        }
    }
    if(!op.revealed)for(const auto& e:f.enemies)if(e.alive()) {
        const double radius=party.hidden?1.5:16.;
        if(scouting::near(party,v,e.pos,radius)) {
            alarm(op);
            v.message="Spotted! The driver is whipping up the team.";
            break;
        }
    }
}

// The watch codec expects at least ten attackers in bridge lanes. Keep its
// combat fields, but verify them against this road, clock and scouting roster.
inline std::string save(const State& op) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"AMBUSH1 "<<int(op.phase)<<' '<<op.revealed<<' '<<op.alertTicks<<' '
        <<std::setprecision(17)<<op.wagon.x<<' '<<op.wagon.y<<' '<<skirmish::save(op.fight);
    return out.str();
}
inline bool load(State& result,const Village& v,const scouting::State& party,const std::string& data) {
    if(data.size()>4096)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State op;
    auto& f=op.fight;
    std::string tag;
    int phase=0,outcome=0;
    if(!(in>>tag>>phase>>op.revealed>>op.alertTicks>>op.wagon.x>>op.wagon.y) ||
       tag!="AMBUSH1" || phase<0 || phase>int(Phase::Defeated))return false;
    if(phase==0) {
        if(save(State{})!=data)return false;
        result=State{};return true;
    }
    op.phase=static_cast<Phase>(phase);
    if(!(in>>tag>>outcome>>f.round>>f.elapsed>>f.reload>>f.volleyReload>>f.loaded
         >>f.hits>>f.shots>>f.volleyShots>>f.wounded>>f.losses>>f.breaches
         >>f.flash>>f.hitFlash>>f.hurtFlash>>f.volleyFlash) || tag!="WATCH1")return false;
    f.outcome=op.active()?skirmish::Outcome::Fighting:
        op.captured()?skirmish::Outcome::Held:skirmish::Outcome::Breached;
    const auto within=[](int n,int cap){return n>=0 && n<=cap;};
    // Officers do not use the party's volley count. Allow at most one
    // prepared interval, including when restoring an older nine-second one.
    if(party.ids.size()<scouting::Minimum || party.ids.size()>scouting::Maximum)return false;
    const int muskets=int(party.ids.size())-2;
    constexpr int headStart=skirmish::VolleyReload-PreparedReload;
    if(!party.active || v.defense==Defense::Approaching || outcome!=int(f.outcome) ||
       f.round!=1 || f.breaches || !within(f.elapsed,MaxTicks) || !within(op.alertTicks,f.elapsed) ||
       !within(f.reload,skirmish::Reload) || (f.loaded && f.reload) ||
       !within(f.volleyReload,skirmish::VolleyReload) || !within(f.shots,1+op.alertTicks/skirmish::Reload) ||
       !within(f.hits,f.shots) ||
       !within(f.volleyShots,muskets*(1+(op.alertTicks+headStart)/skirmish::VolleyReload)) ||
       !within(f.losses,f.wounded) || !within(f.flash,5) || !within(f.hitFlash,10) ||
       !within(f.hurtFlash,12) || !within(f.volleyFlash,7) ||
       (!f.shots && (!f.loaded || f.flash)) || (!f.hits && f.hitFlash) ||
       (!f.volleyShots && (f.volleyReload || f.volleyFlash)) || (!f.wounded && f.hurtFlash) ||
       (!op.revealed && (op.alertTicks || f.shots || f.volleyShots)) ||
       (op.phase==Phase::Defeated)!=(!relief(v,party)) ||
       // MSVC fast floating point may round the previous build's division
       // one ULP away from LLVM. Preserve its bytes and reject any real drift.
       op.wagon.y!=Entry.y || !std::isfinite(op.wagon.x) ||
       std::abs(op.wagon.x-std::min(Exit.x,position(op)))>1.e-10 ||
       (op.phase==Phase::Escaped)!=(op.wagon.x==Exit.x) || position(op)>=Exit.x+.1)return false;
    int fired=0,down=0;
    for(int i=0;i<Guards;++i) {
        auto& e=f.enemies[i];
        int status=0;
        if(!(in>>status>>e.pos.x>>e.pos.y>>e.aim.x>>e.aim.y>>e.windup>>e.flash>>e.target>>e.cooldown>>e.fired) ||
           (status!=int(skirmish::Status::Advancing) && status!=int(skirmish::Status::Down)))return false;
        e.status=static_cast<skirmish::Status>(status);
        const Point front=station(op.wagon,i);
        if(e.pos.y!=front.y || !(e.pos.x>=station(Entry,i).x && e.pos.x<=front.x) ||
           !within(e.windup,skirmish::Windup) || !within(e.flash,6) || !within(e.cooldown,GuardReload) ||
           !within(e.fired,(op.alertTicks+GuardReload)/(GuardReload+skirmish::Windup)) ||
           (e.target && (!v.find(e.target) || !scouting::contains(party,e.target) ||
               !std::isfinite(e.aim.x) || !std::isfinite(e.aim.y) ||
               std::abs(e.aim.y)>40. || e.aim.x<-48. || e.aim.x>mill::End)) ||
           (!e.target && (e.aim.x || e.aim.y || e.windup || e.flash || (e.alive() && e.fired))) ||
           (e.windup && (e.cooldown || !inventory::nearby(e.aim,e.pos,27.))) ||
           (e.flash && (!e.fired || e.cooldown!=GuardReload-6+e.flash)) ||
           (!e.alive() && (e.target || e.cooldown)) ||
           (!op.revealed && (!e.alive() || e.cooldown || e.target ||
               std::abs(e.pos.x-front.x+(op.phase==Phase::Escaped?.075:0.))>1.e-8)))return false;
        fired+=e.fired;
        down+=!e.alive();
    }
    // The unused twelve slots must equal the canonical absent values. The
    // byte comparison also rejects trailing, truncated or alternate spellings.
    if(!within(f.wounded,fired) || f.hits>down || down>f.hits+f.volleyShots ||
       op.captured()!=(down==Guards) || save(op)!=data)return false;
    result=op;
    return true;
}
} // namespace rev::ambush
