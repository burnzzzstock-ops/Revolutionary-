// Portable C++17 gameplay integration. Link Domain/Village.cpp and
// Interface/{FieldDesk,StoryDesk}.cpp. No engine or player files are used.
#include "Domain/Yard.h"
#include "Domain/CrossingDefense.h"
#include "Interface/StoryDesk.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace rev;
using namespace rev::desk;
namespace {
int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"CombinedYard line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
bool has(const Frame& f,const std::string& text) {
    for(const auto& item:f.items)if(item.text.find(text)!=std::string::npos)return true;
    return false;
}
void replay(Story& s) {
    const auto bytes=s.save();Story restored;
    CHECK(!bytes.empty() && restored.load(bytes) && restored.save()==bytes);s=std::move(restored);
}
void tap(StoryDesk& ui,Story& s,const char* key) {CHECK(ui.key(s,key));}
Story opening(StoryDesk& ui) {
    Story s;tap(ui,s,"Enter");tap(ui,s,"1");CHECK(s.buildings.size()==7);
    CHECK(s.choose(0,0));CHECK(s.recruit(true));CHECK(s.choose(1,0) && s.choose(2,0));
    s.step(haul::Leg);CHECK(s.choose(3,0));s.step(s.hold);CHECK(s.page==4);
    tap(ui,s,"4");tap(ui,s,"Enter");CHECK(s.site.kind==Kind::House);
    s.step(home::duration(s.site));CHECK(s.household(7).size()==4);
    tap(ui,s,"M");s.step(45*Hz);CHECK(std::abs(s.band.x-Camp.x)<1 && s.pack.food>=40);
    return s;
}
void selectJob(StoryDesk& ui,Story& s,int lot) {
    tap(ui,s,"L");CHECK(ui.page()==StoryDesk::Page::Residents);
    const std::string label="Timber yard   /   Plot "+std::to_string(lot+1);
    for(int i=0;i<16 && !has(ui.paint(s),label);++i)tap(ui,s,"Right");
    CHECK(has(ui.paint(s),label));tap(ui,s,"Enter");
    CHECK(s.workerLot(73)==lot && s.enRouteAt(lot)==1 && s.productiveAt(lot)==0);
    tap(ui,s,"F");CHECK(ui.takeFollowResident()==73 && !ui.holdsClock());
    s.step(s.resident(73)->journeyDuration);CHECK(s.residentWorking(73));
}
void battle(Story& s,int& maxAllies) {
    StoryDesk ui;ui.reset();tap(ui,s,"C");tap(ui,s,"B");CHECK(s.defense==Defense::Approaching);
    for(int tick=0;tick<crossing::Duration;++tick) {
        s.step();maxAllies=std::max(maxAllies,s.alliedReady());
        if(tick==crossing::Contact || tick==crossing::Strain)replay(s);
    }
    CHECK(s.defense==Defense::Won);replay(s);
}
}
int main() {
    StoryDesk ui;Story s=opening(ui);
    // The initial ordinary volunteer leaves a legacy farm, so record its actual
    // targets now rather than pretending all legacy seats remain filled.
    std::vector<Building> legacy(s.buildings.begin(),s.buildings.begin()+6);
    tap(ui,s,"2");CHECK(ui.placingYard() && ui.placementValid(s));tap(ui,s,"Enter");
    s.step(5*Hz);CHECK(s.site.kind==Kind::Lumber && home::cargo(s.site)==25);
    const auto cart=s.site;const int workers=s.workers();const auto position=home::cartPosition(cart);
    tap(ui,s,"C");tap(ui,s,"B");CHECK(s.defense==Defense::Approaching);
    for(int tick=0;tick<crossing::Duration;++tick) {
        s.step();CHECK(s.site.elapsed==cart.elapsed && s.workers()==workers);
        CHECK(home::cargo(s.site)==25 && home::material(s.site)==0);
        CHECK(home::cartPosition(s.site).x==position.x && home::cartPosition(s.site).y==position.y);
        if(tick==crossing::Contact || tick==crossing::Strain)replay(s);
    }
    CHECK(s.defense==Defense::Won);CHECK(s.site.crew[0]==cart.crew[0] && s.site.crew[1]==cart.crew[1]);
    CHECK(s.choose(4,0) && s.choose(5,0,Story::Sawyer));CHECK(s.page==6 && s.forces.size()==1);
    s.step(home::duration(s.site)-s.site.elapsed);
    CHECK(!s.site.active() && s.workers()==workers+2 && s.handsAt(8)==0);
    CHECK(s.buildings[8].pos.x==27 && s.buildings[8].pos.y==-14);replay(s);
    for(int i=0;i<6;++i) {
        CHECK(s.buildings[i].kind==legacy[i].kind && s.buildings[i].target==legacy[i].target);
        CHECK(s.buildings[i].pos.x==legacy[i].pos.x && s.buildings[i].pos.y==legacy[i].pos.y);
    }
    selectJob(ui,s,8);CHECK(s.workReport().lots[8].timber==120);replay(s);
    CHECK(s.letter() && s.reply==2);CHECK(s.forces[0].strategy.commitment>0);
    tap(ui,s,"M");s.step(85*Hz);
    CHECK(s.pack.food>=s.count()*2-1);CHECK(s.order(Depot));s.step(20*Hz);
    // Only the named yard's staffing differs. Both branches keep all real
    // production, carried stores, autonomous commands and encounter clocks.
    Story staffed=s,idle=s;CHECK(idle.setStaffing(8,0));CHECK(staffed.handsAt(8)==1 && idle.handsAt(8)==0);
    int withAllies=0,idleAllies=0;battle(staffed,withAllies);battle(idle,idleAllies);
    const long long timberDifference=1000LL*(staffed.town.timber-idle.town.timber)+staffed.carry.timber-idle.carry.timber;
    CHECK(timberDifference==45*120);CHECK(staffed.pack.food==idle.pack.food);
    CHECK(staffed.pressure==idle.pressure && staffed.defense==idle.defense);
    CHECK(withAllies>=4 && idleAllies==withAllies);
    CHECK(staffed.productiveAt(8)==1 && staffed.residentWorking(73));
    std::printf("Second defense: named yard adds %.3f timber, progress %d in both branches, independent guards %d\n",
        timberDifference/1000.,staffed.pressure,withAllies);
    // A real resident-screen confirmation moves this exact identity into service.
    s=staffed;ui.reset();tap(ui,s,"L");const auto name=s.resident(73)->name;
    const auto history=s.resident(73)->history;const int civilianCount=s.workers();
    tap(ui,s,"R");CHECK(s.resident(73)->member==0);tap(ui,s,"Enter");
    const int member=s.resident(73)->member;CHECK(member>0 && s.find(member));
    CHECK(s.find(member)->name==name && s.workers()==civilianCount-1);
    CHECK(s.handsAt(8)==0 && s.staffingTarget(8)==0 && s.workerLot(73)<0);
    CHECK(s.find(member)->history.size()>=history.size());
    for(const auto& event:history)CHECK(std::find(s.find(member)->history.begin(),s.find(member)->history.end(),event)!=s.find(member)->history.end());
    tap(ui,s,"Esc");tap(ui,s,"P");
    bool sameRollId=false;
    for(size_t i=0;i<s.people.size() && !sameRollId;++i) {
        for(const auto& button:ui.paint(s).buttons)if(button.act==Act::Select && button.id==member)sameRollId=true;
        if(!sameRollId)tap(ui,s,"Down");
    }
    CHECK(sameRollId && has(ui.paint(s),name));tap(ui,s,"Esc");replay(s);
    const auto reserve=s.forces[0].strategy;CHECK(s.find(Story::Sawyer)->force!=0 && !s.control(Story::Sawyer));
    CHECK(s.forces[0].strategy.lastSerial==reserve.lastSerial);
    std::printf("Volunteer %s retained identity %d, history and exact vacancy; active cart survived first defense\n",name.c_str(),member);
    std::printf("PASS CombinedYard %d checks\n",checks);
}
