#include "Interface/StoryDesk.h"
#include "Interface/ResidentsPage.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"ShiftPage line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

static bool has(const Frame& frame,const std::string& text) {
    for(const auto& item:frame.items)if(item.text.find(text)!=std::string::npos)return true;
    return false;
}
static bool overlap(Bounds a,Bounds b) {
    return a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h;
}
static void layout(const Frame& frame) {
    const Fit fit(2560,1440);
    for(const auto& picture:frame.items)if(picture.plate==28) {
        for(const auto& button:frame.buttons)CHECK(!overlap(button.box,picture.box));
        for(const auto& item:frame.items)if(!item.text.empty())CHECK(!overlap(picture.box,item.box));
    }
    for(const auto& item:frame.items) {
        const auto b=fit.place(item.box);
        CHECK(b.x>=0 && b.y>=0 && b.x+b.w<=2560 && b.y+b.h<=1440);
        if(!item.text.empty())for(const auto& other:frame.items)
            if(&item!=&other && !other.text.empty())CHECK(!overlap(item.box,other.box));
    }
    for(const auto& button:frame.buttons)
        CHECK(frame.hit(button.box.x+button.box.w/2,button.box.y+button.box.h/2)==&button);
}
static void rates(const Story& s) {
    const auto before=s.save();
    const auto forecast=jobs::forecast(s);
    const auto report=s.nextWorkReport();
    CHECK(s.save()==before);
    CHECK(forecast.food==report.food && forecast.timber==report.timber && forecast.funds==report.funds);
    CHECK(forecast.civilianFood==report.civilianFood && forecast.taxes==report.taxes);
    CHECK(forecast.lots.size()==s.buildings.size());
    for(size_t i=0;i<forecast.lots.size();++i) {
        const auto& f=forecast.lots[i];const auto& r=report.lots[i];
        CHECK(f.hands==r.assigned && f.present==r.present && f.enRoute==r.enRoute && f.productive==r.productive);
        CHECK(f.food==r.food && f.timber==r.timber && f.funds==r.funds);
        CHECK(f.equipment==r.arms && f.supplies==r.ammunition);
    }
}
static Frame workPage(Story& s,int lot) {
    StoryDesk desk;desk.reset();CHECK(desk.key(s,"J"));
    for(int i=0;i<lot;++i)CHECK(desk.key(s,"Right"));
    auto frame=desk.paint(s);layout(frame);return frame;
}
static Frame residentsPage(Story& s) {
    StoryDesk desk;desk.reset();CHECK(desk.openResidents(s,6));
    auto frame=desk.paint(s);layout(frame);return frame;
}
int main() {
    Story s;
    CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
    const int id=s.household(6).front();
    CHECK(has(residentsPage(s),"Household consumption") && has(residentsPage(s),"0.012 food/s"));
    CHECK(s.assignResident(id,2));
    CHECK(s.handsAt(2)==4 && s.presentAt(2)==3 && s.enRouteAt(2)==1);
    CHECK(homes::state(s,*s.resident(id)).find("En route")!=std::string::npos);
    CHECK(has(workPage(s,2),"3 working") && has(workPage(s,2),"1 en route"));
    CHECK(has(residentsPage(s),"1 EN ROUTE"));
    rates(s);
    const auto walking=jobs::currentForecast(s);
    CHECK(walking.lots[2].timber==360 && walking.civilianFood==228);
    s.paused=true;const auto paused=s.save();rates(s);CHECK(s.save()==paused);s.paused=false;
    Story restored;CHECK(restored.load(s.save()));
    CHECK(homes::state(restored,*restored.resident(id))==homes::state(s,*s.resident(id)));

    // Arrival can occur on the production boundary. The next-second preview
    // must count that person exactly when the shared domain will do so.
    const int left=s.resident(id)->journeyDuration-s.resident(id)->journeyElapsed;
    s.step(left-1);CHECK(s.enRouteAt(2)==1);rates(s);
    CHECK(jobs::forecast(s).lots[2].timber==480);
    s.step();CHECK(s.residentWorking(id));
    CHECK(homes::state(s,*s.resident(id))=="Working");
    CHECK(has(workPage(s,2),"4 working") && has(residentsPage(s),"1 WORKING"));

    // An occupied workshop seat is not productive without its actual inputs.
    CHECK(s.assignResident(id,3));s.step(s.resident(id)->journeyDuration);
    CHECK(s.setStaffing(2,0));s.town.timber=0;s.carry.timber=0;s.town.funds=0;s.carry.funds=0;
    CHECK(!s.residentWorking(id));
    CHECK(homes::state(s,*s.resident(id)).find("waiting for inputs")!=std::string::npos);
    CHECK(has(workPage(s,3),"0 working") && has(workPage(s,3),"Input shortage"));rates(s);
    CHECK(s.setStaffing(3,s.handsAt(3)-1));
    CHECK(homes::state(s,*s.resident(id)).find("Walking home")!=std::string::npos);
    CHECK(jobs::currentForecast(s).civilianFood==228);

    // The helper reports a closed village without pretending that its household
    // stores are paying the camp's separate consumption.
    CHECK(civilianStatus(s,id,true)=="Work suspended");
    const auto occupied=s.Village::workReport(true,s.householdWork());
    CHECK(occupied.foodProduced==0 && occupied.civilianFood==0 && occupied.taxes==0);
    std::printf("ShiftPage PASS %d checks: arrival, inputs, consumption, pause, replay and 1440p layout\n",checks);
}
