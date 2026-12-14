#pragma once
#include "Company.h"
#include "MorrowCrossing.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rev::march {
constexpr double Gap=.60, Stride=4./Hz;
inline double distance(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
inline double swept(Point a,Point to,Point b,Point otherTo) {
    const Point r{a.x-b.x,a.y-b.y},d{to.x-a.x-otherTo.x+b.x,to.y-a.y-otherTo.y+b.y};
    const double n=d.x*d.x+d.y*d.y;
    const double t=n>1e-16?std::clamp(-(r.x*d.x+r.y*d.y)/n,0.,1.):0.;
    return std::hypot(r.x+t*d.x,r.y+t*d.y);
}
inline bool narrow(const Village& v) {
    if(v.destination.x>=30 || (v.delay && v.pending.x>=30))return true;
    for(const auto& p:v.people)if(company::personal(p) && p.pos.x>=30)return true;
    return false;
}
inline Point target(Point center,int ordinal,bool column) {
    Point result;
    if(column) {
        const int file=(ordinal%6)/2,row=2*(ordinal/6)+ordinal%2;
        result={center.x+.45-.90*row,center.y+.95*(file-1)};
    } else result={center.x-1.45*(ordinal/6),center.y+((ordinal%6)-2.5)*1.24};
    result.x=std::clamp(result.x,-47.5,85.5);result.y=std::clamp(result.y,-39.5,39.5);
    if(result.x>terrain::MorrowCrossing::Left && result.x<terrain::MorrowCrossing::Right)
        result.y=std::clamp(result.y,-.95,.95);
    return result;
}
// Keep each surviving identity in its existing lateral file after a departure.
inline std::vector<Point> targets(const Village& v) {
    const bool column=narrow(v);int rows[6]={};std::vector<Point> result;
    for(const auto& p:v.people)if(company::personal(p)) {
        const int file=column?((p.id-1)%6)/2:(p.id-1)%6;
        const int row=rows[file]++;
        Point at=column?Point{v.band.x+.45-.90*row,v.band.y+.95*(file-1)}:
            Point{v.band.x-1.45*row,v.band.y+(file-2.5)*1.24};
        at.x=std::clamp(at.x,-47.5,85.5);at.y=std::clamp(at.y,-39.5,39.5);
        if(at.x>terrain::MorrowCrossing::Left && at.x<terrain::MorrowCrossing::Right)
            at.y=std::clamp(at.y,-.95,.95);
        result.push_back(at);
    }
    return result;
}
inline Point proposal(Point from,Point goal) {
    using Span=terrain::MorrowCrossing;
    if(!Span::segment(from.x,from.y,goal.x,goal.y)) {
        const bool align=std::abs(from.y)>Span::Limit;
        const double bank=align?from.x:goal.x;
        goal={bank<=Span::Left?Span::Left-.05:Span::Right+.05,std::clamp(goal.y,-.95,.95)};
    }
    const double length=distance(from,goal),f=length>Stride?Stride/length:1.;
    return {from.x+(goal.x-from.x)*f,from.y+(goal.y-from.y)*f};
}
inline bool officerStep(const Village& v,Point from,Point to) {
    for(const auto& p:v.people)if(company::personal(p) && p.id!=v.officer &&
        swept(from,to,p.pos,p.pos)<std::min(Gap,distance(from,p.pos))-1e-10)return false;
    return true;
}
inline Point slideOfficer(const Village& v,Point from,Point desired) {
    if(officerStep(v,from,desired))return desired;
    const double stride=distance(from,desired);const Member* blocker=nullptr;
    for(const auto& p:v.people)if(company::personal(p) && p.id!=v.officer &&
        (!blocker || distance(from,p.pos)<distance(from,blocker->pos)))blocker=&p;
    if(!blocker || stride<=0)return from;
    const double d=distance(from,blocker->pos),nx=d>1e-8?(from.x-blocker->pos.x)/d:1.,ny=d>1e-8?(from.y-blocker->pos.y)/d:0.;
    const double side=nx*(desired.y-from.y)-ny*(desired.x-from.x)>=0?1.:-1.;
    for(double turn:{side,-side}) {
        const Point p{from.x-turn*ny*stride,from.y+turn*nx*stride};
        if(terrain::MorrowCrossing::segment(from.x,from.y,p.x,p.y) && officerStep(v,from,p))return p;
    }
    return from;
}
inline bool placeRecruit(Village& v) {
    auto& recruit=v.people.back();
    const Point anchor=targets(v).back();
    for(int ring=0;ring<=20;++ring)for(int n=0;n<(ring?8*ring:1);++n) {
        const double angle=ring?n*6.283185307179586/(8*ring):0.;
        const Point p{anchor.x+.75*ring*std::cos(angle),anchor.y+.75*ring*std::sin(angle)};
        if(!terrain::MorrowCrossing::permits(p.x,p.y))continue;
        bool clear=true;
        for(const auto& other:v.people)if(other.id!=recruit.id && company::personal(other) && distance(p,other.pos)<Gap)clear=false;
        for(const auto& b:v.buildings)if(std::abs(p.x-b.pos.x)<5 && std::abs(p.y-b.pos.y)<4.5)clear=false;
        if(std::abs(p.x)<5 && std::abs(p.y+6)<4.5)clear=false;
        if(clear){recruit.pos=p;return true;}
    }
    return false;
}
inline void step(Village& v) {
    std::vector<size_t> ids;std::vector<Point> before;
    for(size_t i=0;i<v.people.size();++i)if(company::personal(v.people[i])){ids.push_back(i);before.push_back(v.people[i].pos);}
    auto after=before;const auto goals=targets(v);
    for(size_t i=0;i<ids.size();++i) {
        if(v.people[ids[i]].id==v.officer)continue;
        auto next=proposal(before[i],goals[i]);
        auto safe=[&](double fraction) {
            const Point p{before[i].x+(next.x-before[i].x)*fraction,before[i].y+(next.y-before[i].y)*fraction};
            if(!terrain::MorrowCrossing::segment(before[i].x,before[i].y,p.x,p.y))return false;
            for(size_t j=0;j<ids.size();++j)if(j!=i &&
                swept(before[i],p,before[j],after[j])<std::min(Gap,distance(before[i],before[j]))-1e-10)return false;
            return true;
        };
        double fraction=1.;
        if(!safe(1.)) {
            if(!safe(0.))continue;
            double low=0,high=1;
            for(int n=0;n<18;++n){const double mid=(low+high)*.5;if(safe(mid))low=mid;else high=mid;}
            fraction=low;
        }
        if(fraction<.05 && distance(before[i],goals[i])>.1) {
            const Point goal=goals[i];
            const double heading=std::atan2(goal.y-before[i].y,goal.x-before[i].x);
            const auto direct=next;double best=distance(before[i],goal)+.021;Point alternative{};bool found=false;
            for(double angle:{1.0471975511965976,-1.0471975511965976,1.5707963267948966,-1.5707963267948966}) {
                next={before[i].x+Stride*std::cos(heading+angle),before[i].y+Stride*std::sin(heading+angle)};
                const double remaining=distance(next,goal);
                if(remaining<best && safe(1.)){best=remaining;alternative=next;found=true;}
            }
            next=found?alternative:direct;if(found)fraction=1.;
        }
        after[i]={before[i].x+(next.x-before[i].x)*fraction,before[i].y+(next.y-before[i].y)*fraction};
    }
    for(size_t i=0;i<ids.size();++i)v.people[ids[i]].pos=after[i];
}
}
