// Build with Interface/FieldDesk.cpp and Domain/Village.cpp, separate from other tests.
// This exercises the portable desk and real two-slot codec. The byte store is in
// memory, so it cannot touch a player's files or verify Unreal's slot adapter.
#include "Domain/VillageCodec.h"
#include "Interface/FieldDesk.h"
#include <array>
#include <cstdio>
#include <string>

namespace {
using namespace rev;
using desk::Act;
using disk::Result;
int checks = 0;

#define CHECK(condition) do { \
    ++checks; \
    if (!(condition)) { \
        std::fprintf(stderr,"FAIL DeskJournal.cpp:%d | %s\n",__LINE__,#condition); \
        return false; \
    } \
} while (false)

struct Memory {
    std::array<std::string,2> bytes{};
    bool interrupt = false;
    int unreadable = -1;
    int writes = 0;

    disk::Record read(int slot) const {
        if (slot == unreadable) return {disk::Status::Unreadable,0,{}};
        return bytes[slot].empty() ? disk::Record{} : disk::unpack(bytes[slot]);
    }
    bool write(int slot, const std::string& payload) {
        ++writes;
        bytes[slot] = interrupt ? payload.substr(0,payload.size()/2) : payload;
        // Simulate a store reporting success despite a truncated write.
        return true;
    }
};

// The host holds the game clock in the ledger and resets transient UI state
// only after a successful restore. Pause and slow motion are campaign state.
struct Session {
    Village village;
    Session(){village.orderedMarch=false;}
    desk::FieldDesk desk;
    bool key(const char* token) { return desk.key(village,token); }
    void step(int ticks) { if (!desk.holdsClock()) village.step(ticks); }
    bool contains(const std::string& text) const {
        const auto frame = desk.paint(village);
        for (const auto& label : frame.items) if (label.text.find(text)!=std::string::npos) return true;
        return false;
    }
    bool click(Act action, int id=0) {
        const auto frame = desk.paint(village);
        for (const auto& b : frame.buttons) {
            if (action!=b.act || (id && id!=b.id) || !b.reason.empty()) continue;
            const desk::Fit fit(3440,1440);
            const auto screen = fit.place(b.box);
            const float x = (screen.x + screen.w*0.5f - fit.left)/fit.scale;
            const float y = (screen.y + screen.h*0.5f - fit.top)/fit.scale;
            return frame.hit(x,y)==&b && desk.click(village,x,y);
        }
        return false;
    }
    Result save(Memory& store) const { return disk::VillageJournal<Memory>(store).save(village); }
    Result load(Memory& store, bool previous=false) {
        const Result r = disk::VillageJournal<Memory>(store).restore(village,previous);
        if (r==Result::Loaded || r==Result::Previous || r==Result::Recovered) desk.reset();
        return r;
    }
};

bool playAndRecover() {
    Memory store;
    Session first;
    auto& v = first.village;
    CHECK(first.load(store)==Result::Empty && !store.writes);
    CHECK(disk::unpack(v.save()).body.find("RV-VILLAGE 3 ")==0);
    CHECK(first.click(Act::Farm) && first.key("R") && first.click(Act::Outside));
    CHECK(v.count()==26 && v.workers()==71 && v.buildings.size()==7 && v.town.funds==226);
    CHECK(first.key("V") && v.priority==1);
    CHECK(first.key("P") && first.desk.holdsClock() && !v.paused);
    CHECK(first.click(Act::Harvest) && v.support==70);
    CHECK(first.click(Act::Select,2) && first.key("I") && first.desk.reviewing());
    CHECK(first.contains("Isaac Ward") && first.contains("Seven people"));
    first.step(300);
    CHECK(!v.ticks && v.cooldown==30*Hz && v.forces.empty());
    const auto unsignedState = v.save();
    CHECK(first.save(store)==Result::Saved && store.read(0).generation==1);
    CHECK(store.read(0).body.find("RV-VILLAGE 4 ")==0); // local muster now persists the worker register
    CHECK(v.find(25) && v.find(25)->name==v.civilianName(v.laborOrder.back()));
    CHECK(first.load(store)==Result::Loaded && !first.desk.holdsClock() && !first.desk.reviewing());
    CHECK(!first.key("Enter") && v.save()==unsignedState); // no stale confirmation

    CHECK(first.key("P") && first.click(Act::Select,2) && first.key("I") && first.click(Act::Sign));
    CHECK(v.forces.size()==1 && v.count()==19 && v.workers()==71 && v.town.funds==139);
    CHECK(v.find(2) && v.find(2)->force==2 && v.officerId(Role::Sergeant)==0);
    CHECK(first.click(Act::Fund,2) && !v.forces[0].funded);
    CHECK(first.click(Act::Select,9) && first.key("G") && v.officerId(Role::Sergeant)==9);
    CHECK(first.key("Esc") && !first.desk.holdsClock());
    CHECK(first.click(Act::Defend));
    first.step(4*Hz+3);
    CHECK(v.wagon>0 && v.cargo.food>0 && v.cargo.ammunition>0);
    CHECK(first.key("Space") && first.key("Z") && first.click(Act::CrossingOrder));
    CHECK(first.key("Q") && v.officer==9 && v.delay>0 && v.paused && v.slow);
    CHECK(first.contains(v.find(9)->name) && first.contains("Order in transit"));
    const auto midRaid = v.save();
    CHECK(first.save(store)==Result::Saved && store.read(1).generation==2);
    CHECK(first.load(store,true)==Result::Previous && v.save()==unsignedState && v.forces.empty());

    Session resumed;
    auto& r = resumed.village;
    CHECK(resumed.load(store)==Result::Loaded && r.save()==midRaid);
    CHECK(r.officer==9 && r.forces.size()==1 && !r.forces[0].funded && !r.control(2));
    resumed.step(50*Hz);
    CHECK(r.save()==midRaid && resumed.contains("Paused"));
    CHECK(resumed.key("Space") && resumed.key("Z") && r.walk({0.05,0}));
    CHECK(resumed.key("Tab") && !r.officer && !r.paused && !r.slow);
    resumed.step(45*Hz-r.raid);
    CHECK(r.defense==Defense::Won && r.pressure>=60 && !r.delay && r.trips>=1);
    CHECK(r.find(26) && r.find(26)->health<100 && resumed.contains("Crossing held"));
    const auto won = r.save();

    // Interrupt generation 3. The verified generation 2 must remain playable.
    const auto protectedSlot = store.bytes[1];
    store.interrupt = true;
    CHECK(resumed.save(store)==Result::IoError && store.bytes[1]==protectedSlot);
    store.interrupt = false;
    Session retry;
    CHECK(retry.load(store)==Result::Recovered && retry.village.save()==midRaid);
    CHECK(retry.load(store,true)==Result::NoPrevious && retry.village.save()==midRaid);
    CHECK(retry.key("Space") && retry.key("Z") && retry.village.walk({0.05,0}) && retry.key("Tab"));
    // Replay the same interval at single-tick cadence after recovering.
    for (int i=retry.village.raid; i<45*Hz; ++i) retry.step(1);
    CHECK(retry.village.save()==won);
    CHECK(retry.save(store)==Result::Saved && store.read(0).generation==3);
    CHECK(store.bytes[1]==protectedSlot);
    CHECK(first.load(store)==Result::Loaded && v.save()==won && v.find(26)->health==r.find(26)->health);
    CHECK(first.key("P") && first.contains("Resume recruiting funds") && first.contains("Isaac Ward"));
    CHECK(first.click(Act::Fund,2) && first.key("Esc"));
    CHECK(first.key("H"));
    first.step(18*Hz);
    CHECK(first.key("B"));
    first.step(45*Hz);
    CHECK(v.defense==Defense::Lost && v.blocked && first.contains("Road blocked"));
    CHECK(first.save(store)==Result::Saved && store.read(1).generation==4);
    CHECK(retry.load(store)==Result::Loaded && retry.village.blocked);
    CHECK(retry.click(Act::Reopen) && !retry.village.blocked && !retry.contains("Road blocked"));

    store.bytes[1].back() ^= 1;
    CHECK(first.load(store)==Result::Recovered && v.save()==won);
    CHECK(v.forces.size()==1 && !v.forces[0].funded && !v.blocked && !v.control(2));
    return true;
}

bool badRecords() {
    Memory store;
    Session session;
    auto& v = session.village;
    CHECK(session.key("P") && session.key("Down") && session.key("I") && session.key("Enter"));
    CHECK(session.key("Esc") && session.save(store)==Result::Saved);
    const auto valid = v.save();
    // Preserve the envelope checksum but attempt to restore direct control of Ward.
    Village invalid = v;
    invalid.officer = 2;
    CHECK(disk::VillageJournal<Memory>(store).save(invalid)==Result::InvalidState && store.writes==1);
    store.bytes[1] = disk::pack(2,disk::unpack(invalid.save()).body);
    CHECK(store.read(1).status==disk::Status::Valid);
    CHECK(session.load(store)==Result::Recovered && v.save()==valid && !v.officer);
    store.unreadable = 1;
    CHECK(session.load(store)==Result::Recovered && session.save(store)==Result::IoError);
    store.unreadable = -1;

    CHECK(session.key("R") && session.key("P") && session.key("I") && session.desk.reviewing());
    const auto inProgress = v.save();
    store.bytes[1] = disk::pack(2,"RV-VILLAGE 2 future format");
    CHECK(session.load(store)==Result::Unsupported && session.save(store)==Result::Unsupported);
    CHECK(v.save()==inProgress && session.desk.reviewing() && store.writes==1);
    store.bytes[1] = disk::pack(1,disk::unpack(inProgress).body);
    CHECK(session.load(store)==Result::Conflict && session.save(store)==Result::Conflict);
    CHECK(v.save()==inProgress && session.desk.reviewing() && store.writes==1);
    store.bytes[0]="truncated";
    store.bytes[1]="corrupted";
    CHECK(session.load(store)==Result::Corrupt && session.save(store)==Result::Corrupt);
    CHECK(v.save()==inProgress && session.desk.reviewing() && store.writes==1);
    return true;
}
} // namespace

int main() {
    if (!playAndRecover() || !badRecords()) return 1;
    std::printf("PASS FieldDesk + VillageJournal: %d checks, two-slot memory store, "
                "paused raid replay, recovery and safe failures.\n",checks);
    return 0;
}
