#include "Domain/Story.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "WarCampaign line %d: %s\n", __LINE__, #x);                               \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static Story chapter(bool independent = true, int fare = 0) {
    Story s;
    CHECK(s.validWar() && !s.beginWar());
    CHECK(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(true) && s.choose(1, 0) && s.choose(2, fare));
    s.step(haul::Leg);
    CHECK(s.choose(3, 0));
    s.step(s.hold);
    CHECK(s.order(Crossing) && s.defend());
    s.step(45 * Hz);
    CHECK(s.defense == Defense::Won && s.choose(4, 0) && s.choose(5, independent ? 0 : 1, 2));
    if (independent)
        CHECK(s.letter());
    CHECK(s.canBeginWar() && s.beginWar() && s.validWar());
    CHECK(s.war.legacyBoundary.empty());
    return s;
}
static void replay(Story &s) {
    const auto bytes = s.save();
    Story copy;
    CHECK(!bytes.empty() && copy.load(bytes) && copy.save() == bytes && copy.validWar());
    s = std::move(copy);
}
static Story strategy(Story s, int shipments) {
    while (s.war.outcome == war::Outcome::Ongoing) {
        const int month = s.war.month;
        for (int i = 0; i < 7; ++i)
            CHECK(s.warPolicy(i, i < 4 ? war::Policy::Relief : war::Policy::Sustain));
        if (month % 4 == 0 && month < 4 * shipments)
            CHECK(s.warSend(0, {40, 0, 20}));
        const auto before = s.Village::save();
        const int ticks = s.ticks;
        const auto stores = s.town;
        s.paused = true;
        CHECK(s.warMonth());
        CHECK(s.ticks == ticks && s.town.food == stores.food && s.town.funds == stores.funds);
        s.paused = false;
        CHECK(s.Village::save() == before);
        CHECK(s.validWar());
        replay(s);
    }
    return s;
}
static std::string envelope(const Story &s, const std::string &regional) {
    return disk::pack(1, std::string(Story::WarTag) + std::to_string(regional.size()) + " " +
                             std::to_string(s.warLastSupport) + " " +
                             std::to_string(int(s.warLastDefense)) + " " + std::to_string(s.warFraction) +
                             "\n" + regional + s.saveChapter());
}
static std::string changedHeader(const Story &s, int field, const std::string &value, int second = -1,
                                 const std::string &other = "") {
    const auto original = s.war.save();
    const auto end = original.find('\n');
    std::istringstream in(original.substr(0, end));
    std::vector<std::string> values;
    std::string item;
    while (in >> item)
        values.push_back(item);
    CHECK(values.size() == 10);
    values[field] = value;
    if (second >= 0)
        values[second] = other;
    std::string header;
    for (const auto &part : values) {
        if (!header.empty())
            header += ' ';
        header += part;
    }
    return envelope(s, header + original.substr(end));
}
int main() {
    const auto start = chapter();
    CHECK(start.town.food == 276 && start.town.funds == 143);
    auto five = strategy(start, 5), six = strategy(start, 6);
    CHECK(five.war.outcome == war::Outcome::CrownVictory && six.war.outcome == war::Outcome::Independence);
    CHECK(five.war.month == 96 && six.war.month == 96 && five.war.regions[0].control == 49 &&
          six.war.regions[0].control == 64);
    CHECK(five.town.food == 76 && six.town.food == 36 && five.town.funds == 43 && six.town.funds == 23);
    CHECK(!six.warMonth() && !six.warSend(0, {1, 0, 0}) && !six.warPolicy(1, war::Policy::Relief));
    replay(six);
    {
        auto s = start;
        CHECK(s.warSend(2, {10, 5, 2}));
        s.blocked = true;
        CHECK(s.warMonth());
        CHECK(s.war.shipments.size() == 1 && s.war.shipments[0].remaining == 2);
        replay(s);
        s.blocked = false;
        CHECK(s.warMonth() && s.warMonth());
        CHECK(s.war.shipments.empty());
        CHECK(s.war.report.delivered == 1);
        CHECK(s.warMonth() && s.war.report.delivered == 0);
    }
    {
        auto s = start;
        const auto before = s.war.save();
        s.paused = true;
        CHECK(s.warAdvanceSeconds(42) && s.war.save() == before);
        s.paused = false;
        CHECK(s.warAdvanceSeconds(12) && s.war.seconds == 12);
        s.war.seconds = int(war::MonthSeconds) - 1;
        CHECK(s.defend());
        s.syncWar();
        const auto blocked = s.war.save();
        CHECK(!s.warAdvanceSeconds(1) && s.war.save() == blocked);
        CHECK(!s.warMonth());
        s.step(45 * Hz);
        s.syncWar();
        CHECK(s.war.lastEncounter == 2 && s.validWar());
        const int event = s.war.lastEncounter;
        s.syncWar();
        CHECK(s.war.lastEncounter == event);
        replay(s);
    }
    {
        auto s = start;
        CHECK(s.council(Policy::Relief));
        const int delta = s.support - start.support;
        s.syncWar();
        CHECK(s.war.regions[0].support == std::clamp(start.war.regions[0].support + delta, 0, 100));
        const int last = s.war.regions[0].support;
        s.syncWar();
        CHECK(last == s.war.regions[0].support);
        CHECK(s.recruit(false));
        s.syncWar();
        CHECK(s.war.personalIds.size() == start.war.personalIds.size() + 1 && s.validWar());
        CHECK(!s.warPetition(1, 0));
        CHECK(s.warPetition(s.war.companies[0].commander, 1));
        replay(s);
    }
    {
        auto s = start;
        auto &force = s.forces.front();
        const int old = force.strategy.leader;
        const auto original = s.war.companies.front();
        for (auto &p : s.people)
            if (p.id == old)
                p.health = 0;
        s.syncWar();
        CHECK(s.war.companies[0].readiness == 0 && s.validWar());
        CHECK(!s.warPetition(old, 0));
        s.step(Hz);
        s.syncWar();
        CHECK(force.strategy.leader != old);
        CHECK(s.war.companies[0].commander == force.strategy.leader &&
              s.war.companies[0].people == original.people - 1 && s.validWar());
        replay(s);
    }
    for (int fare = 0; fare < 2; ++fare) {
        auto s = chapter(false, fare);
        CHECK(s.war.companies.empty() && s.warMonth() && s.war.report.aid == 0);
        replay(s);
    }
    {
        auto s = start;
        const auto good = s.save();
        s.war.lastEncounter = 1000000;
        CHECK(!s.validWar());
        CHECK(s.load(good));
        s.war.companies[0].commander = s.war.personalIds.front();
        CHECK(!s.validWar());
        CHECK(s.load(good));
        s.warLastSupport--;
        CHECK(!s.validWar());
        CHECK(s.load(good));
        s.warLastDefense = Defense::Lost;
        CHECK(!s.validWar());
        war::Campaign c;
        auto before = c.save();
        c.month = 24;
        c.outcome = war::Outcome::Independence;
        CHECK(!c.valid() && c.save().empty());
        CHECK(c.load(before));
        c.month = 96;
        CHECK(!c.valid());
        CHECK(c.load(before));
        c.lastShipment = 1000000;
        CHECK(!c.valid());
        CHECK(c.load(before));
        war::Stock stock{100, 0, 20};
        CHECK(c.send(stock, 1, {10, 0, 0}, 1));
        c.shipments.front().remaining = 2;
        CHECK(!c.valid());
    }
    {
        auto s = start;
        const auto before = s.save();
        for (const auto &bad : {changedHeader(s, 8, "1000000"), changedHeader(s, 3, "24", 9, "1"),
                                changedHeader(s, 3, "96"), changedHeader(s, 7, "1000000")}) {
            CHECK(disk::unpack(bad).status == disk::Status::Valid);
            CHECK(!s.load(bad) && s.save() == before);
        }
        CHECK(s.warSend(2, {10, 5, 2}));
        const auto safe = s.save();
        auto regional = s.war.save();
        const auto tail = regional.rfind("1 0 2 2 10 5 2\n");
        CHECK(tail != std::string::npos);
        regional.replace(tail, std::string("1 0 2 2 10 5 2\n").size(), "1 3 2 2 10 5 2\n");
        const auto bad = envelope(s, regional);
        CHECK(disk::unpack(bad).status == disk::Status::Valid);
        CHECK(!s.load(bad) && s.save() == safe);
    }
    std::printf("PASS WarCampaign %d checks. Five consignments lose at 49 control. Six win at 64.\n",
                checks);
}
