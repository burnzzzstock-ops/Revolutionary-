#include "Interface/StoryDesk.h"
#include "Interface/FieldWatch.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static bool contains(const Frame& f,const std::string& text){for(const auto& i:f.items)if(i.text.find(text)!=std::string::npos)return true;return false;}
static bool overlap(Bounds a,Bounds b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;}
static void layout(const Frame& f){
    for(const auto& i:f.items)CHECK(i.box.x>=0&&i.box.y>=0&&i.box.x+i.box.w<=1600&&i.box.y+i.box.h<=900);
    for(size_t i=0;i<f.panels.size();++i)for(size_t j=i+1;j<f.panels.size();++j)CHECK(!overlap(f.panels[i],f.panels[j]));
    for(const auto& b:f.buttons)CHECK(f.hit(b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f)==&b);
}
static bool tap(StoryDesk& ui,Story& s,const std::string& token){
    const auto f=ui.paint(s);for(const auto& b:f.buttons)if(b.key==token)return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);return false;
}
int main(){
    Story s;StoryDesk ui;ui.reset();
    CHECK(!watch::read(s).visible);
    s.defense=Defense::Approaching;s.raid=0;s.pressure=12;
    s.pack.food=25;s.pack.ammunition=120;s.army.food=50;s.army.ammunition=240;
    s.delay=21;s.pending=Crossing;
    CHECK(watch::read(s).remainingTicks==900);
    CHECK(watch::read(s).title=="Defense / 45s remaining");
    CHECK(contains(ui.paint(s),"Reach 60 progress")&&contains(ui.paint(s),"12 of 60"));
    CHECK(contains(ui.paint(s),"Carried / 25 food, 120 supplies")&&contains(ui.paint(s),"Camp reserve / 50 food, 240 supplies"));
    CHECK(contains(ui.paint(s),"Courier arrives in 2s / crossing"));
    layout(ui.paint(s));
    CHECK(s.control(s.officerId(Role::Lieutenant)));
    CHECK(contains(ui.paint(s),"Defense / 45s remaining"));layout(ui.paint(s));
    for(int tick:{1,19,20,899}){
        s.raid=tick;CHECK(watch::read(s).remainingTicks==900-tick);
        CHECK(watch::read(s).title=="Defense / "+std::to_string((900-tick+19)/20)+"s remaining");
    }
    CHECK(watch::remaining(-1)=="0s");
    s.paused=true;const int raid=s.raid;s.step(20);
    CHECK(s.raid==raid&&contains(ui.paint(s),"PAUSED / Objective time is stopped"));
    s.paused=false;s.slow=true;CHECK(contains(ui.paint(s),"quarter speed"));
    s.delay=0;s.destination=Camp;s.band=Depot;
    CHECK(watch::read(s).orderLine=="Order / Moving to camp");
    s.band=Camp;CHECK(watch::read(s).orderLine=="Order / Holding at camp");
    s.pressure=60;CHECK(contains(ui.paint(s),"Progress secured"));
    CHECK(ui.key(s,"J")&&ui.holdsClock()&&!contains(ui.paint(s),"Defense /"));
    CHECK(ui.selectedWorker(s)==s.workerAt(0,0));
    CHECK(ui.key(s,"Down")&&ui.selectedWorker(s)==s.workerAt(0,1));
    const int chosen=ui.selectedWorker(s);
    CHECK(tap(ui,s,"J")&&ui.selectedWorker(s)==chosen&&ui.takeFocusLot()==0);
    CHECK(ui.key(s,"J")&&ui.selectedWorker(s)==chosen);
    CHECK(ui.key(s,"Down")&&ui.selectedWorker(s)==s.workerAt(0,2));
    CHECK(s.setStaffing(0,2)&&ui.selectedWorker(s)==0);
    CHECK(tap(ui,s,"J")&&ui.selectedWorker(s)==0);
    CHECK(ui.key(s,"J"));
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.act==Act::JobSeat&&b.id==0)CHECK(ui.click(s,b.box.x+5,b.box.y+5));
    CHECK(ui.selectedWorker(s)==s.workerAt(0,0));
    CHECK(tap(ui,s,"Esc")&&ui.selectedWorker(s)==s.workerAt(0,0));
    s.defense=Defense::Lost;s.recovery.outcome=recovery::Outcome::Occupied;
    s.recovery.returning=true;s.recovery.returnTicks=0;s.recovery.camp.food=7;s.recovery.camp.ammunition=31;
    CHECK(watch::read(s).remainingTicks==recovery::ReturnTicks);
    CHECK(contains(ui.paint(s),"begin a continuous 12s hold"));
    CHECK(contains(ui.paint(s),"Carried / 7 food, 31 supplies")&&contains(ui.paint(s),"Camp reserve / inaccessible"));
    layout(ui.paint(s));
    s.people[0].pos=Crossing;s.recovery.returnTicks=119;
    CHECK(watch::read(s).remainingTicks==121&&contains(ui.paint(s),"7s hold remaining"));
    CHECK(contains(ui.paint(s),"Leaving resets the 12s hold"));
    s.recovery.returnTicks=239;CHECK(contains(ui.paint(s),"1s hold remaining"));
    s.recovery.returnTicks=0;CHECK(contains(ui.paint(s),"12s hold remaining"));
    s.recovery.returning=false;CHECK(!watch::read(s).visible);
    std::printf("PASS Field Watch %d checks\n",checks);
}
