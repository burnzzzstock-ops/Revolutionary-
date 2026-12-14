#include "Domain/Story.h"
#include "Private/Tests/HarvestSmoke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
namespace p = ridgepromise;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "PromiseEconomy %d %s\n", __LINE__, #x);                                  \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void go(Story &s, Point at) {
    CHECK(s.order(at));
    for (int n = 0; n < 10000; ++n) {
        s.step();
        if (!s.delay && march::distance(s.band, at) < .02) {
            s.step(5 * Hz);
            return;
        }
    }
    CHECK(false);
}
static int witness(const Story &g) {
    for (const auto &m : g.people)
        if (company::personal(m) && m.loyalty >= 70)
            return m.id;
    return 0;
}
static void replay(Story &s, const char *file) {
    const auto before = s.save();
    CHECK(!before.empty());
    std::ofstream out(file, std::ios::binary);
    out << before;
    out.close();
    Story copy;
    CHECK(copy.load(before) && copy.save() == before);
    auto bad = disk::unpack(before);
    bad.body.replace(0, 6, "ALDER9");
    CHECK(!copy.load(disk::pack(1, bad.body)) && copy.save() == before);
    auto corrupt = s;
    ++corrupt.promise.supportAward;
    CHECK(corrupt.save().empty());
    s = copy;
}
static void waitStock(Story &s) {
    for (int n = 0; n < 10000 && !p::stocked(s); ++n)
        s.step();
    CHECK(p::stocked(s));
}
int main() {
    Story base;
    desk::StoryDesk ui;
    CHECK(desk::surveyFarm(base, ui) && desk::startFarm(base, ui) && desk::plantFarm(base, ui) &&
          desk::toAugust(base, ui) && desk::dispatchHarvest(base, ui));
    base.step(base.farm.cart);
    go(base, milltrade::HomeSquare);
    CHECK(milltrade::home(base.millBook, base));
    CHECK(base.prepareRidge());
    go(base, ridge::Gate);
    CHECK(!p::open(base.promise, base));
    const auto legacy = base.save();
    Story old;
    CHECK(old.load(legacy) && old.save() == legacy);
    for (int choice = 1; choice <= 3; ++choice) {
        Story g = base;
        CHECK(g.chooseRidge(choice));
        if (choice != 2)
            CHECK(g.repairRidge());
        g.step(orchardeconomy::Duration);
        CHECK(!p::open(g.promise, g));
        while (g.ridgeBook.timber < 4 || g.ridgeBook.funds < 2)
            g.step();
        const int ordinary = g.support;
        CHECK(g.tradeRidge() && g.support == ordinary);
        go(g, milltrade::HomeSquare);
        CHECK(g.unloadRidge());
        milltrade::home(g.millBook, g);
        CHECK(!p::open(g.promise, g));
        go(g, ridge::Gate);
        waitStock(g);
        CHECK(p::open(g.promise, g) && !p::open(g.promise, g));
        const int support = g.support;
        CHECK(p::attempt(g.promise, g));
        if (g.promise.outcome == p::Outcome::Refused) {
            CHECK(!p::attempt(g.promise, g));
            const int id = witness(g), loyalty = g.find(id)->loyalty, funds = g.town.funds;
            const auto pledge = choice == 2 ? p::Pledge::Personal : p::Pledge::Treasury;
            CHECK(p::vouch(g.promise, g, id, pledge));
            CHECK(g.find(id)->loyalty == loyalty - (pledge == p::Pledge::Personal ? 8 : 0) &&
                  g.town.funds == funds - (pledge == p::Pledge::Treasury ? 6 : 0));
            const auto paid = g.save();
            CHECK(!p::vouch(g.promise, g, id, pledge) && g.save() == paid);
            replay(g, "promise-paid.sav");
            CHECK(p::attempt(g.promise, g));
        }
        CHECK(g.promise.outcome == p::Outcome::Delivered && g.support == std::min(100, support + 4));
        const auto done = g.save();
        CHECK(!p::attempt(g.promise, g) && g.save() == done);
        replay(g, "promise-delivered.sav");
        std::printf("choice%d attempts%d support+%d\n", choice, g.promise.attempts, g.promise.supportAward);
        if (choice == 3) {
            Story seed = g;
            seed.promise = {};
            waitStock(seed);
            CHECK(p::open(seed.promise, seed) && p::attempt(seed.promise, seed) &&
                  seed.promise.outcome == p::Outcome::Refused);
            int general = 0, forceId = 0;
            for (const auto &f : seed.forces) {
                const auto *m = seed.find(f.strategy.leader);
                if (m && m->health > 0 && m->loyalty >= 60) {
                    general = m->id;
                    forceId = f.leader;
                    break;
                }
            }
            CHECK(general > 0);
            for (bool consent : {false, true}) {
                Story test = seed;
                int living = 0;
                for (const auto &m : test.people)
                    if (m.force == forceId && m.health > 0)
                        ++living;
                for (auto &f : test.forces)
                    if (f.leader == forceId) {
                        if (consent) {
                            const int need = std::max(0, living + 5 - f.stores.food);
                            CHECK(test.town.food >= need);
                            test.town.food -= need;
                            f.stores.food += need;
                        } else
                            f.stores.food = 0;
                    }
                test.syncWar();
                CHECK(p::vouch(test.promise, test, general, p::Pledge::General));
                CHECK((test.promise.generalReply == int(generals::Reply::Agreed)) == consent);
                CHECK(!p::vouch(test.promise, test, general, p::Pledge::General));
                if (!consent) {
                    CHECK(test.promise.pledge == p::Pledge::None);
                    CHECK(p::vouch(test.promise, test, witness(test), p::Pledge::Treasury));
                }
                replay(test, consent ? "promise-general-yes.sav" : "promise-general-fallback.sav");
                CHECK(p::attempt(test.promise, test) && test.promise.outcome == p::Outcome::Delivered);
                CHECK(!p::attempt(test.promise, test));
            }
            Story poorFunds = seed;
            poorFunds.town.funds = 0;
            poorFunds.syncWar();
            const auto noMoney = poorFunds.save();
            CHECK(!p::vouch(poorFunds.promise, poorFunds, witness(poorFunds), p::Pledge::Treasury) &&
                  poorFunds.save() == noMoney);
            Story hungry = seed;
            hungry.step(600 * Hz);
            go(hungry, milltrade::HomeSquare);
            CHECK(milltrade::home(hungry.millBook, hungry));
            go(hungry, ridge::Gate);
            waitStock(hungry);
            CHECK(p::vouch(hungry.promise, hungry, witness(hungry), p::Pledge::Personal));
            CHECK(p::attempt(hungry.promise, hungry) && hungry.promise.outcome == p::Outcome::Refused &&
                  hungry.promise.attempts == 2);
            CHECK(!p::vouch(hungry.promise, hungry, witness(hungry), p::Pledge::Treasury) &&
                  !p::attempt(hungry.promise, hungry));
            replay(hungry, "promise-terminal-refusal.sav");
            Story scarce = seed;
            scarce.promise = {};
            CHECK(p::open(scarce.promise, scarce));
            scarce.pack.food = 0;
            const auto before = scarce.save();
            CHECK(!p::attempt(scarce.promise, scarce) && scarce.promise.attempts == 0 &&
                  scarce.save() == before);
            CHECK(p::decline(scarce.promise) && !p::decline(scarce.promise));
            replay(scarce, "promise-declined.sav");
        }
    }
    std::printf("PASS PromiseEconomy %d checks\n", checks);
}
