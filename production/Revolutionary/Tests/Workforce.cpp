#include "Private/Tests/ShiftSmoke.h"
#include "Interface/StoryJournal.h"
#include "Interface/WorkBook.h"
#include <cstdio>
#include <set>
#include <array>
using namespace rev;
namespace {
struct Slots {
    std::array<std::string,2> bytes;
    disk::Record read(int i) const { return bytes[i].empty()?disk::Record{}:disk::unpack(bytes[i]); }
    bool write(int i,const std::string& s) { bytes[i]=s; return true; }
};
}
#define REQUIRE(x) do { ++checks; if(!(x)){std::printf("FAIL %d %s\n",__LINE__,#x); return 1;} } while(false)
int main() {
    int checks=0;
    Story s,base;
    desk::StoryDesk ui;
    REQUIRE(s.workers()==72 && s.idleWorkers()==58 && s.workerAt(0,2)==3);
    std::set<std::string> names;
    for(int id=1;id<=136;++id) REQUIRE(names.insert(s.civilianName(id)).second);
    REQUIRE(s.civilianName(137).empty() && s.civilianName(-1).empty());
    REQUIRE(!s.setStaffing(4,1) && !s.setStaffing(0,4) && !s.setStaffing(-1,2));
    REQUIRE(s.save()==base.save());
    REQUIRE(s.setStaffing(0,2) && s.idleWorkers()==59 && s.nextVolunteer()==3);
    REQUIRE(s.workerAt(1,0)==4 && s.workerAt(2,0)==7 && s.workerAt(3,3)==14);
    s.step(10*Hz); base.step(10*Hz);
    REQUIRE((base.town.food-s.town.food)*1000+base.carry.food-s.carry.food==2200);
    REQUIRE(s.setStaffing(0,3) && s.workerAt(0,2)==3 && s.laborOrder==base.laborOrder);
    s=Story{};
    Slots slots;
    disk::StoryJournal<Slots> journal(slots);
    REQUIRE(journal.save(s)==disk::Result::Saved);
    REQUIRE(desk::shiftSnapshot(s,ui));
    REQUIRE(s.find(25) && s.find(25)->name==s.civilianName(10));
    REQUIRE(s.workerAt(2,3)==3 && s.workers()==71 && s.idleWorkers()==55);
    REQUIRE(s.cargo.food>0 && s.wagon>0 && s.delay>0);
    REQUIRE(journal.save(s)==disk::Result::Saved);
    Story back,previous;
    REQUIRE(journal.restore(previous,true)==disk::Result::Previous && previous.save()==Story{}.save());
    REQUIRE(journal.restore(back)==disk::Result::Loaded && back.save()==s.save());
    REQUIRE(back.workerAt(2,3)==3 && back.nextVolunteer()!=10);
    REQUIRE(back.build(Kind::House) && back.workers()==75);
    for(int k=0;k<back.workers();++k) REQUIRE(back.laborOrder[k]!=10);
    REQUIRE(journal.restore(back)==disk::Result::Loaded);
    desk::StoryDesk replay;
    replay.reset();
    REQUIRE(desk::completeDelivery(s,ui) && desk::completeDelivery(back,replay));
    REQUIRE(s.save()==back.save() && s.officer==1 && s.defense==Defense::Approaching);
    REQUIRE(ui.key(s,"Tab") && replay.key(back,"Tab"));
    s.step(36*Hz);back.step(36*Hz);
    REQUIRE(s.defense==Defense::Won && s.save()==back.save());
    REQUIRE(ui.key(s,"N") && ui.key(s,"1") && ui.key(s,"N") && ui.key(s,"1"));
    REQUIRE(!s.forces.empty() && s.workerAt(2,3)==3 && s.workers()==71);
    REQUIRE(journal.save(s)==disk::Result::Saved && journal.restore(back)==disk::Result::Loaded);
    REQUIRE(back.save()==s.save());
    std::printf("PASS %d workforce checks, named transfer, full chapter and two save generations\n",checks);
}
