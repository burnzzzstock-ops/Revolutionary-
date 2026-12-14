#pragma once
// Renderer input only. No simulation mutation, asset pointers or save fields.
#include "Domain/Village.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace rev::cast {
enum class Look { Militia, Officer, British, Civilian };
constexpr int BritishBase = 10000, CivilBase = 20000;
constexpr double Stride = .96; // metres in the exported one-second walk cycle
struct Figure {
    int key;
    Look look;
    Point at;
    double initialYaw;
    bool working = true;
};
struct Motion {
    int tick = -1;
    Point at{};
    double yaw = 0, stridePhase = 0, seconds = 0;
    bool walk = false;
    void update(const Figure &person, int now) {
        const double dx = person.at.x - at.x, dy = person.at.y - at.y;
        const double travel = std::hypot(dx, dy);
        const double seed = (person.key * 137 % 997) / 997.;
        if (tick < 0 || now < tick || now - tick > Hz || travel > 2.) {
            walk = false;
            yaw = person.initialYaw;
            stridePhase = seed;
        } else if (tick != now) {
            walk = person.working && travel > .001;
            if (walk) {
                yaw = std::atan2(dy, dx) * 57.29577951308232;
                stridePhase = std::fmod(stridePhase + travel / Stride, 1.);
            }
        }
        at = person.at;
        tick = now;
        seconds = walk ? stridePhase : std::fmod(now / double(Hz) + seed * 3., 3.);
    }
};

// Replay the real next-second work calculation on copies through this lot.
// A later lumber yard can supply a later workshop even when an earlier one stalls.
struct Prefix {
    const Building *items;
    size_t n;
    const Building *begin() const { return items; }
    const Building *end() const { return items + n; }
};
inline int paidThrough(const Village &v, size_t n) {
    auto town = v.town, pack = v.pack;
    auto carry = v.carry;
    economy::Report production;
    if (!economy::second(town, pack, carry, {v.workers(), 0}, v.count(), Prefix{v.buildings.data(), n}, false,
                         production))
        return 0;
    return production.workshopSeconds;
}
inline void project(const Village &v, std::vector<Figure> &out, bool occupied=false) {
    out.clear();
    for (const auto &p : v.people) {
        if (p.force || p.health <= 0 || p.id == v.officer)
            continue;
        const bool officer = p.role == Role::Lieutenant || p.role == Role::Sergeant;
        out.push_back({p.id, officer ? Look::Officer : Look::Militia, p.pos, 0});
    }
    if (v.defense == Defense::Approaching) {
        for (int j = 0; j < 18; ++j)
            out.push_back({BritishBase + j,
                           Look::British,
                           {v.enemyX() + .45 + (j / 6) * 1.30, (j % 6 - 2.5) * 1.35},
                           180});
    }
    if(occupied)return; // Closed village worksites do not produce civilian work animations.
    economy::Staffing crew{};
    crew.idle = v.workers();
    int paid = 0;
    for (size_t i = 0; i < v.buildings.size(); ++i) {
        const auto &b = v.buildings[i];
        const int jobs = economy::assign(crew, b.kind);
        if (jobs <= 0)
            continue;
        int active = jobs;
        if (b.kind == Kind::Workshop) {
            const int total = paidThrough(v, i + 1);
            active = std::clamp(total - paid, 0, jobs);
            paid = total;
        }
        // One visible worker per staffed seat. Rows stop short of the building
        // and travel parallel to its frontage, with a pause at each endpoint.
        for (int j = 0; j < jobs; ++j) {
            const int key = CivilBase + int(i) * 8 + j;
            const int leg = b.kind == Kind::Farm ? 75 : b.kind == Kind::Lumber ? 60 : 40;
            const int rest = b.kind == Kind::Workshop ? 56 : 30;
            const int period = 2 * (leg + rest);
            const int t = (v.ticks % period + (key * 37) % period) % period;
            const int forward = t < leg + rest ? std::min(t, leg) : std::max(0, 2 * leg + rest - t);
            const bool working = j < active;
            const double distance = ((working ? forward : 0) - .5 * leg) * Stride / Hz;
            const double side = b.pos.y < 0 ? 1. : -1.;
            const double y = b.pos.y + side * (4.15 + .83 * j);
            out.push_back({key,
                           Look::Civilian,
                           {b.pos.x + distance, y},
                           working ? (t < leg + rest ? 0. : 180.) : (-90. * side),
                           working});
        }
    }
}
} // namespace rev::cast
