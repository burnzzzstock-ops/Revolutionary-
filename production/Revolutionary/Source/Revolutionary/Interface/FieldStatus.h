#pragma once
#include "Domain/Village.h"
#include <string>

namespace rev::desk {
inline std::string number(int n) { return std::to_string(n); }
inline std::string seconds(int ticks) { return number((ticks+Hz-1)/Hz)+"s"; }
template<class State>
inline std::string civilianStatus(const State& v,int id,bool closed=false) {
    if(!id)return "Unfilled place";
    if(closed)return "Work suspended";
    if(v.site.active() && (v.site.crew[0]==id || v.site.crew[1]==id))
        return v.site.kind==Kind::Lumber?"Building a timber yard":"Building a house";
    const auto* resident=v.resident(id);
    if(resident && resident->journeyElapsed<resident->journeyDuration) {
        if(v.defense==Defense::Approaching)return "Journey on hold";
        return (resident->journeyLot>=0?std::string("En route"):std::string("Walking home"))+
            " / "+seconds(resident->journeyDuration-resident->journeyElapsed);
    }
    const int lot=v.workerLot(id);
    if(lot<0)return "Available at home";
    if(resident)return v.residentWorking(id)?"Working":"On site / waiting for inputs";
    return v.productiveAt(lot)==0?"On site / waiting for inputs":"On site";
}
inline std::string dispatch(const Village& v) {
    if (v.delay>0) return "Order in transit  /  "+seconds(v.delay);
    const double dx=v.band.x-v.destination.x, dy=v.band.y-v.destination.y;
    return dx*dx+dy*dy>0.01 ? "On the march" : "Holding position";
}
inline std::string route(const Village& v) {
    if(v.blocked) return "Road blocked";
    if(v.wagon>=22*Hz) return "Returning  /  "+seconds(44*Hz-v.wagon);
    if(v.wagon>0) return "To camp  /  "+seconds(22*Hz-v.wagon);
    return "At depot";
}
}
