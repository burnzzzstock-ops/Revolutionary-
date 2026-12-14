#include "Private/Tests/BrookSmoke.h"
#include "Domain/Inventory.h"
#include "Domain/Homestead.h"
#include <cstdio>
#include <cstdlib>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(expr) do {++checks; if(!(expr)){std::fprintf(stderr,"CampVisit line %d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)

static void reload(Story& s, StoryDesk& ui) {
    Story copy;
    CHECK(copy.load(s.save()) && copy.save()==s.save());
    s=std::move(copy);
    ui.reset();
}

static void unavailable(Story& s,StoryDesk& ui) {
    for(const auto& b:ui.paint(s).buttons) CHECK(b.key!="M");
    const auto before=s.save();
    ui.key(s,"M");
    CHECK(before==s.save());
}

static void visit(bool mouse) {
    Story s;
    StoryDesk ui;
    unavailable(s,ui);
    CHECK(ui.key(s,"Enter"));
    for(const auto* modal:{"J","P","K","N","I","4","Tab"}) {
        CHECK(ui.key(s,modal));
        CHECK(ui.holdsClock() || s.officer);
        unavailable(s,ui);
        CHECK(ui.key(s,"Esc") && !ui.holdsClock() && !s.officer);
    }
    CHECK(ui.key(s,"4") && ui.key(s,"Enter") && s.site.active());
    s.step(home::Duration);
    CHECK(!s.site.active());
    for(const auto* action:{"1","N","1","R","N","1","N","1"})CHECK(ui.key(s,action));
    CHECK(s.page==3 && !s.closed());
    s.step(haul::Leg);
    CHECK(s.waitingCart() && s.army.food>0 && !inventory::nearby(s.band,Camp));
    const auto frame=ui.paint(s);
    const auto* action=frame.hit(1410,566);
    CHECK(action && action->key=="M" && action->reason.empty());
    CHECK(frame.covered(1410,566));
    for(const auto& b:frame.buttons)CHECK(frame.hit(b.box.x+b.box.w/2,b.box.y+b.box.h/2)==&b);
    Story waiting=s;
    CHECK(mouse?ui.click(s,1410,566):ui.key(s,"M"));
    CHECK(s.delay>1 && s.pending.x==Camp.x && s.pending.y==Camp.y);
    CHECK(s.band.x==waiting.band.x && s.destination.x==waiting.destination.x);
    CHECK(s.army.food==waiting.army.food && s.pack.food==waiting.pack.food);
    reload(s,ui);
    const int delay=s.delay;
    s.step(delay-1); waiting.step(delay-1);
    CHECK(s.delay==1 && s.band.x==waiting.band.x);
    for(int n=0;n<30*Hz && !inventory::nearby(s.band,Camp);++n) {
        CHECK(s.pack.food==waiting.pack.food && s.army.food==waiting.army.food);
        s.step();waiting.step();
    }
    CHECK(inventory::nearby(s.band,Camp) && s.pack.food>waiting.pack.food);
    CHECK(s.pack.food-waiting.pack.food==waiting.army.food-s.army.food);
    CHECK(s.pack.ammunition-waiting.pack.ammunition==waiting.army.ammunition-s.army.ammunition);
    reload(s,ui);
    CHECK(ui.key(s,"N") && ui.key(s,"1") && s.page==4);
    s.step(s.hold);
    CHECK(ui.key(s,"C") && ui.key(s,"B") && s.defense==Defense::Approaching);
    unavailable(s,ui);
    CHECK(s.retreat(true) && s.occupied());
    unavailable(s,ui);
}

int main() {
    visit(false);
    visit(true);
    std::printf("Camp visit PASS %d checks\n",checks);
}
