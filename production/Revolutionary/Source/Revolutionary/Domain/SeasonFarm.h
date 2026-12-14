#pragma once
#include "FarmPlan.h"
#include "MillTrade.h"
#include <array>
#include <locale>
#include <sstream>

namespace rev::regionalfarm {
constexpr int BuildTicks = 60 * Hz, SeedFood = 2, Capacity = 48, CartCapacity = 12;
struct State {
    int site = -1, stage = 0, crew = 0, elapsed = 0, lastTick = -1, started = -1, boughtMonth = 0,
        month = 0;
    int sownYear = -1, harvestYear = -1, growth = 0, monthCrew = 0;
    int crewTick = -1, completedTick = -1, haulTick = -1, arrivedTick = -1;
    bool monthFed = true;
    int planted = 0, harvested = 0;
    std::array<int, 9> yields{};
    int bin = 0, produced = 0, collected = 0, seeds = 0, cart = 0, transit = 0, depot = 0;
    bool active() const { return site >= 0; }
    Point center() const { return {double(site), -13}; }
};
inline int calendar(int month) { return 1 + (4 + month) % 12; }
inline int year(int month) { return 1775 + (4 + month) / 12; }
inline int duration(const State &s) {
    return plan(s.site).valid ? plan(s.site).deliveryTicks + BuildTicks : 0;
}
inline int constructionTicks(const State &s) { return duration(s); }
inline int bits(int value) {
    int n = 0;
    for (; value; value >>= 1)
        n += value & 1;
    return n;
}
inline int latest(int mask) {
    int result = -1;
    for (int i = 0; i < 9; ++i)
        if (mask & (1 << i))
            result = 1775 + i;
    return result;
}
inline bool valid(const State &s, int ticks) {
    if (ticks < 0 || ticks > 2000000000)
        return false;
    if (!s.active())
        return s.site == -1 && s.stage == 0 && s.crew == 0 && s.elapsed == 0 && s.lastTick == -1 &&
               s.started == -1 && s.boughtMonth == 0 && s.month == 0 && s.sownYear == -1 &&
               s.harvestYear == -1 && !s.growth && !s.monthCrew && s.monthFed && !s.planted &&
               !s.harvested && s.crewTick == -1 && s.completedTick == -1 && s.haulTick == -1 &&
               s.arrivedTick == -1 && s.yields == std::array<int, 9>{} && !s.bin && !s.produced &&
               !s.collected && !s.seeds && !s.cart && !s.transit && !s.depot;
    if (!plan(s.site).valid || s.stage < 0 || s.stage > 2 || s.crew < 0 ||
        s.crew > economy::plan(Kind::Farm).jobs || s.started < 0 || s.started > s.lastTick ||
        s.lastTick > ticks || s.boughtMonth < 0 || s.boughtMonth > s.month || s.month > 96 ||
        s.elapsed < 0 || s.elapsed > duration(s) || s.monthCrew < 0 || s.monthCrew > s.crew ||
        s.growth < 0 || s.growth > 9 || s.planted < 0 || s.planted > 511 || s.harvested < 0 ||
        s.harvested > 511 || (s.harvested & ~s.planted) || s.seeds != 2 * bits(s.planted) ||
        s.sownYear != latest(s.planted) || s.harvestYear != latest(s.harvested))
        return false;
    if (s.bin < 0 || s.bin > Capacity || s.depot < 0 || s.depot > Capacity || s.transit < 0 ||
        s.transit > CartCapacity || s.cart < 0 || s.cart > plan(s.site).deliveryTicks ||
        (s.cart > 0) != (s.transit > 0) || s.bin + s.depot + s.transit > Capacity || s.collected < 0 ||
        s.collected > 324 || s.produced < 0 || s.produced > 324 ||
        s.produced != s.bin + s.depot + s.transit + s.collected)
        return false;
    int sum = 0;
    const int current = year(s.month), cal = calendar(s.month);
    for (int i = 0; i < 9; ++i) {
        const int y = 1775 + i, bit = 1 << i;
        const bool planted = (s.planted & bit) != 0, harvested = (s.harvested & bit) != 0;
        if (s.yields[i] < 0 || s.yields[i] > 36 || s.yields[i] % 4 || (!harvested && s.yields[i]) ||
            (planted && (y < year(s.boughtMonth) || y > current)) ||
            (planted && y == year(s.boughtMonth) && calendar(s.boughtMonth) > 5) ||
            (harvested && (y > current || (y == current && cal < 9))) ||
            (planted && (y < current || (y == current && cal >= 9)) && !harvested))
            return false;
        sum += s.yields[i];
    }
    if (sum != s.produced)
        return false;
    const int summers = std::clamp(cal - 6, 0, 3);
    if (s.growth > 3 * summers || ((s.sownYear != current || cal >= 9) && s.growth))
        return false;
    if (s.elapsed > s.lastTick - s.started || s.crewTick > s.lastTick || s.completedTick > s.lastTick ||
        s.haulTick > s.lastTick || s.arrivedTick > s.lastTick)
        return false;
    if (s.stage == 0 && (s.elapsed || s.crew || s.monthCrew || s.crewTick != -1))
        return false;
    if (s.stage > 0 && (s.crewTick < s.started))
        return false;
    if (s.stage < 2 && (s.completedTick != -1 || s.haulTick != -1 || s.arrivedTick != -1))
        return false;
    if (s.stage == 2 && (s.completedTick < s.started + duration(s) || s.crewTick < s.completedTick))
        return false;
    if (s.haulTick == -1
            ? (s.cart || s.arrivedTick != -1)
            : (s.haulTick < s.completedTick ||
               (s.cart ? s.arrivedTick != -1 : s.arrivedTick < s.haulTick + plan(s.site).deliveryTicks)))
        return false;
    if (s.stage == 1 && (s.elapsed >= duration(s) || s.crew != 2 || s.monthCrew))
        return false;
    if (s.stage == 2 && s.elapsed != duration(s))
        return false;
    if (s.stage < 2 && (s.planted || s.harvested || s.growth || s.bin || s.produced || s.collected ||
                        s.cart || s.transit || s.depot))
        return false;
    if (s.cart && s.monthCrew > 2)
        return false;
    return true;
}
inline bool valid(const State &s, const milltrade::State &m, int ticks) {
    return valid(s, ticks) && milltrade::valid(m, ticks) && (!s.active() || s.stage == 0 || m.active()) &&
           (!s.active() || !m.active() || s.lastTick == m.lastTick);
}
inline std::string access(const State &s, const Village &v, bool home, bool blocked) {
    if (!valid(s, v.ticks))
        return "The farm ledger is not current.";
    return milltrade::access(v, home, blocked);
}
inline std::string purchaseProblem(const State &s, const Village &v, int site, int month = 0,
                                   bool blocked = false) {
    const auto reason = access(s, v, true, blocked);
    if (!reason.empty())
        return reason;
    if (s.active())
        return "The regional farm is already reserved.";
    if (month < 0 || month > 96 || !plan(site).valid)
        return "Choose a surveyed Mill Hollow parcel.";
    const auto p = economy::plan(Kind::Farm);
    if (!economy::affordable(v.town, {0, p.timber, p.funds, 0, 0}))
        return "Reserve 35 timber and 20 funds in the home store.";
    return {};
}
inline bool purchase(State &s, Village &v, int site, int month = 0, bool blocked = false) {
    if (!purchaseProblem(s, v, site, month, blocked).empty())
        return false;
    State next;
    next.site = site;
    next.started = next.lastTick = v.ticks;
    next.boughtMonth = next.month = month;
    if (!valid(next, v.ticks))
        return false;
    const auto p = economy::plan(Kind::Farm);
    v.town.timber -= p.timber;
    v.town.funds -= p.funds;
    s = next;
    return true;
}
inline bool deliver(State &s, const Village &v, bool blocked = false) {
    if (!access(s, v, false, blocked).empty() || !s.active() || s.stage != 0 || s.lastTick != v.ticks)
        return false;
    s.stage = 1;
    s.crew = 2;
    s.crewTick = v.ticks;
    return true;
}
// This is the one native Mill tick consumer while the farm is active.
inline bool advance(State &state, milltrade::State &stock, const Village &v, bool blocked = false) {
    if (!valid(state, v.ticks) || !milltrade::valid(stock, v.ticks) || (state.stage > 0 && !stock.active()))
        return false;
    if (!state.active())
        return milltrade::advance(stock, v);
    if (v.paused)
        return state.lastTick == v.ticks && (!stock.active() || stock.lastTick == v.ticks);
    State s = state;
    auto mill = stock;
    const int delta = v.ticks - s.lastTick;
    const bool running = !blocked && v.defense != Defense::Approaching;
    if (s.stage == 1 && running && delta > duration(s) - s.elapsed) {
        if (!milltrade::advanceTo(mill, s.lastTick + duration(s) - s.elapsed, false, false) ||
            !milltrade::advanceTo(mill, v.ticks, false, true))
            return false;
    } else if (!milltrade::advance(mill, v, s.crew == 0))
        return false;

    if (!blocked && v.defense != Defense::Approaching) {
        if (s.stage == 1) {
            const int remaining = duration(s) - s.elapsed;
            s.elapsed = std::min(duration(s), s.elapsed + delta);
            if (s.elapsed == duration(s)) {
                s.stage = 2;
                s.crew = 0;
                s.completedTick = s.lastTick + remaining;
                s.crewTick = s.completedTick;
            }
        }
        if (s.cart) {
            const int remaining = s.cart;
            s.cart = std::max(0, s.cart - delta);
            if (!s.cart) {
                s.depot += s.transit;
                s.transit = 0;
                s.arrivedTick = s.lastTick + remaining;
            }
        }
    } else if (s.stage == 2)
        s.monthCrew = 0;
    if (s.stage == 2 && mill.food == 0)
        s.monthFed = false;
    s.lastTick = v.ticks;
    if (!valid(s, v.ticks) || !milltrade::valid(mill, v.ticks))
        return false;
    state = s;
    stock = mill;
    return true;
}
inline bool assign(State &s, int count) {
    if (!valid(s, s.lastTick) || s.stage != 2 || count < 0 || count > economy::plan(Kind::Farm).jobs)
        return false;
    if (s.crew != count)
        s.crewTick = s.lastTick;
    s.crew = count;
    s.monthCrew = std::min(s.monthCrew, count);
    return true;
}
inline std::array<int, 3> workers(const State &s) {
    return {s.crew > 0 ? milltrade::Residents[1].id : 0, s.crew > 1 ? milltrade::Residents[2].id : 0,
            s.crew > 2 && !s.cart ? milltrade::Residents[3].id : 0};
}
inline bool sow(State &s, Village &v, bool blocked = false) {
    if (!valid(s, v.ticks))
        return false;
    const int cal = calendar(s.month), y = year(s.month), bit = 1 << (y - 1775);
    if (!access(s, v, false, blocked).empty() || s.lastTick != v.ticks || s.stage != 2 || !s.crew ||
        cal < 3 || cal > 5 || (s.planted & bit) || v.pack.food < SeedFood)
        return false;
    v.pack.food -= SeedFood;
    s.seeds += SeedFood;
    s.planted |= bit;
    s.sownYear = y;
    s.growth = 0;
    return true;
}
// Close the supplied old month. Staff added during it first count next month.
inline bool season(State &state, const milltrade::State &mill, int nextMonth) {
    if (!valid(state, state.lastTick) || !milltrade::valid(mill, state.lastTick) || !state.active() ||
        nextMonth != state.month + 1 || nextMonth > 96)
        return false;
    State s = state;
    const int cal = calendar(s.month), y = year(s.month);
    if (s.stage == 2 && s.sownYear == y && cal >= 6 && cal <= 8 && s.monthFed && mill.food > 0)
        s.growth += s.monthCrew;
    s.month = nextMonth;
    if (calendar(s.month) == 9 && s.sownYear == year(s.month)) {
        const int bit = 1 << (s.sownYear - 1775),
                  harvest = std::min((Capacity - s.bin - s.transit - s.depot) / 4 * 4, s.growth * 4);
        s.bin += harvest;
        s.produced += harvest;
        s.yields[size_t(s.sownYear - 1775)] = harvest;
        s.harvested |= bit;
        s.harvestYear = s.sownYear;
        s.growth = 0;
    }
    if (calendar(s.month) == 1)
        s.growth = 0;
    s.monthCrew = s.stage == 2 ? std::min(s.crew, s.cart ? 2 : 3) : 0;
    s.monthFed = mill.food > 0;
    if (!valid(s, s.lastTick))
        return false;
    state = s;
    return true;
}
inline bool dispatchHarvest(State &s, int ticks) {
    if (!valid(s, ticks) || s.lastTick != ticks || s.stage != 2 || s.cart || s.bin <= 0)
        return false;
    s.transit = std::min(CartCapacity, s.bin);
    s.bin -= s.transit;
    s.cart = plan(s.site).deliveryTicks;
    s.haulTick = ticks;
    s.arrivedTick = -1;
    s.monthCrew = std::min(s.monthCrew, 2);
    return true;
}
inline bool haulHarvest(State &s, const Village &v, bool blocked = false) {
    return access(s, v, false, blocked).empty() && dispatchHarvest(s, v.ticks);
}
inline int collect(State &s, Village &v, int requested, bool blocked = false) {
    if (!access(s, v, false, blocked).empty() || s.lastTick != v.ticks || s.stage != 2 || requested <= 0)
        return 0;
    const int amount = std::min({requested, s.depot, inventory::PackLimit.food - v.pack.food});
    if (amount <= 0)
        return 0;
    s.depot -= amount;
    s.collected += amount;
    v.pack.food += amount;
    return amount;
}
inline Point cartPosition(const State &s) {
    const auto &p = plan(s.site);
    if (!p.valid)
        return {};
    const double t =
        s.cart ? double(s.cart) / p.deliveryTicks : std::min(1., double(s.elapsed) / p.deliveryTicks);
    return routePosition(p.delivery, t);
}
inline Point cartForward(const State &s) {
    const auto &p = plan(s.site);
    if (!p.valid)
        return {0, -1};
    double t =
        s.cart ? double(s.cart) / p.deliveryTicks : std::min(1., double(s.elapsed) / p.deliveryTicks);
    auto a = routePosition(p.delivery, std::max(0., t - .001)),
         b = routePosition(p.delivery, std::min(1., t + .001));
    double len = std::hypot(b.x - a.x, b.y - a.y);
    const double sign = s.cart ? -1. : 1.;
    return len > 0 ? Point{sign * (b.x - a.x) / len, sign * (b.y - a.y) / len} : Point{0, -1};
}
inline std::string encode(const State &s) {
    if (!valid(s, s.active() ? s.lastTick : 0) || !s.active())
        return {};
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << "FARM 1 " << s.site << ' ' << s.stage << ' ' << s.crew << ' ' << s.elapsed << ' ' << s.lastTick
      << ' ' << s.started << ' ' << s.boughtMonth << ' ' << s.month << ' ' << s.sownYear << ' '
      << s.harvestYear << ' ' << s.growth << ' ' << s.monthCrew << ' ' << int(s.monthFed) << ' '
      << s.planted << ' ' << s.harvested << ' ' << s.crewTick << ' ' << s.completedTick << ' ' << s.haulTick
      << ' ' << s.arrivedTick;
    for (int amount : s.yields)
        o << ' ' << amount;
    o << ' ' << s.bin << ' ' << s.produced << ' ' << s.collected << ' ' << s.seeds << ' ' << s.cart << ' '
      << s.transit << ' ' << s.depot;
    return o.str();
}
inline bool decode(const std::string &bytes, State &out, int ticks) {
    if (bytes.empty()) {
        State s;
        if (!valid(s, ticks))
            return false;
        out = s;
        return true;
    }
    if (bytes.size() > 512)
        return false;
    State s;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    std::string tag;
    int version = 0, fed = 0;
    if (!(in >> tag >> version >> s.site >> s.stage >> s.crew >> s.elapsed >> s.lastTick >> s.started >>
          s.boughtMonth >> s.month >> s.sownYear >> s.harvestYear >> s.growth >> s.monthCrew >> fed >>
          s.planted >> s.harvested >> s.crewTick >> s.completedTick >> s.haulTick >> s.arrivedTick) ||
        tag != "FARM" || version != 1 || fed < 0 || fed > 1)
        return false;
    s.monthFed = fed != 0;
    for (int &amount : s.yields)
        if (!(in >> amount))
            return false;
    if (!(in >> s.bin >> s.produced >> s.collected >> s.seeds >> s.cart >> s.transit >> s.depot) ||
        !valid(s, ticks) || s.lastTick != ticks || encode(s) != bytes)
        return false;
    out = s;
    return true;
}
} // namespace rev::regionalfarm
