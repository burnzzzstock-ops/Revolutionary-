#include "Domain/Skirmish.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::skirmish;
static int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(false)

static void roundtrip(const State& s,const Village& v) {
    State next;
    const auto text=save(s);
    CHECK(load(next,v,text) && save(next)==text);
    CHECK(!load(next,v,text+"!") && save(next)==text);
    CHECK(!load(next,v,text.substr(0,text.size()-1)) && save(next)==text);
}
static void officer() {
    Village v;State s;
    roundtrip(s,v);
    CHECK(v.control(1) && start(s,v) && !start(s,v) && left(s)==10);
    const Point from=v.people[0].pos,aim=s.enemies[0].pos;
    CHECK(sight(s,from,aim)==&s.enemies[0]);
    CHECK(!sight(s,from,aim,40) && !sight(s,from,aim,-45));
    CHECK(!fire(s,v,from) && fire(s,v,aim,60) && !s.hits && !s.loaded);
    CHECK(v.pack.ammunition==287 && v.people[0].issuedAmmo==11);
    CHECK(v.control(2) && !fire(s,v,aim) && reload(s,v) && !reload(s,v));
    for(int i=1;i<Reload;++i)step(s,v);
    CHECK(s.reload==1 && !fire(s,v,aim));
    v.paused=true;
    const auto old=save(s);
    step(s,v);
    CHECK(!fire(s,v,aim) && !reload(s,v) && !volley(s,v) && save(s)==old);
    v.paused=false;step(s,v);
    CHECK(fire(s,v,s.enemies[0].pos) && left(s)==9 && s.hits==1 && s.hitFlash);
    CHECK(v.pack.ammunition==286 && v.people[1].issuedAmmo==11 && inventory::valid(v));
    roundtrip(s,v);
    State bad=s;
    bad.enemies[0].pos.y=6;
    CHECK(!load(s,v,save(bad)));
    bad=s;bad.hits=500;
    CHECK(!load(s,v,save(bad)));
    bad=s;bad.outcome=Outcome::Held;
    CHECK(!load(s,v,save(bad)));
}

static void warning() {
    Village v;State s;
    v.people[0].pos={30,0};
    CHECK(v.control(1) && start(s,v));
    for(int i=0;i<100 && !s.enemies[0].windup;++i)
        step(s,v,[](Point){return false;},true);
    const auto& enemy=s.enemies[0];
    CHECK(enemy.windup==Windup+15 && enemy.target==1 && enemy.aim.x==30);
    roundtrip(s,v);
    auto dodge=v;auto protectedV=v;auto moving=s;auto rail=s;
    CHECK(dodge.walk({0,1.1}));
    CHECK(company::setHealth(v,1,60));
    for(int i=0;i<Windup+15;++i) {
        step(s,v,[](Point){return false;},true);
        step(moving,dodge,[](Point){return false;},true);
        step(rail,protectedV,[](Point p){return p.x==30;},true);
    }
    CHECK(enemy.flash && s.hurtFlash && s.wounded && s.losses==1 && v.officer==2);
    CHECK(v.people[0].health==25 && v.people[0].history.back().find("Alder Brook")!=std::string::npos);
    CHECK(dodge.people[0].health==100 && protectedV.people[0].health==91);
    roundtrip(s,v);
    Village copy;CHECK(copy.load(v.save()) && copy.officer==2 && copy.people[0].health==25);
}
static void run(bool fight) {
    Village v;State s;
    CHECK(start(s,v) && v.pending.x==30);
    CHECK(!volley(s,v));
    bool resumed=false;
    for(int i=0;i<1500 && s.active();++i) {
        v.step();step(s,v);
        if(fight && i>=145 && s.active()) {
            if(!v.officer && fit(v.people[0]))CHECK(v.control(1));
            if(!s.reload && !s.loaded)reload(s,v);
            if(s.loaded && ready(v)) {
                if(const Enemy* e=foremost(s,v.find(v.officer)->pos,60.))
                    CHECK(fire(s,v,e->pos));
            }
            if(!s.volleyReload && s.active() && foremost(s,v.band,19.))volley(s,v);
        }
        if(i%43==0)roundtrip(s,v);
        if(i==192) {
            Village next;State reloaded;
            CHECK(next.load(v.save()) && load(reloaded,next,save(s)));
            for(int j=0;j<16;++j) {
                v.step();step(s,v);next.step();step(reloaded,next);
                CHECK(v.save()==next.save() && save(s)==save(reloaded));
            }
            resumed=true;
        }
    }
    CHECK(resumed && !s.active() && inventory::valid(v));
    CHECK(v.pack.ammunition==288-s.shots-s.volleyShots);
    std::printf("%s at tick %d, %d hits, %d volley rounds, %d wounds, %d down, %d breaches\n",
        fight?"Fight":"Idle",s.elapsed,s.hits,s.volleyShots,s.wounded,s.losses,s.breaches);
    if(fight) {
        CHECK(s.outcome==Outcome::Held && v.support==69 && s.hits && s.volleyShots);
    } else CHECK(s.outcome==Outcome::Breached && s.breaches==3 && v.support==59);
    roundtrip(s,v);
    const auto before=v.save();const auto watch=save(s);
    step(s,v);
    CHECK(!volley(s,v) && !reload(s,v) && v.save()==before && save(s)==watch);
    CHECK(start(s,v) && s.round==2 && left(s)==12);
    roundtrip(s,v);
}
int main() {
    officer();warning();run(false);run(true);
    std::printf("%d Long Watch combat checks passed\n",checks);
}
