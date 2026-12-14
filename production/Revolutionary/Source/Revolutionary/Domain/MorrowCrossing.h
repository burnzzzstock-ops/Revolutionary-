#pragma once
#include "MillRoad.h"
#include <cmath>
#include <utility>
namespace rev::terrain {
// The original bridge stays narrow. The far bank leads to one connected road.
struct MorrowCrossing {
    static constexpr double West=33., East=43., HalfWidth=1.50, Reach=42.;
    static constexpr double Radius=.38; // metres, portable infantry proxy
    static constexpr double Left=West-Radius, Right=East+Radius, Limit=HalfWidth-Radius;
    static bool clear(double x,double y,double radius,bool bridge=true) {
        return x<=West-radius || x>=East+radius || (bridge && std::abs(y)<=HalfWidth-radius);
    }
    static bool permits(double x,double y,bool bridge=true) {
        return x>=-48 && x<=mill::End && y>=-40 && y<=40 &&
               mill::permits(x,y,Radius) && clear(x,y,Radius,bridge);
    }
    // Clip to the interior of the expanded span. Linear y reaches its largest
    // absolute value at one of the two clipped ends, including diagonal steps.
    static bool segment(double x,double y,double u,double v,bool bridge=true) {
        if(!permits(x,y,bridge) || !permits(u,v,bridge)) return false;
        if(!mill::clear({x,y},{u,v},Radius))return false;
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

inline bool roadClear(Point a, Point z) {
    return MorrowCrossing::segment(a.x,a.y,z.x,z.y) && mill::clearRoadside(a,z);
}

// Visibility graph over fixed obstacles, with no mutable path cursor. The
// same position and destination always choose the same next visible corner.
// Most steps need only the direct segment test.
inline Point roadWaypoint(Point from, Point goal) {
    if(roadClear(from,goal))return goal;
    constexpr int Nodes=8+4*(std::size(mill::Buildings)+std::size(mill::Roadside));
    struct Network {
        Point points[Nodes]{};
        double edges[Nodes][Nodes]{};
        Network() {
            int n=0;
            for(double x:{MorrowCrossing::Left-.06,MorrowCrossing::Right+.06,
                          mill::Join-.12,mill::Bend+.12})
                for(double side:{-.95,.95})points[n++]={x,side};
            auto corners=[&](const auto& boxes){
                for(const auto& b:boxes)for(double x:{-1.,1.})for(double y:{-1.,1.})
                    points[n++]={b.x+x*(b.halfX+.46),b.y+y*(b.halfY+.46)};
            };
            corners(mill::Buildings);
            corners(mill::Roadside);
            for(int i=0;i<Nodes;++i)for(int j=0;j<i;++j) {
                const auto a=points[i],z=points[j];
                if(roadClear(a,z))edges[i][j]=edges[j][i]=std::hypot(a.x-z.x,a.y-z.y);
            }
        }
    };
    static const Network graph{};
    double cost[Nodes];
    bool done[Nodes]{};
    for(int i=0;i<Nodes;++i) {
        const auto p=graph.points[i];
        cost[i]=roadClear(p,goal)?std::hypot(p.x-goal.x,p.y-goal.y):1e9;
    }
    Point waypoint=from;
    double best=1e9;
    for(int pass=0;pass<Nodes;++pass) {
        int j=-1;
        for(int i=0;i<Nodes;++i)if(!done[i] && (j<0 || cost[i]<cost[j]))j=i;
        if(j<0 || cost[j]>=best)break;
        done[j]=true;
        const auto p=graph.points[j];
        const double distance=std::hypot(p.x-from.x,p.y-from.y);
        if(distance>1e-8 && cost[j]+distance<best && roadClear(from,p)){
            waypoint=p; best=cost[j]+distance;
        }
        for(int i=0;i<Nodes;++i)if(graph.edges[j][i]>0)
            cost[i]=std::min(cost[i],cost[j]+graph.edges[j][i]);
    }
    return waypoint;
}
}
