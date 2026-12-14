#pragma once
#include "Homestead.h"
#include "MorrowCrossing.h"
#include "../Characters/HousePaths.h"

namespace rev::yard {
constexpr int Timber=25, Funds=15;
// Covers the complete cart's rotated grips as well as the two 0.23 m crew proxies.
constexpr double Speed=.9, Clearance=1.5;
inline Point entrance(Point p) {return {p.x,p.y-home::side(p)*6.5};}
inline home::Rect footprint(Point p) {
    return {p.x-5.1,p.y-(p.y>0?7.5:3.8),p.x+5.1,p.y+(p.y<0?7.5:3.8)};
}
inline double pathLength(const std::vector<Point>& path) {
    double result=0;
    for(size_t i=1;i<path.size();++i)result+=std::hypot(path[i].x-path[i-1].x,path[i].y-path[i-1].y);
    return result;
}
inline int deliveryTicks(const std::vector<Point>& path) {
    return path.size()<2?0:int(std::ceil(pathLength(path)*Hz/Speed));
}
inline std::vector<Point> deliveryPath(const Village& v,Point center,int ignore=-1) {
    Village layout=v;
    if(ignore<0)layout.buildings.push_back({Kind::Lumber,center});
    auto boxes=cast::housepath::obstacles(layout);
    for(auto& b:boxes){b.x0-=Clearance;b.y0-=Clearance;b.x1+=Clearance;b.y1+=Clearance;}
    for(const auto& b:layout.buildings)if(b.kind==Kind::Farm && b.pos.x<-21) {
        const auto f=home::field(b);
        boxes.push_back({f.left-Clearance-.125,f.low-Clearance-.025,f.right+Clearance+.125,f.high+Clearance+.025});
    }
    std::vector<Point> result;
    const Point end=entrance(center);
    const Point gates[]={Depot,{center.x<0?-6.:6.,0},{end.x,end.y-home::side(center)*2.},end};
    for(int i=1;i<4;++i) {
        const auto section=cast::housepath::leg(gates[i-1],gates[i],boxes);
        if(section.empty())return {};
        for(Point p:section)if(result.empty() || p.x!=result.back().x || p.y!=result.back().y)result.push_back(p);
    }
    if(result.size()<2 || result.size()>12)return {};
    for(size_t i=1;i<result.size();++i)
        if(!terrain::MorrowCrossing::segment(result[i-1].x,result[i-1].y,result[i].x,result[i].y))return {};
    return result;
}
inline std::string plotProblem(const Village& v,Point center,int ignore=-1) {
    if(!std::isfinite(center.x) || !std::isfinite(center.y) || center.x<-43 || center.x>28 ||
       std::abs(center.y)<11 || std::abs(center.y)>35)return "Choose level village ground clear of the road.";
    const auto area=footprint(center);
    if(area.left< -48 || area.right>terrain::MorrowCrossing::Left || area.low< -40 || area.high>40)
        return "Keep the whole yard and its crew on village ground.";
    if(home::overlaps(area,{-48,-3,86,3}) || home::overlaps(area,{6,-3.5,28,10}))
        return "Keep the road and wagon turning bay clear.";
    const auto obstacles=cast::housepath::obstacles(v);
    for(size_t i=0;i<obstacles.size();++i) {
        if(int(i)==ignore)continue;
        const auto b=obstacles[i];
        if(home::overlaps(area,{b.x0,b.y0,b.x1,b.y1}))return "Keep buildings, the depot and fences clear.";
    }
    for(size_t i=0;i<v.buildings.size();++i) {
        if(int(i)==ignore)continue;
        const auto& b=v.buildings[i];
        if(home::overlaps(area,home::workplace(b)))return "Another workplace needs this ground.";
        if(b.kind==Kind::Farm && b.pos.x<-21 && home::overlaps(area,home::field(b),.45))
            return "Keep the crops and farm workers' paths clear.";
        if(b.kind==Kind::House && (home::overlaps(area,home::access(b.pos)) || home::routeHits(b.pos,area)))
            return "Keep the household entrance and its delivery path clear.";
    }
    if(ignore<0)for(const auto& r:v.residents)if(!r.member && r.journeyElapsed<r.journeyDuration) {
        const cast::housepath::Box proposed{center.x-3.88,center.y-1.9,center.x+3.88,center.y+1.9};
        for(size_t i=1;i<r.journey.size();++i)if(cast::housepath::hits(r.journey[i-1],r.journey[i],proposed))
            return "A resident is using this route. Let them arrive before building here.";
    }
    for(size_t i=v.buildings.size();i<std::size(home::Lots);++i) {
        const Building future{Kind::Farm,home::Lots[i]};
        if(home::overlaps(area,home::workplace(future)) ||
           (future.pos.x<-21 && home::overlaps(area,home::field(future),.45)))
            return "Keep the remaining village work plots accessible.";
    }
    const auto path=deliveryPath(v,center,ignore);
    if(path.empty() || deliveryTicks(path)>180*Hz)return "No clear route for the timber cart and two builders.";
    // Future fixed plots may not obstruct the saved cart approach.
    for(size_t i=v.buildings.size();i<std::size(home::Lots);++i) {
        const auto future=home::workplace({Kind::Farm,home::Lots[i]});
        const cast::housepath::Box b{future.left-Clearance,future.low-Clearance,future.right+Clearance,future.high+Clearance};
        for(size_t j=1;j<path.size();++j)if(cast::housepath::hits(path[j-1],path[j],b))
            return "The delivery would cross a reserved village work plot.";
        if(home::Lots[i].x<-21) {
            const auto field=home::field({Kind::Farm,home::Lots[i]});
            const cast::housepath::Box crops{field.left-Clearance,field.low-Clearance,field.right+Clearance,field.high+Clearance};
            for(size_t j=1;j<path.size();++j)if(cast::housepath::hits(path[j-1],path[j],crops))
                return "The delivery would cross a reserved crop field.";
        }
    }
    Village layout=v;if(ignore<0)layout.buildings.push_back({Kind::Lumber,center});
    const int lot=ignore<0?int(layout.buildings.size())-1:ignore;
    for(size_t h=0;h<layout.buildings.size();++h)if(layout.buildings[h].kind==Kind::House)
        for(int seat=0;seat<4;++seat) {
            const auto porch=cast::houseIdle(layout,int(h),seat);
            for(int job=0;job<4;++job)if(cast::houseRoute(layout,porch,cast::houseWorkAnchor(layout,lot,job,1)).empty())
                return "A household cannot reach all four places on this shift.";
            for(double flank:{-1.,1.}) {
                const Point from{center.x+flank*4.3,center.y-home::side(center)*2.8};
                if(cast::houseRoute(layout,from,porch).empty())return "The builders need a clear path home.";
            }
        }
    return {};
}
inline bool samePath(const std::vector<Point>& a,const std::vector<Point>& b) {
    if(a.size()!=b.size())return false;
    for(size_t i=0;i<a.size();++i)if(a[i].x!=b[i].x || a[i].y!=b[i].y)return false;
    return true;
}
}
