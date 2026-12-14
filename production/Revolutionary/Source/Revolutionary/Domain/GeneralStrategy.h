#pragma once

namespace rev::generals {
enum class Mission { Patrol, GuardRoute, Recover, Muster, Disbanded };
enum class Petition { None, ProtectRoute, PatrolRoad };
enum class Reply { None, Agreed, LowTrust, Shortage, Danger, NoSurvivors };
enum class Need { None, Provisions, Reinforcements, Sponsorship, RecruitKit };
enum class Hire { Waiting, Suspended, Unaffordable, NoCandidate, Joined, Full, Unsafe };

struct Request { int serial = 0; Petition kind = Petition::None; };

// One sidecar per commissioned force. All other resources and identities remain in Village.
struct State {
    int force = 0, leader = 0, lastTick = 0;
    int metres = 0, returning = 0, foodDebt = 0, hireClock = 0;
    Mission mission = Mission::Patrol;
    Need need = Need::None;
    int lastSerial = 0;
    Petition petition = Petition::None;
    Reply answer = Reply::None;
    int commitment = 0;
};

struct Report {
    bool advanced = false;
    int successor = 0, joined = 0, consumed = 0, living = 0, ready = 0, guarding = 0;
    Reply response = Reply::None;
    Need dispatch = Need::None;
    Hire hiring = Hire::Waiting;
};

constexpr int Trust = 60, MinHealth = 40, RoadLength = 38, MusterSeconds = 60;
constexpr int AgreementSeconds = 25, SliceRoster = 24, PersonSecondsPerFood = 250;

inline const char* objective(Mission task) {
    switch (task) {
    case Mission::Patrol: return "Patrolling the depot road";
    case Mission::GuardRoute: return "Defending the supply crossing";
    case Mission::Recover: return "Regrouping at the depot";
    case Mission::Muster: return "Returning to recruit";
    case Mission::Disbanded: return "No survivors";
    }
    return "";
}

inline const char* message(Need need) {
    switch (need) {
    case Need::Provisions: return "Send provisions. We cannot stay on the road.";
    case Need::Reinforcements: return "We are short of fit hands. Send relief.";
    case Need::Sponsorship: return "Will the council resume our recruiting funds?";
    case Need::RecruitKit: return "We need funds and stores for a volunteer.";
    case Need::None: return "";
    }
    return "";
}

inline Reply consider(Petition ask, int living, int ready, int food, int loyalty, bool danger) {
    if (!living) return Reply::NoSurvivors;
    if (!ready || food < living || ready * 2 < living) return Reply::Shortage;
    if (loyalty < Trust) return Reply::LowTrust;
    if (danger && ask == Petition::PatrolRoad) return Reply::Danger;
    return Reply::Agreed;
}

inline Reply respond(State& s, Request ask, int living, int ready, int food, int loyalty, bool danger,
                     int requiredTrust = Trust) {
    if (ask.serial <= s.lastSerial || ask.kind <= Petition::None || ask.kind > Petition::PatrolRoad)
        return Reply::None;
    s.lastSerial = ask.serial;
    s.petition = ask.kind;
    s.answer = consider(ask.kind, living, ready, food, loyalty, danger);
    // Relationship costs affect the initial decision only. A grant never overrides a shortage.
    if (s.answer == Reply::Agreed && loyalty < requiredTrust) s.answer = Reply::LowTrust;
    s.commitment = s.answer == Reply::Agreed ? AgreementSeconds : 0;
    return s.answer;
}

// The force can abandon a promise when needs or conditions change.
inline void choose(State& s, Report& r, int food, int loyalty, bool danger, Request ask) {
    r.response = respond(s, ask, r.living, r.ready, food, loyalty, danger);
    if (s.commitment && consider(s.petition, r.living, r.ready, food, loyalty, danger) != Reply::Agreed)
        s.commitment = 0;
    if (!r.living) s.mission = Mission::Disbanded;
    else if (!r.ready || food < r.living || r.ready * 2 < r.living) s.mission = Mission::Recover;
    else if (danger || (s.commitment && s.petition == Petition::ProtectRoute))
        s.mission = Mission::GuardRoute;
    else if (!s.commitment && r.hiring == Hire::Waiting && s.hireClock == MusterSeconds)
        s.mission = Mission::Muster;
    else s.mission = Mission::Patrol;
    if (s.commitment) --s.commitment;

    Need now = Need::None;
    if (r.living) {
        if (food < r.living) now = Need::Provisions;
        else if (r.ready < 3 || r.ready * 2 < r.living) now = Need::Reinforcements;
        else if (r.hiring == Hire::Suspended) now = Need::Sponsorship;
        else if (r.hiring == Hire::Unaffordable) now = Need::RecruitKit;
    }
    if (now != s.need) r.dispatch = now;
    s.need = now;
}

inline void travel(State& s, Report& r) {
    if (s.mission == Mission::Disbanded) return;
    bool outbound = s.mission == Mission::GuardRoute ||
                    (s.mission == Mission::Patrol && !s.returning);
    s.metres += outbound ? 2 : -2;
    // Preserve the existing village's 60-second depot muster. Patrol turns
    // at 30 m, while a threatened route or accepted petition uses all 38 m.
    if (s.mission == Mission::Patrol && s.metres >= 30) s.returning = 1;
    if (s.metres >= RoadLength) { s.metres = RoadLength; s.returning = 1; }
    if (s.metres <= 0) { s.metres = 0; s.returning = 0; }
    if (s.metres == RoadLength && s.mission == Mission::GuardRoute) r.guarding = r.ready;
}
} // namespace rev::generals
