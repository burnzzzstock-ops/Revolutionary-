#include "Characters/CartPath.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace rev;
using namespace rev::draft;
static double gap(Point a,Point b) {return std::hypot(a.x-b.x,a.y-b.y);}
int main(){
    double deckWidth=0,maxTravel=0,maxYaw=0,maxOffset=0,clearance=100.,maxNose=0;
    int turn=0;
    for(int t=0;t<Lap;++t) {
        auto a=cartPose(t),b=cartPose(t+1);
        assert(a.at.x==cartPose(t+Lap).at.x && a.at.y==cartPose(t-Lap).at.y);
        const double delta=std::remainder(b.yaw-a.yaw,360.);
        maxYaw=std::max(maxYaw,std::abs(delta));
        maxTravel=std::max(maxTravel,gap(a.at,b.at));
        maxOffset=std::max(maxOffset,gap(a.at,haul::position(t)));
        maxNose=std::max(maxNose,gap(a.world(4.35,.8),b.world(4.35,.8)));
        assert((b.at.x-a.at.x)*a.c+(b.at.y-a.at.y)*a.s>0);
        assert(gap(a.world(.9,0),a.focus)<1.e-9);
        if(std::abs(delta)>1.)++turn;
        if(a.at.x>=32. && a.at.x<=43.5) {
            assert(std::abs(a.at.y)<1.e-6 && std::abs(a.s)<1.e-6);
            assert(gap(a.at,haul::roadCenter(t))<1.e-9);
            if(a.at.x>34.1 && a.at.x<42.) assert(a.z==.07);
        }
        // Sample both long edges of wagon and team against actual kit bounds.
        for(double y:{-1.02,1.02})for(int k=0;k<=60;++k) {
            const auto p=a.world(-1.52+.1*k,y);
            auto check=[&](double x,double yy,double hx,double hy) {
                clearance=std::min(clearance,std::max(std::abs(p.x-x)-hx,std::abs(p.y-yy)-hy));
            };
            check(0,-6,4.227,3.793); check(56,7,4.70,3.22);
            check(54,3,.55,.55); check(55,3,.46,.46);
            for(int j=0;j<4;++j) check(-4.8+j*.53,-3.6,.34,.34);
            for(auto lot:{Point{-23,-12},Point{-23,13},Point{17,15},Point{15,-12},Point{-9,12},Point{4,13}})
                check(lot.x,lot.y,6.3,4.1);
            if(p.x>33 && p.x<43) deckWidth=std::max(deckWidth,std::abs(p.y));
        }
    }
    std::printf("Cart: max travel %.3f m/tick, yaw %.3f deg/tick, nose %.3f m/tick, clock offset %.3f m, clear %.3f m\n",
                maxTravel,maxYaw,maxNose,maxOffset,clearance);
    std::printf("Deck extent %.3f m\n",deckWidth);
    std::fflush(stdout);
    assert(deckWidth<1.9 && maxTravel<.24 && maxYaw<3.6 && maxNose<.34 && clearance>.05 && turn>=96);
    assert(maxOffset==0 && gap(cartPose(0).at,Depot)==0 && gap(cartPose(haul::Leg).at,Camp)==0);
    Stock town{400,0,0,0,1000},army{},cargo{};
    int wagon=0;bool blocked=false;haul::Manifest manifest{};
    haul::Route route{town,army,cargo,wagon,blocked,manifest};
    for(int i=0;i<Lap;++i){
        assert(wagon==i && gap(route.cart().pos,cartPose(i).at)==0);
        const auto before=cartPose(wagon);
        blocked=true;
        assert(route.step(24)==haul::Event::Obstructed && wagon==i);
        blocked=false;
        assert(route.step(24,true)==haul::Event::Paused && wagon==i);
        assert(before.yaw==cartPose(wagon).yaw);
        if(i==haul::Leg-1) {
            army.food=haul::CampLimit.food;
            const int load=cargo.food;
            assert(route.step(24)==haul::Event::WaitingForSpace);
            assert(wagon==i && cargo.food==load && gap(route.cart().pos,before.at)==0.);
            army.food=0;
        }
        const auto result=route.step(24);
        if(i==haul::Leg-1) assert(result==haul::Event::Delivered && army.food==12 && army.ammunition==80);
        assert(route.loaded()==(wagon>0 && wagon<haul::Leg));
    }
    assert(wagon==0 && manifest.serial==1);
    assert(route.step(0)==haul::Event::Idle && wagon==0 && gap(route.cart().pos,Depot)==0.);
    std::puts("PASS loaded and empty turns, terminal reach, deck alignment, stops, delivery and replay");
}
