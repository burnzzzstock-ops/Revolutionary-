#include "Interface/StoryDesk.h"
#include "Interface/YardPage.h"
#include "Interface/WorkBook.h"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"YardInterface line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static bool has(const Frame& f,const std::string& t){for(const auto& i:f.items)if(i.text.find(t)!=std::string::npos)return true;return false;}
static bool overlap(Bounds a,Bounds b){return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;}
static void layout(const Frame& f){
    for(const auto& i:f.items){
        const auto b=Fit(2560,1440).place(i.box);CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=2560 && b.y+b.h<=1440);
        if(!i.text.empty())for(const auto& other:f.items)if(&i!=&other && !other.text.empty()){
            if(overlap(i.box,other.box))std::fprintf(stderr,"Overlap %s / %s\n",i.text.c_str(),other.text.c_str());
            CHECK(!overlap(i.box,other.box));
        }
        if(i.plate==30)for(const auto& text:f.items)if(!text.text.empty())CHECK(!overlap(i.box,text.box));
    }
    for(const auto& b:f.buttons){CHECK(f.hit(b.box.x+b.box.w/2,b.box.y+b.box.h/2)==&b);
        for(const auto& other:f.buttons)if(&b!=&other)CHECK(!overlap(b.box,other.box));}
}
static bool press(StoryDesk& ui,Story& s,const std::string& key,bool mouse){
    if(!mouse)return ui.key(s,key);
    const auto f=ui.paint(s);for(const auto& b:f.buttons)if(b.key==key)return ui.click(s,b.box.x+b.box.w/2,b.box.y+b.box.h/2);
    return false;
}
static bool lot(StoryDesk& ui,Story& s,int index){
    const auto f=ui.paint(s);for(const auto& b:f.buttons)if(b.act==Act::JobLot && b.id==index)return ui.click(s,b.box.x+b.box.w/2,b.box.y+b.box.h/2);
    return false;
}
static void roundtrip(Story& s){Story copy;const auto saved=s.save();CHECK(!saved.empty() && copy.load(saved) && copy.save()==saved);s=copy;}
static void play(bool mouse,bool houseFirst){
    Story s;StoryDesk ui;CHECK(press(ui,s,"Enter",mouse));
    if(houseFirst){CHECK(press(ui,s,"4",mouse) && !ui.placingYard());CHECK(press(ui,s,"Enter",mouse));s.step(home::duration(s.site));}
    const auto before=s.save();const auto stock=s.town;const int workers=s.workers();const int count=int(s.buildings.size());
    CHECK(press(ui,s,"2",mouse) && ui.placingHouse() && ui.placingYard() && ui.surveyKind()==Kind::Lumber && ui.holdsClock());
    CHECK(s.save()==before && ui.placementValid(s));CHECK(ui.houseAim().x==27 && ui.houseAim().y==-14);
    CHECK(ui.clearYardSites()==(houseFirst?4:14));
    std::set<std::pair<int,int>> seen;
    for(int i=0;i<ui.clearYardSites();++i){
        seen.insert({int(ui.houseAim().x),int(ui.houseAim().y)});
        CHECK(ui.placementValid(s) && press(ui,s,"E",mouse) && ui.takeHouseView());
        if(!houseFirst && i<2)CHECK(i==0?ui.houseAim().x<0:ui.houseAim().x>=0);
        CHECK(s.save()==before);
    }
    CHECK(int(seen.size())==ui.clearYardSites());
    CHECK(ui.houseAim().x==27 && ui.houseAim().y==-14);
    CHECK(press(ui,s,"Q",mouse) && press(ui,s,"E",mouse));
    CHECK(ui.houseAim().x==27 && ui.houseAim().y==-14);
    const auto aim=ui.houseAim();const auto frame=ui.paint(s);layout(frame);
    CHECK(has(frame,"25 timber") && has(frame,"15 funds") && has(frame,"4 work places") && has(frame,"0.12 timber/s"));
    CHECK(has(frame,"Cart route") && has(frame,s.civilianName(s.nextVolunteer())) && !frame.covered(800,450));
    CHECK(ui.takeHouseView() && !ui.takeHouseView());
    for(Point blocked:{Depot,Crossing,s.buildings.front().pos,Point{22,26}}){
        ui.aimHouse(blocked);CHECK(!ui.placementValid(s));layout(ui.paint(s));
        CHECK(press(ui,s,"Enter",mouse) && ui.placingYard() && s.save()==before);
        CHECK(press(ui,s,"E",mouse) && ui.placementValid(s) && ui.takeHouseView() && s.save()==before);
    }
    ui.aimHouse(Depot);
    CHECK(ui.groundHouse(s,aim,true) && s.save()==before); // first click only moves stakes
    CHECK(ui.placementValid(s) && press(ui,s,"Enter",mouse));
    CHECK(!ui.holdsClock() && !ui.placingHouse() && ui.takeHouseView());
    CHECK(s.site.active() && s.site.kind==Kind::Lumber && int(s.buildings.size())==count);
    CHECK(s.town.timber==stock.timber-25 && s.town.funds==stock.funds-15 && s.workers()==workers-2);
    // Reading and closing J while the yard is unfinished must not lose its
    // pending completed work plot to the old last building's clamped index.
    CHECK(press(ui,s,"J",mouse) && press(ui,s,"Esc",mouse));
    const int duration=home::duration(s.site),delivery=home::delivery(s.site);
    CHECK(duration==delivery+30*Hz && delivery==yard::deliveryTicks(s.site.path));
    for(int tick:{0,delivery,home::frameAt(s.site),duration-1}){
        s.step(tick-s.site.elapsed);roundtrip(s);layout(ui.paint(s));
        CHECK(has(ui.paint(s),tick<delivery?"timber on cart":"timber on site"));
        CHECK(has(ui.paint(s),seconds(duration-tick)+" left"));
        CHECK(press(ui,s,"2",mouse) && ui.takeHouseView() && !ui.holdsClock());
        CHECK(press(ui,s,"J",mouse));layout(ui.paint(s));
        CHECK(press(ui,s,"2",mouse) && ui.takeHouseView() && !ui.holdsClock());
    }
    s.step();CHECK(!s.site.active() && int(s.buildings.size())==count+1 && s.workers()==workers);
    CHECK(s.buildings.back().kind==Kind::Lumber && s.handsAt(count)==0 && s.staffingTarget(count)==0);
    roundtrip(s);CHECK(press(ui,s,"J",mouse));CHECK(ui.selectedLot()==count);layout(ui.paint(s));
    CHECK(press(ui,s,"J",mouse) && ui.takeFocusLot()==count && press(ui,s,"J",mouse));
    CHECK(ui.selectedLot()==count);
    bool art=false;for(const auto& i:ui.paint(s).items)art|=i.plate==30;CHECK(art);
    CHECK(has(ui.paint(s),"SITE RECORD") && has(ui.paint(s),"0 working") && has(ui.paint(s),"27, -14"));
    CHECK(press(ui,s,"Equals",mouse) && s.handsAt(count)==1);CHECK(press(ui,s,"Minus",mouse) && s.handsAt(count)==0);
    CHECK(press(ui,s,"Esc",mouse));
    if(!houseFirst){CHECK(press(ui,s,"4",mouse) && !ui.placingYard() && ui.houseAim().x==-11);CHECK(press(ui,s,"Enter",mouse));s.step(home::duration(s.site));}
    CHECK(press(ui,s,"L",mouse));const int house=houseFirst?6:7,id=s.household(house).front();
    const std::string label="Timber yard   /   Plot "+number(count+1);
    for(int n=0;n<16 && !has(ui.paint(s),label);++n)CHECK(press(ui,s,"Right",mouse));
    CHECK(has(ui.paint(s),label));CHECK(press(ui,s,"Enter",mouse) && s.workerLot(id)==count);
    CHECK(s.enRouteAt(count)==1 && s.productiveAt(count)==0);
    CHECK(press(ui,s,"F",mouse) && ui.takeFollowResident()==id);
    s.step(s.resident(id)->journeyDuration);CHECK(s.residentWorking(id) && s.productiveAt(count)==1);
    CHECK(press(ui,s,"J",mouse) && lot(ui,s,count));layout(ui.paint(s));CHECK(has(ui.paint(s),"+0.12 timber"));
    CHECK(press(ui,s,"U",mouse) && ui.page()==StoryDesk::Page::Call);CHECK(press(ui,s,"3",mouse));
    CHECK(press(ui,s,"I",mouse));CHECK(has(ui.paint(s),"refused"));layout(ui.paint(s));roundtrip(s);
}
int main(){
    for(bool mouse:{false,true})for(bool first:{false,true})play(mouse,first);
    Story s;StoryDesk ui;ui.reset();s.town.timber=0;
    const auto poor=s.save();CHECK(ui.key(s,"2") && ui.placingYard() && !ui.placementValid(s));layout(ui.paint(s));
    CHECK(ui.key(s,"Enter") && s.save()==poor && ui.key(s,"Esc") && !ui.holdsClock());
    s=Story{};CHECK(s.control(1));const auto officer=s.save();ui.key(s,"2");CHECK(!ui.placingHouse() && s.save()==officer);
    CHECK(s.control(0) && s.Village::defend());const auto defense=s.save();ui.key(s,"2");CHECK(!ui.placingHouse() && s.save()==defense);
    s=Story{};CHECK(ui.key(s,"4") && ui.key(s,"Enter"));const auto busy=s.save();CHECK(ui.key(s,"2") && !ui.placingYard() && s.save()==busy);
    std::printf("PASS YardInterface %d checks, both build orders, keyboard and mouse, geometry, empty staffing, named arrival, care history, art and saves\n",checks);
}
