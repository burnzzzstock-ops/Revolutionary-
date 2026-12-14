#pragma once
#include "Domain/Haul.h"
#include <array>
#include <cmath>

namespace rev::draft {
constexpr int Lap=2*haul::Leg;
constexpr double Lead=2.96, Track=.555, Stride=1.64;
constexpr double Radians=3.14159265358979323846/180.;
struct CartPose {
    Point at{},focus{};
    double yaw=0,z=0;
    // Forward basis and local curvature, measured from the drawn trajectory.
    double c=1,s=0,steer=0;
    Point world(double forward,double right) const {
        return {at.x+c*forward-s*right,at.y+s*forward+c*right};
    }
};
inline double deck(double x,double y=0) {
    if(x>=33.01 && x<=43.015 && std::abs(y)<=4.5) return .07;
    return std::abs(y)<=2.5 ? .015 : -.01;
}

namespace path {
inline int wrap(int tick) {
    const int t=tick%Lap;
    return t<0?t+Lap:t;
}
struct Table {
    std::array<CartPose,Lap> poses{};
    std::array<std::array<double,Lap+1>,2> progress{};
    Table() {
        for(int i=0;i<Lap;++i) {
            auto& p=poses[i];
            p.at=haul::position(i);
            // A short symmetric tangent softens steering into the return lane.
            const auto a=haul::position(wrap(i-2)),b=haul::position(wrap(i+2));
            const double bearing=std::atan2(b.y-a.y,b.x-a.x);
            p.yaw=bearing/Radians;
            p.c=std::cos(bearing); p.s=std::sin(bearing);
            p.focus=p.world(.9,0.);
            // Approximate the axle pair while wheels straddle the deck lip.
            const auto front=p.world(.865,0.),rear=p.world(-.865,0.);
            p.z=.5*(deck(front.x,front.y)+deck(rear.x,rear.y));
        }
        for(int i=0;i<Lap;++i) {
            auto& p=poses[i];
            const auto& a=poses[wrap(i-3)];
            const auto& b=poses[wrap(i+3)];
            const double bend=std::atan2(a.c*b.s-a.s*b.c,a.c*b.c+a.s*b.s);
            const double run=std::hypot(b.at.x-a.at.x,b.at.y-a.at.y);
            // Both horses flex toward the turn, staying either side of the pole.
            p.steer=.21*std::tanh(3.6*bend/run);
            for(int n=0;n!=2;++n) {
                const double y=n?Track:-Track;
                const auto here=p.world(Lead,y);
                const auto next=poses[wrap(i+1)].world(Lead,y);
                // More frequent, shorter steps when turning across the pole.
                progress[n][i+1]=progress[n][i]+std::hypot(next.x-here.x,next.y-here.y)*(1.+2.6*std::abs(p.steer));
            }
        }
    }
};
inline const Table& table() {
    static const Table routeTable{};
    return routeTable;
}
}
inline const CartPose& cartPose(int wagon) { return path::table().poses[path::wrap(wagon)]; }
inline double horseCycles(int wagon,int n) {
    const auto& d=path::table().progress[n];
    // Close the gait at the depot with a whole number of strides per lap.
    return d[path::wrap(wagon)]*std::round(d.back()/Stride)/d.back()+n*.43;
}
}
