#pragma once
#include "CastFrame.h"
#include <array>

// Visual samples of autonomous commands only. No members are returned to the
// player's company and no presentation state participates in a campaign save.
namespace rev::cast {
namespace patrol {
constexpr int MaxGroups=2,MaxHands=12;
inline bool advancing(const generals::State& s) {
    return s.mission==generals::Mission::GuardRoute ||
        (s.mission==generals::Mission::Patrol && !s.returning);
}

// A strategy step moves two metres. Interpolate the completed step using the
// force's own clock, never real elapsed time. Terminal states do not encode
// how long they have held. Ease into them on the last unambiguous segment.
inline double progress(const generals::State& s,int ticks) {
    const int m=s.metres;
    const bool patrol=s.mission==generals::Mission::Patrol;
    if(m==0 || m==generals::RoadLength || (patrol && m==30)) return m;
    const bool forward=advancing(s);
    auto station=[&](int x)->double {
        if(forward && s.mission==generals::Mission::GuardRoute && x>30)
            return 30.+(x-30)*8./6.;
        if(!forward && x<10) return std::max(0.,(x-2)*1.25);
        if(patrol && forward && x>20) return 20.+(x-20)*1.25;
        if(patrol && !forward && x>=30) return 30.+std::max(0,x-32)*8./6.;
        return x;
    };
    const double a=station(m+(forward?-2:2)),b=station(m);
    return a+(b-a)*std::clamp((ticks-s.lastTick)/double(Hz),0.,1.);
}

inline Point place(double metres,int column,int seat) {
    // The yard has an asymmetrical exit. The first column forms north of
    // the wagon loop. The second clears the depot building to the east.
    // Both converge to the actual route distance before the bridge.
    const double head=column?10.7:5.35;
    const double lead=metres+head*std::max(0.,1.-metres/22.);
    const double x=lead-1.02*(seat/2)-.13*(seat%2);
    const double yard=column?0.:3.33*std::clamp((10.-x)/5.6,0.,1.);
    const double span=std::clamp((x-30.)/4.,0.,1.);
    const double y=4.08+yard-1.63*span+1.05*(seat%2);
    return {x,column?-y:y};
}
}

// Append after project() only while the friendly village is on screen. Stable
// commission order avoids swapping banks when two commands pass one another.
inline void appendPatrols(const Village& v,std::vector<Figure>& out,int onExpedition=0) {
    if(v.forces.empty()) return;
    std::array<bool,BattleTarget+1> seen{};
    for(const auto& f:out) if(f.key>0 && f.key<=BattleTarget) {
        const auto* member=v.find(f.key);
        if(member && member->force)return; // already appended to this frame
        seen[f.key]=true;
    }
    int firstColumn=-1;
    int serial=0;
    for(const auto& f:v.forces) {
        // A disbanded first command must not yank the second across the road.
        const int preferred=serial++%patrol::MaxGroups;
        // The scouting scene owns the company's field positions for this outing.
        if(f.leader==onExpedition)continue;
        const int column=firstColumn<0?preferred:1-firstColumn;
        const auto& s=f.strategy;
        if(s.force<=0 || s.force!=f.leader || s.mission==generals::Mission::Disbanded ||
           s.lastTick>v.ticks || s.metres<0 || s.metres>generals::RoadLength) continue;
        const auto* commander=v.find(s.leader);
        if(!commander || commander->force!=s.force)continue;
        const double metres=patrol::progress(s,v.ticks);
        const double yaw=patrol::advancing(s)?0.:180.;
        int seat=0;
        auto append=[&](const Member& person) {
            if(person.force!=s.force || person.id<=0 || person.id>BattleTarget ||
               person.id==v.officer || person.health<=0 || seen[person.id]) return;
            seen[person.id]=true;
            out.push_back({person.id,person.id==s.leader?Look::Officer:Look::Militia,
                           patrol::place(metres,column,seat++),yaw,true,-1,true});
        };
        // Preserve the actual acting leader even after a succession or a
        // long recruiting campaign. A pending election invents no replacement.
        append(*commander);
        for(const auto& person:v.people) {
            if(seat==patrol::MaxHands)break;
            append(person);
        }
        if(!seat)continue;
        if(firstColumn>=0)break;
        firstColumn=column;
    }
}
} // namespace rev::cast
