#pragma once
#include "Village.h"
#include "HaulManifest.h"
#include <climits>
#include <cmath>

namespace rev::haul {
struct Goods { int food=0, ammunition=0; };
struct Store {
    int id, owner;
    Point pos;
    Stock& stock;
    Goods capacity;
};
constexpr Goods WagonLimit{12,80}, CampLimit{600,1800};
constexpr int Leg=22*Hz, TownId=1, CampId=2, WagonId=3;
constexpr double Reach=3.0; // metres, inclusive

enum class Event { Invalid, Paused, Obstructed, OwnershipHold, Idle, Loaded,
                   Moving, WaitingForSpace, Delivered, Home };

inline bool valid(Goods g) { return g.food>=0 && g.ammunition>=0; }
inline bool valid(const Store& s) {
    return s.id>0 && s.owner>0 && std::isfinite(s.pos.x) && std::isfinite(s.pos.y)
        && s.stock.food>=0 && s.stock.ammunition>=0
        && s.stock.food<=s.capacity.food && s.stock.ammunition<=s.capacity.ammunition;
}
namespace detail {
inline int moveUnits(int& from, int& to, int limit, int requested, int keep) {
    int n = from>keep ? from-keep : 0;
    if(n>requested) n=requested;
    if(n>limit-to) n=limit-to;
    from-=n; to+=n;
    return n;
}
}
// The caller supplies authoritative store identities and world positions.
inline Goods resupply(Store from, Store to, Goods requested, Goods keep={}) {
    if(!valid(from) || !valid(to) || !valid(requested) || !valid(keep) ||
       from.id==to.id || &from.stock==&to.stock || from.owner!=to.owner) return {};
    const double dx=from.pos.x-to.pos.x, dy=from.pos.y-to.pos.y;
    if(dx*dx+dy*dy>Reach*Reach) return {};
    return {detail::moveUnits(from.stock.food,to.stock.food,to.capacity.food,requested.food,keep.food),
            detail::moveUnits(from.stock.ammunition,to.stock.ammunition,to.capacity.ammunition,requested.ammunition,keep.ammunition)};
}
inline Goods reserve(Priority p) {
    if(p==Priority::Army) return {15,30};
    if(p==Priority::Reserve) return {120,500};
    return {40,120};
}
inline Point roadCenter(int tick) {
    const double fraction=static_cast<double>(tick<=Leg ? tick : 2*Leg-tick)/Leg;
    return {Depot.x+(Camp.x-Depot.x)*fraction,Depot.y+(Camp.y-Depot.y)*fraction};
}

// Both store contacts remain exact, including the cargo hand-off clock. Run
// slightly past each stop to swing the pole toward clear ground, away from
// the depot house and the camp smithy. The crossing uses the straight road.
// This projection is shared by physical inventory, crew and presentation.
inline Point position(int tick) {
    if(tick==0 || tick==2*Leg) return Depot;
    if(tick==Leg) return Camp;
    const bool inbound=tick>=Leg;
    const int elapsed=tick%Leg;
    const bool leaving=elapsed<=Leg/2;
    const int k=leaving?elapsed:Leg-elapsed;
    constexpr double radius=1.85, deg=.017453292519943295;
    constexpr double stopAngle=48.*deg, pace=(Camp.x-Depot.x)/Leg;
    const double blend=leaving?96.:72.;
    if(k>=blend) return roadCenter(tick);
    const double side=leaving?1.:-1.;
    const double corner=leaving?40.:12.;
    const double rate=(90.*deg+side*stopAngle)/corner;
    const double axis=radius*std::cos(stopAngle), rise=radius*std::sin(stopAngle);
    double x,y;
    if(k<=corner) {
        const double angle=side*rate*k-stopAngle;
        x=axis-radius*std::cos(angle);
        y=rise+radius*std::sin(angle);
    } else {
        // Hermite speed blend on X. Taper Y without a lateral kick.
        const double span=blend-corner;
        const double u=(k-corner)/span, v=1.-u;
        x=axis+(blend*pace-axis)*u*u*(3.-2.*u)+span*u*v*(v*radius*rate-u*pace+(leaving?.33:0.)*u*v*(1.-2.*u));
        y=(rise+side*radius)*v*v*v*v*(1.+4.*u+10.*u*u);
    }
    if(inbound==leaving) return {Camp.x-x,Camp.y-y};
    return {Depot.x+x,Depot.y+y};
}
// Short-lived view over existing campaign fields. Do not retain across a load.
struct Route {
    Stock& town;
    Stock& army; // physical camp reserve, never the moving company
    Stock& cargo;
    int& wagon;
    bool& blocked;
    Manifest& manifest;

    Store source() const { return {TownId,manifest.townOwner,Depot,town,{INT_MAX,INT_MAX}}; }
    Store camp() const { return {CampId,manifest.campOwner,Camp,army,CampLimit}; }
    Store cart() const { return {WagonId,manifest.wagonOwner,position(wagon),cargo,WagonLimit}; }
    bool loaded() const { return cargo.food!=0 || cargo.ammunition!=0; }
    bool authorized() const {
        return manifest.wagonOwner==manifest.townOwner && manifest.wagonOwner==manifest.campOwner;
    }
    bool consistent() const {
        if(wagon<0 || wagon>=2*Leg || manifest.serial<0 || (wagon && !manifest.serial)
           || manifest.priority<Priority::Balanced || manifest.priority>Priority::Reserve
           || &town==&army || &town==&cargo || &army==&cargo
           || cargo.timber || cargo.arms || cargo.funds
           || !valid(source()) || !valid(camp()) || !valid(cart())) return false;
        return loaded()==(wagon>0 && wagon<Leg);
    }
    Event step(int headcount, bool paused=false) const {
        if(!consistent() || headcount<0 || headcount>BandCap) return Event::Invalid;
        if(paused) return Event::Paused;
        if(blocked) return Event::Obstructed;
        if(!authorized()) return Event::OwnershipHold;
        if(!wagon) {
            if(!headcount || manifest.serial==INT_MAX) return Event::Idle;
            int food=headcount*6, ammo=headcount*18;
            if(food<32) food=32;
            if(ammo<240) ammo=240;
            if(food>CampLimit.food) food=CampLimit.food;
            if(ammo>CampLimit.ammunition) ammo=CampLimit.ammunition;
            Goods need{food>army.food ? food-army.food : 0, ammo>army.ammunition ? ammo-army.ammunition : 0};
            resupply(source(),cart(),need,reserve(manifest.priority));
            if(!loaded()) return Event::Idle;
            ++manifest.serial;
            ++wagon;
            return Event::Loaded;
        }
        if(wagon==Leg-1 && (cargo.food>CampLimit.food-army.food ||
                            cargo.ammunition>CampLimit.ammunition-army.ammunition))
            return Event::WaitingForSpace; // remain at the gate until the load fits
        ++wagon;
        if(wagon==Leg) {
            resupply(cart(),camp(),WagonLimit);
            return Event::Delivered;
        }
        if(wagon==2*Leg) {
            wagon=0;
            return Event::Home;
        }
        return Event::Moving;
    }
};
template<class World>
inline Route bind(World& world, Manifest& m) {
    return {world.town,world.army,world.cargo,world.wagon,world.blocked,m};
}
} // namespace rev::haul
