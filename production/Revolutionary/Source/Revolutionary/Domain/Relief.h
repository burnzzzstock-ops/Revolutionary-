#pragma once
#include "SawyerRoad.h"
#include "Ranging.h"
#include "ScoutParty.h"
#include <array>
#include <locale>
#include <sstream>

// One dispatch per encounter. The rider is a member of the patrol, and
// relief volunteers leave the player's roster irreversibly when they set out.
// Their cartridges are off both inventories until the courier hands them over.
namespace rev::relief {
enum class Phase { Idle, Riding, Waiting, Dispatch, Guiding, Returning, Done };
enum class Result { None, Relieved, Led, Declined, Late, Unanswered };
enum class Choice { Send, Lead, Decline };
constexpr int Food=4, Rounds=24;
struct State {
    Phase phase=Phase::Idle;
    Result result=Result::None;
    int sortie=0, rider=0, progress=0, cargo=0;
    std::array<int,2> guards{};
    // Derived from the patrol route on launch and reload. Progress is
    // measured in ticks along that path from the depot to the firing line.
    std::array<Point,4> path{};
};

inline std::array<int,2> reserves(const Village& v,const scouting::State& party) {
    std::array<int,2> ids{};
    int n=0;
    // Prefer the rear ranks, preserving the familiar scouts at the front.
    for(auto it=v.people.rbegin();it!=v.people.rend();++it) {
        if(it->role!=Role::Companion || !scouting::ready(&*it) ||
           scouting::contains(party,it->id) || !inventory::nearby(it->pos,Depot,33.))continue;
        ids[n++]=it->id;
        if(n==2)break;
    }
    return ids;
}

inline std::string problem(const Village& v,const scouting::State& party) {
    if(v.defense==Defense::Approaching || v.defense==Defense::Lost)
        return "The village cannot spare men during an attack or occupation.";
    if(v.town.food<Food || v.town.ammunition<Rounds)return "The depot needs 4 food and 24 cartridges.";
    if(!reserves(v,party)[1])return "Bring two fit companions within 33 m of the depot. Scouts must stay together.";
    int living=0;
    for(const auto& p:v.people)if(p.force==sawyer::Daniel && p.health)++living;
    if(living+2>generals::SliceRoster)return "Sawyer's rolls are full. Lead the relief yourself.";
    for(const auto& force:v.forces)if(force.leader==sawyer::Daniel && force.strategy.leader==sawyer::Daniel) {
        if(force.stores.ammunition>1000000000-64 || force.stores.food>1000000000-8)
            return "Sawyer's stores are full.";
        return inventory::valid(v)?"":"Check the company ammunition count.";
    }
    return "Sawyer's command is unavailable.";
}

namespace detail {
inline double length(const State& s) {
    double total=0.;
    for(int i=1;i<4;++i)total+=march::distance(s.path[i-1],s.path[i]);
    return total;
}
inline int duration(const State& s,bool escort) {
    return std::max(1,int(std::ceil(length(s)*Hz/(escort?3.25:6.25))));
}
inline int duration(const State& s) {return duration(s,s.guards[0]!=0);}
inline bool outbound(const State& s) {return s.phase==Phase::Dispatch || s.phase==Phase::Guiding;}
inline bool onLine(const State& s) {return s.phase==Phase::Guiding && s.progress==duration(s);}
inline Point point(const State& s,double at) {
    at=std::max(0.,at);
    for(int i=1;i<4;++i) {
        const auto a=s.path[i-1],b=s.path[i];
        const double d=march::distance(a,b);
        if(at<d)return {a.x+(b.x-a.x)*at/d,a.y+(b.y-a.y)*at/d};
        at-=d;
    }
    return s.path.back();
}
inline double metres(const State& s) {return length(s)*s.progress/duration(s);}
} // namespace detail

inline bool away(const State& s,int id) {
    return id && (id==s.rider || id==s.guards[0] || id==s.guards[1]) &&
           s.phase!=Phase::Idle && s.phase!=Phase::Done && !detail::onLine(s);
}
inline int eta(const State& s) {
    if(s.phase==Phase::Waiting)return detail::duration(s,true);
    if(detail::outbound(s))return detail::duration(s)-s.progress;
    return s.progress;
}
inline bool moving(const State& s) {return s.phase!=Phase::Waiting && eta(s)>0;}
inline double speed(const State& s) {return moving(s)?detail::length(s)*Hz/detail::duration(s):0.;}
inline Point heading(const State& s) {
    if(!moving(s))return {1.,0.};
    const double at=detail::metres(s);
    const auto a=detail::point(s,at-.85),b=detail::point(s,at+.85);
    const double d=march::distance(a,b)*(detail::outbound(s)?1.:-1.);
    return d==0.?Point{1.,0.}:Point{(b.x-a.x)/d,(b.y-a.y)/d};
}
inline Point position(const State& s,int id) {
    const double at=detail::metres(s);
    if(id==s.rider)return detail::point(s,at);
    const auto dir=heading(s);
    const double side=id==s.guards[0]?-.88:.88;
    auto p=detail::point(s,at+(detail::outbound(s)?-1.75:1.75));
    return {p.x-side*dir.y,p.y+side*dir.x};
}

namespace detail {
inline std::string carrying(int cargo) {
    return "Joined Sawyer's company with the relief carrying "+std::to_string(cargo)+" cartridges between us.";
}
inline void remember(State& s,Village& v,Result result) {
    if(s.result!=Result::None)return;
    const char* note="";
    int trust=0;
    switch(result) {
    case Result::Relieved:note="Mercer's two volunteers arrived with powder while we still held the line.";trust=4;break;
    case Result::Led:note="Mercer's officer came in person when the line faltered.";trust=5;break;
    case Result::Declined:note="Mercer kept the men at home when Sawyer sent for help.";trust=-2;break;
    case Result::Late:note="Mercer answered, but the firing was over by the time help could reach us.";break;
    case Result::Unanswered:note="We waited for word from Alder Brook. None came.";trust=-3;break;
    case Result::None:return;
    }
    s.result=result;
    for(auto& m:v.people)if(m.health && m.force==sawyer::Daniel) {
        if(m.id==sawyer::Daniel)m.loyalty=std::clamp(m.loyalty+trust,0,100);
        company::recordEvent(m,note);
    }
    v.message=note;
}
inline void deliver(State& s,Village& v) {
    if(!s.cargo)return;
    for(auto& force:v.forces)if(force.leader==sawyer::Daniel) {
        force.stores.food+=Food;
        force.stores.ammunition+=s.cargo;
        s.cargo=0;
        break;
    }
}
} // namespace detail

inline bool answer(State& s,Village& v,const scouting::State& party,Choice choice) {
    if(s.phase!=Phase::Waiting || s.result!=Result::None || !v.find(s.rider))return false;
    if(choice==Choice::Send) {
        const auto refusal=problem(v,party);
        if(!refusal.empty()){v.message=refusal;return false;}
        s.guards=reserves(v,party);
        s.cargo=Rounds;
        v.town.food-=Food;
        v.town.ammunition-=Rounds;
        for(int id:s.guards) {
            auto& p=v.people[id-1];
            s.cargo+=p.issuedAmmo;
            v.pack.ammunition-=p.issuedAmmo;
            p.issuedAmmo=0;
            p.force=sawyer::Daniel;
        }
        for(int id:s.guards)company::recordEvent(v.people[id-1],detail::carrying(s.cargo));
        s.phase=Phase::Dispatch;
        v.message=v.find(s.guards[0])->name+" and "+v.find(s.guards[1])->name+" have joined Sawyer. The rider will lead them.";
    } else if(choice==Choice::Lead) {
        s.phase=Phase::Guiding;
        v.message="Follow the rider. Reach Sawyer before the line breaks.";
    } else if(choice==Choice::Decline) {
        s.phase=Phase::Guiding;
        detail::remember(s,v,Result::Declined);
    } else return false;
    return true;
}

// Call after ranging::step. Reversing on the same leg preserves the courier's
// position if the player intervenes early or the line breaks on the way out.
inline void step(State& s,ranging::State& patrol,Village& v,bool playerNearby) {
    if(v.paused)return;
    if(s.sortie!=patrol.sortie && s.phase!=Phase::Idle)s={};
    if(s.phase==Phase::Idle) {
        if(!patrol.rider || !patrol.fight.active())return;
        s.sortie=patrol.sortie;
        s.rider=patrol.rider;
        s.phase=Phase::Riding;
        s.path=ranging::path(patrol);
        s.progress=detail::duration(s);
    }
    if(s.phase==Phase::Done)return;
    // A player who came upon the fight and actually landed a shot has
    // already answered the appeal, even without opening the depot letter.
    if(patrol.helped && s.result==Result::None && s.phase!=Phase::Dispatch) {
        if(s.phase==Phase::Riding || s.phase==Phase::Waiting)s.phase=Phase::Guiding;
        patrol.relieved=true;
        detail::remember(s,v,Result::Led);
    }
    if(!patrol.fight.active() && s.phase!=Phase::Returning) {
        // A rider who reached the line has already rejoined the patrol.
        if(detail::onLine(s)) {
            detail::remember(s,v,Result::Late);
            s.phase=Phase::Done;
            s.progress=0;
            return;
        }
        detail::remember(s,v,detail::outbound(s)?Result::Late:Result::Unanswered);
        s.phase=Phase::Returning;
    }
    if(s.phase==Phase::Returning) {
        if(s.progress)--s.progress;
        if(!s.progress && !patrol.rider) {
            // A late column waits at the depot. The supplies remain in
            // transit until the retreating patrol arrives to receive them.
            detail::deliver(s,v);
            s.phase=Phase::Done;
        }
        return;
    }
    if(s.phase==Phase::Riding) {
        if(!--s.progress) {
            s.phase=Phase::Waiting;
            const auto& rider=v.people[s.rider-1];
            v.message=rider.name+" at the depot. Sawyer needs two men and cartridges at "+ranging::site(patrol)+".";
        }
        return;
    }
    if(s.phase==Phase::Waiting)return;
    if(s.phase==Phase::Guiding && s.result==Result::None && playerNearby) {
        patrol.relieved=true;
        detail::remember(s,v,Result::Led);
    }
    const int end=detail::duration(s);
    if(s.progress<end)++s.progress;
    if(s.progress<end)return;
    patrol.rider=0;
    if(s.phase==Phase::Dispatch) {
        detail::deliver(s,v);
        patrol.ids.insert(patrol.ids.end(),s.guards.begin(),s.guards.end());
        patrol.relieved=true;
        detail::remember(s,v,Result::Relieved);
    }
    if(s.result!=Result::None) {
        s.progress=0;
        s.phase=Phase::Done;
    }
}

inline std::string save(const State& s) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"RELIEF1 "<<int(s.phase)<<' '<<int(s.result)<<' '<<s.sortie<<' '<<s.rider<<' '
       <<s.progress<<' '<<s.cargo<<' '<<s.guards[0]<<' '<<s.guards[1];
    return out.str();
}
inline bool valid(const State& s,const Village& v,const ranging::State& p) {
    if(s.phase==Phase::Idle)return !p.rider && !p.relieved && save(s)==save(State{});
    if(s.sortie!=p.sortie || s.sortie<=0 || !s.rider || s.rider==sawyer::Daniel ||
       p.fight.elapsed<ranging::Dispatch)return false;
    const auto path=ranging::path(p);
    for(int i=0;i<4;++i)
        if(s.path[i].x!=path[i].x || s.path[i].y!=path[i].y)return false;
    const auto controlled=[&](int id){const auto* m=v.find(id);return m && m->force==sawyer::Daniel;};
    const auto present=[&](int id){return std::find(p.ids.begin(),p.ids.end(),id)!=p.ids.end();};
    if(!controlled(s.rider) || (p.rider && p.rider!=s.rider) || !present(s.rider))return false;
    const bool escort=s.guards[0]!=0;
    if(escort) {
        if(s.guards[0]<=s.guards[1] || (s.phase!=Phase::Dispatch &&
           s.phase!=Phase::Returning && s.phase!=Phase::Done))return false;
        if(s.phase==Phase::Done) {
            if(s.cargo || (s.result!=Result::Relieved && s.result!=Result::Late))return false;
        } else if(s.cargo<Rounds || s.cargo>Rounds+2*inventory::IssuedLimit || !inventory::valid(v))return false;
        for(int id:s.guards) {
            if(!controlled(id) || id==s.rider || id==sawyer::Daniel)return false;
            if(s.cargo) {
                const auto& history=v.find(id)->history;
                if(present(id) || std::find(history.begin(),history.end(),detail::carrying(s.cargo))==history.end())return false;
            } else if(present(id)!=(s.result==Result::Relieved))return false;
        }
    } else if(s.guards[1] || s.cargo || s.result==Result::Relieved)return false;
    const int end=detail::duration(s);
    if(s.progress<0 || s.progress>end)return false;
    const bool live=p.fight.active(),none=s.result==Result::None;
    const bool aided=s.result==Result::Relieved || s.result==Result::Led;
    if(p.relieved!=aided)return false;
    if(s.result==Result::Relieved) {
        if(p.ids.size()<4 || p.ids.back()!=s.guards[1] || p.ids[p.ids.size()-2]!=s.guards[0])return false;
    } else if(p.ids.size()>company::PartySize)return false;
    const int elapsed=p.fight.elapsed-ranging::Dispatch+1;
    const int ride=detail::duration(s,false);
    switch(s.phase) {
    case Phase::Riding:return live && p.rider && none && s.progress && s.progress==ride-elapsed;
    case Phase::Waiting:return live && p.rider && none && !s.progress && elapsed>=ride;
    case Phase::Dispatch:return live && p.rider && none && escort && s.progress<end && elapsed>=ride+s.progress;
    case Phase::Guiding:
        return live && (none || s.result==Result::Led || s.result==Result::Declined) &&
            (s.progress<end?p.rider!=0:(!p.rider && none));
    case Phase::Returning:
        return !live && !none && s.result!=Result::Relieved && (!escort || s.result==Result::Late) &&
               (p.rider || s.progress);
    case Phase::Done:
        return !p.rider && !s.progress && !none && (!live || aided || s.result==Result::Declined);
    default:return false;
    }
}
inline bool load(State& result,const Village& v,const ranging::State& patrol,const std::string& data) {
    if(data.size()>128)return false;
    std::istringstream in(data);
    in.imbue(std::locale::classic());
    State s;
    std::string tag;
    int phase=0,status=0;
    if(!(in>>tag>>phase>>status>>s.sortie>>s.rider>>s.progress>>s.cargo>>s.guards[0]>>s.guards[1]) ||
       tag!="RELIEF1" || phase<0 || phase>int(Phase::Done) || status<0 || status>int(Result::Unanswered))return false;
    s.phase=static_cast<Phase>(phase);
    s.result=static_cast<Result>(status);
    if(s.phase!=Phase::Idle)s.path=ranging::path(patrol);
    if(!valid(s,v,patrol) || save(s)!=data)return false;
    result=s;
    return true;
}
} // namespace rev::relief
