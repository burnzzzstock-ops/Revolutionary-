#include "Domain/Homestead.h"
#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static Story householdStart() {
    Story s;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
    CHECK(s.household(6).size()==4 && s.residents.size()==4 && s.workers()==76);return s;
}
static void restore(Story& s) {
    const auto saved=s.save();Story copy;
    CHECK(s.validResidents() && copy.load(saved) && copy.save()==saved);
    disk::StoryCodec codec;Story nested;
    CHECK(codec.decode(codec.encode(s),nested)==disk::Status::Valid && nested.save()==saved);
    s=std::move(copy);
}
static void restore(Village& v) {
    const auto saved=v.save();Village copy;
    CHECK(v.validResidents() && copy.load(saved) && copy.save()==saved);
    disk::VillageCodec codec;Village nested;
    CHECK(codec.decode(codec.encode(v),nested)==disk::Status::Valid && nested.save()==saved);
    v=std::move(copy);
}
static std::string bytes(const char* path) {
    std::ifstream file(path,std::ios::binary);CHECK(bool(file));
    return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}
int main(int argc,char** argv) {
    auto s=householdStart();restore(s);const auto family=s.household(6);
    CHECK(family==std::vector<int>({73,74,75,76}));
    std::set<std::string> names,traits;
    for(int id:family) {
        const auto* r=s.resident(id);CHECK(r && r->age>=18 && r->home==6 && !r->member);
        CHECK(names.insert(r->name).second && !r->family.empty() && !r->relation.empty() && !r->history.empty());
        traits.insert(r->trait);CHECK(s.civilianName(id)==r->name);
    }
    CHECK(traits.size()==4);
    const int displaced=s.workerAt(2,s.handsAt(2)-1),workers=s.workers(),target=s.staffingTarget(2);
    CHECK(s.assignResident(73,2));CHECK(s.workerLot(73)==2 && s.workerLot(displaced)==-1);
    CHECK(s.workers()==workers && s.staffingTarget(2)==target && s.nextVolunteer()==displaced);restore(s);
    CHECK(s.resident(73)->journeyDuration>0 && s.resident(73)->journeyElapsed==0);
    {
        auto altered=s;
        auto& route=altered.residents.front();
        const auto start=route.journey.front(),finish=route.journey.back();
        // Both ends and the recomputed clock are legal, but the path runs
        // straight through the depot. Reject even when both waypoints are clear.
        route.journey={start,{-6.,-6.},{6.,-6.},finish};
        double length=0.;
        for(size_t j=1;j<route.journey.size();++j)
            length+=std::hypot(route.journey[j].x-route.journey[j-1].x,route.journey[j].y-route.journey[j-1].y);
        route.journeyDuration=int(std::ceil(length*Hz/1.2));
        CHECK(!altered.validResidents());
        CHECK(disk::VillageCodec{}.encode(altered).empty());
    }
    auto position=s.residentPosition(73);s.step();auto moved=s.residentPosition(73);
    CHECK(std::hypot(position.x-moved.x,position.y-moved.y)<=1.2/Hz+.000001);
    s.step(7*Hz);restore(s);position=s.residentPosition(73);
    CHECK(s.assignResident(73,0));CHECK(std::hypot(position.x-s.residentPosition(73).x,position.y-s.residentPosition(73).y)<1e-9);restore(s);
    s.paused=true;const auto paused=s.save();s.step(2000);CHECK(s.save()==paused);s.paused=false;
    s.step(s.resident(73)->journeyDuration);CHECK(s.resident(73)->journeyElapsed==s.resident(73)->journeyDuration);restore(s);
    const int source=s.workerLot(73);const int beforeTarget=s.staffingTarget(source),beforeHands=s.handsAt(source);
    const auto town=s.town,pack=s.pack;const auto name=s.resident(73)->name;const auto history=s.resident(73)->history;
    CHECK(s.enlistResident(73));const int member=s.resident(73)->member;CHECK(member>24);
    CHECK(s.town.food==town.food-2 && s.town.funds==town.funds-2 && s.town.arms==town.arms-1 && s.town.ammunition==town.ammunition-6);
    CHECK(s.pack.food==pack.food+2 && s.pack.ammunition==pack.ammunition+6);
    CHECK(s.staffingTarget(source)==beforeTarget-1 && s.handsAt(source)==beforeHands-1 && s.workerLot(73)==-1);
    CHECK(s.find(member)->name==name && s.find(member)->trade==s.resident(73)->trade);
    CHECK(s.find(member)->history.size()>history.size());restore(s);
    const auto enlisted=s.save();CHECK(!s.enlistResident(73) && !s.assignResident(73,1) && s.save()==enlisted);
    CHECK(s.assignResident(74,2));CHECK(s.setStaffing(2,s.staffingTarget(2)-1));
    CHECK(s.nextVolunteer()==74 && s.recruit(true));CHECK(s.resident(74)->member==int(s.people.size()));restore(s);
    auto build=householdStart();CHECK(build.assignResident(73,2));CHECK(build.setStaffing(2,3));
    CHECK(build.nextVolunteer()==73 && build.startHouse({28,15}));
    CHECK(build.site.crew[0]==73 && !build.enlistResident(73) && !build.assignResident(73,0));restore(build);
    build.step(home::Duration-1);const auto returnFrom=build.residentPosition(73);build.step();
    CHECK(build.residents.size()==8 && build.household(7).size()==4);
    CHECK(std::hypot(returnFrom.x-build.residentPosition(73).x,returnFrom.y-build.residentPosition(73).y)<1e-9);restore(build);
    Village relief=householdStart();CHECK(relief.assignResident(73,2) && relief.setStaffing(2,3));
    CHECK(relief.reserveHand(0,Duty::Shelter) && relief.coverHand());
    CHECK(relief.shift.cover==73 && relief.workerLot(73)==0);restore(relief);
    CHECK(relief.releaseHand() && relief.workerLot(73)==-1 && relief.resident(73)->journeyLot==-1);restore(relief);
    auto invalid=relief;std::swap(invalid.residents[0],invalid.residents[1]);CHECK(!invalid.validResidents());
    invalid=relief;invalid.residents[0].journey.back().x+=1;CHECK(!invalid.validResidents());
    for(int i=1;i<argc;++i) {
        const auto legacy=bytes(argv[i]);Story story;Village village;
        if(story.load(legacy)) {CHECK(story.validResidents());const auto save=story.save();Story again;CHECK(again.load(save)&&again.save()==save);}
        else {CHECK(village.load(legacy) && village.validResidents());const auto save=village.save();Village again;CHECK(again.load(save)&&again.save()==save);}
    }
    std::printf("PASS %d household roster checks: four persistent adults, exact shifts, swaps, service, travel and migration.\n",checks);
}
