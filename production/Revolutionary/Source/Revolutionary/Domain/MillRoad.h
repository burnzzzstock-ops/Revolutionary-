#pragma once
#include "Village.h"
#include <algorithm>
#include <array>
#include <cmath>

// All coordinates are metres from Alder Brook. The source village's lots
// and worker routes remain local. Only the company can cross the eastern seam.
namespace rev::mill {
inline constexpr Point Square{232,0}, Door{232,-3.5};
constexpr double Join=86, Bend=196, End=244, Shoulder=3.25, Boundary=18;
constexpr int Courier=274; // 3 + floor(hypot(244,18)*20/18)
struct House {const char* use; double x,y,halfX,halfY;};
inline constexpr House farmBarn(int site) { return {"farm barn",double(site),-13,4.5,3.75}; }
inline constexpr House Buildings[]={
    {"orchard barn",204,-11,5,4},{"cottage",208,10,4,4},
    {"store",232,-8,4,4},{"cottage",227,10,4,4},{"mill",238,11,4,4}
};

inline double feather(double t) {
    t=std::clamp(t,0.,1.);
    return t*t*(3.-2.*t);
}
inline double height(double x,double y) {
    const double road=.015*feather((2.75-std::abs(y))/.5);
    const double deck=.055*feather((4.5-std::abs(y))/.5)*feather((x-32.)/1.10)*feather((44.-x)/1.10);
    return road+deck+3.2*feather((x-Join)/(Bend-Join));
}
inline bool extended(const Village& v) {
    if(v.delay>108 || v.band.x>Join || v.pending.x>Join || v.destination.x>Join)return true;
    for(const auto& person:v.people)if(person.pos.x>Join)return true;
    return false;
}
inline bool inside(const House& b,double x,double y,double margin) {
    return std::abs(x-b.x)<b.halfX+margin && std::abs(y-b.y)<b.halfY+margin;
}
inline bool permits(double x,double y,double margin) {
    if(x<=Join)return true;
    if(x>End || std::abs(y)>(x<=Bend?Shoulder:Boundary))return false;
    for(const auto& b:Buildings)if(inside(b,x,y,margin))return false;
    return true;
}
inline bool intersects(const House& b,Point a,Point z,double margin) {
    double lo=0,hi=1;
    const auto axis=[&](double start,double delta,double center,double radius) {
        if(std::abs(delta)<1e-12)return std::abs(start-center)<radius;
        double enter=(center-radius-start)/delta,leave=(center+radius-start)/delta;
        if(enter>leave)std::swap(enter,leave);
        lo=std::max(lo,enter);hi=std::min(hi,leave);
        return lo<hi;
    };
    return axis(a.x,z.x-a.x,b.x,b.halfX+margin) && axis(a.y,z.y-a.y,b.y,b.halfY+margin);
}
// Endpoint checks belong to MorrowCrossing. Clip diagonals to the narrow
// road even when both endpoints lie in the larger settlement clearings.
inline bool clear(Point a,Point z,double margin) {
    if(a.x>z.x)std::swap(a,z);
    if(z.x<=Join)return true;
    if(a.x<=Bend && a.x!=z.x) {
        const auto at=[&](double station){return a.y+(z.y-a.y)*(station-a.x)/(z.x-a.x);};
        if(std::abs(at(std::max(Join,a.x)))>Shoulder+1e-10 ||
           std::abs(at(std::min(z.x,Bend)))>Shoulder+1e-10)return false;
    }
    if(z.x>Bend)for(const auto& b:Buildings)if(intersects(b,a,z,margin))return false;
    return true;
}
// Keep a clear path around the old depot steps and the camp store. Legacy
// saves may start inside these volumes. Always allow those people to leave.
inline constexpr House Roadside[]={
    {"depot",0,-6,4.9,4.2},{"camp",56,7,5.1,3.55},{"crates",54.475,3,1.025,.55}
};
inline bool clearRoadside(Point a,Point z) {
    if(std::min(a.x,z.x)>62 || std::max(a.x,z.x)<-6)return true;
    for(const auto& b:Roadside)
        if(intersects(b,a,z,.23) && !inside(b,a.x,a.y,.23))return false;
    return true;
}
} // namespace rev::mill
