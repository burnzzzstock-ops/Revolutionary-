#pragma once

#include "Village.h"
#include "Inventory.h"
#include <algorithm>
#include <array>
#include <limits>
#include <unordered_set>
#include <utility>

// C++17 rules. Village owns all state. Keep IDs across calls, never vector addresses.
namespace rev::company {
static_assert(BandCap == 100);
constexpr int MinTrust = 60;
constexpr int PartySize = 7;
constexpr Stock Grant{28, 0, 57, 0, 42};

inline bool fieldOffice(Role role) {
    return role == Role::Lieutenant || role == Role::Sergeant;
}

inline bool personal(const Member& person) {
    return person.id > 0 && person.force == 0 && person.health > 0 &&
           (person.role == Role::Companion || fieldOffice(person.role));
}

inline int activeCount(const Village& v) {
    return static_cast<int>(std::count_if(v.people.begin(), v.people.end(), personal));
}

// Subtract from the original census only. Local deaths already count as lost residents.
inline int unavailableLocals(const Village& v) {
    return static_cast<int>(std::count_if(v.people.begin(), v.people.end(),
        [](const Member& person) { return person.local; }));
}

inline int office(const Village& v, Role role) {
    if (!fieldOffice(role)) return 0;
    for (const auto& person : v.people)
        if (personal(person) && person.role == role) return person.id;
    return 0;
}

inline bool canPossess(const Village& v, int id) {
    if (id <= 0) return false;
    const Member* candidate = nullptr;
    for (const auto& person : v.people) {
        if (person.id != id) continue;
        if (candidate || !personal(person) || !fieldOffice(person.role)) return false;
        candidate = &person;
    }
    return candidate != nullptr;
}

inline void refreshControl(Village& v) {
    if (v.officer && !canPossess(v, v.officer)) v.officer = 0;
}

inline bool control(Village& v, int id) {
    if (id && !canPossess(v, id)) return false;
    v.officer = id;
    return true;
}

// Validate identities and force ownership before a roster mutation or save adoption.
// Force membership persists after death, so surviving forces keep their founding key.
inline bool validRoster(const Village& v) {
    if(!inventory::valid(v)) return false;
    std::unordered_set<int> ids, forces, generals;
    int lieutenants = 0, sergeants = 0, active = 0;
    for (const auto& f : v.forces)
        if (f.leader <= 0 || !forces.insert(f.leader).second) return false;
    for (const auto& m : v.people) {
        if (m.id <= 0 || !ids.insert(m.id).second || m.health < 0 || m.health > 100 ||
            m.loyalty < 0 || m.loyalty > 100) return false;
        if (m.role != Role::Companion && !fieldOffice(m.role) && m.role != Role::General)
            return false;
        if (m.force != 0 && (!forces.count(m.force) || fieldOffice(m.role))) return false;
        if (m.role == Role::General) {
            if (m.force != m.id) return false;
            generals.insert(m.id);
        }
        if (!personal(m)) continue;
        if (++active > BandCap) return false;
        if (m.role == Role::Lieutenant && ++lieutenants > 1) return false;
        if (m.role == Role::Sergeant && ++sergeants > 1) return false;
    }
    return generals == forces && (!v.officer || canPossess(v, v.officer));
}

inline Member* serving(Village& v, int id) {
    for (auto& person : v.people)
        if (person.id == id && personal(person)) return &person;
    return nullptr;
}

// Numeric suffix of Godot patriot_NNNNN. Retain fallen and departed records.
inline int nextId(const Village& v) {
    int last = 0;
    for (const auto& m : v.people) if (m.id > last) last = m.id;
    return last == (std::numeric_limits<int>::max)() ? 0 : last + 1;
}

// The caller supplies a new ID, never an index in the active roster.
inline Member makeMember(int id, bool local, Point pos) {
    static constexpr const char* First[] = {
        "Samuel","Thomas","William","Caleb","Joseph","Benjamin","Ephraim","Daniel",
        "Josiah","Peter","Henry","Abel","Robert","David","Silas","James","Levi",
        "Jonathan","Nathan","Amos","Matthew","Andrew","Simon","Edward"};
    static constexpr const char* Last[] = {
        "Hale","Brooks","Reed","Carter","Bennett","Parker","Hayes","Turner","Collins",
        "Foster","Webb","Cole","Hughes","Mason","Cooper","Baker","Morris","Ellis",
        "Porter","Cook","Fletcher","Warren","Bishop","Price","Sawyer"};
    static constexpr const char* Trades[] = {
        "farmer","carpenter","smith","merchant","hunter","teamster","miller","sailor"};
    static constexpr const char* Traits[] = {
        "steadfast","ambitious","compassionate","cautious","defiant","pragmatic","generous","disciplined"};
    Member m;
    if (id <= 0) return m;
    const long long n = id - 1;
    m.id = id;
    m.pos = pos;
    m.local = local;
    m.name = std::string(First[n % 24]) + " " + Last[(n * 7 + n / 24) % 25];
    if (n >= 600) m.name += " " + std::to_string(n / 600 + 1);
    m.trade = Trades[(n * 3 + n / 8) % 8];
    m.trait = Traits[(n + n / 8) % 8];
    m.loyalty = static_cast<int>(55 + (n * 9) % 36);
    m.relation = local ? "Village acquaintance" : "Outside volunteer";
    m.history.emplace_back(local ? "Joined the founder's company from local recruitment."
                                 : "Joined the founder's company from outside recruitment.");
    return m;
}

inline bool startCompany(Village& v) {
    if (!v.people.empty() || !v.forces.empty() || v.officer || v.pack.ammunition < 24*12) return false;
    v.people.reserve(BandCap);
    for (int id = 1; id <= 24; ++id) {
        v.people.push_back(makeMember(id, true, v.band));
        v.people.back().issuedAmmo=12;
    }
    auto& son = v.people[0];
    son.name = "Nathaniel Mercer";
    son.trade = "merchant";
    son.trait = "ambitious";
    son.role = Role::Lieutenant;
    son.relation = "Adult son";
    son.loyalty = 92;
    auto& veteran = v.people[1];
    veteran.name = "Isaac Ward";
    veteran.trade = "hunter";
    veteran.trait = "steadfast";
    veteran.role = Role::Sergeant;
    veteran.relation = "Trusted veteran";
    veteran.loyalty = 86;
    return true;
}

// Call once as the entire personal recruiting transaction. The caller supplies
// civilian capacity after excluding all local recruits, including allied forces.
inline bool recruit(Village& v, bool local, int availableWorkers, bool occupied = false) {
    const int price = local ? 2 : 12;
    if (occupied || v.away() || v.people.size() >= 5000 || (local && availableWorkers < 1) || activeCount(v) >= BandCap ||
        v.town.funds < price || v.town.arms < 1 || v.town.food < 2 ||
        v.town.ammunition < 6 || v.pack.food > inventory::PackLimit.food - 2 ||
        v.pack.ammunition > inventory::PackLimit.ammunition - 6 ||
        !validRoster(v)) return false;
    const int id = nextId(v);
    if (!id) return false;
    v.people.push_back(makeMember(id, local, v.band));
    v.people.back().issuedAmmo = 6;
    v.town.funds -= price;
    --v.town.arms;
    v.town.food -= 2;
    v.town.ammunition -= 6;
    v.pack.food += 2;
    v.pack.ammunition += 6;
    return true;
}

// Preserve the first service entry and the 63 latest events, like Village::record.
inline void recordEvent(Member& m, std::string event) {
    if (m.history.size() >= 64) m.history.erase(m.history.begin()+1, m.history.end()-62);
    m.history.push_back(std::move(event));
}

inline bool setHealth(Village& v, int id, int health) {
    if (id <= 0 || health < 0 || health > 100) return false;
    for (auto& m : v.people) {
        if (m.id != id) continue;
        if (!m.health && health) return false;
        if (health == m.health) return true;
        const char* event = health == 0 ? "Fell" : health < m.health ? "Wounded" : "Recovered";
        recordEvent(m, std::string(event) + " at tick " + std::to_string(v.ticks) +
                            " (" + std::to_string(health) + "/100).");
        m.health = health;
        refreshControl(v);
        return true;
    }
    return false;
}

inline bool appoint(Village& v, int id, Role role) {
    if (!fieldOffice(role) || v.defense == Defense::Approaching || !validRoster(v)) return false;
    Member* candidate = serving(v, id);
    if (!candidate) return false;
    if (candidate->role == role) return true;
    if (fieldOffice(candidate->role)) return false;
    if (Member* previous = serving(v, office(v, role))) {
        previous->role = Role::Companion;
        recordEvent(*previous, "Returned to the ranks.");
    }
    candidate->role = role;
    recordEvent(*candidate, role == Role::Lieutenant ?
        "Appointed lieutenant." : "Appointed sergeant.");
    refreshControl(v);
    return true;
}

enum class Refusal { None, Occupied, DefenseActive, InvalidRoster, Ineligible, Trust, Size, Stores, Away };

struct CommissionPreview {
    Refusal reason = Refusal::Ineligible;
    std::array<int, PartySize> ids{}; // Leader first, then companions in muster order.
    bool ready() const { return reason == Refusal::None; }
};

inline CommissionPreview preview(const Village& v, int id, bool occupied = false) {
    if (occupied) return {Refusal::Occupied};
    if (v.away()) return {Refusal::Away};
    if (v.defense == Defense::Approaching) return {Refusal::DefenseActive};
    if (!validRoster(v)) return {Refusal::InvalidRoster};
    const auto leader = std::find_if(v.people.begin(), v.people.end(),
        [id](const Member& m) { return m.id == id && personal(m); });
    if (leader == v.people.end()) return {Refusal::Ineligible};
    if (leader->loyalty < MinTrust) return {Refusal::Trust};

    CommissionPreview plan;
    plan.ids[0] = id;
    int count = 1;
    for (bool officers : {false, true}) {
        for (const auto& person : v.people) {
            if (count == PartySize) break;
            if (personal(person) && person.id != id && fieldOffice(person.role) == officers)
                plan.ids[count++] = person.id;
        }
    }
    if (count != PartySize) return {Refusal::Size};
    plan.reason = (v.town.funds < Grant.funds || v.town.food < Grant.food ||
                   v.town.ammunition < Grant.ammunition) ? Refusal::Stores : Refusal::None;
    return plan;
}

// The preview is never authority. Revalidate even when confirming from a paused HUD.
inline bool commission(Village& v, int id, bool occupied = false,
                       const CommissionPreview* expected = nullptr) {
    const auto plan = preview(v, id, occupied);
    if (!plan.ready() || (expected && (!expected->ready() || expected->ids != plan.ids)))
        return false;

    Member& leader = *serving(v, id);
    Force force;
    force.leader = id;
    force.founded = v.ticks;
    force.stores.food = Grant.food;
    force.stores.ammunition = Grant.ammunition;
    int issued=0;
    for(int memberId:plan.ids) issued+=serving(v,memberId)->issuedAmmo;
    force.stores.ammunition+=issued;
    // Seed the campaign stance from Godot. All later strategy belongs to generals.
    if (leader.trait == "ambitious" || leader.trait == "defiant")
        force.objective = "seeking recruits";
    else if (leader.trait == "cautious" || leader.trait == "pragmatic")
        force.objective = "securing provisions";
    else
        force.objective = "guarding roads";

    v.forces.push_back(std::move(force));
    v.town.funds -= Grant.funds;
    v.town.food -= Grant.food;
    v.town.ammunition -= Grant.ammunition;
    v.pack.ammunition -= issued;
    for (int memberId : plan.ids) {
        Member& person = *serving(v, memberId);
        person.issuedAmmo = 0; // Consolidated into the independent force, not duplicated.
        person.force = id;
        recordEvent(person, "Joined the independent command of " + leader.name + ".");
        // Any fallback field officer vacates the founder's office, even as a volunteer.
        person.role = memberId == id ? Role::General : Role::Companion;
    }
    refreshControl(v);
    return true;
}
} // namespace rev::company
