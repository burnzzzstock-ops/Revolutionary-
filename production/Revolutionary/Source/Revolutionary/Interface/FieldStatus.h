#pragma once
#include "Domain/Village.h"
#include <string>

namespace rev::desk {
inline std::string number(int n) { return std::to_string(n); }
inline std::string seconds(int ticks) { return number((ticks+Hz-1)/Hz)+"s"; }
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
