#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include "Private/Tests/HarvestSmoke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "RidgeEconomy line %d %s\n", __LINE__, #x);                               \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void move(Story &s, Point p) {
    CHECK(s.order(p));
    for (int i = 0; i < 8000; ++i) {
        s.step();
        if (!s.delay && march::distance(s.band, p) < .02) {
            bool settled = true;
            for (const auto &m : s.people)
                if (company::personal(m) && march::distance(m.pos, s.band) > 40)
                    settled = false;
            if (settled) {
                s.step(4 * Hz);
                return;
            }
        }
    }
    CHECK(false);
}
static void replay(Story &s, const char *name) {
    const auto bytes = s.save();
    CHECK(!bytes.empty());
    std::ofstream file(name, std::ios::binary);
    file << bytes;
    file.close();
    Story copy;
    CHECK(copy.load(bytes));
    CHECK(copy.save() == bytes);
    const auto body = disk::unpack(bytes).body;
    CHECK(disk::StoryCodec{}.decode(body, copy) == disk::Status::Valid);
    CHECK(copy.save() == bytes);
    auto bad = body;
    bad.replace(0, 6, "ALDER8");
    CHECK(disk::StoryCodec{}.decode(bad, copy) == disk::Status::Unsupported);
    CHECK(copy.save() == bytes);
    s = copy;
}
int main() {
    Story base;
    desk::StoryDesk ui;
    CHECK(desk::surveyFarm(base, ui) && desk::startFarm(base, ui) && desk::plantFarm(base, ui) &&
          desk::toAugust(base, ui) && desk::dispatchHarvest(base, ui));
    base.step(base.farm.cart);
    CHECK(base.assignFarm(2));
    move(base, milltrade::HomeSquare);
    CHECK(milltrade::home(base.millBook, base));
    CHECK(milltrade::home(base.millBook, base));
    base.syncWar();
    const auto old = base.save();
    Story legacy;
    CHECK(legacy.load(old) && legacy.save() == old);
    for (int choice = 1; choice <= 3; ++choice) {
        Story s = base;
        const int money = s.town.funds, boards = s.town.timber;
        CHECK(s.prepareRidge());
        CHECK(s.town.funds == money - 12 && s.town.timber == boards - 4 && !s.prepareRidge());
        CHECK(s.setOrders(harvestcontract::Priority::Households));
        move(s, ridge::Gate);
        CHECK(s.ridgeBook.visited && s.ridgeClosed && s.ridgeArrived());
        CHECK(s.chooseRidge(choice));
        CHECK(!s.chooseRidge(choice));
        if (choice == 3) {
            while (s.ridgeBook.timber < 5)
                s.step();
            CHECK(!s.tradeRidge());
        }
        if (choice != 2)
            CHECK(s.repairRidge());
        const int made = s.ridgeBook.madeTimber;
        replay(s, "ridge-working.sav");
        s.paused = true;
        const auto paused = s.save();
        s.step(100);
        CHECK(s.save() == paused);
        s.paused = false;
        for (int i = s.ridgeBook.repair; i < orchardeconomy::Duration; ++i) {
            s.step();
            CHECK(!s.save().empty());
        }
        CHECK(!s.ridgeClosed && s.ridgeBook.madeTimber == made);
        const int before = s.pack.food;
        if (before >= 4) {
            while (s.ridgeBook.food > 20 || s.ridgeBook.timber < 4 || s.ridgeBook.funds < 2)
                s.step();
            const int tradeFood = s.pack.food;
            CHECK(s.tradeRidge());
            CHECK(!s.tradeRidge());
            CHECK(s.pack.food == tradeFood - 4);
        }
        replay(s, "ridge-return-load.sav");
        Story twin = s;
        s.step(180 * Hz);
        twin.step(180 * Hz);
        CHECK(s.save() == twin.save());
        move(s, milltrade::HomeSquare);
        const int town = s.town.timber, credit = s.ridgeBook.exportTimber + s.ridgeBook.importTimber;
        CHECK(s.unloadRidge() && s.town.timber == town + credit && !s.unloadRidge());
        replay(s, "ridge-home.sav");
        CHECK(s.contracts.active());
        std::printf("choice %d local meals %d missed %d returned boards %d\n", choice, s.ridgeBook.eaten,
                    s.ridgeBook.hungry, s.ridgeBook.returnedTimber);
    }
    Story empty = base;
    CHECK(empty.prepareRidge());
    move(empty, ridge::Fork);
    empty.pack.food = 0;
    move(empty, ridge::Gate);
    CHECK(!empty.ridgeBook.visited && !empty.ridgeClosed && !empty.chooseRidge(1) && !empty.repairRidge());
    replay(empty, "ridge-food-shortage.sav");
    move(empty, milltrade::HomeSquare);
    CHECK(milltrade::home(empty.millBook, empty));
    std::printf("PASS RidgeEconomy %d checks\n", checks);
}
