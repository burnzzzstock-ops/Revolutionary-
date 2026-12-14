#include "Characters/CastFrame.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
#define REQUIRE(x) do { if(!(x)) {std::fprintf(stderr,"Construction cast failure %d: %s\n",__LINE__,#x); std::exit(1);} } while(false)
static void check(const Village& v,bool occupied) {
    std::vector<cast::Figure> actors;
    cast::project(v,actors,occupied);
    std::set<int> ids;
    int hands=0;
    for(const auto& a:actors) {
        REQUIRE(ids.insert(a.key).second);
        if (a.look!=cast::Look::Civilian || a.lot>=0) continue;
        REQUIRE(!occupied && v.site.active());
        const int seat=(a.key==cast::CivilBase+v.site.crew[1]);
        REQUIRE(a.key==cast::CivilBase+v.site.crew[seat]);
        const auto pos=home::crewPosition(v.site,seat);
        REQUIRE(pos.x==a.at.x && pos.y==a.at.y && std::isfinite(a.initialYaw));
        if(v.site.elapsed<home::Delivery) {
            const auto center=home::cartPosition(v.site);
            REQUIRE(std::hypot(center.x-pos.x,center.y-pos.y)>.78);
        }
        ++hands;
    }
    REQUIRE(hands==(v.site.active() && !occupied?2:0));
}
int main() {
    int frames=0;
    for(double sign:{-1.,1.}) {
        Village v;
        Point homeSite{-11.,sign*12.};
        if(!v.houseProblem(homeSite).empty()) {
            for(int x=-30;x<=28 && !v.site.active();++x)
                for(int y=11;y<34 && !v.site.active();++y)
                    if(v.houseProblem({double(x),sign*y}).empty()) v.startHouse({double(x),sign*y});
        } else REQUIRE(v.startHouse(homeSite));
        REQUIRE(v.site.active());
        for(int t=0;t<home::Duration;++t) {
            REQUIRE(v.site.elapsed==t);
            check(v,false);
            if(t%Hz==0 || t==home::Duration-1) {
                Village restored;
                REQUIRE(restored.load(v.save()));
                check(restored,false);
                check(restored,true);
            }
            ++frames;
            v.step();
        }
        REQUIRE(!v.site.active());
        check(v,false);
    }
    std::printf("HomesteadCast PASS %d ticks, both road frontages\n",frames);
}
