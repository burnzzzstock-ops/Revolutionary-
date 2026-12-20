#include "Domain/Frontier.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace rev::frontier;
using rev::Village;
using rev::Hz;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d  %s\n",__LINE__,#x);std::exit(1);}}while(false)
static void advance(State& w,Village& v,int ticks) {
    for(int i=0;i<ticks;++i)step(w,v);
}
int main() {
    const Site rail{},tower{Kind::Lookout,{26,-6},0},shop{Kind::Workshop,{26,6},0};
    State w;
    Village v;
    const auto reject=[&](Site s) {
        const auto before=v.save(),works=encode(w);
        CHECK(!problem(w,v,s).empty() && !build(w,v,s) && !v.message.empty());
        CHECK(before==v.save() && works==encode(w));
    };
    for(const auto& stop:rev::trail::Sites)reject({Kind::Rail,stop.pos,0});
    reject({Kind::Rail,{38,0},0});
    reject({Kind::Lookout,{15,-12},1});
    reject({Kind::Workshop,{23,0},1});
    reject({Kind::Rail,{32,0},1});
    reject({Kind::Rail,{31.5,0},0});
    reject({Kind::Rail,{std::numeric_limits<double>::quiet_NaN(),0},0});
    reject({Kind::Rail,{32,0},-1});
    v.town.timber=11;reject(rail);
    v.town.timber=180;v.town.funds=3;reject(rail);
    v.town.funds=260;
    CHECK(build(w,v,rail));
    CHECK(v.town.timber==168 && v.town.funds==256 && w.remaining==4*Hz);
    reject(tower);
    v.paused=true;advance(w,v,1000);
    CHECK(w.remaining==4*Hz);
    v.paused=false;advance(w,v,4*Hz-1);
    CHECK(!cover(w,{30,0}));
    State restored;
    CHECK(decode(encode(w),restored) && restored.remaining==1);
    step(restored,v);step(w,v);
    CHECK(encode(restored)==encode(w));
    CHECK(cover(w,{30,0}) && cover(w,{26,2.35}) && cover(w,{31,-2.35}));
    CHECK(!cover(w,{32.1,0}) && !cover(w,{25.9,0}) && !cover(w,{30,2.36}));
    reject(rail);
    for(int turn=0;turn<4;++turn) {
        State trial;
        Village fresh;
        Site rotated{Kind::Rail,{26,-8},turn};
        CHECK(build(trial,fresh,rotated));
        advance(trial,fresh,4*Hz);
        CHECK(cover(trial,world(rotated,-4,1)) && !cover(trial,world(rotated,1,1)));
        CHECK(blocks(trial,rev::Kind::House,{26,-11}));
        CHECK(!blocks(trial,rev::Kind::House,{-26,11}));
        fresh.buildings.push_back({rev::Kind::House,{26,-11}});
        CHECK(!valid(trial,fresh));
    }
    CHECK(build(w,v,tower) && !lookout(w));
    advance(w,v,8*Hz);
    CHECK(lookout(w) && cover(w,{29,0}));
    reject({Kind::Lookout,{22,-6},0});
    CHECK(build(w,v,shop));
    advance(w,v,10*Hz+Batch-1);
    CHECK(!w.remaining && w.progress==Batch-1);
    const auto full=encode(w);
    CHECK(!full.empty() && decode(full,restored) && valid(restored,v));
    CHECK(!status(w,v).empty() && !details(Kind::Workshop).empty());
    const auto ammo=v.town.ammunition;
    v.town.timber=1;advance(w,v,Batch);
    CHECK(encode(w)==full && v.town.ammunition==ammo);
    v.town.timber=2;v.town.funds=1;
    step(w,v);
    CHECK(!w.progress && !v.town.timber && !v.town.funds && v.town.ammunition==ammo+18);
    CHECK(v.pack.ammunition==288 && v.army.ammunition==0);
    advance(w,v,10*Batch);
    CHECK(v.town.ammunition==ammo+18 && !w.progress);
    Village match;
    CHECK(match.load(v.save()) && valid(w,match));
    Village shortCrew;
    while(shortCrew.idleWorkers()>0)CHECK(shortCrew.recruit(true));
    CHECK(!build(w,shortCrew,{Kind::Rail,{26,0},0}));
    CHECK(shortCrew.setStaffing(0,2) && shortCrew.idleWorkers()==1);
    CHECK(build(w,shortCrew,{Kind::Rail,{26,0},0}));
    CHECK(shortCrew.setStaffing(0,3));
    advance(w,shortCrew,4*Hz);
    CHECK(w.remaining==4*Hz && w.progress==0);
    CHECK(shortCrew.setStaffing(0,2));
    advance(w,shortCrew,4*Hz);
    CHECK(!w.remaining && w.progress==0);
    step(w,shortCrew);
    CHECK(w.progress==1);
    for(const auto& malformed:{"", "WORKS2 0 0 0", "WORKS1 1 0 0", "WORKS1 0 2 0",
        "WORKS1 0 0 0 ", "WORKS1 0 0 11", "WORKS1 0 0 1 0 32 0 9", "WORKS1 0 0 1 3 32 0 0",
        "WORKS1 81 0 1 0 32 0 0", "WORKS1 2 1 1 2 26 6 0", "WORKS1 0 240 1 2 26 6 0",
        "WORKS1 0 0 2 0 32 0 0 0 32 0 0", "WORKS1 0 0 1 0 9999999999999999 0 0"}) {
        CHECK(!decode(malformed,restored) && encode(restored)==full);
    }
    for(size_t n=0;n<full.size();++n)CHECK(!decode(full.substr(0,n),restored) && encode(restored)==full);
    std::printf("Frontier passed %d checks\n",checks);
}
