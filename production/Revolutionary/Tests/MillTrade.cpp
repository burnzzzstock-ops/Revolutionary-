#include "Domain/MillTrade.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
namespace trade = rev::milltrade;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "MillTrade line%d %s\n", __LINE__, #x);                                   \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void tick(Village &v, trade::State &s) {
    v.step();
    CHECK(trade::advance(s, v));
    CHECK(trade::valid(s, v.ticks));
}
static void replay(Village &v, trade::State &s) {
    const auto village = v.save(), mill = trade::encode(s);
    CHECK(!village.empty());
    Village copy;
    trade::State state;
    CHECK(copy.load(village) && copy.save() == village && trade::decode(mill, state, copy.ticks));
    CHECK(trade::encode(state) == mill);
    Village next = v;
    auto future = s;
    for (int n = 0; n < 13; ++n) {
        tick(next, future);
        tick(copy, state);
    }
    CHECK(next.save() == copy.save() && trade::encode(future) == trade::encode(state));
    v = std::move(copy);
    s = state;
}
static void travel(Village &v, trade::State &s, Point destination) {
    CHECK(v.order(destination));
    for (int n = 0; n < 2200; ++n) {
        tick(v, s);
        if (n == 500)
            replay(v, s);
        if (!v.delay && inventory::nearby(v.band, destination, .03) && trade::assembled(v, destination))
            return;
    }
    CHECK(false);
}
int main() {
    Village v;
    trade::State s;
    CHECK(trade::encode(s).empty());
    for (int n = 0; n < 100; ++n)
        tick(v, s);
    CHECK(!s.active() && trade::encode(s).empty());
    const auto originalFood = v.town.food, pack = v.pack.food;
    CHECK(trade::home(s, v));
    CHECK(s.active() && v.pack.food == trade::loadTarget(v));
    CHECK(originalFood - v.town.food == v.pack.food - pack && s.loadedFood == v.pack.food - pack);
    CHECK(!trade::home(s, v));
    replay(v, s);
    auto state = trade::encode(s);
    v.paused = true;
    for (int n = 0; n < 100; ++n)
        tick(v, s);
    CHECK(state == trade::encode(s));
    v.paused = false;
    CHECK(!trade::exchange(s, v));
    travel(v, s, mill::Square);
    const int food = v.pack.food, remote = s.food, timber = s.timber, funds = s.funds;
    CHECK(trade::exchange(s, v));
    CHECK(v.pack.food == food - trade::FoodOffer && s.food == remote + trade::FoodOffer &&
          s.timber == timber - trade::ReturnTimber && s.funds == funds - trade::ReturnFunds &&
          s.carrying());
    state = trade::encode(s);
    const auto unchanged = v.save();
    CHECK(!trade::exchange(s, v) && state == trade::encode(s) && unchanged == v.save());
    CHECK(!trade::home(s, v));
    replay(v, s);
    travel(v, s, trade::HomeSquare);
    const int homeTimber = v.town.timber, homeFunds = v.town.funds;
    CHECK(trade::home(s, v));
    CHECK(!s.carrying() && s.returns == 1 && v.town.timber == homeTimber + 12 &&
          v.town.funds == homeFunds + 8);
    CHECK(trade::home(s, v));
    CHECK(s.returns == 1 && v.town.timber == homeTimber + 12 && v.town.funds == homeFunds + 8);
    replay(v, s);
    travel(v, s, mill::Square);
    CHECK(v.control(1));
    CHECK(!trade::exchange(s, v));
    for (int n = 0; n < 200 && !inventory::nearby(v.find(1)->pos, mill::Door, 1.4); ++n) {
        const auto p = v.find(1)->pos;
        const double dx = mill::Door.x - p.x, dy = mill::Door.y - p.y, d = std::hypot(dx, dy);
        CHECK(v.walk({dx / d * .12, dy / d * .12}));
        tick(v, s);
    }
    CHECK(inventory::nearby(v.find(1)->pos, mill::Door, 1.5));
    CHECK(trade::exchange(s, v));
    CHECK(s.trades == 2 && s.carrying());
    replay(v, s);
    CHECK(v.control(0));
    travel(v, s, trade::HomeSquare);
    const auto blocked = trade::encode(s), town = v.save();
    CHECK(!trade::home(s, v, true) && trade::encode(s) == blocked && v.save() == town);
    CHECK(trade::home(s, v));
    CHECK(s.returns == 2);
    replay(v, s);
    std::printf("two real round trips, %d food loaded, %d food traded, %d timber and %d funds returned\n",
                s.loadedFood, 4 * s.trades, 12 * s.returns, 8 * s.returns);
    {
        const auto good = trade::encode(s);
        trade::State restored;
        CHECK(trade::decode(good, restored, v.ticks));
        for (const auto &bad : {good + "\n", good + " 0", std::string("MILL 9 ") + good.substr(7)}) {
            CHECK(!trade::decode(bad, restored, v.ticks));
            CHECK(trade::encode(restored) == good);
        }
        CHECK(!trade::decode(good, restored, v.ticks + 1));
        auto bad = s;
        ++bad.food;
        CHECK(!trade::valid(bad, v.ticks));
        bad = s;
        ++bad.returns;
        CHECK(!trade::valid(bad, v.ticks));
        bad = s;
        ++bad.lastTick;
        CHECK(!trade::valid(bad, v.ticks));
        bad = s;
        bad.eaten = INT_MAX;
        bad.hungry = INT_MAX;
        CHECK(!trade::valid(bad, v.ticks));
    }
    {
        Village clock;
        trade::State settlement;
        CHECK(trade::home(settlement, clock));
        const auto start = settlement;
        auto split = settlement;
        Village parts = clock;
        clock.ticks += 180 * Hz;
        CHECK(trade::advance(settlement, clock));
        for (int n = 0; n < 180 * Hz; ++n) {
            ++parts.ticks;
            CHECK(trade::advance(split, parts));
        }
        CHECK(trade::encode(settlement) == trade::encode(split));
        CHECK(settlement.food == 0 && settlement.eaten == 2 && settlement.hungry == 1);
        const int boards = settlement.timber, money = settlement.funds;
        clock.ticks += 120 * Hz;
        CHECK(trade::advance(settlement, clock));
        CHECK(settlement.timber == boards && settlement.funds == money && settlement.hungry == 3);
        CHECK(settlement.goodwill() < start.goodwill());
        const auto same = trade::encode(settlement);
        CHECK(trade::advance(settlement, clock) && same == trade::encode(settlement));
    }
    for (size_t i = 0; i < trade::Residents.size(); ++i) {
        CHECK(trade::Residents[i].id > 5000);
        for (size_t j = i + 1; j < trade::Residents.size(); ++j)
            CHECK(trade::Residents[i].id != trade::Residents[j].id);
    }
    std::printf("PASS MillTrade %d checks\n", checks);
}
