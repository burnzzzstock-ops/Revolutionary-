#pragma once
#include <cmath>
#include <utility>
namespace rev::terrain {
// Exact straight reach of the authored tile. All current village coordinates
// lie inside this reach. The rest of the tile still requires a loaded height grid.
struct MorrowCrossing {
    static constexpr double West=33., East=43., HalfWidth=1.50, Reach=42.;
    static constexpr double Radius=.38; // metres, portable infantry proxy
    static constexpr double Left=West-Radius, Right=East+Radius, Limit=HalfWidth-Radius;
    static bool clear(double x,double y,double radius,bool bridge=true) {
        return x<=West-radius || x>=East+radius || (bridge && std::abs(y)<=HalfWidth-radius);
    }
    static bool permits(double x,double y,bool bridge=true) {
        return x>=-48 && x<=86 && y>=-40 && y<=40 && clear(x,y,Radius,bridge);
    }
    // Clip to the interior of the expanded span. Linear y reaches its largest
    // absolute value at one of the two clipped ends, including diagonal steps.
    static bool segment(double x,double y,double u,double v,bool bridge=true) {
        if(!permits(x,y,bridge) || !permits(u,v,bridge)) return false;
        if((x<=Left && u<=Left) || (x>=Right && u>=Right)) return true;
        if(!bridge) return false;
        if(std::abs(y)<=Limit && std::abs(v)<=Limit) return true;
        if(x>u) {std::swap(x,u); std::swap(y,v);}
        if(x==u) return false;
        const auto at=[&](double k){return y+(v-y)*((k-x)/(u-x));};
        return (x>Left || std::abs(at(Left))<=Limit) &&
               (u<Right || std::abs(at(Right))<=Limit);
    }
};
}
