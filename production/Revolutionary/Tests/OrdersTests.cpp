#include "Domain/Story.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
namespace c = harvestcontract;
namespace f = regionalfarm;
static int checks = 0, replays = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "OrdersTests line%d %s\n", __LINE__, #x);                                 \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void step(Story &g, int n = 1) {
    for (int i = 0; i < n; ++i) {
        g.step();
        CHECK(g.validOrders() && g.validFarm() && g.validWar());
    }
}
static void travel(Story &s, Point p) {
    CHECK(s.order(p));
    for (int i = 0; i < 3000 && !milltrade::assembled(s, p); ++i)
        step(s);
    CHECK(milltrade::assembled(s, p));
}
static void replay(Story &s) {
    auto data = s.save();
    CHECK(!data.empty());
    Story t;
    CHECK(t.load(data) && t.save() == data);
    s = std::move(t);
    ++replays;
}
static Story harvest() {
    Story s;
    CHECK(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(true) && s.choose(1, 0) && s.choose(2, 0));
    step(s, haul::Leg);
    CHECK(s.choose(3, 0));
    step(s, s.hold);
    CHECK(s.order(Crossing) && s.defend());
    step(s, 45 * Hz);
    CHECK(s.defense == Defense::Won && s.choose(4, 0) && s.choose(5, 0, 2) && s.letter() && s.beginWar());
    CHECK(s.fund(2, false));
    travel(s, milltrade::HomeSquare);
    CHECK(milltrade::home(s.millBook, s));
    s.syncWar();
    CHECK(f::purchase(s.farm, s, 216, s.war.month));
    s.syncWar();
    travel(s, mill::Square);
    CHECK(f::deliver(s.farm, s));
    while (s.farm.stage != 2)
        step(s);
    CHECK(milltrade::exchange(s.millBook, s));
    CHECK(s.assignFarm(3) && f::sow(s.farm, s));
    s.syncWar();
    s.paused = true;
    for (int i = 0; i < 4; ++i)
        CHECK(s.warMonth());
    s.paused = false;
    CHECK(s.farm.bin == 36);
    return s;
}
static int delivered(const Story &s, c::Target t) {
    int n = 0;
    for (const auto &r : s.contracts.receipts)
        if (r.target == t && r.status == c::Status::Delivered)
            n += c::payload(r);
    return n;
}
int main() {
    const auto base = harvest();
    {
        auto g = base;
        const auto old = g.save();
        CHECK(g.setOrders(c::Priority::Off) && g.save() == old);
        CHECK(g.setOrders(c::Priority::Home));
        CHECK(g.farm.crew == 2 && g.message.find("third") != std::string::npos);
        CHECK(!g.assignFarm(3) && !g.haulFarm() && !g.collectFarm());
        step(g);
        CHECK(g.contracts.fieldApproach > 0);
        const auto ticks = g.ticks, approach = g.contracts.fieldApproach;
        g.paused = true;
        g.step(300);
        CHECK(g.ticks == ticks && g.contracts.fieldApproach == approach);
        g.paused = false;
        replay(g);
        CHECK(g.setOrders(c::Priority::Off));
        while (g.contracts.fieldApproach || g.farm.cart)
            step(g);
        CHECK(g.farm.depot == 12 && g.contracts.receipts.empty());
        CHECK(g.assignFarm(3));
        replay(g);
        std::puts("OFF finishes the empty field approach and loaded pickup, then releases Thomas");
    }
    {
        auto g = base, control = base;
        CHECK(g.setOrders(c::Priority::Home));
        const int initialFunds = g.town.funds;
        for (int i = 0; i < 16000; ++i) {
            step(g);
            step(control);
            if (i == 500 || i == 5000)
                replay(g);
        }
        const int home = delivered(g, c::Target::Home), mill = delivered(g, c::Target::Households);
        int ration = 0;
        for (auto r : g.contracts.receipts)
            ration += r.ration;
        CHECK(home > 0 && mill >= 8 && g.millBook.donatedFood == mill);
        CHECK(g.millBook.hungry < control.millBook.hungry);
        CHECK(g.farm.produced == g.farm.bin + g.farm.depot + g.farm.transit + g.farm.collected);
        CHECK(g.farm.collected == home + mill + ration);
        CHECK(g.town.food - control.town.food == home);
        CHECK(initialFunds > 0);
        replay(g);
        std::printf(
            "Automatic harvest36 -> home%d Mill%d rations%d remainder%d, actual hunger %d versus %d\n",
            home, mill, ration, g.farm.depot, g.millBook.hungry, control.millBook.hungry);
    }
    {
        auto g = base;
        CHECK(g.setOrders(c::Priority::Independent, 2));
        bool outbound = false;
        for (int i = 0; i < 12000 && !outbound; ++i) {
            step(g);
            for (auto r : g.contracts.receipts)
                outbound =
                    outbound || (r.target == c::Target::Independent && r.status == c::Status::Outbound);
        }
        CHECK(outbound);
        for (auto &p : g.people)
            if (p.id == 2)
                p.loyalty = 10;
        g.syncWar();
        int sent = 0;
        for (int i = 0; i < 12000; ++i)
            step(g);
        for (auto r : g.contracts.receipts)
            if (r.target == c::Target::Independent) {
                ++sent;
                CHECK(r.status == c::Status::Returned);
            }
        CHECK(sent == 1 && g.contracts.refused && c::toGeneral(g.contracts, 1775, 2) == 0);
        replay(g);
        std::puts("Named general refusal returns cargo and suspends repeated paid offers");
    }
    {
        auto g = base;
        CHECK(g.setOrders(c::Priority::Home));
        while (g.contracts.receipts.empty())
            step(g);
        const int left = g.contracts.receipts.back().remaining;
        g.blocked = true;
        step(g, 400);
        CHECK(g.contracts.receipts.back().remaining == left);
        replay(g);
        g.blocked = false;
        CHECK(g.setOrders(c::Priority::Off));
        while (g.ordersBusy())
            step(g);
        const auto n = g.contracts.receipts.size();
        step(g, 300);
        CHECK(g.contracts.receipts.size() == n && g.assignFarm(3));
        replay(g);
    }
    {
        auto g = base;
        CHECK(g.setOrders(c::Priority::Independent, 2));
        while (g.contracts.receipts.empty() || g.contracts.receipts.back().target != c::Target::Independent)
            step(g);
        CHECK(company::setHealth(g, 2, 0));
        g.syncWar();
        step(g, Hz);
        CHECK(g.forces[0].strategy.leader != 2);
        replay(g);
        step(g, 2 * c::RoadTicks + 2);
        CHECK(g.contracts.refused);
        CHECK(g.setOrders(c::Priority::Independent, g.forces[0].strategy.leader));
        replay(g);
    }
    {
        auto g = base;
        g.town.funds = 0;
        g.syncWar();
        CHECK(g.setOrders(c::Priority::Home));
        g.blocked = true;
        const auto before = g.farm.collected;
        step(g, 100);
        CHECK(g.contracts.receipts.empty() && g.farm.collected == before);
    }
    std::printf("PASS OrdersTests %d checks %d replays\n", checks, replays);
}
