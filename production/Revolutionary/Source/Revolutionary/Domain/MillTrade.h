#pragma once
#include "Village.h"
#include "Inventory.h"
#include "MillRoad.h"
#include <algorithm>
#include <array>
#include <climits>
#include <locale>
#include <sstream>
#include <string>

namespace rev::milltrade {
inline constexpr Point HomeSquare{12, 0}, HomeDoor{12.5, -5.5};
constexpr int FoodOffer = 4, ReturnTimber = 12, ReturnFunds = 8, Cooldown = 120 * Hz;
constexpr int FoodPeriod = 60 * Hz, TimberPeriod = 10 * Hz, FundsPeriod = 15 * Hz;
constexpr int SeedFood = 2, SeedTimber = 24, SeedFunds = 16, FoodCap = 24, TimberCap = 48, FundsCap = 32;
struct Profile {
    int id;
    const char *name;
    const char *job;
    const char *trait;
};
inline constexpr std::array<Profile, 4> Residents = {{{20001, "Ruth Bell", "storekeeper", "patient"},
                                                      {20002, "Gideon Hale", "sawyer", "steadfast"},
                                                      {20003, "Mercy Bell", "miller", "generous"},
                                                      {20004, "Thomas Voss", "carter", "careful"}}};
struct State {
    int started = -1, lastTick = -1, lastTrade = -1;
    int food = SeedFood, timber = SeedTimber, funds = SeedFunds;
    int trades = 0, returns = 0, loadCount = 0, loadedFood = 0;
    int eaten = 0, hungry = 0, timberMade = 0, fundsMade = 0;
    int donatedFood = 0;
    bool active() const { return started >= 0; }
    bool carrying() const { return trades > returns; }
    int goodwill() const { return std::clamp(45 + 5 * trades - 2 * hungry, 0, 100); }
};
inline bool valid(const State &s, int nativeTicks) {
    if (nativeTicks < 0 || nativeTicks > 2000000000)
        return false;
    if (!s.active())
        return s.started == -1 && s.lastTick == -1 && s.lastTrade == -1 && s.food == SeedFood &&
               s.timber == SeedTimber && s.funds == SeedFunds && !s.trades && !s.returns && !s.loadCount &&
               !s.loadedFood && !s.eaten && !s.hungry && !s.timberMade && !s.fundsMade && !s.donatedFood;
    if (s.started > nativeTicks || s.lastTick < s.started || s.lastTick > nativeTicks ||
        s.lastTrade > s.lastTick || s.food < 0 || s.food > FoodCap || s.timber < 0 ||
        s.timber > TimberCap || s.funds < 0 || s.funds > FundsCap || s.trades < 0 || s.returns < 0 ||
        s.returns > s.trades || s.trades - s.returns > 1 || s.loadCount < 0 || s.loadedFood < 0 ||
        s.eaten < 0 || s.hungry < 0 || s.timberMade < 0 || s.fundsMade < 0 || s.donatedFood < 0 ||
        s.donatedFood > 324)
        return false;
    const int elapsed = s.lastTick - s.started;
    if (s.trades > 1 + elapsed / Cooldown ||
        static_cast<long long>(s.eaten) + s.hungry != elapsed / FoodPeriod ||
        s.timberMade > elapsed / TimberPeriod || s.fundsMade > elapsed / FundsPeriod ||
        (s.trades == 0 ? s.lastTrade != -1 : s.lastTrade < s.started) ||
        (s.trades > 0 && s.lastTrade - s.started < (s.trades - 1) * Cooldown) ||
        s.loadedFood < s.loadCount ||
        static_cast<long long>(s.loadedFood) >
            static_cast<long long>(s.loadCount) * inventory::PackLimit.food ||
        (!s.trades && !s.loadCount))
        return false;
    return s.food == SeedFood + FoodOffer * s.trades + s.donatedFood - s.eaten &&
           s.timber == SeedTimber + s.timberMade - ReturnTimber * s.trades &&
           s.funds == SeedFunds + s.fundsMade - ReturnFunds * s.trades;
}
// Native elapsed ticks only. Repeating the same tick is inert. Default legacy state stays empty.
inline bool advanceTo(State &state, int nativeTicks, bool paused, bool sawyerAvailable = true) {
    if (!valid(state, nativeTicks))
        return false;
    if (!state.active() || nativeTicks == state.lastTick)
        return true;
    if (paused)
        return false;
    State s = state;
    int at = s.lastTick;
    while (at < nativeTicks) {
        const int age = at - s.started;
        const int nextFood = FoodPeriod - age % FoodPeriod, nextTimber = TimberPeriod - age % TimberPeriod,
                  nextFunds = FundsPeriod - age % FundsPeriod;
        const int step = std::min({nativeTicks - at, nextFood, nextTimber, nextFunds});
        at += step;
        const int now = at - s.started;
        if (now % FoodPeriod == 0) {
            if (s.food) {
                --s.food;
                ++s.eaten;
            } else
                ++s.hungry;
        }
        if (sawyerAvailable && s.food > 0 && now % TimberPeriod == 0 && s.timber < TimberCap) {
            ++s.timber;
            ++s.timberMade;
        }
        if (s.food > 0 && now % FundsPeriod == 0 && s.funds < FundsCap) {
            ++s.funds;
            ++s.fundsMade;
        }
    }
    s.lastTick = nativeTicks;
    if (!valid(s, nativeTicks))
        return false;
    state = s;
    return true;
}
inline bool advance(State &state, const Village &v, bool sawyerAvailable = true) {
    return advanceTo(state, v.ticks, v.paused, sawyerAvailable);
}
inline int loadTarget(const Village &v) {
    return std::clamp(v.count() * 2 + FoodOffer, 24, inventory::PackLimit.food);
}
inline bool assembled(const Village &v, Point square) {
    if (v.delay || !inventory::nearby(v.band, square, 4) || !inventory::nearby(v.destination, square, 4))
        return false;
    int living = 0, present = 0;
    bool leader = false;
    for (const auto &p : v.people)
        if (inventory::personal(p)) {
            ++living;
            if (inventory::nearby(p.pos, v.band, 35))
                ++present;
            if (p.role == Role::Lieutenant || p.role == Role::Sergeant) {
                const Point door = square.x == HomeSquare.x ? HomeDoor : mill::Door;
                if (inventory::nearby(p.pos, square, 4) ||
                    (p.id == v.officer && inventory::nearby(p.pos, door, 1.5)))
                    leader = true;
            }
        }
    return living > 0 && present * 4 >= living * 3 && leader;
}
inline std::string access(const Village &v, bool atHome, bool occupied) {
    if (occupied)
        return "Recover Alder Brook before trading again.";
    if (v.defense == Defense::Approaching)
        return "Finish the live crossing encounter before trading.";
    if (!inventory::valid(v) || v.town.food < 0 || v.town.timber < 0 || v.town.funds < 0 ||
        v.town.food > 1000000000 || v.town.timber > 1000000000 || v.town.funds > 1000000000)
        return "The inventory is not ready for exchange.";
    const Point square = atHome ? HomeSquare : mill::Square, door = atHome ? HomeDoor : mill::Door;
    if (v.delay)
        return "Wait for the company to receive its travel order.";
    if (!inventory::nearby(v.band, square, 4) || !inventory::nearby(v.destination, square, 4))
        return atHome ? "Recall the company to the home receiving square."
                      : "Bring the company to Mill Hollow square.";
    int living = 0, present = 0;
    bool office = false;
    for (const auto &p : v.people)
        if (inventory::personal(p)) {
            ++living;
            if (inventory::nearby(p.pos, v.band, 35))
                ++present;
            office = office || p.role == Role::Lieutenant || p.role == Role::Sergeant;
        }
    if (!office)
        return "Appoint a living lieutenant or sergeant in the company book.";
    if (!living || present * 4 < living * 3)
        return "Wait for the company to assemble around its receiving square.";
    if (v.officer) {
        const auto *p = v.find(v.officer);
        if (!p || !inventory::personal(*p) || p->health <= 0 ||
            (p->role != Role::Lieutenant && p->role != Role::Sergeant))
            return "An available lieutenant or sergeant must receive the goods.";
        if (!inventory::nearby(p->pos, door, 1.5))
            return atHome ? "Walk your officer to the home receiving desk."
                          : "Walk your officer to Ruth Bell's store door.";
    } else if (!assembled(v, square)) {
        return "Let a serving lieutenant or sergeant reach the receiving square.";
    }
    return {};
}
inline std::string problem(const State &state, const Village &v, bool atHome, bool occupied = false) {
    State s = state;
    if (!advance(s, v))
        return "The trade ledger needs its current native clock.";
    const auto reason = access(v, atHome, occupied);
    if (!reason.empty())
        return reason;
    if (atHome) {
        if (s.carrying()) {
            if (v.town.timber > 1000000000 - ReturnTimber || v.town.funds > 1000000000 - ReturnFunds)
                return "Make room in the home store before unloading.";
            return {};
        }
        if (v.pack.food >= loadTarget(v))
            return "The company already carries enough food for the road.";
        if (v.town.food <= 0)
            return "The village store has no food to load.";
        return {};
    }
    if (s.carrying())
        return "Return Ruth's timber and funds to Alder Brook before taking another load.";
    if (s.trades && v.ticks - s.lastTrade < Cooldown)
        return "The next return load is ready in " +
               std::to_string((Cooldown - v.ticks + s.lastTrade + Hz - 1) / Hz) + " seconds.";
    if (v.pack.food < FoodOffer)
        return "Carry four food from Alder Brook to supply Mill Hollow.";
    if (s.food > FoodCap - FoodOffer)
        return "Mill Hollow's food store is full. Give its households time to use their provisions.";
    if (s.timber < ReturnTimber || s.funds < ReturnFunds)
        return "The Mill Hollow crew is still preparing the next return load.";
    return {};
}
inline void activate(State &s, int ticks) {
    if (!s.active())
        s.started = s.lastTick = ticks;
}
inline bool exchange(State &state, Village &v, bool occupied = false) {
    if (!problem(state, v, false, occupied).empty())
        return false;
    State s = state;
    if (!advance(s, v))
        return false;
    activate(s, v.ticks);
    s.food += FoodOffer;
    s.timber -= ReturnTimber;
    s.funds -= ReturnFunds;
    ++s.trades;
    s.lastTrade = v.ticks;
    if (!valid(s, v.ticks))
        return false;
    v.pack.food -= FoodOffer;
    state = s;
    v.message = "Ruth Bell received four food. Carry twelve timber and eight funds back to Alder Brook.";
    return true;
}
inline bool home(State &state, Village &v, bool occupied = false) {
    if (!problem(state, v, true, occupied).empty())
        return false;
    State s = state;
    if (!advance(s, v))
        return false;
    activate(s, v.ticks);
    if (s.carrying()) {
        ++s.returns;
        if (!valid(s, v.ticks))
            return false;
        v.town.timber += ReturnTimber;
        v.town.funds += ReturnFunds;
        v.message =
            "Twelve timber and eight funds unloaded. Use the desk again to provision the next journey.";
    } else {
        const int amount = std::min(loadTarget(v) - v.pack.food, v.town.food);
        if (amount <= 0 || s.loadedFood > INT_MAX - amount || s.loadCount == INT_MAX)
            return false;
        ++s.loadCount;
        s.loadedFood += amount;
        if (!valid(s, v.ticks))
            return false;
        v.town.food -= amount;
        v.pack.food += amount;
        v.message = std::to_string(amount) + " food loaded from the village store into the company pack.";
    }
    state = s;
    return true;
}
inline bool donate(State &state, int amount, int ticks) {
    if (!state.active() || !valid(state, ticks) || amount <= 0 || amount > FoodCap - state.food ||
        state.donatedFood > 324 - amount)
        return false;
    state.food += amount;
    state.donatedFood += amount;
    return true;
}
inline std::string encode(const State &s) {
    if (!valid(s, s.active() ? s.lastTick : 0) || !s.active())
        return {};
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "MILL " << (s.donatedFood ? 2 : 1) << ' ' << s.started << ' ' << s.lastTick << ' ' << s.lastTrade
        << ' ' << s.food << ' ' << s.timber << ' ' << s.funds << ' ' << s.trades << ' ' << s.returns << ' '
        << s.loadCount << ' ' << s.loadedFood << ' ' << s.eaten << ' ' << s.hungry << ' ' << s.timberMade
        << ' ' << s.fundsMade;
    if (s.donatedFood)
        out << ' ' << s.donatedFood;
    return out.str();
}
inline bool decode(const std::string &bytes, State &out, int nativeTicks) {
    if (bytes.empty()) {
        State s;
        if (!valid(s, nativeTicks))
            return false;
        out = s;
        return true;
    }
    if (bytes.size() > 256)
        return false;
    State s;
    std::string tag;
    int version = 0;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    if (!(in >> tag >> version >> s.started >> s.lastTick >> s.lastTrade >> s.food >> s.timber >> s.funds >>
          s.trades >> s.returns >> s.loadCount >> s.loadedFood >> s.eaten >> s.hungry >> s.timberMade >>
          s.fundsMade) ||
        tag != "MILL" || (version != 1 && version != 2))
        return false;
    if (version == 2 && (!(in >> s.donatedFood) || s.donatedFood <= 0))
        return false;
    if (!valid(s, nativeTicks) || s.lastTick != nativeTicks || encode(s) != bytes)
        return false;
    out = s;
    return true;
}
} // namespace rev::milltrade
