#include "Domain/Story.h"
#include "Domain/Homestead.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static long long amount(int whole,int fraction){return 1000LL*whole+fraction;}
static Story homestead() {
    Story s;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
    CHECK(s.residents.size()==4);return s;
}
static void reload(Story& s) {
    const auto bytes=s.save();Story next;
    CHECK(!bytes.empty() && next.load(bytes) && next.save()==bytes);s=std::move(next);
}
static void economyTick(Story& s) {
    CHECK(s.ticks%Hz==Hz-1);
    const auto report=s.nextWorkReport();const auto town=s.town,pack=s.pack;
    const auto carry=s.carry;s.step();
    CHECK(amount(s.town.food,s.carry.food)-amount(town.food,carry.food)==report.food);
    CHECK(amount(s.town.timber,s.carry.timber)-amount(town.timber,carry.timber)==report.timber);
    CHECK(amount(s.town.funds,s.carry.funds)-amount(town.funds,carry.funds)==report.funds);
    CHECK(amount(s.town.arms,s.carry.arms)-amount(town.arms,carry.arms)==report.arms);
    CHECK(amount(s.town.ammunition,s.carry.ammunition)-amount(town.ammunition,carry.ammunition)==report.ammunition);
    CHECK(amount(s.pack.food,s.carry.armyFood)-amount(pack.food,carry.armyFood)==-report.personalFood);
}
static void walk(Story& s,int ticks) {
    while(ticks-->0) {if(s.ticks%Hz==Hz-1)economyTick(s);else s.step();}
}
static std::string poseRecord(const std::string& bytes,const std::array<Point,3>& poses) {
    auto raw=disk::unpack(bytes);CHECK(raw.status==disk::Status::Valid);
    const auto at=raw.body.find("SITEPOSE"),end=raw.body.find('\n',at);CHECK(at!=std::string::npos && end!=std::string::npos);
    std::ostringstream line;line.imbue(std::locale::classic());line<<std::setprecision(17)<<"SITEPOSE";
    for(auto point:poses)line<<' '<<point.x<<' '<<point.y;
    raw.body.replace(at,end-at,line.str());return disk::pack(1,raw.body);
}
int main(int argc,char** argv) {
    Story legacy;const auto unchanged=legacy.workReport();
    CHECK(unchanged.foodProduced==1320 && unchanged.civilianFood==216 && unchanged.personalFood==96);
    CHECK(unchanged.taxes==288 && unchanged.food==1104 && unchanged.timber==160);
    for(int i=0;i<4;++i)CHECK(legacy.presentAt(i)==legacy.handsAt(i) && !legacy.enRouteAt(i));
    auto s=homestead();const int assigned=s.handsAt(2),workers=s.workers();
    CHECK(s.assignResident(73,2));
    CHECK(s.handsAt(2)==assigned && s.presentAt(2)==assigned-1 && s.enRouteAt(2)==1);
    CHECK(s.productiveAt(2)==3 && !s.residentWorking(73));
    const auto travelling=s.workReport();
    CHECK(travelling.lots[2].timber==360 && travelling.lots[2].assigned==4);
    CHECK(travelling.civilianFood==3LL*workers && travelling.taxes==4LL*workers);
    CHECK(travelling.food==travelling.foodProduced-travelling.civilianFood);
    walk(s,7*Hz);reload(s);
    const auto paused=s.save();s.paused=true;const auto held=s.save();s.step(1000);CHECK(s.save()==held);s.paused=false;
    CHECK(s.save()==paused);
    const auto from=s.residentPosition(73);CHECK(s.assignResident(73,0));
    CHECK(std::hypot(from.x-s.residentPosition(73).x,from.y-s.residentPosition(73).y)<1e-9);
    CHECK(s.presentAt(2)==4 && s.presentAt(0)==2 && s.enRouteAt(0)==1);reload(s);
    walk(s,s.resident(73)->journeyDuration);CHECK(s.residentWorking(73) && s.presentAt(0)==3 && !s.enRouteAt(0));reload(s);
    CHECK(s.enlistResident(73));CHECK(s.handsAt(0)==2 && s.presentAt(0)==2 && !s.enRouteAt(0));
    CHECK(!s.residentWorking(73) && s.workReport().civilianFood==3LL*(workers-1));reload(s);

    // Arrive on the exact economy boundary. This tick earns its first output.
    auto arrival=homestead(),probe=arrival;CHECK(probe.assignResident(73,0));
    const int duration=probe.resident(73)->journeyDuration;
    arrival.step((Hz-duration%Hz)%Hz);CHECK(arrival.assignResident(73,0));
    walk(arrival,duration-1);CHECK(arrival.ticks%Hz==Hz-1 && arrival.presentAt(0)==2);
    CHECK(arrival.nextWorkReport().lots[0].present==3 && arrival.nextWorkReport().lots[0].food==660);
    reload(arrival);economyTick(arrival);CHECK(arrival.residentWorking(73));

    auto workshop=homestead();CHECK(workshop.assignResident(74,3));walk(workshop,workshop.resident(74)->journeyDuration);
    CHECK(workshop.presentAt(3)==4 && workshop.residentWorking(74));
    workshop.town.timber=workshop.town.funds=0;workshop.carry.timber=workshop.carry.funds=0;
    const auto shortage=workshop.workReport();
    CHECK(shortage.lots[3].present==4 && shortage.lots[3].productive==0 && shortage.lots[3].shortFunds);
    CHECK(!workshop.residentWorking(74) && workshop.productiveAt(3)==0 && !workshop.enRouteAt(3));
    workshop.town.funds=10;CHECK(workshop.residentWorking(74));

    // A defense freezes unfinished journeys through its final tick, then work resumes.
    Village battle=homestead();CHECK(battle.assignResident(73,0));
    battle.step(battle.resident(73)->journeyDuration-1);const int before=battle.resident(73)->journeyElapsed;
    CHECK(battle.defend());battle.step(45*Hz);
    CHECK(battle.resident(73)->journeyElapsed==before && battle.presentAt(0)==2);
    battle.step();CHECK(battle.residentWorking(73));

    // Occupation freezes town stores, production and journeys, while camp demand is separate.
    auto occupied=homestead();CHECK(occupied.assignResident(73,0));
    occupied.step(occupied.resident(73)->journeyDuration-1);
    const int progress=occupied.resident(73)->journeyElapsed;
    const auto town=occupied.town;const auto carry=occupied.carry;
    occupied.Village::stepRecovery(3*Hz,true);
    CHECK(occupied.resident(73)->journeyElapsed==progress && occupied.town.food==town.food && occupied.carry.food==carry.food);
    const auto shut=occupied.Village::workReport(true);
    CHECK(shut.foodProduced==0 && shut.civilianFood==0 && shut.taxes==0 && shut.personalFood==occupied.count()*4LL);
    CHECK(shut.lots[0].productive==0 && shut.lots[0].enRoute==1);
    occupied.step();CHECK(occupied.residentWorking(73));

    // New homes and absent builders eat without becoming production hands.
    auto building=homestead();const auto population=building.workReport().civilianFood;
    CHECK(building.startHouse({28,15}));CHECK(building.workReport().civilianFood==population);
    building.step(home::Duration);CHECK(building.workReport().civilianFood==population+12);reload(building);
    Village relief=homestead();CHECK(relief.reserveHand(0,Duty::Shelter));
    CHECK(relief.workReport().civilianFood==population && relief.presentAt(0)==2);
    CHECK(relief.releaseHand() && relief.presentAt(0)==3);

    // The optional presence adapter is atomic on malformed counts.
    Stock t{50,50,50,50,50},p=t;economy::Carry c;economy::Report report;
    std::vector<int> bad(legacy.buildings.size(),99);const auto beforeStock=t;
    CHECK(!economy::second(t,p,c,{72,0},24,legacy.buildings,false,report,{},&bad));
    CHECK(t.food==beforeStock.food && t.timber==beforeStock.timber && !c.food && report.lots.empty());

    // The UE 0.12 package and LLVM used two different, exact evaluations of
    // elapsed / 600. Preserve either original record without a broad tolerance.
    Village construction;CHECK(construction.startHouse({-11,-12}));construction.step(467);
    const auto original=construction.save();const auto division=home::savedPoses(construction.site);
    const auto reciprocal=home::savedPoses(construction.site,true);
    CHECK(division[0].x==-9.9439999999999991 && reciprocal[0].x==-9.9440000000000008);
    Village first,second;CHECK(first.load(original) && first.save()==original);
    const auto oldPackage=poseRecord(original,reciprocal);
    CHECK(second.load(oldPackage) && second.save()==oldPackage && oldPackage!=original);
    const auto untouched=second.save();auto mixed=division;mixed[0]=reciprocal[0];
    CHECK(!second.load(poseRecord(original,mixed)) && second.save()==untouched);
    auto corrupt=reciprocal;corrupt[0].x+=1e-9;
    CHECK(!second.load(poseRecord(original,corrupt)) && second.save()==untouched);
    auto badSpelling=disk::unpack(original);const auto poseAt=badSpelling.body.find("SITEPOSE -");
    CHECK(poseAt!=std::string::npos);badSpelling.body.insert(poseAt+10,"0");
    CHECK(!second.load(disk::pack(1,badSpelling.body)) && second.save()==untouched);
    first.step();second.step();CHECK(first.save()==second.save());
    second.step(home::Duration);CHECK(second.validHomestead() && second.validResidents());

    for(int arg=1;arg<argc;++arg) {
        std::ifstream input(argv[arg],std::ios::binary);CHECK(bool(input));
        const std::string bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        const auto raw=disk::unpack(bytes);CHECK(raw.status==disk::Status::Valid);
        Story upgraded;CHECK(disk::StoryCodec{}.decode(raw.body,upgraded)==disk::Status::Valid);reload(upgraded);
        for(int lot=0;lot<int(upgraded.buildings.size());++lot)
            CHECK(upgraded.presentAt(lot)+upgraded.enRouteAt(lot)==upgraded.handsAt(lot));
        for(const auto& resident:upgraded.residents)if(upgraded.workerLot(resident.id)>=0 && resident.journeyElapsed<resident.journeyDuration)
            CHECK(!upgraded.residentWorking(resident.id));
    }
    std::printf("PASS %d shift yield checks: arrival, paid presence, food demand, boundary forecasts, freeze, enlistment and migration.\n",checks);
}
