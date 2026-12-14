#include "CampaignClock.h"
#include <cstdlib>
#include <iostream>
using namespace rev::time;
static int checks=0,failed=0;
static void check(bool value,const char* name) {++checks;if(!value){++failed;std::cerr<<"FAIL "<<name<<'\n';}}
static Frame step(Clock& c,double seconds,double speed=1,Context context=Context::Campaign,RunMode mode=RunMode::Running) {
    Frame f;check(c.advance(seconds,speed,mode,context,f),"valid clock advance");return f;
}
int main() {
    Clock normal,half,combat;
    check(close(step(normal,300).world_end,3600),"300 normal seconds equal campaign hour");
    check(close(step(half,600,0.5).world_end,3600),"600 half-speed seconds equal campaign hour");
    check(close(step(combat,60,1,Context::Combat).world_end,60),"60 combat seconds equal one world minute");
    check(close(step(combat,60,0.25,Context::Combat).world_seconds,15),"combat slow motion applied once");
    const auto stopped=normal.snapshot();
    const auto pause=step(normal,500,1,Context::Campaign,RunMode::Paused);
    check(pause.world_seconds==0&&pause.motion_seconds==0&&normal.snapshot().world_seconds==stopped.world_seconds,"pause freezes every converted duration");
    Clock saved;check(saved.restore(normal.snapshot()),"clock restored");
    check(close(step(saved,1).world_end,step(normal,1).world_end),"clock continues identically after restore");
    const auto original=saved.snapshot();Frame unchanged{42,1,2,1,1,Context::Combat};
    for(double invalid:{-1.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
        check(!saved.advance(invalid,1,RunMode::Running,Context::Campaign,unchanged),"invalid duration rejected");
        check(!saved.advance(1,invalid,RunMode::Running,Context::Campaign,unchanged),"invalid speed rejected");
    }
    check(saved.snapshot().sequence==original.sequence&&unchanged.sequence==42,"failed advance preserves state and output");
    check(!saved.advance(1,1,static_cast<RunMode>(99),Context::Combat,unchanged),"unknown run mode rejected");
    check(!saved.advance(1,1,RunMode::Running,static_cast<Context>(99),unchanged),"unknown context rejected");
    check(!saved.advance(1e308,1e308,RunMode::Running,Context::Campaign,unchanged),"overflow rejected");
    auto bad_clock=original;bad_clock.world_seconds=-1;check(!saved.restore(bad_clock),"invalid clock restore rejected atomically");

    TravelProfile map;check(valid(map),"two settlement travel profile valid");
    check(compression_at(map,50)==1&&compression_at(map,500)==10&&compression_at(map,950)==1,"full-scale and compressed zones explicit");
    check(close(historical_metres(map,600)-historical_metres(map,500),1000),"ten historic metres per playable metre on connector");
    for(double x:{-50.0,0.0,99.999,100.0,100.001,150.0,199.999,200.0,500.0,800.0,850.0,900.0,1200.0}) {
        double restored=777;
        check(playable_metres(map,historical_metres(map,x),restored)&&close(restored,x),"continuous mapping is reversible");
    }
    for(double edge:{100.0,200.0,800.0,900.0}) {
        const double gap=historical_metres(map,edge+1e-6)-historical_metres(map,edge-1e-6);
        check(gap>0&&gap<0.000021,"zone edge is continuous without teleport");
        check(std::abs(compression_at(map,edge+1e-6)-compression_at(map,edge-1e-6))<1e-6,"zone derivative blends continuously");
    }
    Clock a,b;Traveller walkerA,walkerB;
    check(walkerA.attach(map,90,a.snapshot())&&walkerB.attach(map,90,b.snapshot()),"travellers attach to one saved clock");
    check(walkerA.advance(step(a,500),2),"single step crosses both blends");
    for(int i=0;i<500;++i) {Frame f;check(b.advance(1,1,RunMode::Running,Context::Campaign,f)&&walkerB.advance(f,2),"partitioned travel step");}
    check(close(walkerA.snapshot().playable,walkerB.snapshot().playable)&&close(walkerA.snapshot().historical,walkerB.snapshot().historical),"travel is independent of timestep across both transitions");
    check(close(walkerA.snapshot().playable,1090),"campaign clock does not accidentally multiply walking velocity by twelve");
    check(walkerA.advance(step(a,500),-2)&&close(walkerA.snapshot().playable,90)&&close(walkerA.snapshot().historical,90),"reverse traversal retraces mapping without drift");
    const auto before_mode=walkerA.snapshot();
    Frame switch_frame=step(a,0,1,Context::Combat);
    check(walkerA.advance(switch_frame,2)&&walkerA.snapshot().playable==before_mode.playable,"combat mode switch never rescales position");
    check(!walkerA.advance(switch_frame,2),"duplicate frame cannot move traveller twice");
    const auto parked=walkerA.snapshot();
    check(walkerA.advance(step(a,120,1,Context::Combat,RunMode::Paused),2)&&walkerA.snapshot().playable==parked.playable,"pause freezes travel too");
    Clock resume;Traveller loaded;check(resume.restore(b.snapshot())&&loaded.restore(walkerB.snapshot(),resume.snapshot()),"paired clock/travel save restores");
    check(loaded.advance(step(resume,1,0.5),-2)&&walkerB.advance(step(b,1,0.5),-2)&&close(loaded.snapshot().historical,walkerB.snapshot().historical),"resumed traversal matches uninterrupted traversal");
    const auto good=loaded.snapshot();auto bad=good;bad.historical+=1;
    check(!loaded.restore(bad,resume.snapshot())&&loaded.snapshot().historical==good.historical,"inconsistent mapped save rejects without mutation");
    bad=good;bad.last_sequence--;
    check(!loaded.restore(bad,resume.snapshot()),"mismatched consumer clock rejects");
    bad=good;bad.profile.exit_end=bad.profile.exit_begin;
    check(!loaded.restore(bad,resume.snapshot()),"zero-length transition rejects");
    for(double position:{99.5,150.0,200.5,850.0}) {
        Clock route_clock,copy_clock;Traveller original_travel,copy_travel;
        check(original_travel.attach(map,position,route_clock.snapshot()),"attach before or inside transition");
        check(original_travel.advance(step(route_clock,0.25),1.7),"move fractionally before transition save");
        check(copy_clock.restore(route_clock.snapshot())&&copy_travel.restore(original_travel.snapshot(),copy_clock.snapshot()),"restore fractional transition state");
        check(original_travel.advance(step(route_clock,37),1.7)&&copy_travel.advance(step(copy_clock,37),1.7)
            &&close(original_travel.snapshot().playable,copy_travel.snapshot().playable)
            &&close(original_travel.snapshot().historical,copy_travel.snapshot().historical),"save continuation crosses transition with no jump or duplicate distance");
    }
    Clock shared;Cursor economy,courier;double produced=0,delivered_time=0;
    auto frame=step(shared,5);
    if(consume(frame,economy)) produced+=frame.world_seconds;
    if(consume(frame,economy)) produced+=frame.world_seconds;
    if(consume(frame,courier)) delivered_time+=frame.world_seconds;
    check(produced==60&&delivered_time==60,"all systems share one conversion without duplicate application");
    auto frame2=step(shared,5,1,Context::Combat);
    check(consume(frame2,economy)&&frame2.world_seconds==5,"campaign-to-combat conversion changes only future frames");
    auto corrupt=frame2;corrupt.world_seconds*=12;
    check(!valid(corrupt),"already-converted frame cannot be multiplied again unnoticed");
    std::cout<<"Clock/travel: "<<checks<<" checks; "<<failed<<" failures\n";
    return failed?EXIT_FAILURE:EXIT_SUCCESS;
}
