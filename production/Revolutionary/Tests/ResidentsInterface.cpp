#include "Interface/StoryDesk.h"
#include "Interface/ResidentsPage.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(expr) do { ++checks; if(!(expr)){std::fprintf(stderr,"Residents interface line %d: %s\n",__LINE__,#expr);std::exit(1);} }while(false)

static bool has(const Frame& f,const std::string& text) {
    for(const auto& t:f.items)if(t.text.find(text)!=std::string::npos)return true;
    return false;
}
static bool press(StoryDesk& ui,Story& s,const std::string& key,bool mouse) {
    if(!mouse)return ui.key(s,key);
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.key==key)
        return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);
    return false;
}
static bool overlap(Bounds a,Bounds b) {
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}
static void layout(const Frame& f) {
    bool picture=false;
    for(const auto& i:f.items) {
        const auto b=i.box;
        CHECK(b.x>=0 && b.x+b.w<=1600 && b.y>=0 && b.y+b.h<=900);
        if(i.plate==27) {
            CHECK(b.w*9==b.h*16);
            picture=true;
        }
        if(!i.text.empty())for(const auto& j:f.items)if(!j.text.empty() && &i!=&j) {
            if(overlap(b,j.box))std::fprintf(stderr,"Overlap: %s / %s\n",i.text.c_str(),j.text.c_str());
            CHECK(!overlap(b,j.box));
        }
    }
    CHECK(picture);
    for(const auto& b:f.buttons) {
        CHECK(f.hit(b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f)==&b);
        for(const auto& other:f.buttons)if(&other!=&b)CHECK(!overlap(b.box,other.box));
    }
}
static void restore(StoryDesk& ui,Story& s) {
    Story copy;
    CHECK(copy.load(s.save()) && copy.save()==s.save());
    s=std::move(copy);
    ui.reset();
    CHECK(!ui.holdsClock() && ui.takeFollowResident()==-1);
}
static void play(bool mouse) {
    Story s;
    StoryDesk ui;
    auto key=[&](const char* token){return press(ui,s,token,mouse);};
    CHECK(!ui.openResidents(s,0) && key("Enter"));
    CHECK(!ui.openResidents(s,4) && !ui.openResidents(s,-1) && !ui.openResidents(s,200));
    CHECK(ui.key(s,"L") && !ui.holdsClock());
    CHECK(key("4") && ui.placingHouse() && key("Enter") && s.site.active());
    const int first=int(s.buildings.size());
    s.step(home::Duration-1);
    CHECK(!ui.openResidents(s,first));
    s.step();
    const auto ids=s.household(first);
    CHECK(ids.size()==4 && has(ui.paint(s),"Residents"));
    const auto village=ui.paint(s);
    for(int x=210;x<360;++x)for(int y=140;y<177;++y) {
        const auto* hit=village.hit(float(x),float(y));
        CHECK(hit && hit->key=="L");
    }
    const auto initial=s.save();
    CHECK(key("L") && ui.page()==StoryDesk::Page::Residents && ui.holdsClock());
    CHECK(!ui.openResidents(s,first) && !ui.takeHouseView());
    for(int i=0;i<4;++i) {
        CHECK(press(ui,s,number(i+1),mouse));
        const auto* r=s.resident(ids[i]);
        CHECK(r && !r->member);
        const auto f=ui.paint(s);
        layout(f);
        CHECK(has(f,r->name) && has(f,r->relation) && has(f,r->trait) && has(f,r->trade));
        CHECK(has(f,"0.012"));
    }
    CHECK(ui.key(s,"Down") && has(ui.paint(s),s.resident(ids[0])->relation));
    CHECK(ui.key(s,"Up") && has(ui.paint(s),s.resident(ids[3])->relation));
    CHECK(s.save()==initial);
    CHECK(key("Esc") && ui.openResidents(s,first));
    CHECK(key("Right") && key("Right") && has(ui.paint(s),"Timber yard"));
    const int id=ids[0];
    const auto name=s.civilianName(id);
    const auto original=s.workerAt(2,s.handsAt(2)-1);
    CHECK(has(ui.paint(s),s.civilianName(original)));
    CHECK(key("Enter") && s.workerLot(id)==2 && s.workerLot(original)<0);
    CHECK(key("F") && !ui.holdsClock() && ui.takeFollowResident()==id && ui.takeFollowResident()==-1);
    s.step(Hz);
    restore(ui,s);
    CHECK(s.workerLot(id)==2 && s.household(first)==ids);
    s.step(60*Hz);
    CHECK(key("L") && key("R") && has(ui.paint(s),"2 food") && has(ui.paint(s),"2 funds"));
    layout(ui.paint(s));
    const auto before=s.save();
    CHECK(ui.key(s,"2") && ui.key(s,"F") && ui.takeFollowResident()==-1);
    CHECK(key("Esc") && ui.holdsClock() && s.save()==before);
    CHECK(key("R"));
    ++s.town.food;
    CHECK(key("Enter") && !s.resident(id)->member && has(ui.paint(s),"changed"));
    --s.town.food;
    const int hands=s.handsAt(2),workers=s.workers(),members=s.count();
    const auto stock=s.town;
    CHECK(key("R") && key("Enter") && ui.holdsClock());
    const int joined=s.resident(id)->member;
    CHECK(joined && s.find(joined) && s.find(joined)->name==name);
    CHECK(s.count()==members+1 && s.workers()==workers-1 && s.handsAt(2)==hands-1);
    CHECK(s.town.food==stock.food-2 && s.town.funds==stock.funds-2 &&
          s.town.arms==stock.arms-1 && s.town.ammunition==stock.ammunition-6);
    const auto after=s.save();
    const auto roll=ui.paint(s);
    layout(roll);
    CHECK(has(roll,"COMPANY ROLL"));
    for(const auto& b:roll.buttons)CHECK(b.key!="R" && b.key!="Enter");
    CHECK(ui.key(s,"R") && ui.key(s,"Enter") && ui.holdsClock() && s.save()==after);
    CHECK(key("F") && ui.takeFollowResident()==id && !ui.holdsClock() && s.save()==after);
    restore(ui,s);
    CHECK(ui.openResidents(s,first) && s.resident(id)->member==joined && has(ui.paint(s),"0.009"));
    CHECK(key("Esc") && key("4") && !ui.openResidents(s,first));
    CHECK(key("Enter") && s.site.active());
    s.step(home::Duration);
    CHECK(key("L") && has(ui.paint(s),"HOME 2 OF 2"));
    layout(ui.paint(s));
    CHECK(key("Q") && has(ui.paint(s),"HOME 1 OF 2") && has(ui.paint(s),name));
    CHECK(key("E") && has(ui.paint(s),"HOME 2 OF 2") && key("Esc"));
    CHECK(s.control(1) && !ui.openResidents(s,first));
    ui.key(s,"L");
    CHECK(!ui.holdsClock() && s.control(0));
    CHECK(key("Space") && s.paused && key("L") && key("Esc") && s.paused);
    CHECK(key("Space") && !s.paused);
    CHECK(key("P") && !ui.openResidents(s,first) && key("P"));
    CHECK(s.Village::defend() && !ui.openResidents(s,first));
}
int main() {
    play(false);play(true);
    Story s;
    StoryDesk ui;
    CHECK(ui.key(s,"Enter") && ui.key(s,"4") && ui.key(s,"Enter"));
    s.step(home::Duration);
    const int lot=int(s.buildings.size())-1;
    CHECK(ui.openResidents(s,lot) && ui.key(s,"F"));
    ui.reset();
    CHECK(ui.takeFollowResident()==-1);
    for(const auto* action:{"1","N","1","R","N","1","N","1"})CHECK(ui.key(s,action));
    s.step(haul::Leg);
    CHECK(ui.key(s,"N") && ui.key(s,"1") && s.page==4);
    s.step(s.hold);
    CHECK(ui.key(s,"B") && s.retreat(true) && s.occupied());
    CHECK(!ui.openResidents(s,lot));
    ui.key(s,"L");
    CHECK(!ui.holdsClock());
    std::printf("PASS %d resident interface checks, work, follow, enlistment, costs, guards and restore\n",checks);
}
