// Deterministic CPU-only household audit. Run with tools/Test-Households.ps1.
// All saves, including malformed negative controls, stay entirely in memory.
#include "Characters/CastFrame.h"
#include "Domain/Homestead.h"
#include "Domain/Village.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace {
using namespace rev;
int checks = 0;
int actions = 0;
int replays = 0;

void require(bool condition, const char* message, int step = -1) {
    ++checks;
    if (!condition) {
        std::fprintf(stderr, "HouseholdReplay FAIL: %s; step=%d\n", message, step);
        std::exit(1);
    }
}

double distance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

void verify(const Village& village, int step) {
    const std::set<int> ids(village.laborOrder.begin(), village.laborOrder.end());
    require(ids.size() == 136 && *ids.begin() == 1 && *ids.rbegin() == 136,
            "civilian register is not a complete permutation", step);
    require(village.validResidents(), "resident invariant failed", step);
    const auto bytes = village.save();
    Village restored;
    ++replays;
    require(restored.load(bytes) && restored.save() == bytes, "canonical reload failed", step);
    for (const auto& person : village.residents)
        require(distance(village.residentPosition(person.id), restored.residentPosition(person.id)) < 1e-9,
                "reload moved a resident", step);

    std::vector<cast::Figure> frame;
    cast::project(village, frame);
    std::set<int> visible;
    for (const auto& figure : frame)
        require(visible.insert(figure.key).second, "duplicate visible identity", step);
    for (const auto& person : village.residents)
        if (person.member)
            require(!visible.count(cast::CivilBase + person.id), "enlisted civilian still visible", step);
}

template<class Operation>
bool action(Village& village, Operation operation, int step) {
    const auto before = village.save();
    const bool succeeded = operation();
    ++actions;
    if (!succeeded)
        require(village.save() == before, "failed action changed saved state", step);
    verify(village, step);
    return succeeded;
}

Village threeHomes() {
    Village village;
    for (Point plot : {Point{-11, -12}, Point{28, 15}, Point{28, -14}}) {
        require(village.startHouse(plot), "three-home setup failed");
        village.step(home::Duration);
        verify(village, -1);
    }
    return village;
}

void fullJobsAndVolunteers(const Village& base) {
    for (int pass = 0; pass < 2; ++pass) {
        Village village = base;
        for (int j = 0; j < 12; ++j) {
            const int id = village.residents[j].id;
            require(action(village, [&] { return village.assignResident(id, (j + pass) % 4); }, 100 * pass + j),
                    "full job assignment should succeed");
            village.step(17);
        }
        for (int lot = 0; lot < 4; ++lot)
            require(action(village, [&] { return village.setStaffing(lot, 0); }, 210 + lot),
                    "staff release should succeed");
        for (int lot = 3; lot >= 0; --lot)
            require(action(village, [&] {
                return village.setStaffing(lot, economy::plan(village.buildings[lot].kind).jobs);
            }, 220 + lot), "staff restoration should succeed");
        for (int j = 0; j < 12; ++j) {
            const int id = village.residents[j].id;
            require(action(village, [&] { return village.enlistResident(id); }, 240 + j),
                    "funded volunteer should succeed");
        }
    }
}

Village residentFirstInIdleQueue() {
    Village village;
    require(village.startHouse({-11, -12}), "first home failed");
    village.step(home::Duration);
    const int id = village.residents.front().id;
    require(village.assignResident(id, 2), "initial lumber assignment failed");
    require(village.setStaffing(2, village.handsAt(2) - 1), "resident release failed");
    return village;
}

void reliefDuringConstruction() {
    Village village = residentFirstInIdleQueue();
    const int id = village.residents.front().id;
    require(action(village, [&] { return village.reserveHand(village.workerLot(3), Duty::Shelter); }, 300),
            "Jonas could not leave his shift");
    require(action(village, [&] { return village.coverHand(); }, 301), "relief failed");
    require(village.shift.cover == id, "relief did not use the same named resident");
    require(action(village, [&] { return village.startHouse({28, 15}); }, 302), "second build failed");
    village.step(89);
    verify(village, 303);
    require(action(village, [&] { return village.releaseHand(); }, 304), "shift return failed");
    village.step(home::Duration);
    verify(village, 305);
}

void householdBuilder() {
    Village village = residentFirstInIdleQueue();
    const int id = village.residents.front().id;
    require(village.startHouse({28, 15}) && village.site.crew[0] == id,
            "named resident was not selected as builder");
    for (int tick = 0; tick < home::Duration; ++tick) {
        const Point before = village.residentPosition(id);
        require(distance(before, home::crewPosition(village.site, 0)) < 1e-9,
                "resident differs from authoritative builder position", tick);
        village.step();
        if (tick == home::Duration - 1)
            require(distance(before, village.residentPosition(id)) < .061,
                    "builder teleported when construction completed");
        if (tick % 137 == 0 || tick == home::Duration - 1) verify(village, 700 + tick);
    }
}

void mixedActions(const Village& base) {
    std::uint32_t random = 0x173712u;
    Village village = base;
    for (int step = 0; step < 220; ++step) {
        random = random * 1664525u + 1013904223u;
        const int id = village.residents[(random >> 8) % village.residents.size()].id;
        const int lot = (random >> 16) % 4;
        const int marker = 400 + step;
        switch (random % 9) {
        case 0:
            action(village, [&] { return village.assignResident(id, lot); }, marker);
            break;
        case 1:
            action(village, [&] {
                const int target = (random >> 24) % (economy::plan(village.buildings[lot].kind).jobs + 1);
                return village.setStaffing(lot, target);
            }, marker);
            break;
        case 2:
            action(village, [&] { return village.enlistResident(id); }, marker);
            break;
        case 3:
            action(village, [&] { return village.recruit((random & 512) != 0); }, marker);
            break;
        case 4:
            action(village, [&] { return village.build(Kind((random >> 12) % 4)); }, marker);
            break;
        case 5:
            village.step(1 + (random >> 20) % 80);
            verify(village, marker);
            break;
        case 6:
            action(village, [&] {
                return village.shift.away() ? village.releaseHand()
                    : village.reserveHand(village.workerLot(3), Duty::Shelter);
            }, marker);
            break;
        case 7: {
            village.paused = true;
            const auto paused = village.save();
            village.step(60);
            require(village.save() == paused, "pause changed saved state", marker);
            village.paused = false;
            verify(village, marker);
            break;
        }
        default: {
            // A deliberately empty-store copy is a failure control. No resources
            // are injected into the evolving ordinary-play sequence.
            Village poor = village;
            poor.town.food = poor.town.funds = poor.town.arms = poor.town.ammunition = 0;
            require(!action(poor, [&] { return poor.enlistResident(id); }, marker),
                    "empty stores allowed a volunteer");
            break;
        }
        }
    }
}

void malformedJourney(const Village& base) {
    Village altered = base;
    const int id = altered.residents.front().id;
    require(altered.assignResident(id, 2), "negative-control assignment failed");
    auto& person = altered.residents.front();
    const Point destination = person.journey.back();
    person.journey = {person.journey.front(), Point{0, -6}, destination};
    person.journeyElapsed = 0;
    double length = 0;
    for (size_t i = 1; i < person.journey.size(); ++i)
        length += distance(person.journey[i - 1], person.journey[i]);
    person.journeyDuration = int(std::ceil(length * Hz / 1.2));
    Village recipient = base;
    const auto before = recipient.save();
    require(!recipient.load(altered.save()), "path through the depot was accepted", 800);
    require(recipient.save() == before, "rejected save changed its recipient", 801);
}
} // namespace

int main() {
    const Village base = threeHomes();
    require(base.residents.size() == 12, "three homes did not retain twelve residents");
    fullJobsAndVolunteers(base);
    reliefDuringConstruction();
    householdBuilder();
    mixedActions(base);
    malformedJourney(base);
    std::printf("HouseholdReplay PASS: %d checks, %d mutation attempts, %d canonical save replays.\n",
                checks, actions, replays);
    std::puts("This fixed-seed small village suite covers saved journeys and rosters. ShiftYield checks production separately.");
}
