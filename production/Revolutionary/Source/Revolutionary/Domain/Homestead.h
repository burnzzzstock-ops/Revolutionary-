#pragma once
#include "Village.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace rev::home {
constexpr int Delivery=30*Hz, FrameAt=45*Hz, Duration=60*Hz;
constexpr int Timber=30, Funds=15, NewResidents=4;
constexpr double HalfWidth=4.7, HalfDepth=4.0;
inline constexpr Point Lots[]={{-23,-12},{-23,13},{17,15},{15,-12},{-9,12},{4,13},
    {-34,26},{-20,26},{-6,26},{8,26},{22,26},{-34,-26},{-20,-26},{-6,-26},{8,-26},{22,-26}};

inline double side(Point center) { return center.y<0?-1.:1.; }
inline Point entrance(Point center) { return {center.x,center.y-side(center)*3.8}; }
inline int delivery(const Site& site) { return site.kind==Kind::Lumber?site.delivery:Delivery; }
inline int frameAt(const Site& site) { return delivery(site)+15*Hz; }
inline int duration(const Site& site) { return delivery(site)+30*Hz; }
inline int cargo(const Site& site) { return site.active() && site.elapsed<delivery(site)?(site.kind==Kind::Lumber?25:Timber):0; }
inline int material(const Site& site) { return site.active() && site.elapsed>=delivery(site)?(site.kind==Kind::Lumber?25:Timber):0; }

// A deterministic handcart trip from the central store apron, around its house,
// along the road verge, then up the site's clear entrance. No extra travel clock.
inline std::array<Point,5> route(Point center) {
    const double flank=center.x<0?-6.:6.;
    const double verge=side(center)*5.;
    return {{{0,0},{flank,0},{flank,verge},{center.x,verge},entrance(center)}};
}
inline Point routePosition(Point center,double fraction) {
    const auto path=route(center);
    std::array<double,4> lengths{};
    double total=0;
    for(size_t i=0;i<lengths.size();++i) {
        lengths[i]=std::hypot(path[i+1].x-path[i].x,path[i+1].y-path[i].y);
        total+=lengths[i];
    }
    double distance=total*std::clamp(fraction,0.,1.);
    for(size_t i=0;i<lengths.size();++i) {
        if(distance<=lengths[i] && lengths[i]>0) {
            const double f=distance/lengths[i];
            return {path[i].x+(path[i+1].x-path[i].x)*f,
                    path[i].y+(path[i+1].y-path[i].y)*f};
        }
        distance-=lengths[i];
    }
    return path.back();
}
inline std::vector<Point> path(const Site& site) {
    if(site.kind==Kind::Lumber)return site.path;
    const auto points=route(site.pos);return {points.begin(),points.end()};
}
inline Point routePosition(const Site& site,double fraction) {
    if(site.kind!=Kind::Lumber)return routePosition(site.pos,fraction);
    if(site.path.empty())return {};
    double total=0;
    for(size_t i=1;i<site.path.size();++i)total+=std::hypot(site.path[i].x-site.path[i-1].x,site.path[i].y-site.path[i-1].y);
    double remaining=total*std::clamp(fraction,0.,1.);
    for(size_t i=1;i<site.path.size();++i) {
        const auto a=site.path[i-1],b=site.path[i];const double run=std::hypot(b.x-a.x,b.y-a.y);
        if(run>0 && remaining<=run) {const double f=remaining/run;return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};}
        remaining-=run;
    }
    return site.path.back();
}
inline Point cartPosition(const Site& site) {
    return site.active()?routePosition(site,site.elapsed/double(delivery(site))):Point{};
}
inline Point cartForward(const Site& site) {
    if(!site.active())return {1,0};
    const auto a=routePosition(site,(site.elapsed-8.)/delivery(site));
    const auto b=routePosition(site,(site.elapsed+8.)/delivery(site));
    const double length=std::hypot(b.x-a.x,b.y-a.y);
    return length>1e-10?Point{(b.x-a.x)/length,(b.y-a.y)/length}:Point{0,side(site.pos)};
}
inline Point crewPosition(const Site& site,int seat) {
    if(!site.active() || seat<0 || seat>1)return {};
    const Point door=site.kind==Kind::Lumber && !site.path.empty()?site.path.back():entrance(site.pos);
    const double flank=seat?1.:-1.;
    // Keep each named hand on its own side of the cart. At arrival the crew
    // walks out to the two front corners rather than appearing there instantly.
    if(site.elapsed<=delivery(site)) {
        const Point cart=cartPosition(site);
        const Point forward=cartForward(site);
        return {cart.x-flank*.91*forward.y,cart.y+flank*.91*forward.x};
    }
    const double f=std::min(1.,(site.elapsed-delivery(site))/(3.*Hz));
    if(site.kind==Kind::Lumber) {
        const Point start{door.x-flank*side(site.pos)*.91,door.y};
        const Point finish{site.pos.x-flank*side(site.pos)*4.3,site.pos.y-side(site.pos)*2.8};
        return {start.x+(finish.x-start.x)*f,start.y+(finish.y-start.y)*f};
    }
    return {door.x-flank*side(site.pos)*(.91+3.89*f),door.y-side(site.pos)*.7*f};
}

// The original MSVC package folded constant division into multiplication by a
// rounded reciprocal. Accept these two exact, coherent encodings, never an
// epsilon around arbitrary coordinates. Volatile operands retain the intended
// operation even when this header is built with the engine's fast math flags.
inline double poseFraction(double value,double denominator,bool reciprocal) {
    if(reciprocal) {volatile double factor=1./denominator;return value*factor;}
    volatile double divisor=denominator;return value/divisor;
}
inline std::array<Point,3> savedPoses(const Site& site,bool reciprocal=false) {
    if(!site.active())return {};
    const Point cart=routePosition(site,poseFraction(site.elapsed,delivery(site),reciprocal));
    const auto a=routePosition(site,poseFraction(site.elapsed-8.,delivery(site),reciprocal));
    const auto b=routePosition(site,poseFraction(site.elapsed+8.,delivery(site),reciprocal));
    const double length=std::hypot(b.x-a.x,b.y-a.y);
    const Point forward=length>1e-10?Point{(b.x-a.x)/length,(b.y-a.y)/length}:Point{0,side(site.pos)};
    std::array<Point,3> result{{cart,{},{}}};
    for(int seat=0;seat<2;++seat) {
        const double flank=seat?1.:-1.;
        if(site.elapsed<=delivery(site))result[seat+1]={cart.x-flank*.91*forward.y,cart.y+flank*.91*forward.x};
        else {
            const Point door=site.kind==Kind::Lumber && !site.path.empty()?site.path.back():entrance(site.pos);
            const double f=std::min(1.,poseFraction(site.elapsed-delivery(site),3.*Hz,reciprocal));
            if(site.kind==Kind::Lumber) {
                const Point start{door.x-flank*side(site.pos)*.91,door.y};
                const Point finish{site.pos.x-flank*side(site.pos)*4.3,site.pos.y-side(site.pos)*2.8};
                result[seat+1]={start.x+(finish.x-start.x)*f,start.y+(finish.y-start.y)*f};
            } else result[seat+1]={door.x-flank*side(site.pos)*(.91+3.89*f),door.y-side(site.pos)*.7*f};
        }
    }
    return result;
}

struct Rect { double left,low,right,high; };
inline Rect footprint(Point p) {
    return {p.x-HalfWidth,p.y-HalfDepth,p.x+HalfWidth,p.y+HalfDepth};
}
inline bool overlaps(Rect a,Rect b,double margin=.3) {
    return a.left<b.right+margin && a.right>b.left-margin &&
           a.low<b.high+margin && a.high>b.low-margin;
}
inline Rect access(Point center) {
    const Point door=entrance(center);
    const double verge=side(center)*5.;
    return {center.x-1.,std::min(door.y,verge),center.x+1.,std::max(door.y,verge)};
}
inline Rect workplace(const Building& b) {
    const double toward=b.pos.y<0?1.:-1.;
    double width=HalfWidth,depth=HalfDepth,apron=HalfDepth;
    if(b.kind==Kind::Farm) {width=5.5;depth=3.8;apron=6.3;}
    if(b.kind==Kind::Lumber) {width=4.5;depth=3.8;apron=3.8;}
    if(b.kind==Kind::Workshop) {width=5.9;depth=3.8;apron=4.8;}
    return {b.pos.x-width,b.pos.y-(toward<0?apron:depth),
            b.pos.x+width,b.pos.y+(toward>0?apron:depth)};
}
inline Rect field(const Building& b) {
    return {b.pos.x-18.4,b.pos.y-6.,b.pos.x-6.4,b.pos.y+6.};
}
inline bool routeHits(Point center,Rect obstacle) {
    const auto points=route(center);
    for(size_t i=1;i<points.size();++i) {
        const auto a=points[i-1],b=points[i];
        const Rect lane{std::min(a.x,b.x)-.85,std::min(a.y,b.y)-.85,
                        std::max(a.x,b.x)+.85,std::max(a.y,b.y)+.85};
        if(overlaps(lane,obstacle,0.))return true;
    }
    return false;
}

// Geometry only. Ignore the house being checked after it has been appended.
// Fixed historical lots are retained, while new sites must preserve their lanes.
inline std::string plotProblem(const Village& v,Point center,int ignore=-1) {
    if(!std::isfinite(center.x) || !std::isfinite(center.y) ||
       center.x<-43 || center.x>28 || std::abs(center.y)<11 || std::abs(center.y)>35)
        return "Choose level village ground west of the brook, clear of the road.";
    const auto house=footprint(center);
    // Give priority to what a player is actually pointing at. A farm
    // can also have an obstructed approach beyond its front gate.
    for(size_t i=0;i<v.buildings.size();++i) {
        if(int(i)!=ignore && overlaps(house,workplace(v.buildings[i])))
            return "This ground already belongs to a village building.";
    }
    const Rect depot{-4.7,-10.,4.7,-2.};
    if(overlaps(house,depot) || routeHits(center,depot))
        return "Keep the depot house and its entrance clear.";
    if(overlaps(house,{6.,-3.5,28.,10.}))
        return "Keep the wagon's turning bay clear.";
    const Rect fences[]={{-32.5,19.35,-5.5,19.65},{-32.5,-19.65,-5.5,-19.35},
        {-42.15,-25.,-41.85,25.},{-41.5,4.4,-20.5,4.7},{-41.5,-4.7,-20.5,-4.4}};
    for(const auto fence:fences)if(overlaps(house,fence) || routeHits(center,fence))
        return "Keep the field fence and boundary wall clear.";
    for(size_t i=0;i<v.buildings.size();++i) {
        if(int(i)==ignore)continue;
        const auto& b=v.buildings[i];
        const Rect busy=workplace(b);
        if(overlaps(access(center),busy) || routeHits(center,busy))
            return "This site or its delivery path crosses another workplace.";
        if(b.kind==Kind::Farm && b.pos.x<-21.) {
            if(overlaps(house,field(b)) || overlaps(access(center),field(b)) || routeHits(center,field(b)))
                return "Keep the planted field and its workers' paths clear.";
        }
        if(b.kind==Kind::House && overlaps(house,access(b.pos)))
            return "Keep the neighbouring household's entrance clear.";
    }
    // New houses cannot occupy the remaining legacy farm/workshop plots. This
    // keeps old build(kind) callers and the chapter's required farm reachable.
    for(size_t i=v.buildings.size();i<std::size(Lots);++i) {
        const Building reserved{Kind::Farm,Lots[i]};
        if(overlaps(house,workplace(reserved)) || routeHits(center,workplace(reserved)))
            return "Keep the remaining village work plots accessible.";
        if(reserved.pos.x<-21. && (overlaps(house,field(reserved)) || routeHits(center,field(reserved))))
            return "Keep the remaining farm ground accessible.";
    }
    return {};
}
} // namespace rev::home
