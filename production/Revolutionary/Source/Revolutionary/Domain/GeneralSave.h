#pragma once
#include "GeneralBridge.h"
#include <charconv>
#include <string_view>
#include <unordered_set>

namespace rev::generals {
inline bool consistent(const Village& v, const Force& f, const State& s) {
    if (!linked(v, f, s) || v.ticks - s.lastTick >= Hz ||
        s.metres < 0 || s.metres > RoadLength || s.metres % 2 ||
        s.returning < 0 || s.returning > 1 ||
        (!s.metres && s.returning) || (s.metres == RoadLength && !s.returning) ||
        s.foodDebt < 0 || s.foodDebt >= PersonSecondsPerFood ||
        s.hireClock < 0 || s.hireClock > MusterSeconds ||
        s.hireClock > (s.lastTick - f.founded) / Hz ||
        s.mission < Mission::Patrol || s.mission > Mission::Disbanded ||
        s.need < Need::None || s.need > Need::RecruitKit ||
        s.lastSerial < 0 || s.petition < Petition::None || s.petition > Petition::PatrolRoad ||
        s.answer < Reply::None || s.answer > Reply::NoSurvivors ||
        (s.lastSerial == 0) != (s.petition == Petition::None) ||
        (s.lastSerial == 0) != (s.answer == Reply::None) ||
        s.commitment < 0 || s.commitment > AgreementSeconds ||
        (s.commitment && (s.answer != Reply::Agreed ||
            (s.commitment < AgreementSeconds && s.mission != (s.petition == Petition::ProtectRoute ? Mission::GuardRoute : Mission::Patrol)))))
        return false;
    for (const auto& m : v.people) {
        if (m.force != s.force || m.health <= 0) continue;
        if (s.mission == Mission::Disbanded || (m.id == s.force && s.leader != s.force)) return false;
    }
    // A death between strategy ticks can leave an election pending.
    return true;
}

// Canonical one-line-per-force extension, ordered like Village::forces.
// The host must separately validate the authoritative village and its member graph.
inline std::string encode(const Village& v) {

    std::unordered_set<int> seen;
    std::string bytes = "RG1\n";
    for (std::size_t i = 0; i < v.forces.size(); ++i) {
        const auto& s = v.forces[i].strategy;
        if (!consistent(v, v.forces[i], s) || !seen.insert(s.force).second) return {};
        for (int n : {s.force,s.leader,s.lastTick,s.metres,s.returning,s.foodDebt,s.hireClock,
                      int(s.mission),int(s.need),s.lastSerial,int(s.petition),int(s.answer),s.commitment})
            bytes += std::to_string(n) + " ";
        bytes.back() = '\n';
    }
    return bytes;
}

inline bool restore(Village& scratch, std::string_view bytes) {
    if (bytes.substr(0,4) != "RG1\n" || bytes.size() > 4 + scratch.forces.size() * 150) return false;
    const char* p = bytes.data() + 4;
    const char* end = bytes.data() + bytes.size();
    Village next = scratch;
    for (std::size_t i = 0; i < scratch.forces.size(); ++i) {
        int a[13]{};
        for (int j = 0; j < 13; ++j) {
            const auto result = std::from_chars(p, end, a[j]);
            if (result.ec != std::errc{} || result.ptr == end ||
                *result.ptr != (j == 12 ? '\n' : ' ')) return false;
            p = result.ptr + 1;
        }
        next.forces[i].strategy = {a[0],a[1],a[2],a[3],a[4],a[5],a[6],Mission(a[7]),Need(a[8]),
                        a[9],Petition(a[10]),Reply(a[11]),a[12]};
    }
    if (p != end || encode(next) != bytes) return false;
    for (std::size_t i = 0; i < scratch.forces.size(); ++i)
        scratch.forces[i].strategy = next.forces[i].strategy;
    return true;
}
} // namespace rev::generals
