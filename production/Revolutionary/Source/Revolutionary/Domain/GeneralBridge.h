#pragma once
#include "Village.h"
#include "GeneralStrategy.h"
#include "Company.h"

namespace rev::generals {
static_assert(Depot.x == 0 && Crossing.x == RoadLength && Depot.y == 0 && Crossing.y == 0);
constexpr Stock Price{2, 0, 12, 1, 6};

inline bool payable(const Stock& town, const Stock& stores) {
    return town.food >= Price.food && town.funds >= Price.funds && town.arms >= Price.arms &&
           town.ammunition >= Price.ammunition && stores.food <= 1000000000 - Price.food &&
           stores.ammunition <= 1000000000 - Price.ammunition;
}

inline bool available(const Village& v, const Member* candidate) {
    if (v.people.size() >= BattleTarget || !candidate || candidate->id != static_cast<int>(v.people.size()) + 1 ||
        candidate->force || candidate->local || candidate->issuedAmmo ||
        candidate->role != Role::Companion || candidate->health < MinHealth ||
        candidate->health > 100 || candidate->loyalty < 0 || candidate->loyalty > 100 ||
        candidate->name.empty()) return false;
    for (const auto& m : v.people) if (m.id == candidate->id) return false;
    return true;
}

inline bool preferred(const Member& a, const Member& b) {
    if ((a.health >= MinHealth) != (b.health >= MinHealth)) return a.health >= MinHealth;
    if (a.loyalty != b.loyalty) return a.loyalty > b.loyalty;
    return a.id < b.id;
}

// The founding member remains in the history even after the force changes leaders.
inline bool linked(const Village& v, const Force& f, const State& s) {
    if (s.force <= 0 || s.leader <= 0 || f.leader != s.force || f.founded < 0 ||
        s.lastTick < f.founded || s.lastTick > v.ticks || (s.lastTick - f.founded) % Hz ||
        f.stores.food < 0 || f.stores.ammunition < 0) return false;
    int founders = 0, leaders = 0;
    for (const auto& m : v.people) {
        if (m.id == s.force && m.force == s.force && m.role == Role::General) ++founders;
        if (m.id == s.leader && m.force == s.force) ++leaders;
    }
    return founders == 1 && leaders == 1;
}

// Call once after Company creates the force, never on reload.
inline bool bindCommission(const Village& v, const Force& f, State& out) {
    State seed{f.leader, f.leader, f.founded};
    if (out.force || f.founded != v.ticks || !linked(v, f, seed)) return false;
    out = seed;
    return true;
}

// Deliver a political request on the campaign thread, including from a paused council.
// No time, movement, hiring or supply transfer occurs here. The next second can override it.
inline Reply deliver(Village& v, int forceId, Request ask, int requiredTrust = Trust) {
    for (auto& f : v.forces) {
        State& s = f.strategy;
        if (s.force != forceId || !linked(v, f, s)) continue;
        int living = 0, ready = 0;
        const auto* leader = v.find(s.leader);
        for (const auto& m : v.people) if (m.force == forceId && m.health > 0) {
            ++living;
            if (m.health >= MinHealth) ++ready;
        }
        if (!leader || (living && !leader->health)) return Reply::None; // election pending
        return respond(s, ask, living, ready, f.stores.food, leader->loyalty,
                       v.blocked || v.defense == Defense::Approaching, requiredTrust);
    }
    return Reply::None;
}

// Run on the campaign thread every Hz simulation ticks since commissioning.
// The caller owns the outside volunteer until Report.joined confirms a transfer.
inline Report advance(Village& v, Force& f, State& s, Request ask = {}, const Member* offer = nullptr) {
    Report r;
    if (v.paused || s.lastTick < 0 || v.ticks < s.lastTick || v.ticks - s.lastTick != Hz ||
        !linked(v, f, s) || ask.serial < 0 || (ask.serial == 0) != (ask.kind == Petition::None) ||
        ask.kind < Petition::None || ask.kind > Petition::PatrolRoad) return r;

    Member* leader = nullptr;
    Member* next = nullptr;
    for (auto& m : v.people) {
        if (m.force != s.force) continue;
        if (m.id == s.leader) leader = &m;
        if (m.health <= 0) continue;
        ++r.living;
        if (m.health >= MinHealth) ++r.ready;
        if (!next || preferred(m, *next)) next = &m;
    }
    if (!leader || r.living > BattleTarget) return r;
    r.advanced = true;
    s.lastTick = v.ticks;
    if (leader->health <= 0 && next) {
        company::recordEvent(*leader, "Command passed to " + next->name + ".");
        // Keep the founder's commission key and record stable.
        company::recordEvent(*next, "Assumed independent command after the loss of " + leader->name + ".");
        s.leader = r.successor = next->id;
        leader = next;
        s.commitment = 0;
    }

    Stock& stores = f.stores;
    if (r.living) {
        s.foodDebt += r.living;
        r.consumed = s.foodDebt / PersonSecondsPerFood;
        if (r.consumed > stores.food) r.consumed = stores.food;
        stores.food -= r.consumed;
        s.foodDebt %= PersonSecondsPerFood;
        if (s.hireClock < MusterSeconds) ++s.hireClock;
    }

    const bool danger = v.blocked || v.defense == Defense::Approaching;
    if (r.living >= SliceRoster || v.people.size() >= BattleTarget) r.hiring = Hire::Full;
    else if (!r.living || danger || v.defense == Defense::Lost) r.hiring = Hire::Unsafe;
    else if (s.hireClock == MusterSeconds) {
        if (!f.funded) r.hiring = Hire::Suspended;
        else if (!payable(v.town, stores)) r.hiring = Hire::Unaffordable;
        else if (!available(v, offer)) r.hiring = Hire::NoCandidate;
    }

    choose(s, r, stores.food, leader->loyalty, danger, ask);
    travel(s, r);
    f.objective = objective(s.mission);
    if (!s.metres && s.hireClock == MusterSeconds && r.hiring == Hire::Waiting &&
        s.mission == Mission::Muster && offer) {
        Member person = *offer;
        person.force = s.force;
        person.pos = Depot;
        company::recordEvent(person, "Enlisted under " + leader->name + " at the depot.");
        v.people.push_back(person); // may invalidate all Member pointers
        v.town.food -= Price.food;
        v.town.funds -= Price.funds;
        v.town.arms -= Price.arms;
        v.town.ammunition -= Price.ammunition;
        stores.food += Price.food;
        stores.ammunition += Price.ammunition;
        r.joined = person.id;
        ++r.living;
        ++r.ready;
        s.hireClock = 0;
        r.hiring = Hire::Joined;
    }
    return r;
}
} // namespace rev::generals
