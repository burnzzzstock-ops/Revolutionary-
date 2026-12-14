#pragma once
#include "CastFrame.h"
#include "Domain/SeasonFarm.h"

namespace rev::farmtraffic {
using Farm = regionalfarm::State;
enum class Phase { Survey, Reserved, Delivering, Foundation, Framing, Ready };

inline Phase phase(const Farm& farm) {
    if(!farm.active())return Phase::Survey;
    if(!farm.stage)return Phase::Reserved;
    if(farm.stage==2)return Phase::Ready;
    const int build=farm.elapsed-regionalfarm::plan(farm.site).deliveryTicks;
    return build<0?Phase::Delivering:build<30*Hz?Phase::Foundation:Phase::Framing;
}
inline int foliage(const Farm& farm) {
    if(farm.stage!=2 || farm.sownYear<0 || farm.sownYear<=farm.harvestYear)return 0;
    return 1+std::clamp(farm.growth,0,9);
}
struct Cart {
    bool live=false,produce=false;
    Point at{},forward{};
    double travel=0.;
};
inline Cart cart(const Farm& farm) {
    const bool produce=farm.cart>0;
    if(!produce && phase(farm)!=Phase::Delivering)return {};
    const auto& layout=regionalfarm::plan(farm.site);
    const int elapsed=produce?layout.deliveryTicks-farm.cart:farm.elapsed;
    const auto at=regionalfarm::cartPosition(farm);
    // Ease the shaft turn on the garden side of the road, never through the
    // assembled company's feet. The axle follows the saved polyline exactly.
    const double arc=1.5707963267948966*craft::smooth((layout.delivery[1].y-at.y)/1.8);
    const double sign=produce?1.:-1.;
    return {true,produce,at,{sign*std::cos(arc),sign*std::sin(arc)},
            yard::pathLength(layout.delivery)*elapsed/layout.deliveryTicks};
}
inline Point offset(Point at,Point axis,double ahead) {
    return {at.x+axis.x*ahead,at.y+axis.y*ahead};
}
inline Point between(Point a,Point b,double u) {
    const double t=std::clamp(u,0.,1.);
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
}
inline double yaw(Point p) {return std::atan2(p.y,p.x)*57.29577951308232;}
inline cast::Figure person(int i,Point at,double heading,bool walk=true) {
    return {10000+milltrade::Residents[i].id,cast::Look::Civilian,at,heading,walk};
}
inline cast::Figure working(int i,Point at,double heading,Kind kind,int ticks) {
    auto sample=person(i,at,heading,false);
    sample.task=craft::station(kind,milltrade::Residents[i].id,ticks);
    sample.onStation=true;
    return sample;
}
inline cast::Figure resident(const Farm& farm,int i,int ticks) {
    constexpr Point posts[]={{233.8,-3.43},{206.,-6.16},{237.,6.12},{224.,5.}};
    if(!i)return person(0,posts[0],90.,false);
    if(!farm.active()) {
        Point at=posts[i];
        at.x+=(i==3?4.:1.3)*std::sin((ticks+i*60)*.017);
        return person(i,at,at.y<0.?90.:-90.);
    }
    const auto& layout=regionalfarm::plan(farm.site);
    const auto& route=layout.delivery;
    const double x=farm.center().x;
    const auto stage=phase(farm);
    const double ahead=i==1?1.30:-1.32;
    // A puller stands between the paired shafts. The helper walks behind
    // the load. Neither shares the wheel path at the turn beside the rows.
    if(stage==Phase::Reserved && i<=2)
        return person(i,offset(route.front(),{-1.,0.},ahead),180.,false);
    if((stage==Phase::Delivering && i<=2) || (farm.cart>0 && i==3)) {
        const auto drive=cart(farm);
        return person(i,offset(drive.at,drive.forward,i==3?1.30:ahead),yaw(drive.forward));
    }
    constexpr double aisle[]={0.,-2.96,-.76,.76};
    const double base=i==1?-7.28:-8.54;
    const Point gate{x+aisle[i],base};
    const Point station{x+5.04,i==1?-14.3:-11.68};
    const Point waiting{x+5.6,-16.35};
    if(stage!=Phase::Ready && i==3)return person(i,waiting,100.,false);
    if(stage!=Phase::Ready) {
        const auto start=offset(route.back(),{0.,-1.},ahead);
        const int elapsed=farm.elapsed-layout.deliveryTicks;
        if(elapsed<3*Hz)return person(i,between(start,station,elapsed/(3.*Hz)),180.);
        return working(i,station,180.,i==1?Kind::Lumber:Kind::Workshop,ticks);
    }
    // Workers leave the frame by its open eastern side and enter the field
    // at different rows. Thomas returns along the cart route after unloading.
    const bool unloading=i==3 && farm.arrivedTick>=0;
    const int elapsed=ticks-(unloading?farm.arrivedTick:farm.completedTick);
    const int approach=(i==1?12:i==2?8:16)*Hz;
    if(elapsed<approach) {
        if(unloading) {
            const Point door=offset(route.front(),{1.,0.},1.30);
            const double u=elapsed/double(approach);
            if(u<.55)return person(i,between(door,{x+5.96,-2.43},u/.55),180.);
            const Point outside{x+5.96,base};
            if(u<.8)return person(i,between({outside.x,-2.43},outside,(u-.55)/.25),-90.);
            return person(i,between(outside,gate,(u-.8)/.2),180.);
        }
        const double u=elapsed/double(approach);
        if(i==3) {
            if(u<.15)return person(i,waiting,90.,false);
            if(u<.61)return person(i,between(waiting,{x+5.6,base},(u-.15)/.46),90.);
            return person(i,between({x+5.6,base},gate,(u-.61)/.39),180.);
        }
        const double edge=i==1?.45:.36;
        const Point corner{x+(i==1?5.72:5.04),base};
        if(u<edge)return person(i,between(station,corner,u/edge),90.);
        return person(i,between(corner,gate,(u-edge)/(1.-edge)),180.);
    }
    // Paths occupy gaps in the crop pattern. The rake points along the
    // aisle, with work poses coming only from real named appointments.
    const double top=-4.32;
    const int leg=i==1?64:89,rest=117+(i*13)%19;
    const int t=(elapsed-approach)%(2*(leg+rest));
    const bool back=t>=leg+rest;
    const int local=t%(leg+rest);
    const double from=back?top:base,to=back?base:top;
    const Point at{x+aisle[i],from+(to-from)*std::min(1.,local/double(leg))};
    if(local<leg)return person(i,at,back?-90.:90.);
    if(regionalfarm::workers(farm)[i-1])return working(i,at,back?90.:-90.,Kind::Farm,ticks);
    return person(i,at,back?90.:-90.,false);
}
} // namespace rev::farmtraffic
