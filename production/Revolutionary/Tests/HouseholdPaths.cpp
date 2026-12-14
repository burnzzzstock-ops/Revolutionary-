#include "Characters/CastFrame.h"
#include "Characters/HousePaths.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"HouseholdPaths line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static double apart(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
static void figures(const Village& v) {
    std::vector<cast::Figure> frame;
    cast::project(v,frame);
    std::set<int> keys;
    for(const auto& figure:frame)CHECK(keys.insert(figure.key).second);
    for(const auto& person:v.residents) {
        cast::WorkPose pose{};
        const bool visible=cast::residentPose(v,person.id,pose);
        CHECK(keys.count(cast::CivilBase+person.id)==size_t(visible));
        if(person.member)CHECK(!visible);
        if(visible) {
            const auto at=std::find_if(frame.begin(),frame.end(),[&](const cast::Figure& f){return f.key==cast::CivilBase+person.id;});
            CHECK(at!=frame.end() && apart(at->at,pose.at)<1e-10 && std::isfinite(pose.yaw));
        }
    }
}
static void replay(Village& v,int id) {
    const auto bytes=v.save();
    const auto before=v.residentPosition(id);
    Village restored;
    CHECK(restored.load(bytes) && restored.save()==bytes);
    CHECK(apart(before,restored.residentPosition(id))<1e-10);
    figures(restored);
    v=restored;
}
static void travel(Village& v,int id,int ticks) {
    for(int t=0;t<ticks;++t) {
        const auto before=v.residentPosition(id);
        v.step();
        CHECK(apart(before,v.residentPosition(id))<=1.2/Hz+1e-8);
        figures(v);
        if(t%137==0)replay(v,id);
    }
}
static void route(const Village& v,Point from,Point to) {
    const auto path=cast::houseRoute(v,from,to);
    if(path.empty())std::fprintf(stderr,"Missing route %.3f %.3f -> %.3f %.3f\n",from.x,from.y,to.x,to.y);
    CHECK(!path.empty() && path.size()<=12);
    CHECK(apart(path.front(),from)<1e-9 && apart(path.back(),to)<1e-9);
    const auto boxes=cast::housepath::obstacles(v);
    bool road=false;
    for(size_t i=0;i<path.size();++i) {
        CHECK(std::isfinite(path[i].x) && std::isfinite(path[i].y));
        if(std::abs(path[i].y)<=1.51)road=true;
        if(i)CHECK(cast::housepath::clear(path[i-1],path[i],boxes));
    }
    CHECK(road || apart(from,to)<1e-9);
    // Reassigning from the middle of any existing leg must not jump to a
    // hypothetical door or work point before following the new route.
    for(size_t i=1;i<path.size();++i) {
        const Point mid{(path[i-1].x+path[i].x)*.5,(path[i-1].y+path[i].y)*.5};
        const auto changed=cast::houseRoute(v,mid,from);
        CHECK(!changed.empty() && apart(changed.front(),mid)<1e-9);
        for(size_t j=1;j<changed.size();++j)CHECK(cast::housepath::clear(changed[j-1],changed[j],boxes));
    }
}
int main() {
    // Every ordinary initial plot must give all four adults clear, distinct
    // doorstep positions and an accessible route to a real job. In particular,
    // (-6,-15)'s fourth original spot intersects the neighbouring depot.
    Village initial;
    int idleHomes=0;
    for(int x=-43;x<=28;++x)for(int y=-35;y<=35;++y) {
        const Point plot{double(x),double(y)};
        if(!initial.houseProblem(plot).empty())continue;
        Village home=initial;
        CHECK(home.startHouse(plot));home.step(home::Duration);++idleHomes;
        const auto boxes=cast::housepath::obstacles(home);
        CHECK(cast::housepath::obstacles(home,6).size()==12);
        for(const auto& r:home.residents) {
            const Point at=home.residentPosition(r.id);
            for(const auto& box:boxes)CHECK(!cast::housepath::inside(at,box));
            for(const auto& other:home.residents)if(other.id<r.id)
                CHECK(apart(at,home.residentPosition(other.id))>=1.05);
            Village work=home;CHECK(work.assignResident(r.id,2));replay(work,r.id);
            if(x==-6 && y==-15 && r.id==76)CHECK(apart(at,{-9.125,-9.2})<1e-9);
        }
    }
    CHECK(idleHomes==36);
    int homes=0;
    for(double sign:{-1.,1.}) {
        Village v;
        Point plot{};
        bool found=false;
        for(int x=-30;x<=28 && !found;++x)for(int y=11;y<34 && !found;++y)
            if(v.houseProblem({double(x),sign*y}).empty()){plot={double(x),sign*y};found=true;}
        CHECK(found && v.startHouse(plot));
        v.step(home::Duration);
        const int home=int(v.buildings.size())-1;
        CHECK(v.buildings[home].kind==Kind::House);
        for(int seat=0;seat<4;++seat) {
            const auto idle=cast::houseIdle(v,home,seat);
            for(int other=0;other<seat;++other)CHECK(apart(idle,cast::houseIdle(v,home,other))>1.2);
            for(int lot=0;lot<4;++lot)for(int job=0;job<v.handsAt(lot);++job)
                route(v,idle,cast::houseWorkAnchor(v,lot,job,73+seat));
        }
        ++homes;
    }
    Village live;
    CHECK(live.startHouse({-11,-12}));
    live.step(home::Duration);
    const auto family=live.household(int(live.buildings.size())-1);
    CHECK(family.size()==4);
    figures(live);
    const int id=family.front();
    const auto doorstep=live.residentPosition(id);
    CHECK(live.assignResident(id,0));
    CHECK(apart(doorstep,live.residentPosition(id))<1e-10);
    CHECK(live.resident(id)->journeyDuration>0);
    travel(live,id,std::max(1,live.resident(id)->journeyDuration/3));
    live.paused=true;
    const auto paused=live.save();
    live.step(3*Hz);
    CHECK(live.save()==paused);
    replay(live,id);
    live.paused=false;
    const auto mid=live.residentPosition(id);
    CHECK(live.assignResident(id,2));
    CHECK(apart(mid,live.residentPosition(id))<1e-10);
    travel(live,id,live.resident(id)->journeyDuration+2);
    CHECK(live.workerLot(id)==2);
    const auto atWork=live.residentPosition(id);
    live.step(Hz);
    CHECK(apart(atWork,live.residentPosition(id))<1e-10);
    CHECK(live.setStaffing(2,live.handsAt(2)-1));
    CHECK(live.workerLot(id)==-1);
    CHECK(apart(atWork,live.residentPosition(id))<1e-10);
    travel(live,id,20);
    const auto occupied=live.residentPosition(id);
    live.stepRecovery(Hz,true);
    CHECK(apart(occupied,live.residentPosition(id))<1e-10);
    replay(live,id);
    travel(live,id,live.resident(id)->journeyDuration-live.resident(id)->journeyElapsed+2);
    CHECK(apart(doorstep,live.residentPosition(id))<1e-9);
    CHECK(live.enlistResident(id));
    CHECK(live.resident(id)->member>0);
    figures(live);
    replay(live,id);
    std::printf("HouseholdPaths PASS %d checks, %d home frontages and all original work seats\n",checks,homes);
}
