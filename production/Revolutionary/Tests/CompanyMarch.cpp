#include "Domain/CompanyMarch.h"
#include "Domain/Story.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"CompanyMarch line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static std::vector<Point> positions(const Village& v) {
    std::vector<Point> out;for(const auto& p:v.people)if(company::personal(p))out.push_back(p.pos);return out;
}
static void tick(Village& v,double& closest) {
    const auto before=positions(v);v.step();const auto after=positions(v);CHECK(before.size()==after.size());
    for(size_t i=0;i<after.size();++i) {
        CHECK(march::distance(before[i],after[i])<=march::Stride+1e-8);
        CHECK(terrain::MorrowCrossing::segment(before[i].x,before[i].y,after[i].x,after[i].y));
        for(size_t j=i+1;j<after.size();++j) {
            const double gap=march::swept(before[i],after[i],before[j],after[j]);closest=std::min(closest,gap);
            CHECK(gap>=std::min(march::Gap,march::distance(before[i],before[j]))-1e-8);
        }
    }
}
static bool settled(const Village& v) {
    const auto goals=march::targets(v);int i=0;for(const auto& p:v.people)if(company::personal(p)) {
        if(p.id!=v.officer && march::distance(p.pos,goals[i])>.03)return false;++i;
    }
    return !v.delay && march::distance(v.band,v.destination)<.01;
}
static void replay(Village& v) {
    const auto saved=v.save();Village copy;CHECK(copy.load(saved) && copy.save()==saved && copy.orderedMarch==v.orderedMarch);
    Village next=v;next.step(37);copy.step(37);CHECK(next.save()==copy.save());v=std::move(copy);
}
int main() {
    for(int count:{24,25})for(int redirect:{-1,35,150}) {
        Village v;CHECK(v.orderedMarch);if(count==25)CHECK(v.recruit(true));
        CHECK(v.order(Crossing));double closest=100;
        for(int t=0;t<800;++t){if(t==redirect)CHECK(v.order(Camp));tick(v,closest);if(t==200)replay(v);}
        std::printf("count%d redirect%d east settled%d gap%.6f\n",count,redirect,settled(v),closest);CHECK(settled(v));
        CHECK(v.order({12,0}));for(int t=0;t<1000;++t)tick(v,closest);
        std::printf("return settled%d gap%.6f\n",settled(v),closest);CHECK(settled(v));replay(v);
        CHECK(v.order(Crossing));for(int t=0;t<500;++t)tick(v,closest);CHECK(settled(v));
    }
    {
        Village v;CHECK(v.order(Crossing));double closest=100;for(int t=0;t<80;++t)tick(v,closest);
        CHECK(v.order({12,0}));for(int t=0;t<1000;++t)tick(v,closest);CHECK(settled(v));
        CHECK(v.control(1));const auto officer=v.find(1)->pos;for(int t=0;t<40;++t)tick(v,closest);
        CHECK(march::distance(officer,v.find(1)->pos)==0);CHECK(v.control(0));
    }
    {
        Village v;for(int i=24;i<40;++i)CHECK(v.recruit(false));double closest=100;
        CHECK(v.order(Crossing));for(int t=0;t<1600;++t)tick(v,closest);
        std::printf("40 real recruits settled%d gap%.6f\n",settled(v),closest);
        if(!settled(v))for(size_t i=0;i<v.people.size();++i){const auto to=march::target(v.band,int(i),march::narrow(v));if(march::distance(v.people[i].pos,to)>.1)std::printf("id%zu %.3f %.3f -> %.3f %.3f\n",i+1,v.people[i].pos.x,v.people[i].pos.y,to.x,to.y);}
        CHECK(settled(v));
    }
    {
        // Initial identity files must keep the exact original 25-person layout.
        Village v;CHECK(v.recruit(true));
        for(Point destination:{Point{12,0},Crossing}) {
            v.destination=destination;const auto goals=march::targets(v);
            for(size_t i=0;i<goals.size();++i)
                CHECK(march::distance(goals[i],march::target(v.band,int(i),march::narrow(v)))<1e-12);
        }
    }
    for(int count:{60,100}) {
        Village v;v.town={5000,5000,5000,5000,5000};
        for(int i=24;i<count;++i)CHECK(v.recruit(false));
        double closest=100;
        for(Point goal:{Crossing,Camp,Point{12,0},Crossing,Point{12,0}}) {
            CHECK(v.order(goal));for(int t=0;t<1000;++t)tick(v,closest);CHECK(settled(v));
        }
        CHECK(v.commission(8));CHECK(v.count()==count-7);CHECK(v.forces.size()==1);
        CHECK(v.order(Crossing));
        for(int t=0;t<1000;++t) {
            if(t==80)CHECK(v.order(Camp));
            if(t==180)CHECK(v.control(1));
            if(t>=180 && t<200)CHECK(v.walk({-.05,.01}));
            if(t==200)CHECK(v.control(0));
            tick(v,closest);if(t==270)replay(v);
        }
        CHECK(settled(v));
        for(Point goal:{Point{12,0},Crossing,Point{12,0}}) {
            CHECK(v.order(goal));for(int t=0;t<1000;++t)tick(v,closest);CHECK(settled(v));replay(v);
        }
        std::printf("commission %d -> %d, redirect/release/return settled1 gap%.6f\n",count,v.count(),closest);
    }
    {
        Village v;v.orderedMarch=false;CHECK(v.order(Crossing));v.step(167);
        const auto* a=v.find(1);const auto* b=v.find(4);CHECK(a && b);
        std::printf("legacy Nathaniel/Caleb %.9f\n",march::distance(a->pos,b->pos));replay(v);
    }
    std::printf("PASS CompanyMarch %d checks\n",checks);
}
