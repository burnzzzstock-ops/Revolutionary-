#include "Domain/SeasonFarm.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
namespace f = regionalfarm;
static int checks = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "Farm line%d %s\n", __LINE__, #x);                                        \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void tick(Village &v, milltrade::State &m, f::State &s) {
    v.step();
    CHECK(f::advance(s, m, v));
}
static void regressions();
int main() {
    int accepted = 0;
    for (int x = 196; x <= 244; ++x)
        for (int y = -18; y <= 18; ++y) {
            const auto p = f::survey({double(x), double(y)});
            if (p.valid) {
                ++accepted;
                std::printf("site %d %d crops%zu delivery%.2fs\n", x, y, p.layout.crowns.size(),
                            p.deliveryTicks / double(Hz));
                for (const auto &crown : p.layout.crowns)
                    CHECK(crown.y < -3.3);
            }
        }
    CHECK(accepted >= 2);
    for (int crew : {0, 1, 3}) {
        Village v;
        milltrade::State m;
        f::State s;
        CHECK(milltrade::home(m, v));
        const auto timber = v.town.timber, money = v.town.funds;
        CHECK(f::purchase(s, v, 216));
        CHECK(v.town.timber == timber - 35 && v.town.funds == money - 20);
        CHECK(!f::purchase(s, v, 217));
        CHECK(v.order(mill::Square));
        for (int n = 0; n < 2400 && !milltrade::assembled(v, mill::Square); ++n)
            tick(v, m, s);
        CHECK(f::deliver(s, v));
        CHECK(f::workers(s)[0] == 20002 && f::workers(s)[1] == 20003);
        const int boards = m.timberMade;
        while (s.stage != 2)
            tick(v, m, s);
        CHECK(m.timberMade == boards);
        CHECK(!f::deliver(s, v));
        CHECK(milltrade::exchange(m, v));
        CHECK(f::assign(s, crew));
        const int pack = v.pack.food;
        const bool seeded = f::sow(s, v);
        CHECK(seeded == (crew > 0));
        CHECK(v.pack.food == pack - (crew ? 2 : 0));
        for (int month = 1; month <= 4; ++month) {
            CHECK(f::season(s, m, month));
            CHECK(!f::season(s, m, month));
            f::State copy;
            CHECK(f::decode(f::encode(s), copy, v.ticks));
            CHECK(f::encode(copy) == f::encode(s));
            s = copy;
        }
        CHECK(s.bin == crew * 12);
        CHECK(f::season(s, m, 5));
        CHECK(s.bin == crew * 12);
        for (int month = 6; month <= 9; ++month)
            CHECK(f::season(s, m, month));
        CHECK(s.bin == crew * 12);
        CHECK(!f::sow(s, v));
        CHECK(f::collect(s, v, 4) == 0);
        if (crew) {
            CHECK(f::haulHarvest(s, v));
            CHECK(!f::haulHarvest(s, v));
            CHECK(f::collect(s, v, 4) == 0);
            f::State hauling;
            CHECK(f::decode(f::encode(s), hauling, v.ticks));
            s = hauling;
            while (s.cart)
                tick(v, m, s);
        }
        const int food = v.pack.food;
        CHECK(f::collect(s, v, 4) == std::min(4, crew * 12));
        CHECK(v.pack.food == food + std::min(4, crew * 12));
        CHECK(s.produced == s.collected + s.bin + s.transit + s.depot);
        const auto frozen = f::encode(s);
        v.paused = true;
        v.step(200);
        CHECK(f::advance(s, m, v) && f::encode(s) == frozen);
        v.paused = false;
        // Complete the already-paid return, then a crop-funded four-food delivery uses the native Mill
        // ledger.
        CHECK(v.order(milltrade::HomeSquare));
        for (int n = 0; n < 2400 && !milltrade::assembled(v, milltrade::HomeSquare); ++n)
            tick(v, m, s);
        CHECK(milltrade::home(m, v));
        CHECK(v.order(mill::Square));
        for (int n = 0; n < 2400 && !milltrade::assembled(v, mill::Square); ++n)
            tick(v, m, s);
        const int before = m.food;
        if (crew) {
            CHECK(milltrade::exchange(m, v));
            CHECK(m.food == before + 4 && m.trades == 2);
        }
        CHECK(milltrade::valid(m, v.ticks));
        auto bad = s;
        ++bad.bin;
        CHECK(!f::valid(bad, v.ticks));
        std::printf("crew%d harvest%d collected%d lost timber production during build, pack-to-Mill "
                    "handoff verified\n",
                    crew, s.produced, s.collected);
    }
    regressions();
    std::printf("PASS SeasonalFarm %d checks\n", checks);
}

static void regressions() {
    Village v;
    milltrade::State m;
    f::State s;
    CHECK(f::encode(s).empty());
    f::State empty;
    CHECK(f::decode("", empty, 0));
    empty.growth = 1;
    CHECK(!f::valid(empty, 0));
    CHECK(milltrade::home(m, v));
    CHECK(f::purchase(s, v, 217));
    CHECK(v.order(mill::Square));
    for (int i = 0; i < 2400 && !milltrade::assembled(v, mill::Square); ++i)
        tick(v, m, s);
    CHECK(f::deliver(s, v));
    const auto construction = s;
    // A blocked build preserves its two reserved names and opportunity cost.
    const int boards = m.timberMade;
    for (int i = 0; i < 40 * Hz; ++i) {
        v.step();
        CHECK(f::advance(s, m, v, true));
    }
    CHECK(s.elapsed == 0 && s.crew == 2 && m.timberMade == boards);
    CHECK(!f::assign(s, 0));
    CHECK(!f::haulHarvest(s, v));
    CHECK(!f::sow(s, v));
    // Both batched and per-tick advancement release Gideon at the exact completion tick.
    Village many = v;
    auto multi = s;
    auto market = m;
    const int span = f::duration(s) + 20 * Hz;
    many.step(span);
    CHECK(f::advance(multi, market, many));
    for (int i = 0; i < span; ++i)
        tick(v, m, s);
    if (f::encode(multi) != f::encode(s))
        std::fprintf(stderr, "batch %s\nsteps %s\n", f::encode(multi).c_str(), f::encode(s).c_str());
    CHECK(f::encode(multi) == f::encode(s));
    CHECK(milltrade::encode(market) == milltrade::encode(m));
    CHECK(s.completedTick >= construction.started + f::duration(s) + 40 * Hz);
    CHECK(f::assign(s, 3));
    CHECK(f::sow(s, v));
    CHECK(!f::sow(s, v));
    CHECK(milltrade::exchange(m, v));
    CHECK(f::season(s, m, 1));
    // Releasing and readding on the last June instant cannot recover that month's labor.
    CHECK(f::assign(s, 0));
    CHECK(f::assign(s, 3));
    CHECK(f::season(s, m, 2));
    CHECK(s.growth == 0);
    CHECK(f::season(s, m, 3));
    CHECK(s.growth == 3);
    CHECK(f::season(s, m, 4));
    CHECK(s.produced == 24);
    const auto bytes = f::encode(s);
    f::State copy;
    CHECK(f::decode(bytes, copy, v.ticks));
    CHECK(f::valid(copy, m, v.ticks));
    CHECK(!f::decode(bytes + " ", copy, v.ticks));
    CHECK(f::encode(copy) == bytes);
    CHECK(!f::decode(bytes, copy, v.ticks + 1));
    for (int field = 0; field < 14; ++field) {
        auto bad = s;
        switch (field) {
        case 0:
            bad.site = 220;
            break;
        case 1:
            bad.crew = 4;
            break;
        case 2:
            bad.stage = 1;
            break;
        case 3:
            bad.elapsed = 0;
            break;
        case 4:
            ++bad.bin;
            break;
        case 5:
            ++bad.produced;
            break;
        case 6:
            bad.harvested = 0;
            break;
        case 7:
            bad.seeds = 0;
            break;
        case 8:
            bad.month = 0;
            break;
        case 9:
            bad.cart = 1;
            break;
        case 10:
            bad.monthCrew = 4;
            break;
        case 11:
            bad.yields[0] = 28;
            break;
        case 12:
            bad.completedTick = -1;
            break;
        case 13:
            bad.arrivedTick = 0;
            break;
        }
        CHECK(!f::valid(bad, v.ticks));
        CHECK(f::encode(bad).empty());
    }
    CHECK(!f::haulHarvest(s, v, true));
    CHECK(f::haulHarvest(s, v));
    CHECK(f::workers(s)[2] == 0);
    const auto load = s;
    const auto pos = f::cartPosition(s);
    CHECK(std::hypot(pos.x - f::plan(s.site).delivery.back().x, pos.y + 13) < 1e-9);
    v.paused = true;
    v.step(200);
    CHECK(f::advance(s, m, v));
    CHECK(f::encode(s) == f::encode(load));
    v.paused = false;
    for (int i = 0; i < 20; ++i) {
        v.step();
        CHECK(f::advance(s, m, v, true));
    }
    CHECK(s.cart == load.cart);
    while (s.cart)
        tick(v, m, s);
    CHECK(s.depot == 12 && s.arrivedTick > s.haulTick);
    CHECK(f::collect(s, v, 1000000) == std::min(12, inventory::PackLimit.food - v.pack.food + 12));
    CHECK(f::collect(s, v, 1) == 0);
    // Unknown, future, noncanonical and hostile byte streams are rejected atomically.
    for (const std::string &bad :
         std::array<std::string, 4>{"FARM 2", "FARM 1 -1", std::string(513, 'x'), bytes + "\n"}) {
        auto keep = s;
        CHECK(!f::decode(bad, keep, v.ticks));
        CHECK(f::encode(keep) == f::encode(s));
    }
    // A late, unfed May does not poison an actually fed June commitment.
    Village starving = v;
    auto hungry = m;
    auto crop = s;
    for (int next = crop.month + 1; next <= 12; ++next)
        CHECK(f::season(crop, hungry, next));
    CHECK(f::calendar(crop.month) == 5);
    while (hungry.food) {
        starving.step();
        CHECK(f::advance(crop, hungry, starving));
    }
    CHECK(!crop.monthFed);
    // Use the real return/load/trade path to replenish the Mill before June.
    CHECK(starving.order(milltrade::HomeSquare));
    for (int i = 0; i < 2400 && !milltrade::assembled(starving, milltrade::HomeSquare); ++i)
        tick(starving, hungry, crop);
    CHECK(milltrade::home(hungry, starving));
    CHECK(milltrade::home(hungry, starving));
    CHECK(starving.order(mill::Square));
    for (int i = 0; i < 2400 && !milltrade::assembled(starving, mill::Square); ++i)
        tick(starving, hungry, crop);
    CHECK(milltrade::exchange(hungry, starving));
    CHECK(f::sow(crop, starving));
    CHECK(f::season(crop, hungry, 13));
    CHECK(crop.monthFed && crop.monthCrew == 3);
    CHECK(f::season(crop, hungry, 14));
    CHECK(crop.growth == 3);
    for (int next = 15; next <= 16; ++next)
        CHECK(f::season(crop, hungry, next));
    CHECK(crop.yields[1] == 36);
}
