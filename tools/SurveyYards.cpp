// Enumerate keyboard positions using the same site, route and save rules as the Windows game.
#include "Domain/Yard.h"
#include "Domain/Story.h"
#include "Domain/VillageCodec.h"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
using namespace rev;
static long long checks=0,issues=0,roundtrips=0,crewSamples=0;
static void check(bool ok,const char* label,Point p) {
    ++checks;if(ok)return;++issues;
    if(issues<=30)std::cout<<"ISSUE "<<label<<" at "<<p.x<<","<<p.y<<'\n';
}
static void replay(Village& v,Point p) {
    const auto bytes=v.save();Village loaded;
    const bool good=loaded.load(bytes) && loaded.save()==bytes;
    check(good,"canonical round trip",p);++roundtrips;
    if(good)v=std::move(loaded);
}
static bool circleClear(Point p,double radius,const cast::housepath::Box& box) {
    const double dx=std::max({box.x0-p.x,0.,p.x-box.x1});
    const double dy=std::max({box.y0-p.y,0.,p.y-box.y1});
    return dx*dx+dy*dy>=radius*radius;
}
static void inspect(Village& v,Point p) {
    auto layout=v;layout.buildings.push_back({Kind::Lumber,p,0});
    const auto obstacles=cast::housepath::obstacles(layout);
    Site animated=v.site;
    // Every simulation tick on delivery and the three-second construction walk.
    for(int tick=0;tick<=home::delivery(animated)+3*Hz;++tick) {
        animated.elapsed=tick;
        for(int seat=0;seat<2;++seat) {
            const auto at=home::crewPosition(animated,seat);++crewSamples;
            check(terrain::MorrowCrossing::permits(at.x,at.y),"builder outside ground",p);
            for(const auto& solid:obstacles)check(circleClear(at,.23,solid),"builder intersects solid",p);
            for(const auto& b:v.buildings)if(b.kind==Kind::Farm && b.pos.x<-21) {
                const auto f=home::field(b);
                check(circleClear(at,.23,{f.left-.125,f.low-.025,f.right+.125,f.high+.025}),"builder crosses crops",p);
            }
        }
        if(tick<=home::delivery(animated)) {
            const auto at=home::cartPosition(animated),f=home::cartForward(animated);
            // Actual grip/axle envelope in runtime axes, conservatively rounded.
            for(double x:{-.9,1.34})for(double y:{-.68,.68}) {
                const Point edge{at.x+x*f.x-y*f.y,at.y+x*f.y+y*f.x};
                for(const auto& solid:obstacles)check(!cast::housepath::inside(edge,solid),"cart corner intersects solid",p);
            }
        }
    }
}
static void representative(Village base,Point p) {
    check(base.startYard(p),"representative start",p);base.step(home::duration(base.site));
    const int lot=int(base.buildings.size())-1;
    check(base.setStaffing(lot,4) && base.handsAt(lot)==4,"fill all four seats",p);
    check(base.setStaffing(lot,0) && base.handsAt(lot)==0,"release all four seats",p);
    if(!base.residents.empty()) {
        const int id=base.residents.front().id;
        check(base.assignResident(id,lot),"named assignment",p);
        check(base.presentAt(lot)==0 && base.enRouteAt(lot)==1,"no output before arrival",p);
        base.step(base.resident(id)->journeyDuration);
        check(base.residentWorking(id) && base.productiveAt(lot)==1,"arrival produces",p);
        check(base.requestCare(id) && base.chooseCare(care::Choice::Cover),"named paid cover",p);
        for(int i=0;base.care.active() && i<16000;++i)base.step();
        check(base.care.phase==care::Phase::Complete && base.workerLot(id)==lot,"covered worker returns",p);
    }
    replay(base,p);
    check(base.build(Kind::Farm),"required future farm remains possible",p);replay(base,p);
    const auto obstacles=cast::housepath::obstacles(base);
    for(int seat=0;seat<4;++seat)for(int tick=0;tick<1600;++tick) {
        const auto at=cast::workPath(base.buildings[lot],seat,20073,tick,true).at;
        for(const auto& solid:obstacles)check(!cast::housepath::inside(at,solid),"work loop intersects solid",p);
    }
}
int main(int argc,char** argv) {
    const std::string dir=argc>1?argv[1]:".";
    if(argc!=2 || std::ifstream(dir+"/accepted.csv").good())return 2;
    std::ofstream csv(dir+"/accepted.csv");
    if(!csv)return 3;
    csv<<"scenario,x,y,delivery_ticks,path_points\n";
    const auto start=std::chrono::steady_clock::now();
    for(int scenario=0;scenario<2;++scenario) {
        Village base;if(scenario){check(base.startHouse({-11,-12}),"baseline home",{});base.step(home::Duration);}
        std::map<std::string,int> blocked;std::vector<Point> accepted;
        int minTicks=100000,maxTicks=0;
        for(int x=-43;x<=28;++x)for(int y=-35;y<=35;++y)if(std::abs(y)>=11) {
            const Point p{double(x),double(y)};const auto before=base.save();
            const auto problem=base.yardProblem(p);check(base.save()==before,"pure preview",p);
            if(!problem.empty()){++blocked[problem];continue;}
            accepted.push_back(p);Village trial=base;
            check(trial.startYard(p),"accepted site failed to start",p);
            minTicks=std::min(minTicks,trial.site.delivery);maxTicks=std::max(maxTicks,trial.site.delivery);
            csv<<scenario<<','<<x<<','<<y<<','<<trial.site.delivery<<','<<trial.site.path.size()<<'\n';
            inspect(trial,p);
            trial.step(std::max(1,trial.site.delivery/2));replay(trial,p);
            trial.step(home::delivery(trial.site)-trial.site.elapsed+5*Hz);replay(trial,p);
            trial.step(home::duration(trial.site)-trial.site.elapsed);replay(trial,p);
            check(!trial.site.active() && trial.buildings.back().kind==Kind::Lumber,"construction completes",p);
            check(trial.workers()==base.workers() && trial.residents.size()==base.residents.size(),"worker conservation",p);
            check(trial.handsAt(int(trial.buildings.size())-1)==0,"new yard stays empty",p);
            check(trial.build(Kind::Farm),"farm follow-up at every accepted site",p);replay(trial,p);
        }
        std::cout<<(scenario?"AFTER HOUSE":"FRESH")<<" accepted="<<accepted.size()<<" blocked="<<3600-accepted.size()
            <<" delivery_ticks="<<minTicks<<".."<<maxTicks<<'\n';
        for(const auto& why:blocked)std::cout<<"  "<<why.second<<" "<<why.first<<'\n';
        for(size_t i=0;i<accepted.size();i+=std::max(size_t(1),accepted.size()/8))representative(base,accepted[i]);
        representative(base,{27,-14});
    }
    std::cout<<"checks="<<checks<<" roundtrips="<<roundtrips<<" crew_samples="<<crewSamples<<" issues="<<issues
        <<" elapsed_seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
    csv.close();
    return issues || !csv ? 1:0;
}
