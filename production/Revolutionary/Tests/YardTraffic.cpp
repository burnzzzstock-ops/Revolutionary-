#include "Characters/YardTraffic.h"
#include "Characters/HousePaths.h"
#include "Characters/CastFrame.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"Traffic line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static double gap(Point p,Point q){return std::hypot(p.x-q.x,p.y-q.y);}
static bool bodyClear(Point p,const cast::housepath::Box& b,double radius=.28) {
    const double dx=std::max({b.x0-p.x,0.,p.x-b.x1}),dy=std::max({b.y0-p.y,0.,p.y-b.y1});
    return dx*dx+dy*dy>=radius*radius;
}
int main() {
    double minCrew=100,minPeople=100,maxStep=0;
    for(bool ordered:{false,true})for(bool house:{false,true})for(bool recruit:{false,true})for(int orderAt:{-1,50,150,450}) {
        Village v;v.orderedMarch=ordered;if(house){CHECK(v.startHouse({-11,-12}));v.step(home::Duration);}
        if(recruit)CHECK(v.recruit(true));
        CHECK(v.startYard({27,-14}));
        const int duration=home::duration(v.site);const auto solids=cast::housepath::obstacles(v);
        std::vector<Point> previous;for(const auto& p:v.people)previous.push_back(p.pos);
        for(int tick=0;tick<=duration;++tick) {
            if(tick==orderAt) {
                std::vector<Point> before;for(const auto& p:v.people)before.push_back(cast::yardtraffic::position(v,p));
                CHECK(v.order(Crossing));
                for(size_t i=0;i<v.people.size();++i)CHECK(gap(before[i],cast::yardtraffic::position(v,v.people[i]))==0);
            }
            std::vector<Point> poses;
            const auto saved=v.save();
            for(size_t i=0;i<v.people.size();++i) {
                const auto at=cast::yardtraffic::position(v,v.people[i]);poses.push_back(at);
                const double stride=gap(at,previous[i]);maxStep=std::max(maxStep,stride);
                // Ordered lateral avoidance can add to the five-second courtesy
                // walk. Bound that combined motion; retain the exact legacy gate.
                CHECK(stride<(ordered?.30:.24));previous[i]=at;
                // Underlying company path is already tested by the game. The
                // courtesy projection must introduce no new solid intersections.
                for(const auto& b:solids)if(bodyClear(v.people[i].pos,b))CHECK(bodyClear(at,b));
                if(v.site.active() && v.site.elapsed<=home::delivery(v.site)) {
                    for(int seat=0;seat<2;++seat) {
                        const double d=gap(at,home::crewPosition(v.site,seat));
                        minCrew=std::min(minCrew,d);
                        if(d<.59)std::fprintf(stderr,"crew house%d recruit%d order%d tick%d person%zu d%.3f\n",house,recruit,orderAt,tick,i+1,d);
                        CHECK(d>=.28+.23+.08);
                    }
                    const auto cart=home::cartPosition(v.site),f=home::cartForward(v.site);
                    const double dx=at.x-cart.x,dy=at.y-cart.y;
                    const Point local{dx*f.x+dy*f.y,-dx*f.y+dy*f.x};
                    CHECK(bodyClear(local,{-.9,-.68,1.34,.68}));
                }
            }
            for(size_t a=0;a<poses.size();++a)for(size_t b=a+1;b<poses.size();++b) {
                const double d=gap(poses[a],poses[b]);minPeople=std::min(minPeople,d);
                const double original=gap(v.people[a].pos,v.people[b].pos);
                if(d<std::min(.70,original)-1e-8)std::fprintf(stderr,"stack house%d recruit%d order%d tick%d ids%zu,%zu d%.3f original%.3f\n",house,recruit,orderAt,tick,a+1,b+1,d,original);
                CHECK(d>=std::min(.70,original)-1e-8);
            }
            CHECK(v.save()==saved);
            if(tick==200) {
                std::vector<cast::Figure> frame;
                cast::project(v,frame);
                for(size_t i=0;i<poses.size();++i) {
                    CHECK(frame[i].key==v.people[i].id && gap(frame[i].at,poses[i])==0);
                }
                Village loaded;CHECK(loaded.load(saved));
                for(size_t i=0;i<poses.size();++i)CHECK(gap(poses[i],cast::yardtraffic::position(loaded,loaded.people[i]))==0);}
            v.step();
        }
    }
    Village pov;CHECK(pov.startYard({27,-14}));pov.step(120);CHECK(pov.control(1));
    CHECK(gap(cast::yardtraffic::position(pov,*pov.find(1)),pov.find(1)->pos)==0);
    CHECK(gap(cast::yardtraffic::position(pov,*pov.find(2),true),pov.find(2)->pos)==0);
    std::printf("PASS %d traffic checks; crew gap %.3f m, formation gap %.3f m, max step %.3f m\n",checks,minCrew,minPeople,maxStep);
}
