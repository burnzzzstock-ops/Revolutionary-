#pragma once
#include "FarmPlan.h"
#include "Domain/CompanyMarch.h"

#include "OrchardTrack.h"

namespace rev::ridge {
inline bool whole(Point p) { return std::isfinite(p.x) && std::isfinite(p.y); }
inline bool orchard(Point p, double r) {
    return p.x >= 155. + r && p.x <= 199. - r && p.y >= 125. + r && p.y <= 171. - r;
}
inline bool branch(Point p, double r) {
    if (orchard(p, r))
        return true;
    if (p.x >= 171. + r && p.x <= 185. - r && p.y >= 3.1 && p.y <= 158.)
        return true;
    // Shared fan at grade. Its eastern limit stays west of the Mill fence.
    return p.x >= 166. + r && p.x <= 190. - r && p.y >= -3.25 && p.y <= 12. - r;
}
inline bool clear(Point a, Point b, bool closed, double radius = .38) {
    if (!whole(a) || !whole(b) || !std::isfinite(radius) || radius < 0.)
        return false;
    if (closed && mill::intersects(Cut, a, b, radius))
        return false;
    for (const auto &lot : Lots)
        if (mill::intersects(lot, a, b, radius))
            return false;
    for (const auto &lot : mill::Buildings)
        if (mill::intersects(lot, a, b, radius))
            return false;
    for (int site = 215; site <= 219; ++site) {
        const auto &layout = regionalfarm::plan(site).layout;
        for (const auto &r : {layout.field, layout.yard})
            if (mill::intersects({"reserved", (r.left + r.right) / 2, (r.low + r.high) / 2,
                                  (r.right - r.left) / 2, (r.high - r.low) / 2},
                                 a, b, radius))
                return false;
    }
    const auto legal = [&](Point p) {
        return p.x >= 110. &&
               ((p.y >= -mill::Shoulder && p.y <= mill::Shoulder && mill::permits(p.x, p.y, radius)) ||
                branch(p, radius));
    };
    if (!legal(a) || !legal(b))
        return false;
    // Split exactly at every domain change, including the two expanded mouths.
    double knots[18] = {0., 1.};
    int n = 2;
    for (double x : {166. + radius, 190. - radius, 171. + radius, 185. - radius, 155. + radius,
                     199. - radius, mill::Bend})
        if (a.x != b.x && x > std::min(a.x, b.x) && x < std::max(a.x, b.x))
            knots[n++] = (x - a.x) / (b.x - a.x);
    for (double y : {3.1, mill::Shoulder, 12. - radius, 125. + radius, 158., 171. - radius})
        if (a.y != b.y && y > std::min(a.y, b.y) && y < std::max(a.y, b.y))
            knots[n++] = (y - a.y) / (b.y - a.y);
    std::sort(knots, knots + n);
    for (int i = 1; i < n; ++i) {
        const double t = (knots[i - 1] + knots[i]) * .5;
        if (!legal({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}))
            return false;
    }
    return true;
}
// Same random draws as WoodlandStage.h. Keep RNG advancement for culled items.
inline bool removePlant(Point p, double radius) {
    return (p.x > 165. - radius && p.x < 191. + radius && p.y > 2. && p.y < 16. + radius) ||
           (p.x > 170. - radius && p.x < 186. + radius && p.y >= 10. && p.y < 126. + radius) ||
           (p.x > 155. - radius && p.x < 199. + radius && p.y >= 125. - radius && p.y < 171. + radius);
}

// The company marker follows the road centre. Each individual carries their own
// transformed physical coordinate in Member.pos, including while commanded west.
inline int stop(Point p) {
    if (!whole(p) || std::abs(p.x - FootX) > 4.0 || p.y < 9.80 || p.y > Plaza + .01)
        return 0;
    return std::clamp(int(std::round((10. * Quarter + p.y - 10. + .45) * PaceTicks / Foot.length())), 1,
                      PaceTicks);
}
inline bool mainRoad(Point p) { return terrain::MorrowCrossing::permits(p.x, p.y); }
inline bool legal(Point p) { return mainRoad(p) || clear(p, p, false); }
inline bool validDestination(Point p) {
    return mainRoad(p) || (stop(p) > 0 && march::distance(p, center(stop(p))) < 1e-9);
}
inline bool upland(Point p) { return p.x >= 110. && p.y > mill::Shoulder && !mainRoad(p); }
inline bool usesRidge(const Village &v) {
    if (v.ridgeTick || v.ridgeClosed || v.ridgeReturning || !v.ridgePath.empty() || upland(v.pending) ||
        upland(v.destination) || upland(v.band))
        return true;
    for (const auto &m : v.people)
        if (upland(m.pos))
            return true;
    return false;
}
inline Point seatFor(const Village &v, int id) {
    // Once the line is far away on the original road the normal movement
    // solver handles the last leg. Keep the saved rendezvous on its shoulder.
    if (!v.ridgeTick && std::abs(v.band.x - Fork.x) > 26.)
        return {Fork.x, 2.60};
    const auto points = march::targets(v);
    size_t n = 0;
    for (const auto &m : v.people)
        if (company::personal(m)) {
            if (m.id == id)
                return points[n];
            ++n;
        }
    return {};
}
inline bool fits(const Village &v, int id, Point a, Point b) {
    if (!clear(a, b, v.ridgeClosed) && !terrain::roadClear(a, b))
        return false;
    for (const auto &m : v.people)
        if (m.id != id && company::personal(m) && march::swept(a, b, m.pos, m.pos) < march::Gap - 1e-9)
            return false;
    return true;
}
// Paths are small and deterministic. Build visibility edges only when handing
// a displaced officer back to the AI. The rest of the ranks wait at their posts.
inline std::vector<Point> path(const Village &v, int id, Point goal) {
    const auto origin = v.find(id)->pos;
    if (fits(v, id, origin, goal))
        return {goal};
    std::vector<Point> p{origin, goal};
    const auto offer = [&](Point at) {
        if (fits(v, id, at, at))
            p.push_back(at);
    };
    for (double side : {-.95, .95})
        for (double x : {31., 45., 85., 124.})
            offer({x, side});
    for (double side : {-2.25, 2.25}) {
        for (double d : {-51., -26., 0., 3., 6., 9., 12., 15., 18., 68., 91., 120., 157.})
            offer(Foot.at(d, side));
        for (double start : {origin.y, goal.y})
            if (start > 10.)
                offer({FootX - side, start});
        for (double start : {origin.x, goal.x})
            if (start < Foot.start)
                offer({start, side});
    }
    for (const auto &b : Lots)
        for (double m : {-1., 1.})
            for (double n : {-1., 1.})
                offer({b.x + m * (b.halfX + .46), b.y + n * (b.halfY + .46)});
    for (double m : {-1., 1.})
        for (double n : {-1., 1.})
            offer({goal.x + .66 * m, goal.y + .65 * n});
    std::vector<double> d(p.size(), 1e9);
    std::vector<int> prior(p.size(), -1);
    std::vector<bool> settled(p.size());
    d[0] = 0;
    const int count = int(p.size());
    for (int n = 0; n < count; ++n) {
        int j = -1;
        for (int i = 0; i < count; ++i)
            if (!settled[i] && (j < 0 || d[i] < d[j]))
                j = i;
        if (j < 0 || j == 1 || d[j] >= 1e9)
            break;
        settled[j] = true;
        for (int i = 1; i < count; ++i)
            if (!settled[i]) {
                const double cost = d[j] + march::distance(p[j], p[i]);
                if (cost < d[i] && fits(v, id, p[j], p[i])) {
                    prior[i] = j;
                    d[i] = cost;
                }
            }
    }
    if (prior[1] < 0)
        return {};
    std::vector<Point> result;
    for (int i = 1; i > 0; i = prior[i])
        result.push_back(p[i]);
    std::reverse(result.begin(), result.end());
    return result;
}

inline bool handBack(Village &v, int next) {
    if (v.ridgeReturning)
        return false;
    if (!v.officer || v.officer == next)
        return true;
    const auto *m = v.find(v.officer);
    if (!m || (!v.ridgeTick && mainRoad(m->pos)))
        return true;
    const auto seat = seatFor(v, m->id);
    if (march::distance(m->pos, seat) < 1e-8)
        return true;
    if (next) {
        v.message = "Return the current officer to the company first.";
        return false;
    }
    auto route = path(v, m->id, seat);
    if (route.empty()) {
        v.message = "Move closer to your file or reopen the ridge road.";
        return false;
    }
    v.ridgeReturning = m->id;
    v.ridgePath = std::move(route);
    return true;
}

inline bool process(Village &v) {
    if (v.ridgeReturning) {
        auto &at = v.people[v.ridgeReturning - 1].pos;
        const auto next = v.ridgePath.front();
        const double d = march::distance(at, next);
        if (d <= march::Stride) {
            at = next;
            v.ridgePath.erase(v.ridgePath.begin());
            if (v.ridgePath.empty())
                v.ridgeReturning = 0;
        } else {
            at.x += (next.x - at.x) * march::Stride / d;
            at.y += (next.y - at.y) * march::Stride / d;
        }
        return true;
    }
    const int toward = stop(v.destination);
    if (!v.ridgeTick) {
        if (!toward || march::distance(v.band, Fork) > 1e-8)
            return false;
        const auto start = seats(v, 0);
        size_t i = 0;
        for (const auto &m : v.people)
            if (company::personal(m)) {
                if (march::distance(m.pos, start[i++]) > 1e-7)
                    return false;
            }
    }
    if (toward == v.ridgeTick)
        return true;
    const int next = v.ridgeTick + (toward > v.ridgeTick ? 1 : -1);
    if (v.ridgeClosed && mill::intersects(Cut, v.band, center(next), .38)) {
        v.message = "The company waits at the washout.";
        return true;
    }
    const auto after = seats(v, next);
    const auto *controlled = v.find(v.officer);
    size_t i = 0;
    for (const auto &m : v.people)
        if (company::personal(m)) {
            const auto to = after[i++];
            if (m.id == v.officer)
                continue;
            if (v.ridgeClosed && mill::intersects(Cut, m.pos, to, .38)) {
                v.message = "The company waits at the washout.";
                return true;
            }
            if (controlled &&
                march::swept(m.pos, to, controlled->pos, controlled->pos) < march::Gap - 1e-9) {
                v.message = "Move the officer clear of the column.";
                return true;
            }
        }
    i = 0;
    for (auto &m : v.people)
        if (company::personal(m)) {
            if (m.id != v.officer)
                m.pos = after[i];
            ++i;
        }
    v.band = center(next);
    v.ridgeTick = next;
    return true;
}

inline bool valid(const Village &v) {
    if (!usesRidge(v))
        return true;
    if (!v.orderedMarch || v.ridgeTick < 0 || v.ridgeTick > PaceTicks || !validDestination(v.pending) ||
        !validDestination(v.destination) || !legal(v.band) || v.ridgePath.size() > 96 ||
        (v.defense == Defense::Approaching && (v.away() || v.ridgeTick)))
        return false;
    if (v.ridgeTick) {
        if (v.ridgeClosed && mill::inside(Cut, v.band.x, v.band.y, .38))
            return false;
        if (march::distance(v.band, center(v.ridgeTick)) > 1e-8)
            return false;
        size_t i = 0;
        const auto expected = seats(v, v.ridgeTick);
        for (const auto &m : v.people)
            if (company::personal(m)) {
                if (m.id != v.officer && m.id != v.ridgeReturning &&
                    march::distance(m.pos, expected[i]) > 1e-8)
                    return false;
                ++i;
            }
    } else if (!mainRoad(v.band))
        return false;
    for (const auto &m : v.people) {
        if (!legal(m.pos) || (!mainRoad(m.pos) && m.id != v.officer && m.id != v.ridgeReturning &&
                              (!v.ridgeTick || !company::personal(m))))
            return false;
        if (v.ridgeClosed && mill::inside(Cut, m.pos.x, m.pos.y, .38))
            return false;
    }
    if (v.officer && v.ridgeTick) {
        const auto *p = v.find(v.officer);
        if (!p)
            return false;
        for (const auto &m : v.people)
            if (m.id != p->id && company::personal(m) &&
                march::distance(p->pos, m.pos) < march::Gap - 1e-9)
                return false;
    }
    if (!v.ridgeReturning)
        return v.ridgePath.empty();
    if (v.officer || v.ridgePath.empty() || !company::canPossess(v, v.ridgeReturning))
        return false;
    auto at = v.find(v.ridgeReturning)->pos;
    for (auto target : v.ridgePath) {
        if (!fits(v, v.ridgeReturning, at, target))
            return false;
        at = target;
    }
    return march::distance(at, seatFor(v, v.ridgeReturning)) < 1e-8;
}
} // namespace rev::ridge
