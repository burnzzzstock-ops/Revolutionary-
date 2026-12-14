#include "Interface/StoryDesk.h"
#include "Interface/HomesteadPage.h"
#include "Interface/WorkBook.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"Homestead interface failure %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

static bool same(Point p,Point q){return p.x==q.x && p.y==q.y;}
static bool has(const Frame& frame,const std::string& text){
    for(const auto& i:frame.items)if(i.text.find(text)!=std::string::npos)return true;
    return false;
}
static bool press(StoryDesk& ui,Story& s,const std::string& key,bool mouse) {
    if(!mouse)return ui.key(s,key);
    const auto screen=ui.paint(s);
    for(const auto& b:screen.buttons)if(b.key==key)
        return ui.click(s,b.box.x+b.box.w/2,b.box.y+b.box.h/2);
    return false;
}
static bool overlaps(Bounds a,Bounds b){
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}
static void layout(const Frame& f) {
    for(const auto& t:f.items){
        const auto b=t.box;
        CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=1600 && b.y+b.h<=900);
        if(!t.text.empty())for(const auto& other:f.items)if(&t!=&other && !other.text.empty())
            CHECK(!overlaps(b,other.box));
    }
    for(const auto& b:f.buttons)CHECK(f.hit(b.box.x+b.box.w/2,b.box.y+b.box.h/2)==&b);
}
static void play(bool mouse){
    Story s;
    StoryDesk ui;
    auto key=[&](const char* k){return press(ui,s,k,mouse);};
    CHECK(key("Enter") && !ui.placingHouse());
    const auto initial=s.save();
    const int food=s.town.food,timber=s.town.timber,funds=s.town.funds,workers=s.workers();
    const auto plots=s.buildings.size();
    CHECK(key("4") && ui.placingHouse() && ui.holdsClock() && !s.paused);
    CHECK(ui.takeHouseView() && !ui.takeHouseView());
    const auto aim=ui.houseAim();
    CHECK(s.houseProblem(aim).empty());
    auto screen=ui.paint(s);
    layout(screen);
    CHECK(!screen.covered(800,450) && !ui.click(s,800,450));
    CHECK(has(screen,"30 timber") && has(screen,"15 funds") && has(screen,"4 more workers"));
    CHECK(has(screen,s.civilianName(s.nextVolunteer())) && has(screen,"road access"));
    for(const auto* k:{"1","4","Space","P","N","J","B","C","Tab"})CHECK(ui.key(s,k));
    CHECK(ui.placingHouse() && s.save()==initial);
    for(auto p:{Crossing,Depot,s.buildings.front().pos}) {
        ui.aimHouse(p);
        CHECK(!s.houseProblem(p).empty());
        const auto f=ui.paint(s);
        layout(f);
        CHECK(!has(f,"Ready to build"));
        CHECK(key("Enter") && ui.placingHouse() && !ui.takeHouseView() && s.save()==initial);
    }
    CHECK(key("Esc") && !ui.holdsClock() && !ui.placingHouse() && s.save()==initial);
    CHECK(key("4") && ui.takeHouseView());
    Point alternate=aim;
    for(int x=-43;x<=24 && same(alternate,aim);++x)
        for(int y=-35;y<=35;++y) {
            const Point q{double(x),double(y)};
            if(!same(aim,q) && s.houseProblem(q).empty()){alternate=q;break;}
        }
    CHECK(!same(alternate,aim));
    // A click arriving at an unseen position moves the stakes without spending.
    CHECK(ui.groundHouse(s,alternate,true) && s.save()==initial && same(ui.houseAim(),alternate));
    CHECK(!ui.groundHouse(s,{aim.x+.1,aim.y-.3},false) && same(ui.houseAim(),aim));
    CHECK(!ui.groundHouse(s,alternate,false) && same(ui.houseAim(),alternate));
    CHECK((mouse?ui.groundHouse(s,alternate,true):key("Enter")) && !ui.placingHouse() && !ui.holdsClock() && ui.takeHouseView());
    CHECK(s.site.active() && same(s.site.pos,alternate) && s.site.elapsed==0);
    CHECK(s.town.timber==timber-30 && s.town.funds==funds-15 && s.town.food==food);
    CHECK(s.workers()==workers-2 && s.buildings.size()==plots);
    const int a=s.site.crew[0],b=s.site.crew[1];
    CHECK(a!=b);
    {
        // The crew still eats. Count the four future residents only
        // after completion and keep the forecast tied to the next actual tick.
        Story probe=s;
        const auto predicted=jobs::forecast(probe);
        const auto before=probe.town.food*1000LL+probe.carry.food;
        probe.step(Hz);
        CHECK(probe.town.food*1000LL+probe.carry.food-before==predicted.food);
        CHECK(probe.site.elapsed==Hz);
        probe.paused=true;
        probe.step(Hz);
        CHECK(probe.site.elapsed==Hz);
        probe.paused=false;
        CHECK(probe.Village::defend());
        probe.step(Hz);
        CHECK(probe.site.elapsed==Hz && !ui.paint(probe).covered(800,450));
        CHECK(ui.key(probe,"4") && ui.takeHouseView() && !ui.holdsClock());
    }
    for(int tick:{0,home::Delivery,home::FrameAt,home::Duration-1}) {
        s.step(tick-s.site.elapsed);
        CHECK(s.site.active() && s.site.elapsed==tick);
        const auto saved=s.save();
        Story copy;
        CHECK(copy.load(saved) && saved==copy.save());
        ui.reset();
        s=copy;
        CHECK(!ui.placingHouse() && !ui.takeHouseView());
        CHECK(key("4") && ui.takeHouseView() && same(ui.houseAim(),alternate) && !ui.holdsClock());
        const auto build=ui.paint(s);
        layout(build);
        CHECK(has(build,"Find site") && has(build,tick<home::Delivery?"timber on cart":"timber on site"));
        CHECK(has(build,s.civilianName(a)) && has(build,s.civilianName(b)));
        CHECK(has(build,tick<home::Delivery?"Delivery":tick<home::FrameAt?"Foundation":"Timber frame"));
        CHECK(has(build,seconds(home::Duration-tick)+" left"));
        CHECK(key("J") && ui.holdsClock() && has(ui.paint(s),"Find site"));
        CHECK(key("4") && !ui.holdsClock() && ui.takeHouseView() && same(ui.houseAim(),alternate));
        CHECK(s.save()==saved);
    }
    const auto finalFood=s.town.food*1000LL+s.carry.food;
    const auto predicted=jobs::forecast(s);
    s.step();
    CHECK(s.town.food*1000LL+s.carry.food-finalFood==predicted.food);
    CHECK(!s.site.active() && s.buildings.size()==plots+1 && s.workers()==workers+4);
    CHECK(s.buildings.back().kind==Kind::House && same(s.buildings.back().pos,alternate));
    CHECK(!has(ui.paint(s),"Find site"));
    CHECK(key("4") && ui.placingHouse() && !same(ui.houseAim(),alternate));
    CHECK(key("Esc") && !ui.takeHouseView());
    CHECK(key("Space") && s.paused && key("4") && key("Esc") && s.paused);
}
int main(){
    play(false);
    play(true);
    Story s;
    StoryDesk ui;
    ui.reset();
    s.town.funds=0;
    CHECK(ui.key(s,"4") && ui.placingHouse());
    CHECK(ui.key(s,"Enter") && !s.site.active() && ui.placingHouse());
    CHECK(ui.key(s,"Esc"));
    s=Story{};
    CHECK(s.control(1));
    ui.key(s,"4");
    CHECK(!ui.placingHouse() && !s.site.active());
    CHECK(s.control(0) && s.Village::defend());
    CHECK(ui.key(s,"4") && !ui.placingHouse() && !ui.holdsClock());
    CHECK(!ui.paint(s).covered(800,450));
    s=Story{};
    CHECK(s.setStaffing(0,2) && s.nextVolunteer()==Story::Jonas);
    CHECK(ui.key(s,"4") && has(ui.paint(s),"Jonas Fiske"));
    CHECK(ui.key(s,"Enter") && s.site.active() && s.site.crew[0]==Story::Jonas);
    CHECK(ui.key(s,"K") && has(ui.paint(s),"Homestead crew"));
    CHECK(ui.key(s,"Esc"));
    s=Story{};
    s.town.timber=s.town.funds=2000;
    while(s.buildings.size()<15)CHECK(s.build(Kind::Lumber));
    CHECK(ui.key(s,"4") && !ui.placingHouse() && has(ui.paint(s),"reserved for a farm"));
    CHECK(ui.key(s,"1") && s.buildings.size()==16);
    CHECK(ui.key(s,"4") && !ui.placingHouse() && has(ui.paint(s),"plots are in use"));
    std::printf("PASS %d homestead interface checks, mouse + keyboard, preview, crew, progress, reload and completion\n",checks);
}
