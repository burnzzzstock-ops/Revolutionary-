#pragma once
// Shared, portable geometry for saved civilian journeys. No renderer or clock.
#include "Domain/Village.h"
#include "Domain/Homestead.h"
#include "WorkPaths.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace rev::cast {
inline Point houseIdle(const Village& v,int home,int seat);
inline Point houseWorkAnchor(const Village& v,int lot,int seat,int id) {
    if(lot<0 || lot>=int(v.buildings.size()) || seat<0)return {};
    return workPath(v.buildings[lot],seat,20000+id,0,false).at;
}
namespace housepath {
struct Box {double x0,y0,x1,y1;};
inline std::vector<Box> obstacles(const Village& v,size_t buildingLimit=16) {
    std::vector<Box> out;
    for(size_t i=0;i<std::min(buildingLimit,v.buildings.size());++i) {
        const auto& b=v.buildings[i];
        double x=4.7,y=4.;
        if(b.kind==Kind::Lumber){x=3.68;y=1.70;}
        else if(b.kind==Kind::Workshop){x=5.10;y=3.55;}
        else if(b.kind==Kind::Farm){x=5.05;y=3.95;}
        out.push_back({b.pos.x-x-.10,b.pos.y-y-.10,b.pos.x+x+.10,b.pos.y+y+.10});
    }
    out.push_back({-4.9,-10.2,4.9,-1.8}); // Depot house and steps.
    for(double sign:{-1.,1.}) {
        out.push_back({-32.70,sign*19.5-.35,-5.30,sign*19.5+.35});
        out.push_back({-41.70,sign*4.55-.35,-20.30,sign*4.55+.35});
    }
    out.push_back({-42.35,-25.2,-41.65,25.2});
    return out;
}
inline bool inside(Point p,const Box& b) {
    return p.x>b.x0 && p.x<b.x1 && p.y>b.y0 && p.y<b.y1;
}
inline bool hits(Point a,Point z,const Box& b) {
    double lo=0,hi=1;
    const double p[]={a.x,a.y},d[]={z.x-a.x,z.y-a.y},low[]={b.x0,b.y0},high[]={b.x1,b.y1};
    for(int axis=0;axis<2;++axis) {
        if(std::abs(d[axis])<1e-12) {if(p[axis]<=low[axis] || p[axis]>=high[axis])return false;}
        else {
            double x=(low[axis]-p[axis])/d[axis],y=(high[axis]-p[axis])/d[axis];
            if(x>y)std::swap(x,y);
            lo=std::max(lo,x);hi=std::min(hi,y);
            if(lo>=hi)return false;
        }
    }
    return hi>0 && lo<1;
}
inline bool clear(Point a,Point b,const std::vector<Box>& boxes) {
    return std::none_of(boxes.begin(),boxes.end(),[&](const Box& box){return hits(a,b,box);});
}
inline std::vector<Point> leg(Point from,Point to,const std::vector<Box>& boxes) {
    if(clear(from,to,boxes))return {from,to};
    std::vector<Point> nodes{from,to};
    for(const auto& b:boxes)
        for(double x:{b.x0-.02,b.x1+.02})for(double y:{b.y0-.02,b.y1+.02}) {
            const Point p{x,y};
            if(std::none_of(boxes.begin(),boxes.end(),[&](const Box& q){return inside(p,q);}))nodes.push_back(p);
        }
    std::vector<double> cost(nodes.size(),std::numeric_limits<double>::infinity());
    std::vector<int> prev(nodes.size(),-1);
    std::vector<bool> done(nodes.size(),false);
    cost[0]=0;
    for(size_t step=0;step<nodes.size();++step) {
        int next=-1;
        for(size_t i=0;i<nodes.size();++i)if(!done[i] && (next<0 || cost[i]<cost[next]))next=int(i);
        if(next<0 || !std::isfinite(cost[next]))return {};
        if(next==1)break;
        done[next]=true;
        for(size_t j=0;j<nodes.size();++j)if(!done[j] && clear(nodes[next],nodes[j],boxes)) {
            const double offer=cost[next]+std::hypot(nodes[j].x-nodes[next].x,nodes[j].y-nodes[next].y);
            if(offer<cost[j]){cost[j]=offer;prev[j]=next;}
        }
    }
    if(prev[1]<0)return {};
    std::vector<Point> result;
    for(int at=1;at>=0;at=prev[at])result.push_back(nodes[at]);
    std::reverse(result.begin(),result.end());
    return result;
}
} // namespace housepath

// Keep the familiar yard positions unless a neighbouring solid occupies one.
// Alternate porch ends stay inside this home's frontage and preserve spacing.
inline Point houseIdle(const Village& v,int home,int seat) {
    if(home<0 || home>=int(v.buildings.size()) || seat<0 || seat>3)return {};
    const auto p=v.buildings[home].pos;
    const double side=p.y<0?-1.:1.;
    Point poses[4];
    for(int n=0;n<4;++n)poses[n]={p.x+(n-1.5)*1.25,p.y-side*(5.15+(n%2)*.65)};
    const auto boxes=housepath::obstacles(v);
    auto clear=[&](Point at,int index) {
        for(const auto& b:boxes)
            if(housepath::inside(at,{b.x0-.12,b.y0-.12,b.x1+.12,b.y1+.12}))return false;
        for(int n=0;n<4;++n)if(n!=index && std::hypot(at.x-poses[n].x,at.y-poses[n].y)<1.05)return false;
        return true;
    };
    for(int n=0;n<4;++n)if(!clear(poses[n],n)) {
        bool found=false;
        for(double depth:{5.15+(n%2)*.65,4.55,6.45}) {
            for(double flank:{-3.125,3.125,-3.75,3.75,0.}) {
                const Point alternate{p.x+flank,p.y-side*depth};
                if(clear(alternate,n)){poses[n]=alternate;found=true;break;}
            }
            if(found)break;
        }
    }
    return poses[seat];
}

// Every trip visits the road verge. Visibility detours keep people out of
// building solids and continuous fence runs, including a mid-trip job change.
inline std::vector<Point> houseRoute(const Village& v,Point from,Point to) {
    if(!std::isfinite(from.x) || !std::isfinite(from.y) || !std::isfinite(to.x) || !std::isfinite(to.y))return {};
    if(std::hypot(to.x-from.x,to.y-from.y)<1e-9)return {from};
    const auto boxes=housepath::obstacles(v);
    const Point gates[]={from,{from.x,from.y<0?-1.5:1.5},{to.x,to.y<0?-1.5:1.5},to};
    std::vector<Point> result;
    for(int k=1;k<4;++k) {
        const auto section=housepath::leg(gates[k-1],gates[k],boxes);
        if(section.empty())return {};
        for(const auto p:section)
            if(result.empty() || std::hypot(p.x-result.back().x,p.y-result.back().y)>1e-8)result.push_back(p);
    }
    if(result.size()>12)return {};
    return result;
}

// The follow camera and figure projection use exactly this saved position.
// A commissioned, recruited or absent resident never acquires a second body.
inline bool residentPose(const Village& v,int id,WorkPose& result) {
    const auto* person=v.resident(id);
    if(!person || person->member)return false;
    if(v.site.active())for(int seat=0;seat<2;++seat)if(v.site.crew[seat]==id) {
        const auto forward=home::cartForward(v.site);
        result={home::crewPosition(v.site,seat),std::atan2(forward.y,forward.x)*57.29577951308232};
        return true;
    }
    const auto end=v.laborOrder.begin()+std::clamp(v.workers(),0,int(v.laborOrder.size()));
    // A visit home holds two adults out of the labor pool. Both still
    // occupy their real, saved positions in the village.
    if(!v.careBusy(id) && std::find(v.laborOrder.begin(),end,id)==end)return false;
    result.at=v.residentPosition(id);
    const int home=person->home;
    result.yaw=home>=0 && home<int(v.buildings.size()) && v.buildings[home].pos.y<0 ? 90.:-90.;
    const auto& path=person->journey;
    double total=0;
    for(size_t i=1;i<path.size();++i)total+=std::hypot(path[i].x-path[i-1].x,path[i].y-path[i-1].y);
    double distance=total*(person->journeyDuration>0?
        std::clamp(person->journeyElapsed/double(person->journeyDuration),0.,1.):1.);
    for(size_t i=1;i<path.size();++i) {
        const double dx=path[i].x-path[i-1].x,dy=path[i].y-path[i-1].y;
        const double length=std::hypot(dx,dy);
        if(length>1e-9)result.yaw=std::atan2(dy,dx)*57.29577951308232;
        if(distance<=length)break;
        distance-=length;
    }
    return true;
}
} // namespace rev::cast
