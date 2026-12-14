#include "Interface/StoryDesk.h"
#include "Interface/ResidentsPage.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"CallPage line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static bool has(const Frame& f,const std::string& value) {
    for(const auto& i:f.items)if(i.text.find(value)!=std::string::npos)return true;
    return false;
}
static bool overlap(Bounds a,Bounds b) {
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}
static void layout(const Frame& f,bool painting=false) {
    bool image=false;
    for(const auto& item:f.items) {
        const auto b=Fit(2560,1440).place(item.box);
        CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=2560 && b.y+b.h<=1440);
        if(item.plate==29) {
            image=true;CHECK(item.box.w*9==item.box.h*16);
            for(const auto& text:f.items)if(!text.text.empty())CHECK(!overlap(item.box,text.box));
            for(const auto& button:f.buttons)CHECK(!overlap(item.box,button.box));
        }
        if(!item.text.empty())for(const auto& other:f.items)
            if(&item!=&other && !other.text.empty()) {
                if(overlap(item.box,other.box))std::fprintf(stderr,"Overlap %s / %s\n",item.text.c_str(),other.text.c_str());
                CHECK(!overlap(item.box,other.box));
            }
    }
    if(painting)CHECK(image);
    for(const auto& b:f.buttons) {
        CHECK(f.hit(b.box.x+b.box.w/2,b.box.y+b.box.h/2)==&b);
        for(const auto& other:f.buttons)if(&b!=&other)CHECK(!overlap(b.box,other.box));
    }
}
static bool press(StoryDesk& ui,Story& s,const std::string& key,bool mouse) {
    if(!mouse)return ui.key(s,key);
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.key==key)return ui.click(s,b.box.x+b.box.w/2,b.box.y+b.box.h/2);
    return false;
}
static Story ready() {
    Story s;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
    const int id=s.household(6).front();CHECK(s.assignResident(id,0));
    CHECK(!s.careRequestCandidate());s.step(s.resident(id)->journeyDuration);
    CHECK(s.residentWorking(id) && s.careRequestCandidate()==id);
    return s;
}
static void branch(int choice,bool mouse) {
    Story s=ready();StoryDesk ui;ui.reset();
    const auto old=s.save();const auto stock=s.town;const int support=s.support;
    CHECK(has(ui.paint(s),"A Call Home"));layout(ui.paint(s));CHECK(s.save()==old);
    CHECK(press(ui,s,"U",mouse) && ui.page()==StoryDesk::Page::Call && ui.holdsClock());
    CHECK(s.care.phase==care::Phase::Requested);
    const int id=s.care.worker,cover=s.careCoverCandidate();
    const auto requested=s.save();CHECK(!requested.empty());
    const auto page=ui.paint(s);layout(page,true);CHECK(has(page,s.civilianName(cover)));
    CHECK(has(page,"2 food and 8 funds") && has(page,"Support -3"));
    CHECK(press(ui,s,"I",mouse));layout(ui.paint(s),true);CHECK(has(ui.paint(s),"SAVED HOUSEHOLD RECORD"));
    CHECK(ui.key(s,"Up") && ui.key(s,"Down") && press(ui,s,"I",mouse));CHECK(s.save()==requested);
    CHECK(press(ui,s,number(choice),mouse));layout(ui.paint(s),true);
    CHECK(s.town.food==stock.food-(choice==3?0:2));CHECK(s.town.funds==stock.funds-(choice==2?8:0));
    CHECK(s.support==support-(choice==3?3:0));
    const auto settled=s.save();CHECK(!settled.empty());
    CHECK(ui.key(s,number(choice)) && s.save()==settled);
    CHECK(press(ui,s,"I",mouse));layout(ui.paint(s),true);
    CHECK(has(ui.paint(s),choice==3?"refused":"Granted time") || has(ui.paint(s),"Accepted a paid shift"));
    CHECK(press(ui,s,"I",mouse));
    CHECK(press(ui,s,"J",mouse) && ui.page()==StoryDesk::Page::Jobs);layout(ui.paint(s));CHECK(has(ui.paint(s),"A Call Home"));
    CHECK(press(ui,s,"U",mouse) && ui.page()==StoryDesk::Page::Call);
    CHECK(press(ui,s,"L",mouse) && ui.page()==StoryDesk::Page::Residents);layout(ui.paint(s));CHECK(has(ui.paint(s),"A Call Home"));
    CHECK(press(ui,s,"U",mouse));
    if(choice==2) {CHECK(press(ui,s,"G",mouse));CHECK(ui.takeFollowResident()==cover);CHECK(ui.openCall(s));}
    CHECK(press(ui,s,"F",mouse) && !ui.holdsClock());CHECK(ui.takeFollowResident()==id && ui.takeFollowResident()==-1);
    if(choice!=3) {
        for(int ticks=0;ticks<4000 && s.care.phase!=care::Phase::AtHome;++ticks)s.step();
        CHECK(s.care.phase==care::Phase::AtHome && s.care.remaining>0);
        Story replay;CHECK(replay.load(s.save()) && replay.save()==s.save());
        CHECK(ui.openCall(s));layout(ui.paint(s),true);CHECK(has(ui.paint(s),"seconds remain"));
        CHECK(ui.key(s,"J"));layout(ui.paint(s));CHECK(ui.key(s,"U"));
        CHECK(press(ui,s,"Esc",mouse));
        // J changed the originating page to the Work Book, so leave that too.
        CHECK(ui.key(s,"Esc"));
        for(int ticks=0;ticks<4000 && s.care.phase!=care::Phase::Complete;++ticks){s.step();replay.step();}
        CHECK(s.care.phase==care::Phase::Complete && s.support==support+3);CHECK(s.save()==replay.save());
        CHECK(ui.openCall(s));layout(ui.paint(s),true);CHECK(has(ui.paint(s),"kept its promise"));
        CHECK(ui.key(s,"J"));layout(ui.paint(s));
    }
}
static void exceptionalCases() {
    Story s=ready();StoryDesk ui;ui.reset();CHECK(ui.openCall(s));CHECK(ui.key(s,"1"));
    CHECK(ui.key(s,"Esc") && s.setStaffing(0,0));
    for(int tick=0;tick<6000 && s.care.phase!=care::Phase::Complete;++tick)s.step();
    CHECK(s.care.phase==care::Phase::Complete && s.workerLot(s.care.worker)<0);
    CHECK(ui.openCall(s));layout(ui.paint(s),true);CHECK(has(ui.paint(s),"No place remained"));
    CHECK(ui.key(s,"J"));layout(ui.paint(s));

    s=ready();ui.reset();CHECK(ui.openCall(s));CHECK(ui.key(s,"2"));CHECK(ui.key(s,"Esc"));
    CHECK(s.assignResident(s.care.worker,2) && s.setStaffing(2,3));
    for(int tick=0;tick<6000 && s.care.phase!=care::Phase::Returning;++tick)s.step();
    CHECK(s.care.phase==care::Phase::Returning);
    CHECK(ui.openCall(s));layout(ui.paint(s),true);CHECK(has(ui.paint(s),"Return shift"));
    CHECK(ui.key(s,"J"));layout(ui.paint(s));CHECK(ui.key(s,"U") && ui.key(s,"L"));
    layout(ui.paint(s));CHECK(has(ui.paint(s),"Returning to a shift"));

    s=ready();ui.reset();CHECK(s.requestCare());
    CHECK(s.build(Kind::Farm) && s.choose(0,0) && s.recruit(false));
    CHECK(s.choose(1,0) && s.choose(2,0));s.step(haul::Leg+1);
    CHECK(s.choose(3,0));s.step(s.hold);
    CHECK(s.chooseCare(care::Choice::Cover));s.enableRecovery();CHECK(s.defend() && s.retreat(true));
    CHECK(s.occupied() && s.care.phase==care::Phase::Evacuated);
    const auto old=s.save();CHECK(ui.openCall(s));layout(ui.paint(s),true);
    CHECK(has(ui.paint(s),"departure closed") && ui.key(s,"1") && ui.key(s,"F") && ui.key(s,"G"));
    CHECK(ui.takeFollowResident()==-1 && s.save()==old);
    CHECK(ui.key(s,"I"));layout(ui.paint(s),true);CHECK(ui.key(s,"I") && ui.key(s,"J"));layout(ui.paint(s));
    CHECK(ui.key(s,"U") && ui.key(s,"L") && ui.page()==StoryDesk::Page::Call && s.save()==old);
}
int main() {
    for(bool mouse:{false,true})for(int choice=1;choice<=3;++choice)branch(choice,mouse);
    exceptionalCases();
    Story s=ready();StoryDesk ui;ui.reset();CHECK(ui.openCall(s));
    ++s.town.food;const auto changed=s.save();CHECK(ui.key(s,"1") && s.save()==changed);CHECK(has(ui.paint(s),"changed"));layout(ui.paint(s),true);
    CHECK(ui.key(s,"Esc"));s.town.food=0;CHECK(ui.openCall(s));const auto poor=s.save();
    CHECK(press(ui,s,"1",true) && press(ui,s,"2",true) && s.save()==poor);layout(ui.paint(s),true);CHECK(has(ui.paint(s),"needs 2 food"));
    CHECK(ui.key(s,"3"));Story loaded;CHECK(loaded.load(s.save()));ui.reset();CHECK(ui.openCall(loaded));layout(ui.paint(loaded),true);CHECK(has(ui.paint(loaded),"refused"));
    std::printf("CallPage PASS %d checks: three choices, named cover, costs, history, return, journal, mouse, keyboard and 1440p layout\n",checks);
}
