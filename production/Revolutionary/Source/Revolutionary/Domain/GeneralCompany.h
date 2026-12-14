#pragma once
#include "Company.h"
#include "GeneralBridge.h"

namespace rev::generals {
// The slice offers one outside applicant at the depot. nextId has no side effects.
// For a finite pool supply an existing candidate to advance() instead.
inline Report stepCompany(Village& v, Force& f, State& s, Request ask = {},
                          bool applicantAtDepot = true) {
    if (!applicantAtDepot || s.hireClock < MusterSeconds - 1 || !f.funded ||
        !payable(v.town, f.stores) || v.paused || v.blocked || v.defense == Defense::Lost ||
        v.defense == Defense::Approaching || v.people.size() >= BattleTarget)
        return advance(v, f, s, ask);
    Member candidate = company::makeMember(company::nextId(v), false, Depot);
    candidate.history.clear(); // Not a past member of the founder's band.
    return advance(v, f, s, ask, &candidate);
}
} // namespace rev::generals
