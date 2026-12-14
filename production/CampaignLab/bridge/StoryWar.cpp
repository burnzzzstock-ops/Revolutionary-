#include "Bridge.h"
#include <iostream>
#include <cassert>
using namespace game;
int main() {
    auto source = completed();
    Bridge initial;
    assert(initial.begin(source));
    const auto &s = initial.story;
    std::cout << "Alder Brook: " << s.town.food << " food " << s.town.timber << " timber " << s.town.funds
              << " pounds. Support " << s.support << " personal " << initial.war.personalIds.size()
              << " independent " << s.find(2)->name << " " << initial.war.companies[0].people << " loyalty "
              << s.find(2)->loyalty << "\n";
    assert(s.support + 4 == initial.war.regions[0].support && initial.war.companies[0].requestSerial == 1);
    assert(initial.war.personalIds.size() == 18 && initial.war.companies[0].people == 7);
    assert(s.save() == source);
    auto bytes = initial.save();
    Bridge current;
    assert(current.resume(bytes));
    assert(!current.begin(rev::Story{}.save()) && current.save() == bytes);
    rev::Story legacy;
    assert(disk::StoryCodec{}.decode(disk::unpack(bytes).body, legacy) == disk::Status::Unsupported);
    for (size_t i = 0; i < bytes.size(); i += 101) {
        auto bad = bytes;
        bad[i] ^= 1;
        assert(!current.resume(bad) && current.save() == bytes);
    }
    for (int test = 0; test < 6; ++test) {
        auto bad = current.war;
        if (test == 0)
            bad.companies[0].people = 5000;
        if (test == 1)
            bad.personalIds.pop_back();
        if (test == 2)
            bad.legacyBoundary.clear();
        if (test == 3)
            bad.companies[0].requestSerial = 0;
        if (test == 4)
            bad.companies.clear();
        if (test == 5)
            bad.lastEncounter = 999;
        assert(!current.resume(disk::pack(1, std::string(tag) + bad.save())) && current.save() == bytes);
    }
    assert(!current.war.encounter(1, 0, true) && current.save() == bytes);
    assert(!current.send(0, {s.town.food + 1, 0, 0}, 1) && current.save() == bytes);
    assert(current.send(1, {10, 1, 1}, 1));
    auto sent = current.save();
    assert(!current.send(1, {10, 1, 1}, 1) && current.save() == sent);
    assert(current.resume(sent) && current.story.town.food == s.town.food - 10 &&
           current.story.town.funds == s.town.funds - 1 && current.story.town.timber == s.town.timber - 1 &&
           current.war.shipments.size() == 1);
    int without = 0;
    for (int i = 0; i < 128; ++i) {
        using namespace rev;
        Story a;
        assert(a.build(Kind::Farm) && a.choose(0, i & 1) && a.recruit(i & 64) && a.choose(1, i >> 1 & 1) &&
               a.choose(2, i >> 2 & 1));
        a.step(haul::Leg);
        assert(a.choose(3, i >> 3 & 1));
        a.step(a.hold);
        assert(a.order(Crossing) && a.defend());
        a.step(45 * Hz);
        assert(a.choose(4, i >> 4 & 1) && a.choose(5, i >> 5 & 1));
        assert(current.begin(disk::pack(17, disk::unpack(a.save()).body)) &&
               current.story.save() == a.save());
        without += current.war.companies.empty();
        assert(current.resume(current.save()) && current.story.save() == a.save());
        assert(current.send(2, {10, 0, 0}, 1) && current.resume(current.save()) &&
               current.story.town.food == a.town.food - 10);
    }
    assert(without == 64);
    std::cout << "128 chapter paths loaded and debited, 64 without a general\n";
    for (int active : {1, 0}) {
        Bridge b = initial;
        auto &c = b.war;
        while (c.outcome == w::Outcome::Ongoing) {
            if (active) {
                for (int i = 1; i < 7; ++i)
                    assert(c.setPolicy(i, c.month < 4 ? w::Policy::Investment : w::Policy::Relief));
                assert(c.setPolicy(0, w::Policy::Relief));
                if (c.month % 4 == 0 && b.story.town.food >= 40 && b.story.town.funds >= 20)
                    assert(b.send(0, {40, 0, 20}, c.lastShipment + 1));
            }
            auto before = b.save();
            assert(c.advance(w::MonthSeconds, true) && before == b.save());
            assert(c.advance(w::MonthSeconds));
            auto after = b.save();
            assert(!after.empty());
            Bridge replay;
            assert(replay.resume(before) && replay.war.advance(w::MonthSeconds) && replay.save() == after);
            assert(b.resume(after));
        }
        assert(c.outcome == (active ? w::Outcome::Independence : w::Outcome::CrownVictory));
        assert(!b.send(0, {1, 0, 0}, c.lastShipment + 1));
        std::cout << (active ? "Independence" : "Crown victory") << " " << c.calendarMonth() << "/"
                  << c.year() << " at month " << c.month << ", food left " << b.story.town.food
                  << ", funds " << b.story.town.funds << "\n";
    }
    std::cout << "PASS StoryWar\n";
}
