#pragma once

#include "Company.h"
#include "Village.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <unordered_map>

// Authoritative C++17 locked campaign rules for Unreal 5.9 (production) / 5.8 (compatibility).
// Zero engine dependencies; operates alongside Village/Company without altering ALDER1/ALDER2 layouts.
namespace rev::rules {

// --- Decision 1: Engine & Baseline Hierarchy ---
constexpr int PrimaryUnrealMajor = 5;
constexpr int PrimaryUnrealMinor = 9;
constexpr int CompatUnrealMajor = 5;
constexpr int CompatUnrealMinor = 8;
constexpr const char* GodotTestingVersion = "0.6";
constexpr const char* GodotPreservedVersion = "0.2";

constexpr bool isSupportedUnrealVersion(int major, int minor) {
    return major == 5 && (minor == PrimaryUnrealMinor || minor == CompatUnrealMinor);
}

// --- Decision 3: Start Setting, World Scale & Clocks ---
constexpr const char* StartVillage = "Alder Brook";
constexpr const char* StartColony = "Massachusetts";
constexpr const char* StartRegionId = "massachusetts";
constexpr int StartYear = 1775;
constexpr int StartMonth = 5; // May 1775
constexpr int StartDay = 1;
constexpr int StartHour = 6;  // 06:00 local morning

// Villages and encounters run at 1:1 full metric scale; inter-settlement travel uses 10:1 compression.
constexpr double LocalScaleRatio = 1.0;
constexpr double InterSettlementCompression = 10.0;

constexpr double localMetersToWorldMeters(double localMeters) {
    return localMeters / LocalScaleRatio;
}

constexpr double realKmToCompressedWorldMeters(double realKilometers) {
    return (realKilometers * 1000.0) / InterSettlementCompression;
}

constexpr double compressedWorldMetersToRealKm(double worldMeters) {
    return (worldMeters * InterSettlementCompression) / 1000.0;
}

// Campaign clock: 1 game hour per 5 real minutes => 3600 game sec / 300 real sec = 12.0x.
// Battles run in real time (1.0x) with tactical pause (0.0x) and slow motion (0.25x default).
constexpr int CampaignRealSecondsPerGameHour = 300;
constexpr double CampaignTimeScale = 3600.0 / static_cast<double>(CampaignRealSecondsPerGameHour); // 12.0
constexpr double BattleTimeScale = 1.0;
constexpr double DefaultBattleSlowScale = 0.25;

struct CampaignClock {
    int year = StartYear;
    int month = StartMonth;
    int day = StartDay;
    int hour = StartHour;
    int minute = 0;
    int second = 0;
    int64_t totalGameSeconds = 0;
    double remainderGameSeconds = 0.0;

    bool inBattle = false;
    bool paused = false;
    bool slowMotion = false;
    double slowScale = DefaultBattleSlowScale;

    static constexpr int daysInMonth(int y, int m) {
        constexpr std::array<int, 12> Days = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (m < 1 || m > 12) return 30;
        if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))) return 29;
        return Days[static_cast<size_t>(m - 1)];
    }

    double activeTimeScale() const {
        if (paused) return 0.0;
        if (inBattle) return slowMotion ? std::clamp(slowScale, 0.1, 0.9) : BattleTimeScale;
        return CampaignTimeScale;
    }

    void enterBattle() {
        inBattle = true;
    }

    void exitBattle() {
        inBattle = false;
        slowMotion = false;
    }

    // Advances the clock from real elapsed seconds, respecting pause, real-time battle, slow-mo, and 12x campaign rate.
    int64_t advanceRealSeconds(double realSeconds) {
        if (paused || !std::isfinite(realSeconds) || realSeconds <= 0.0) return 0;
        const double scaled = realSeconds * activeTimeScale() + remainderGameSeconds;
        const auto whole = static_cast<int64_t>(std::floor(scaled + 1e-9));
        remainderGameSeconds = std::max(0.0, scaled - static_cast<double>(whole));
        if (whole <= 0) return 0;
        totalGameSeconds += whole;
        int64_t rem = whole;
        second += static_cast<int>(rem % 60);
        rem /= 60;
        if (second >= 60) {
            minute += second / 60;
            second %= 60;
        }
        minute += static_cast<int>(rem % 60);
        rem /= 60;
        if (minute >= 60) {
            hour += minute / 60;
            minute %= 60;
        }
        hour += static_cast<int>(rem % 24);
        int64_t addDays = rem / 24;
        if (hour >= 24) {
            addDays += hour / 24;
            hour %= 24;
        }
        while (addDays > 0) {
            const int dim = daysInMonth(year, month);
            const int leftInMonth = dim - day + 1;
            if (addDays >= leftInMonth) {
                addDays -= leftInMonth;
                day = 1;
                if (++month > 12) {
                    month = 1;
                    ++year;
                }
            } else {
                day += static_cast<int>(addDays);
                addDays = 0;
            }
        }
        return whole;
    }
};

// --- Decision 2: Founder HQ Default, Voluntary Fielding, Succession, Companion Wound/Capture/Permadeath, Battle Takeover ---
constexpr int FounderId = 0;
constexpr int NathanielId = 1; // patriot_00001 (adult son, first in succession if available)

enum class CompanionFate { Active, Wounded, Captured, Killed };

struct FounderState {
    std::string name = "Elias Mercer";
    int age = 48;
    bool atHeadquarters = true;       // Elias stays at headquarters by default.
    bool voluntarilyFielded = false;  // Fielding him is strictly voluntary.
    int health = 100;
    CompanionFate fate = CompanionFate::Active;

    bool isAvailableLeader() const {
        return fate != CompanionFate::Captured && fate != CompanionFate::Killed && health > 0;
    }

    bool canField() const {
        return atHeadquarters && isAvailableLeader();
    }

    bool fieldVoluntarily() {
        if (!canField()) return false;
        atHeadquarters = false;
        voluntarilyFielded = true;
        return true;
    }

    bool returnToHeadquarters() {
        if (!isAvailableLeader()) return false;
        atHeadquarters = true;
        voluntarilyFielded = false;
        return true;
    }

    bool applyFieldDamage(int damage) {
        if (atHeadquarters || !isAvailableLeader() || damage <= 0) return false;
        health = std::max(0, health - damage);
        fate = (health == 0) ? CompanionFate::Killed : CompanionFate::Wounded;
        return true;
    }

    bool captureInField() {
        if (atHeadquarters || !isAvailableLeader()) return false;
        fate = CompanionFate::Captured;
        return true;
    }
};

struct FateRegistry {
    std::unordered_map<int, CompanionFate> byMemberId;

    CompanionFate get(const Village& v, int id) const {
        const Member* m = v.find(id);
        if (!m) return CompanionFate::Killed;
        if (m->health <= 0) return CompanionFate::Killed;
        const auto it = byMemberId.find(id);
        if (it != byMemberId.end()) return it->second;
        return m->health < 100 ? CompanionFate::Wounded : CompanionFate::Active;
    }

    bool isCaptured(const Village& v, int id) const {
        return get(v, id) == CompanionFate::Captured;
    }

    bool isKilled(const Village& v, int id) const {
        return get(v, id) == CompanionFate::Killed;
    }

    bool isAvailableInPersonalCompany(const Village& v, int id) const {
        const Member* m = v.find(id);
        if (!m || !company::personal(*m)) return false;
        const CompanionFate f = get(v, id);
        return f == CompanionFate::Active || f == CompanionFate::Wounded;
    }

    bool canPossessOfficer(const Village& v, int id) const {
        return company::canPossess(v, id) && isAvailableInPersonalCompany(v, id);
    }
};

struct BattleTakeoverResult {
    bool occurred = false;
    int newOfficerId = 0;
    bool fieldPromotedCompanion = false;
    Role assignedRole = Role::Companion;
};

// Transfers active command/possession to a surviving uncaptured officer during battle.
// Order: surviving Lieutenant -> surviving Sergeant -> field-promoted senior living uncaptured companion.
inline BattleTakeoverResult resolveBattleTakeover(Village& v, FateRegistry& fates, int lostOfficerId) {
    BattleTakeoverResult result{};
    if (v.defense != Defense::Approaching) return result;
    const bool needed = (v.officer == lostOfficerId) ||
                        (v.officer != 0 && !fates.canPossessOfficer(v, v.officer));
    if (!needed) return result;

    // 1. Prefer an already appointed, living, uncaptured field officer (Lt then Sgt).
    for (Role role : {Role::Lieutenant, Role::Sergeant}) {
        const int candidateId = company::office(v, role);
        if (candidateId > 0 && candidateId != lostOfficerId && fates.canPossessOfficer(v, candidateId)) {
            v.officer = candidateId;
            result.occurred = true;
            result.newOfficerId = candidateId;
            result.assignedRole = role;
            if (const Member* m = v.find(candidateId)) {
                v.message = m->name + " assumes field command.";
            }
            return result;
        }
    }

    // 2. No appointed field officer remains available: field-promote the senior surviving uncaptured companion.
    Member* best = nullptr;
    for (auto& m : v.people) {
        if (m.id == lostOfficerId || !fates.isAvailableInPersonalCompany(v, m.id)) continue;
        if (!best || m.loyalty > best->loyalty || (m.loyalty == best->loyalty && m.id < best->id)) {
            best = &m;
        }
    }
    if (!best) {
        v.officer = 0;
        return result;
    }

    // Vacate any dead/captured holder of the field office before field promotion so roster stays valid.
    Role targetRole = Role::Sergeant;
    const int currentLt = company::office(v, Role::Lieutenant);
    const int currentSgt = company::office(v, Role::Sergeant);
    if (currentLt == 0 || !fates.isAvailableInPersonalCompany(v, currentLt)) {
        if (Member* prev = company::serving(v, currentLt)) {
            if (!fates.isAvailableInPersonalCompany(v, currentLt)) prev->role = Role::Companion;
        }
        targetRole = Role::Lieutenant;
    } else if (currentSgt == 0 || !fates.isAvailableInPersonalCompany(v, currentSgt)) {
        if (Member* prev = company::serving(v, currentSgt)) {
            if (!fates.isAvailableInPersonalCompany(v, currentSgt)) prev->role = Role::Companion;
        }
        targetRole = Role::Sergeant;
    }

    best->role = targetRole;
    company::recordEvent(*best, targetRole == Role::Lieutenant
                                    ? "Assumed battle command as acting lieutenant."
                                    : "Assumed battle command as acting sergeant.");
    v.officer = best->id;
    v.message = best->name + " takes over command in the field.";
    result.occurred = true;
    result.newOfficerId = best->id;
    result.fieldPromotedCompanion = true;
    result.assignedRole = targetRole;
    return result;
}

inline bool woundCompanion(Village& v, FateRegistry& fates, int id, int damage) {
    if (damage <= 0 || !fates.isAvailableInPersonalCompany(v, id)) return false;
    const Member* m = v.find(id);
    if (!m) return false;
    const int nextHealth = std::max(1, m->health - damage);
    if (!company::setHealth(v, id, nextHealth)) return false;
    fates.byMemberId[id] = CompanionFate::Wounded;
    return true;
}

inline BattleTakeoverResult captureCompanion(Village& v, FateRegistry& fates, int id) {
    BattleTakeoverResult takeover{};
    Member* m = company::serving(v, id);
    if (!m || !fates.isAvailableInPersonalCompany(v, id)) return takeover;
    fates.byMemberId[id] = CompanionFate::Captured;
    company::recordEvent(*m, "Captured by enemy forces at tick " + std::to_string(v.ticks) + ".");
    if (v.defense == Defense::Approaching) {
        takeover = resolveBattleTakeover(v, fates, id);
        if (!takeover.occurred && v.officer == id) v.officer = 0;
    } else if (v.officer == id) {
        v.officer = 0;
    }
    return takeover;
}

inline bool rescueCompanion(Village& v, FateRegistry& fates, int id) {
    Member* m = company::serving(v, id);
    if (!m || !fates.isCaptured(v, id)) return false; // Never resurrects Killed companions.
    fates.byMemberId[id] = (m->health < 100) ? CompanionFate::Wounded : CompanionFate::Active;
    company::recordEvent(*m, "Returned from captivity at tick " + std::to_string(v.ticks) + ".");
    return true;
}

inline BattleTakeoverResult killCompanionPermanently(Village& v, FateRegistry& fates, int id) {
    BattleTakeoverResult takeover{};
    const Member* m = v.find(id);
    if (!m || m->health <= 0) return takeover;
    const bool wasControlled = (v.officer == id);
    if (!company::setHealth(v, id, 0)) return takeover;
    fates.byMemberId[id] = CompanionFate::Killed;
    if (v.defense == Defense::Approaching && (wasControlled || company::fieldOffice(m->role))) {
        if (wasControlled) v.officer = id; // Let resolveBattleTakeover hand off cleanly from the fallen officer.
        takeover = resolveBattleTakeover(v, fates, id);
        if (!takeover.occurred && v.officer == id) v.officer = 0;
    } else if (v.officer == id) {
        v.officer = 0;
    }
    return takeover;
}

struct SuccessionOutcome {
    bool hasLeader = false;
    bool isFounder = false;
    bool isNathaniel = false;
    int memberId = 0;
    std::string name;
    std::string reason;
};

// Founder succession: Elias leads if available; otherwise Nathaniel Mercer is FIRST in succession
// if living, uncaptured, and serving in the personal company; otherwise senior surviving officer/companion.
inline SuccessionOutcome resolveSuccession(const Village& v, const FounderState& founder, const FateRegistry& fates) {
    if (founder.isAvailableLeader()) {
        return {true, true, false, FounderId, founder.name, "Founder remains in command."};
    }
    if (fates.isAvailableInPersonalCompany(v, NathanielId)) {
        const Member* nathaniel = v.find(NathanielId);
        return {true, false, true, nathaniel->id, nathaniel->name,
                "Nathaniel Mercer succeeds as adult son and first heir."};
    }
    for (Role role : {Role::Lieutenant, Role::Sergeant}) {
        const int officerId = company::office(v, role);
        if (officerId > 0 && fates.isAvailableInPersonalCompany(v, officerId)) {
            const Member* m = v.find(officerId);
            return {true, false, false, m->id, m->name,
                    "Nathaniel unavailable; surviving field officer assumes leadership."};
        }
    }
    const Member* senior = nullptr;
    for (const auto& m : v.people) {
        if (!fates.isAvailableInPersonalCompany(v, m.id)) continue;
        if (!senior || m.loyalty > senior->loyalty || (m.loyalty == senior->loyalty && m.id < senior->id)) {
            senior = &m;
        }
    }
    if (senior) {
        return {true, false, false, senior->id, senior->name,
                "Senior surviving companion assumes interim command."};
    }
    return {false, false, false, 0, "", "No eligible surviving leader remains in the personal company."};
}

} // namespace rev::rules
