#include "Interface/StoryDesk.h"
#include "Interface/FieldWatch.h"
#include "Private/Tests/BrookSmoke.h"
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
static void defenseLayout(StoryDesk& ui,Story& s) {
    const auto frame=ui.paint(s);
    layout(frame);
    const bool pov=s.officer!=0;
    // Includes the former left build menu, central readout and lower deck.
    for(int x=25;x<=(pov?1575:1240);x+=35)for(int y=pov?96:200;y<726;y+=25) {
        CHECK(!frame.covered(x,y));
        CHECK(!ui.click(s,x,y));
    }
    for(const auto& a:frame.items)if(!a.text.empty())
        for(const auto& b:frame.items)if(&a!=&b && !b.text.empty())CHECK(!overlap(a.box,b.box));
    for(const char* word:{"Defense /","Fit ","Morale ","Officer","Carried /","Camp reserve /","Order /","Household","Records"})
        CHECK(contains(frame,word) || (std::string(word)=="Officer" && contains(frame,"No officer")));
    CHECK(!contains(frame,"British column approaching"));
    CHECK(!contains(frame,"Defense ends in"));
    auto button=[&](const char* key){
        for(const auto& b:frame.buttons)if(b.key==key)return true;
        return false;
    };
    for(const char* k:{"Tab","J","I","K","N","C","Space","Z"})CHECK(button(k));
    if(pov) {
        CHECK(contains(frame,"Health")&&contains(frame,"Command")&&!button("O"));
    } else {
        for(const char* k:{"1","2","3","4","R","T","P","Q","O","B","X","V","H"})CHECK(button(k));
        for(const char* label:{"FOOD","TIMBER","TREASURY","ARMS","ROUNDS","ASSIGNED","COMPANY","Wagon","Cargo"})
            CHECK(contains(frame,label));
        const Bounds wagon{1446,140,111,40};
        CHECK(frame.covered(1450,147));
        for(const auto& b:frame.buttons)CHECK(!overlap(b.box,wagon));
        for(const auto& t:frame.items)if(!t.text.empty())CHECK(!overlap(t.box,wagon));
    }
}
static void liveWatch() {
    Story s;
    StoryDesk ui;
    CHECK(startLiveWatch(s,ui));
    defenseLayout(ui,s);
    CHECK(tap(ui,s,"O")&&ui.takeCrossingView());
    CHECK(tap(ui,s,"Space")&&s.paused);
    CHECK(tap(ui,s,"Space")&&!s.paused);
    CHECK(tap(ui,s,"Z")&&s.slow);
    CHECK(tap(ui,s,"Z")&&!s.slow);
    CHECK(tap(ui,s,"C"));
    s.step(17*Hz);
    CHECK(tap(ui,s,"Tab")&&s.officer==1);
    defenseLayout(ui,s);
    CHECK(tap(ui,s,"C")&&s.delay>0);
    CHECK(tap(ui,s,"Tab")&&!s.officer);
    CHECK(tap(ui,s,"Q")&&s.officer==2);
    CHECK(tap(ui,s,"Tab")&&!s.officer);
    s.step(25*Hz);
    defenseLayout(ui,s);
    CHECK(contains(ui.paint(s),"Progress secured"));
    CHECK(tap(ui,s,"P")&&ui.holdsClock());
    CHECK(ui.key(s,"Esc")&&!ui.holdsClock());
    CHECK(tap(ui,s,"N")&&ui.holdsClock());
    CHECK(ui.key(s,"Esc")&&!ui.holdsClock());
    s.step(3*Hz);
    CHECK(s.defense==Defense::Won && !contains(ui.paint(s),"Defense /"));
    CHECK(ui.paint(s).covered(100,300)); // normal village menu restored
}
int main(){
    liveWatch();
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
