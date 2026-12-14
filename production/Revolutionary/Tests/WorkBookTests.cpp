#include "Interface/StoryDesk.h"
#include "Interface/WorkBook.h"
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace rev;
using namespace rev::desk;
static int checks=0;
#define CHECK(expr) do { ++checks; if(!(expr)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#expr); std::exit(1); } } while(false)
static bool text(const Frame& f,const std::string& token) {
    for(const auto& item:f.items) if(item.text.find(token)!=std::string::npos)return true;
    return false;
}
static bool tap(StoryDesk& ui,Story& s,const std::string& token) {
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.key==token)return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);
    return false;
}
static bool chooseLot(StoryDesk& ui,Story& s,int index) {
    const auto f=ui.paint(s);
    for(const auto& b:f.buttons)if(b.act==Act::JobLot&&b.id==index)
        return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);
    return false;
}
static void legal(const Frame& f) {
    for(const auto& item:f.items) {
        const auto r=item.box;
        CHECK(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1600&&r.y+r.h<=900);
    }
    for(const auto& b:f.buttons) {
        const auto r=b.box;
        CHECK(r.x>=0&&r.y>=0&&r.x+r.w<=1600&&r.y+r.h<=900);
        CHECK(f.hit(r.x+r.w*.5f,r.y+r.h*.5f)==&b);
        for(const auto& other:f.buttons)if(&other!=&b) {
            const auto q=other.box;
            CHECK(r.x+r.w<=q.x||q.x+q.w<=r.x||r.y+r.h<=q.y||q.y+q.h<=r.y);
        }
    }
}
static long long milli(int whole,int fraction) {return 1000LL*whole+fraction;}
static void forecastMatches(const Story& s) {
    const auto f=jobs::forecast(s);
    auto town=s.town,army=s.army;
    auto carry=s.carry;
    economy::Report report;
    if(s.occupied()) {
        // Occupation skips settlement production and household withdrawals.
        // Check against an actual second in camp, including fractional stores.
        Story frozen=s;
        frozen.step(Hz);
        CHECK(frozen.ticks==s.ticks+Hz && frozen.occupied());
        town=frozen.town;
        carry=frozen.carry;
    } else {
        CHECK(economy::second(town,army,carry,economy::Population{s.workers(),0},s.count(),s.buildings,false,report));
    }
    const long long oldFood=milli(s.town.food,s.carry.food);
    CHECK(milli(town.food,carry.food)==std::max(0LL,oldFood+f.food));
    CHECK(milli(town.timber,carry.timber)==milli(s.town.timber,s.carry.timber)+f.timber);
    CHECK(milli(town.funds,carry.funds)==milli(s.town.funds,s.carry.funds)+f.funds);
    long long equipment=0,supplies=0;
    int paid=0;
    for(const auto& lot:f.lots) {equipment+=lot.equipment;supplies+=lot.supplies;paid+=lot.paid;}
    CHECK(milli(town.arms,carry.arms)==milli(s.town.arms,s.carry.arms)+equipment);
    CHECK(milli(town.ammunition,carry.ammunition)==milli(s.town.ammunition,s.carry.ammunition)+supplies);
    CHECK(paid==report.workshopSeconds);
}
int main() {
    Story s;
    StoryDesk ui;
    CHECK(ui.key(s,"Enter"));
    legal(ui.paint(s));
    CHECK(text(ui.paint(s),"Jobs"));
    const auto original=s.save();
    const int companion=ui.selectedId();
    CHECK(tap(ui,s,"J")&&ui.page()==StoryDesk::Page::Jobs&&ui.holdsClock());
    CHECK(ui.selectedLot()==0&&s.save()==original);
    CHECK(text(ui.paint(s),"The Work Book")&&text(ui.paint(s),s.civilianName(s.workerAt(0,0))));
    CHECK(text(ui.paint(s),"14 assigned")&&text(ui.paint(s),"58 available"));
    legal(ui.paint(s));
    CHECK(ui.key(s,"Right")&&ui.selectedLot()==1&&ui.selectedId()==companion);
    CHECK(ui.key(s,"Down")&&ui.selectedId()==companion);
    CHECK(tap(ui,s,"J")&&!ui.holdsClock());
    CHECK(ui.takeFocusLot()==1&&ui.takeFocusLot()==-1);
    s.paused=true;s.slow=true;
    CHECK(ui.key(s,"J")&&ui.holdsClock());
    CHECK(ui.key(s,"Esc")&&!ui.holdsClock()&&s.paused&&s.slow&&ui.takeFocusLot()==-1);
    s.paused=false;s.slow=false;
    CHECK(s.control(s.officerId(Role::Lieutenant)));
    const int officer=s.officer;
    CHECK(ui.key(s,"J")&&tap(ui,s,"Esc")&&s.officer==officer);
    CHECK(s.control(0)&&ui.key(s,"J")&&chooseLot(ui,s,3));

    // A named person leaves the workshop, stays first in reserve, then fills a field.
    const int workshopLast=s.workerAt(3,3);
    const std::string workerName=s.civilianName(workshopLast);
    std::vector<int> unaffected;
    for(int lot=0;lot<3;++lot)for(int seat=0;seat<s.handsAt(lot);++seat)unaffected.push_back(s.workerAt(lot,seat));
    CHECK(tap(ui,s,"Minus")&&s.handsAt(3)==3&&s.idleWorkers()==59);
    CHECK(s.nextVolunteer()==workshopLast&&text(ui.paint(s),workerName));
    int j=0;
    for(int lot=0;lot<3;++lot)for(int seat=0;seat<s.handsAt(lot);++seat)CHECK(s.workerAt(lot,seat)==unaffected[j++]);
    CHECK(tap(ui,s,"Equals")&&s.handsAt(3)==4&&s.workerAt(3,3)==workshopLast);
    const auto full=s.save();
    CHECK(tap(ui,s,"Equals")&&s.save()==full&&text(ui.paint(s),"Every place"));
    CHECK(chooseLot(ui,s,0)&&tap(ui,s,"Minus"));
    const int fieldLast=s.nextVolunteer();
    CHECK(chooseLot(ui,s,3)&&tap(ui,s,"Minus"));
    CHECK(s.nextVolunteer()==workshopLast);
    CHECK(chooseLot(ui,s,0)&&tap(ui,s,"Equals"));
    CHECK(s.workerAt(0,2)==workshopLast&&s.nextVolunteer()==fieldLast);
    CHECK(tap(ui,s,"Esc"));
    CHECK(s.recruit(true)&&s.people.back().name==s.civilianName(fieldLast));
    CHECK(ui.key(s,"J")&&chooseLot(ui,s,4));
    const auto house=s.save();
    CHECK(tap(ui,s,"Minus")&&tap(ui,s,"Equals")&&s.save()==house);
    CHECK(text(ui.paint(s),"Room for 4")&&text(ui.paint(s),"no work crew"));

    Story loaded;
    CHECK(loaded.load(s.save()));
    for(int lot=0;lot<int(s.buildings.size());++lot) {
        CHECK(loaded.staffingTarget(lot)==s.staffingTarget(lot));
        for(int seat=0;seat<economy::plan(s.buildings[lot].kind).jobs;++seat)CHECK(loaded.workerAt(lot,seat)==s.workerAt(lot,seat));
    }
    CHECK(loaded.nextVolunteer()==s.nextVolunteer());
    forecastMatches(s);
    for(int funds: {0,1,4})for(int timber: {0,1,9})for(int fraction: {0,17,79,999}) {
        Story probe=s;
        probe.town.funds=funds;probe.town.timber=timber;probe.carry.funds=fraction;probe.carry.timber=fraction;
        forecastMatches(probe);
    }
    CHECK(chooseLot(ui,s,3));
    s.town.funds=0;s.carry.funds=0;
    CHECK(text(ui.paint(s),"Input shortage")&&text(ui.paint(s),"funds."));
    s.town.timber=0;s.carry.timber=0;
    CHECK(s.setStaffing(2,0));
    CHECK(text(ui.paint(s),"timber and funds."));
    forecastMatches(s);
    for(int n=0;n<5;++n)CHECK(ui.key(s,"Minus"));
    CHECK(s.handsAt(3)==0&&text(ui.paint(s),"No assigned worker"));
    const auto empty=s.save();
    CHECK(ui.key(s,"Minus")&&s.save()==empty);

    // Locked actions and same book navigation remain harmless during occupation.
    Story occupied;
    occupied.recovery.outcome=recovery::Outcome::Occupied;
    occupied.recovery.phase=recovery::Phase::WinterCamp;
    StoryDesk camp;camp.reset();
    CHECK(camp.key(occupied,"J")&&occupied.occupied());
    const auto occupiedBefore=occupied.save();
    CHECK(tap(camp,occupied,"Minus")&&tap(camp,occupied,"Equals")&&occupied.save()==occupiedBefore);
    CHECK(text(camp.paint(occupied),"Work suspended")&&text(camp.paint(occupied),"Village occupied"));
    forecastMatches(occupied);
    legal(camp.paint(occupied));

    // No labor, full layout, mouse lots, button boundaries, future plots.
    Story scarce;
    scarce.town={1000,1000,1000,1000,10000};
    for(int i=0;i<72;++i)CHECK(scarce.recruit(true));
    CHECK(scarce.workers()==0&&scarce.idleWorkers()==0);
    StoryDesk shortage;shortage.reset();
    CHECK(shortage.key(scarce,"J")&&tap(shortage,scarce,"Equals"));
    CHECK(text(shortage.paint(scarce),"No available civilian"));
    forecastMatches(scarce);
    Story many;many.town={10000,10000,10000,10000,10000};
    for(int i=0;i<10;++i)CHECK(many.build(Kind(i%4)));
    StoryDesk all;all.reset();CHECK(all.key(many,"J"));
    for(int lot=0;lot<16;++lot) {
        CHECK(chooseLot(all,many,lot)&&all.selectedLot()==lot);
        legal(all.paint(many));
    }
    CHECK(all.key(many,"Right")&&all.selectedLot()==15);
    CHECK(tap(all,many,"J")&&all.takeFocusLot()==15&&all.takeFocusLot()==-1);
    forecastMatches(many);
    std::printf("PASS Work Book %d checks\n",checks);
}
