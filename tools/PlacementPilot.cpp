// CPU-only feasibility study. Does not implement placement or write game saves.
#include "Domain/Village.h"
#include "Domain/Homestead.h"
#include "Domain/MorrowCrossing.h"
#include "Characters/HousePaths.h"
#include "Characters/DraftMotion.h"
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

using namespace rev;
using Rect = home::Rect;
using Box = cast::housepath::Box;
static int checks=0;
static void require(bool condition,const char* text) {
    ++checks;
    if(!condition){std::cerr<<"FAIL "<<text<<'\n';std::exit(1);}
}
static Rect expand(Rect r,double d) {return {r.left-d,r.low-d,r.right+d,r.high+d};}
static Box box(Rect r) {return {r.left,r.low,r.right,r.high};}
static Rect rect(Box b) {return {b.x0,b.y0,b.x1,b.y1};}
static bool inGround(Rect r) {
    // Conservative test envelope from the portable walkable world, west of brook.
    return r.left>=-48 && r.right<=terrain::MorrowCrossing::Left && r.low>=-40 && r.high<=40;
}
static std::vector<Rect> occupied(const Building& b) {
    std::vector<Rect> result{home::workplace(b)};
    // Include the real 12.25 x 12.05 soil patch, which exceeds the domain field box.
    if(b.kind==Kind::Farm && b.pos.x<-21)
        result.push_back({b.pos.x-18.525,b.pos.y-6.025,b.pos.x-6.275,b.pos.y+6.025});
    return result;
}
static std::vector<Rect> wagonSweep() {
    std::vector<Rect> result;
    for(int tick=0;tick<draft::Lap;++tick) {
        const auto pose=draft::cartPose(tick);
        Rect r{1e9,1e9,-1e9,-1e9};
        auto add=[&](Point p,double radius){r.left=std::min(r.left,p.x-radius);
            r.right=std::max(r.right,p.x+radius);r.low=std::min(r.low,p.y-radius);
            r.high=std::max(r.high,p.y+radius);};
        // Conservative wagon body proxy, actual procedural horses and coupling.
        for(double x:{-1.8,1.9})for(double y:{-1.2,1.2})add(pose.world(x,y),.15);
        draft::build(tick,tick,1.,[&](const draft::Part& p){
            const double radius=.5*std::max(p.width,p.depth)+.15;
            add(pose.world(p.a.x,p.a.y),radius);add(pose.world(p.b.x,p.b.y),radius);
        });
        result.push_back(r);
    }
    return result;
}
static const std::vector<Rect> sweep=wagonSweep();

static std::string screen(const Village& v,Building candidate,size_t reserveFrom) {
    if(candidate.kind==Kind::Farm && candidate.pos.x>=-21)return "no rendered crop field";
    const auto areas=occupied(candidate);
    const auto obstacles=cast::housepath::obstacles(v);
    for(const auto area:areas) {
        if(!inGround(expand(area,.30)))return "terrain envelope";
        if(home::overlaps(area,{-48,-3,86,3}))return "road";
        if(home::overlaps(area,{6,-3.5,28,10}) || home::overlaps(area,{39,-6,56,6}))return "turn bay";
        for(const auto b:obstacles)if(home::overlaps(area,rect(b)))return "solid or fence";
        for(const auto& b:v.buildings) {
            for(const auto used:occupied(b))if(home::overlaps(area,used))return "workplace or crops";
            if(b.kind==Kind::House && home::overlaps(area,home::access(b.pos)))return "home entrance";
        }
        for(size_t i=reserveFrom;i<std::size(home::Lots);++i)
            for(const auto reserved:occupied({Kind::Farm,home::Lots[i]}))
                if(home::overlaps(area,reserved))return "future fixed plot";
        for(const auto swept:sweep)if(home::overlaps(area,swept,0.))return "actual wagon sweep";
        // The existing construction path remains a reserved transport corridor.
        if(v.site.active() && home::routeHits(v.site.pos,area))return "active house delivery";
        for(const auto& b:v.buildings)if(b.kind==Kind::House && home::routeHits(b.pos,area))
            return "house delivery corridor";
    }
    return {};
}

struct Detail {bool clear=true;size_t routes=0,maxNodes=0;double storageLength=0;bool oldCartClear=true;};
static double length(const std::vector<Point>& path) {
    double total=0;for(size_t i=1;i<path.size();++i)total+=std::hypot(path[i].x-path[i-1].x,path[i].y-path[i-1].y);
    return total;
}
static std::vector<Box> beds(const Building& b) {
    std::vector<Box> result;
    for(int row=0;row<13;++row) {
        const double x=b.pos.x-12.4-5.16+row*.86;
        result.push_back({x-.34,b.pos.y-5.64,x+.34,b.pos.y+5.64});
    }
    return result;
}
static bool touches(const std::vector<Point>& path,const std::vector<Box>& obstacles) {
    for(size_t n=1;n<path.size();++n)if(!cast::housepath::clear(path[n-1],path[n],obstacles))return true;
    return false;
}
static void cropEntry(Village v,Building candidate) {
    const int lot=int(v.buildings.size());v.buildings.push_back(candidate);
    auto obstacles=cast::housepath::obstacles(v);
    for(const auto& b:v.buildings)if(b.kind==Kind::Farm && b.pos.x<-21)
        obstacles.push_back(box(expand(occupied(b)[1],.05)));
    const auto cropBeds=beds(candidate);
    std::vector<Point> starts{{0,0}};
    for(int h=0;h<lot;++h)if(v.buildings[h].kind==Kind::House)
        for(int person=0;person<4;++person)starts.push_back(cast::houseIdle(v,h,person));
    int cuts=0,safe=0;size_t most=0;
    for(int seat=0;seat<3;++seat)for(const auto from:starts) {
        const auto to=cast::houseWorkAnchor(v,lot,seat,1);
        if(touches(cast::houseRoute(v,from,to),cropBeds))++cuts;
        // Approach the far headland, then follow the person's existing crop aisle.
        const Point gate{to.x,candidate.pos.y+(candidate.pos.y<0?-6.6:6.6)};
        auto path=cast::housepath::leg(from,gate,obstacles);
        path.push_back(to);most=std::max(most,path.size());
        require(path.size()>1 && path.size()<=12,"crop-aware approach fits saved path capacity");
        require(!touches(path,cropBeds),"crop-aware approach does not cross a planted bed");
        require(!touches(path,cast::housepath::obstacles(v)),"crop-aware approach clears solids");
        ++safe;
    }
    std::cout<<"  current worker entries crossing planted bed="<<cuts<<"/"<<safe
        <<" crop-aware alternate PASS="<<safe<<" maxNodes="<<most<<'\n';
}
static Detail detail(Village v,Building candidate) {
    const size_t original=v.buildings.size();v.buildings.push_back(candidate);
    Detail result;
    const auto bodies=cast::housepath::obstacles(v);
    auto testRoute=[&](const std::vector<Point>& path) {
        ++result.routes;result.maxNodes=std::max(result.maxNodes,path.size());
        if(path.empty() || path.size()>12)result.clear=false;
        for(size_t n=1;n<path.size();++n) {
            if(!cast::housepath::clear(path[n-1],path[n],bodies) ||
               !terrain::MorrowCrossing::segment(path[n-1].x,path[n-1].y,path[n].x,path[n].y))result.clear=false;
        }
    };
    // New and existing occupied lanes remain outside every other solid.
    for(size_t lot=0;lot<v.buildings.size();++lot) {
        const auto& b=v.buildings[lot];
        for(int seat=0;seat<economy::plan(b.kind).jobs;++seat) {
            for(int t=0;t<1600;++t) {
                const auto p=cast::workPath(b,seat,20001+seat,t,true).at;
                if(!terrain::MorrowCrossing::permits(p.x,p.y))result.clear=false;
                for(size_t j=0;j<bodies.size();++j)if(j!=lot && cast::housepath::inside(p,bodies[j]))result.clear=false;
            }
            const auto to=cast::houseWorkAnchor(v,int(lot),seat,1);
            testRoute(cast::houseRoute(v,{0,0},to));
            // All four porch positions of every actual village house can reach
            // every original and candidate job, not only one selected endpoint.
            for(size_t h=0;h<original;++h)if(v.buildings[h].kind==Kind::House)
                for(int person=0;person<4;++person)testRoute(cast::houseRoute(v,cast::houseIdle(v,int(h),person),to));
        }
    }
    // Proposed cargo approach uses the existing visibility solver with a wider
    // 0.85 m handcart envelope; crop patches are forbidden for the cargo route.
    std::vector<Box> cargo;
    for(const auto b:bodies)cargo.push_back(box(expand(rect(b),.85)));
    for(const auto& b:v.buildings)if(b.kind==Kind::Farm && b.pos.x<-21)
        cargo.push_back(box(expand(occupied(b)[1],.85)));
    const double face=candidate.pos.y<0?1.:-1.;
    const Point apron{candidate.pos.x,candidate.pos.y+face*6.5};
    const auto path=cast::housepath::leg({0,0},apron,cargo);
    ++result.routes;result.maxNodes=std::max(result.maxNodes,path.size());
    result.storageLength=length(path);
    if(path.empty() || path.size()>12)result.clear=false;
    for(size_t i=1;i<path.size();++i)if(!cast::housepath::clear(path[i-1],path[i],cargo))result.clear=false;
    // Diagnose whether the current hard-coded house handcart route is reusable.
    for(size_t i=0;i+1<bodies.size();++i)if(i!=original && home::routeHits(candidate.pos,rect(bodies[i])))result.oldCartClear=false;
    return result;
}

int main() {
    const auto started=std::chrono::steady_clock::now();
    Village v;
    std::cout<<std::fixed<<std::setprecision(3);
    std::cout<<"CPU workplace feasibility, integer centers x[-43,28], |y|[11,35]\n";
    for(const Kind kind:{Kind::Lumber,Kind::Farm})for(const size_t from:{6u,7u,8u}) {
        std::map<std::string,int> reasons;std::vector<Point> accepted;
        for(int x=-43;x<=28;++x)for(int y=-35;y<=35;++y)if(std::abs(y)>=11) {
            const Point point{double(x),double(y)};const auto reason=screen(v,{kind,point},from);
            if(reason.empty())accepted.push_back(point);else ++reasons[reason];
        }
        std::cout<<(kind==Kind::Lumber?"TIMBER":"FARM")<<" reserveFrom="<<from<<" screened="<<3600<<" clear="<<accepted.size()<<'\n';
        for(const auto& item:reasons)std::cout<<"  reject "<<item.first<<" "<<item.second<<'\n';
        std::cout<<"  examples";for(size_t i=0;i<accepted.size();i+=std::max(size_t(1),accepted.size()/8))
            std::cout<<" ("<<accepted[i].x<<","<<accepted[i].y<<")";
        std::cout<<'\n';
    }
    const Building pilots[]={{Kind::Lumber,{-11,-12}},{Kind::Lumber,{27,-14}},
        {Kind::Farm,{-22,28}},{Kind::Farm,{-26,32}}};
    for(const auto pilot:pilots) {
        const auto reason=screen(v,pilot,pilot.kind==Kind::Farm?8:7);
        std::cout<<"PILOT "<<(pilot.kind==Kind::Farm?"farm":"timber")<<" ("<<pilot.pos.x<<","<<pilot.pos.y<<") "
            <<(reason.empty()?"screen PASS":reason)<<'\n';
        if(reason.empty()) {
            const auto d=detail(v,pilot);
            std::cout<<"  routes="<<d.routes<<" maxNodes="<<d.maxNodes<<" cargoLength="<<d.storageLength
                <<" oldHouseCart="<<(d.oldCartClear?"clear":"blocked")<<" allPaths="<<(d.clear?"PASS":"FAIL")<<'\n';
            require(d.clear,"pilot route and live worker clearance");
            if(pilot.kind==Kind::Farm)cropEntry(v,pilot);
        }
    }
    // Both pilots coexist with a completed freely placed house. Its fixed
    // handcart corridor is protected, as are all four porch-to-work paths.
    Village withHome=v;withHome.buildings.push_back({Kind::House,{-11,-12}});
    require(screen(v,{Kind::Lumber,{-11,-12}},6).empty(),"west yard preserves every future plot");
    require(screen(v,{Kind::Lumber,{27,-14}},6).empty(),"east yard preserves every future plot");
    require(screen(withHome,{Kind::Lumber,{27,-14}},8).empty(),"yard beside custom house");
    require(detail(withHome,{Kind::Lumber,{27,-14}}).clear,"custom household can reach yard");
    Village withYard=withHome;withYard.buildings.push_back({Kind::Lumber,{27,-14}});
    require(screen(withYard,{Kind::Farm,{-22,28}},8).empty(),"farm and custom house and yard coexist");
    require(detail(withYard,{Kind::Farm,{-22,28}}).clear,"combined pilot route clearance");
    cropEntry(withYard,{Kind::Farm,{-22,28}});
    Village active=v;active.site={{-11,-12},1,{80,81}};
    require(!screen(active,{Kind::Lumber,{-11,-12}},7).empty(),"active house construction path protected");
    std::cout<<"COMBINED house(-11,-12), timber(27,-14), farm(-22,28) PASS\n";
    require(!screen(v,{Kind::Lumber,{0,0}},7).empty(),"road rejection");
    require(!screen(v,{Kind::Lumber,{0,-6}},7).empty(),"depot rejection");
    require(!screen(v,{Kind::Lumber,{18,5}},7).empty(),"wagon bay rejection");
    require(!screen(v,{Kind::Lumber,{-35,-12}},7).empty(),"crop worker path rejection");
    require(!screen(v,{Kind::Lumber,{-20,19.5}},7).empty(),"fence rejection");
    require(!screen(v,{Kind::Farm,{28,28}},7).empty(),"crop-less east barn rejection");
    require(!screen(v,{Kind::Lumber,{38,0}},7).empty(),"crossing rejection");
    require(!screen(v,{Kind::Lumber,{-20,26}},7).empty(),"remaining future plot cannot be overlapped");
    std::cout<<"Assertions="<<checks<<" elapsed_ms="
        <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count()<<'\n';
}
