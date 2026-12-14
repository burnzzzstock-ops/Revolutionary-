#pragma once
#include "Company.h"
#include "MorrowCrossing.h"
#include "OrchardTrack.h"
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
// A three-file rank needs a shared centre lane. Compress at the road and
// skirt buildings as a rank instead of clamping three bodies to one wall.
inline Point fitted(Point pos,double centerY,int file,bool column) {
    pos.x=std::clamp(pos.x,-47.5,mill::End-.5);
    pos.y=std::clamp(pos.y,-39.5,39.5);
    if(pos.x>terrain::MorrowCrossing::Left && pos.x<terrain::MorrowCrossing::Right)
        pos.y=.95*(file-1);
    if(pos.x>mill::Join) {
        const double spacing=.95+.35*mill::feather((pos.x-mill::Join)/20.);
        // Keep the rear files roadward of each frontage. A flank command
        // can fan into a gap, but never sends half a rank around the back.
        const double opening=std::max(0.,pos.x-mill::Bend);
        const double limit=std::min(mill::Shoulder+opening*.8,mill::Boundary)-spacing-.12;
        double y=std::clamp(centerY,-limit,limit);
        for(const auto& b:mill::Buildings) {
            const double flare=.8*std::max(0.,std::abs(pos.x-b.x)-b.halfX-.5);
            const double radius=b.halfY+spacing+.48-flare;
            if(b.y>0)y=std::min(y,b.y-radius);
            else y=std::max(y,b.y+radius);
        }
        pos.y=y+spacing*(file-1);
    }
    for(const auto& b:mill::Roadside)if(std::abs(pos.x-b.x)<b.halfX+.80) {
        const double spacing=column?.95:1.24;
        const double reach=(column?1.:2.5)*spacing;
        const double radius=b.halfY+.40+reach;
        if(std::abs(centerY-b.y)<radius) {
            const double y=b.y+(centerY<b.y?-radius:radius);
            pos.y=y+(file-(column?1.:2.5))*spacing;
        }
    }
    return pos;
}
inline double rowSpace(Point center) {return .9+.4*mill::feather((center.x-105.)/44.);}
inline Point target(Point center,int ordinal,bool column) {
    Point result;
    if(column) {
        const int file=(ordinal%6)/2,row=2*(ordinal/6)+ordinal%2;
        result={center.x+.45-rowSpace(center)*row,center.y+.95*(file-1)};
    } else result={center.x-1.45*(ordinal/6),center.y+((ordinal%6)-2.5)*1.24};
    return fitted(result,center.y,column?(ordinal%6)/2:ordinal%6,column);
}
// Keep each surviving identity in its existing lateral file after a departure.
inline std::vector<Point> targets(const Village& v) {
    if(v.ridgeTick)return ridge::seats(v,v.ridgeTick);
    const bool column=narrow(v);int rows[6]={};std::vector<Point> result;
    for(const auto& p:v.people)if(company::personal(p)) {
        const int file=column?((p.id-1)%6)/2:(p.id-1)%6;
        const int row=rows[file]++;
        Point at=column?Point{v.band.x+.45-rowSpace(v.band)*row,v.band.y+.95*(file-1)}:
            Point{v.band.x-1.45*row,v.band.y+(file-2.5)*1.24};
        result.push_back(fitted(at,v.band.y,file,column));
    }
    return result;
}
inline Point proposal(Point from,Point goal) {
    using Span=terrain::MorrowCrossing;
    if(from.x>mill::Join || goal.x>mill::Join || !mill::clearRoadside(from,goal))
        goal=terrain::roadWaypoint(from,goal);
    else if(!Span::segment(from.x,from.y,goal.x,goal.y)) {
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
        if(p.x>mill::Join || !terrain::MorrowCrossing::permits(p.x,p.y))continue;
        bool clear=true;
        for(const auto& other:v.people)if(other.id!=recruit.id && company::personal(other) && distance(p,other.pos)<Gap)clear=false;
        for(const auto& b:v.buildings)if(std::abs(p.x-b.pos.x)<5 && std::abs(p.y-b.pos.y)<4.5)clear=false;
        if(std::abs(p.x)<5 && std::abs(p.y+6)<4.5)clear=false;
        if(clear){recruit.pos=p;return true;}
    }
    return false;
}
inline void step(Village& v,int farmSite=0) {
    std::vector<size_t> ids;std::vector<Point> before;
    for(size_t i=0;i<v.people.size();++i)if(company::personal(v.people[i])){ids.push_back(i);before.push_back(v.people[i].pos);}
    auto after=before;const auto goals=targets(v);
    // Once the line stops, a late arrival may have an entire file in its
    // path. Use the gaps between ranks as aisles, outside the narrow span.
    const bool east=v.band.x>=mill::Bend+20;
    const bool aisles=!v.delay && distance(v.band,v.destination)<.001 &&
                      (east || (!narrow(v) && v.band.x<20));
    for(size_t i=0;i<ids.size();++i) {
        if(v.people[ids[i]].id==v.officer)continue;
        Point aim=goals[i];
        if(aisles && distance(before[i],aim)>.02) {
            const double stepY=east?1.30:1.24;
            const double pivot=east?v.band.y+.65:v.band.y;
            const double gap=pivot+stepY*std::round((before[i].y-pivot)/stepY);
            bool blocked=false;
            for(size_t j=0;j<ids.size();++j)if(j!=i &&
                swept(before[i],aim,before[j],before[j])<Gap-1e-8) {blocked=true;break;}
            if(blocked) {
                const double stepX=east?1.30:1.45;
                const double side=before[i].x<=aim.x?-1.:1.;
                const auto edge=aim.x+stepX*.5*side;
                const auto at=before[i];
                Point turn{std::abs(at.y-gap)>.002?at.x:edge,gap};
                if(std::abs(at.x-edge)<.01)turn={edge,aim.y};
                if(std::abs(at.x-aim.x)<.01)turn={edge,at.y};
                if(terrain::roadClear(before[i],turn))aim=turn;
            }
        }
        auto next=proposal(before[i],aim);
        auto safe=[&](double fraction) {
            const Point p{before[i].x+(next.x-before[i].x)*fraction,before[i].y+(next.y-before[i].y)*fraction};
            if(!terrain::roadClear(before[i],p))return false;
            if(farmSite && mill::intersects(mill::farmBarn(farmSite),before[i],p,.23))return false;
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
            const Point goal=terrain::roadWaypoint(before[i],goals[i]);
            const double heading=std::atan2(goal.y-before[i].y,goal.x-before[i].x);
            const auto direct=next;double best=distance(before[i],goal)+.07;Point alternative{};bool found=false;
            for(double angle:{1.0471975511965976,-1.0471975511965976,1.5707963267948966,-1.5707963267948966}) {
                const double sidestep=std::min(Stride,distance(before[i],goal)*.45);next={before[i].x+sidestep*std::cos(heading+angle),before[i].y+sidestep*std::sin(heading+angle)};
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
