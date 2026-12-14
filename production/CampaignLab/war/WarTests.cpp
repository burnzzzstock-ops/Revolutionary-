#include "WarCampaign.h"
#include <cstdio>
#include <cstdlib>
using namespace rev::war;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "WarTests line %d: %s\n", __LINE__, #x);                                  \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static Campaign beginning() {
    Campaign c;
    CHECK(c.attachLegacy("ALDER native bytes are retained\n", 0, {1, 2, 3, 4},
                         {{8, 0, 7, 85, 70, -1, 0, true}}));
    return c;
}
static void replay(const Campaign &original) {
    Campaign copy;
    CHECK(copy.load(original.save()));
    CHECK(copy.save() == original.save());
    Campaign a = original;
    CHECK(a.advance(MonthSeconds));
    CHECK(copy.advance(MonthSeconds));
    CHECK(a.save() == copy.save());
}
static Campaign run(bool cooperate) {
    Campaign c = beginning();
    Stock live{2000, 1000, 2000};
    for (int n = 0; n < 96 && c.outcome == Outcome::Ongoing; ++n) {
        for (int i = 0; i < 7; ++i)
            CHECK(c.setPolicy(
                i, cooperate ? (n < 4 ? (i == 0 ? Policy::Sustain : Policy::Investment) : Policy::Relief)
                             : Policy::Sustain));
        if (cooperate && n % 4 == 0)
            CHECK(c.send(live, 0, {40, 0, 20}, c.lastShipment + 1));
        CHECK(c.advance(MonthSeconds));
        CHECK(c.valid());
        replay(c);
    }
    std::printf("choice=%s outcome=%d year=%d month=%d turns=%d homeStock=%d liveFood=%d\n",
                cooperate ? "invest then relief" : "neglect", int(c.outcome), c.year(), c.calendarMonth(),
                c.month, c.regions[0].stores.food, live.food);
    return c;
}
int main() {
    for (int i = 0; i < 7; ++i) {
        Campaign c;
        CHECK(c.attachLegacy("old", i, {1, 2}, {}));
        CHECK(c.valid());
        CHECK(std::string(RegionIds[i]).size() > 0);
    }
    const auto supported = run(true), neglected = run(false);
    CHECK(supported.outcome == Outcome::Independence);
    CHECK(neglected.outcome == Outcome::CrownVictory);
    CHECK(supported.month >= 24 && neglected.month >= 24);
    {
        Campaign c = beginning();
        const auto before = c.save();
        CHECK(c.advance(MonthSeconds, true));
        CHECK(c.save() == before);
        CHECK(!c.advance(-1));
        CHECK(c.save() == before);
    }
    {
        Campaign c = beginning();
        Stock live{100, 50, 60};
        CHECK(c.send(live, 2, {30, 10, 8}, 1));
        CHECK(live.food == 70 && live.timber == 40 && live.funds == 52);
        const auto before = c.save();
        CHECK(!c.send(live, 2, {30, 0, 0}, 1));
        CHECK(c.save() == before && live.food == 70);
        CHECK(!c.send(live, 2, {999, 0, 0}, 2));
        CHECK(c.save() == before);
        CHECK(c.advance(MonthSeconds));
        CHECK(c.shipments.size() == 1 && c.shipments[0].cargo.food == 30);
        replay(c);
        CHECK(c.advance(MonthSeconds));
        CHECK(c.shipments.empty() && c.report.delivered == 1);
        CHECK(c.advance(MonthSeconds));
        CHECK(c.report.delivered == 0);
    }
    {
        Campaign c = beginning();
        Stock live{100, 0, 0};
        CHECK(c.send(live, 2, {30, 0, 0}, 1));
        CHECK(c.encounter(1, 1, false));
        CHECK(c.regions[1].occupied);
        const auto before = c.save();
        CHECK(!c.encounter(1, 1, true));
        CHECK(c.save() == before);
        CHECK(c.advance(3 * MonthSeconds));
        CHECK(c.shipments.size() == 1 && c.shipments[0].remaining == 2 && c.shipments[0].cargo.food == 30);
        CHECK(c.encounter(2, 1, true));
        CHECK(!c.regions[1].occupied);
        CHECK(c.advance(2 * MonthSeconds));
        CHECK(c.shipments.empty());
    }
    {
        Campaign a = beginning(), b = a;
        CHECK(a.petition(8, 0, 1));
        CHECK(!a.petition(8, 0, 1));
        CHECK(a.advance(MonthSeconds));
        CHECK(b.advance(MonthSeconds));
        CHECK(a.companies[0].region == 0 && b.companies[0].region == 1);
        CHECK(a.regions[0].control > b.regions[0].control);
        CHECK(a.companies[0].independent);
        a.companies[0].loyalty = 20;
        CHECK(!a.petition(8, 0, 2));
        CHECK(a.companies[0].request == -1);
    }
    {
        Campaign c = beginning();
        const auto good = c.save();
        CHECK(!c.load(good + "junk"));
        CHECK(c.save() == good);
        auto bad = good;
        bad.replace(0, 9, "REV-WAR 9");
        CHECK(!c.load(bad));
        CHECK(c.save() == good);
        Campaign duplicate;
        CHECK(!duplicate.attachLegacy("old", 0, {1, 1}, {}));
        CHECK(duplicate.legacyBoundary.empty());
        CHECK(!duplicate.attachLegacy("old", 0, {1, 8}, {{8, 0, 7, 60, 70, -1, 0, true}}));
    }
    {
        Campaign c = beginning();
        CHECK(c.advance(MonthSeconds / 2));
        replay(c);
        Campaign d;
        CHECK(d.load(c.save()));
        CHECK(c.advance(MonthSeconds / 2));
        CHECK(d.advance(MonthSeconds / 4));
        CHECK(d.advance(MonthSeconds / 4));
        CHECK(c.save() == d.save());
        CHECK(c.legacyBoundary == "ALDER native bytes are retained\n");
    }

    {
        Campaign c = beginning();
        const auto original = c.save();
        c.outcome = Outcome::Independence;
        CHECK(c.save().empty());
        CHECK(c.load(original));
        Campaign chunk = c;
        CHECK(c.advance(96 * MonthSeconds));
        for (int n = 0; n < 96; ++n)
            CHECK(chunk.advance(MonthSeconds));
        CHECK(c.save() == chunk.save());
        CHECK(c.seconds == 0);
    }
    {
        Campaign c = beginning();
        Stock live{100, 0, 100};
        CHECK(c.send(live, 0, {100, 0, 100}, 1));
        CHECK(!c.setPolicy(0, Policy::Investment));
        const int farms = c.regions[0].farms;
        CHECK(c.advance(MonthSeconds));
        CHECK(c.regions[0].farms == farms);
        CHECK(c.report.producedFood == 6 * 28);
    }

    // Every starting identity remains replayable through a whole campaign under each policy.
    for (int home = 0; home < 7; ++home)
        for (int choice = 0; choice < 3; ++choice) {
            Campaign c;
            CHECK(c.attachLegacy("native", home, {1, 2}, {{8, home, 7, 70, 70, -1, 0, true}}));
            Stock live{500, 200, 500};
            for (int m = 0; m < 96 && c.outcome == Outcome::Ongoing; ++m) {
                for (int i = 0; i < 7; ++i)
                    if (i != home || choice != 2)
                        CHECK(c.setPolicy(i, Policy(choice)));
                if (m % 6 == 0 && live.food >= 30)
                    CHECK(c.send(live, (home + 1) % 7, {30, 0, 5}, c.lastShipment + 1));
                CHECK(c.advance(MonthSeconds));
                CHECK(c.valid());
                replay(c);
            }
            CHECK(c.outcome != Outcome::Ongoing);
            CHECK(c.month >= 24 && c.month <= 96);
        }
    std::printf("PASS WarCampaign %d checks\n", checks);
}
