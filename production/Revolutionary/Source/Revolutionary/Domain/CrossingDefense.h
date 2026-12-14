#pragma once
#include "Company.h"
#include <algorithm>
#include <cmath>
#include <string>

// Fictional, abstract crossing encounter. The caller owns time, expenditure,
// wounds and outcomes. All observations derive from existing saved Village data.
namespace rev::crossing {
constexpr int Duration=45*Hz, Contact=12*Hz, Strain=28*Hz, LastStand=38*Hz;
constexpr int Secured=60;
enum class Phase { Approach, Contest, Strain, Withdrawal, Secured, Lost };

inline double ease(double x) {
    x=std::clamp(x,0.,1.);
    return x*x*(3.-2.*x);
}

// Cast owns individual targets. This shared opposing front never enters the
// bridge or teleports, including on an older in-progress save.
inline double front(const Village& v) {
    const double t=std::clamp(v.raid,0,Duration)/double(Hz);
    const double arrival=ease(t/30.);
    const double ground=ease(std::clamp(v.pressure,0,100)/100.);
    // Pressure produces only a small continuous yielding step. Cast owns the
    // complete departure after the outcome, so a late success cannot teleport it.
    return std::clamp(79.-35.4*arrival+1.8*ground*arrival,43.6,79.);
}

struct Status {
    int present=0,fit=0,morale=0;
    bool led=false;
    double front=79.;
    std::string phaseName;
    bool active=false,wantsSupplies=false;
    Phase stage=Phase::Approach;
};
struct Step {
    int pressure=0,wounds=0;
    bool finished=false,won=false;
};

// alliedReady counts fit people physically supporting this crossing from an
// autonomous force, not force records or members elsewhere on the road.
inline Status inspect(const Village& v,int alliedReady=0) {
    Status out;
    out.active=v.defense==Defense::Approaching;
    out.front=front(v);
    if(v.defense==Defense::Won) {
        out.stage=Phase::Secured;out.phaseName="Crossing held";
    } else if(v.defense==Defense::Lost) {
        out.stage=Phase::Lost;out.phaseName="Regroup the survivors";
    } else if(v.raid<Contact) {
        out.stage=Phase::Approach;out.phaseName="Gather at the crossing";
    } else if(v.raid<Strain) {
        out.stage=Phase::Contest;out.phaseName="Keep the crossing together";
    } else if(v.raid<LastStand) {
        out.stage=Phase::Strain;out.phaseName="Steady the tired company";
    } else {
        out.stage=Phase::Withdrawal;
        out.phaseName=v.pressure>=Secured?"The opposing column falls back":"Bring the last hands forward";
    }
    int trust=0,personal=0,issued=0;
    for(const auto& person:v.people) {
        if(!company::personal(person))continue;
        ++personal;
        if(inventory::nearby(person.pos,v.band,9.))issued+=person.issuedAmmo;
        if(!inventory::nearby(person.pos,Crossing,9.))continue;
        ++out.present;
        trust+=std::clamp(person.loyalty,0,100);
        if(person.health<generals::MinHealth)continue;
        ++out.fit;
        if(company::fieldOffice(person.role))out.led=true;
    }
    const bool nearStores=inventory::nearby(v.band,Crossing,14.);
    const bool provisioned=nearStores && v.pack.food>=1 && issued>=3;
    if(out.present) {
        out.morale=20+(trust/out.present)/2+(out.led?15:0)+
            (out.fit>=16?8:out.fit>=8?4:0)+(provisioned?10:-12)+
            std::min(8,std::max(0,alliedReady));
        out.morale-=15*(out.present-out.fit)/out.present;
        if(out.present*2<personal)out.morale-=12;
        if(out.stage==Phase::Strain)out.morale-=8;
        out.morale=std::clamp(out.morale,0,100);
    }
    out.wantsSupplies=out.active && !v.paused && v.raid>=Contact && v.raid<=Duration &&
        out.fit>=4 && nearStores;
    return out;
}

inline bool needsSupplies(const Status& status) { return status.wantsSupplies; }

// Call after incrementing raid, on whole encounter seconds only. A repeated
// read is harmless. Apply the returned pressure once, just as for any game tick.
// Spend the existing abstract encounter allowance before passing supplied=true.
inline Step second(const Village& v,bool supplied,int alliedReady=0) {
    Step result{std::clamp(v.pressure,0,100),0,false,false};
    if(v.paused || v.defense!=Defense::Approaching || v.raid<=0 ||
       v.raid>Duration || v.raid%Hz)return result;
    const auto state=inspect(v,alliedReady);
    if(v.raid>=Contact) {
        int gain=0;
        if(state.fit<4)gain=-2;
        else if(!state.wantsSupplies || !supplied)gain=state.stage==Phase::Strain?-2:-1;
        else {
            gain=state.fit>=16?3:2;
            if(state.morale<45)gain=1;
            else if(state.led && state.morale>=75)++gain;
            if(alliedReady>=4)++gain;
            if(state.stage==Phase::Strain) {
                if(state.morale<55)gain=std::max(0,gain-1);
                else if(state.led && state.fit>=8)++gain;
            }
        }
        const int floor=v.pressure>=Secured?Secured:0;
        result.pressure=std::clamp(result.pressure+gain,floor,100);
    }
    if(v.raid==Duration) {
        result.finished=true;
        result.won=result.pressure>=Secured;
        result.wounds=result.won?1:4;
    }
    return result;
}
} // namespace rev::crossing
