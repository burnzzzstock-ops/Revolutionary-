#pragma once
#include "Company.h"
#include "MillRoad.h"

namespace rev::ridge {
constexpr Point Fork{166., 0.};
constexpr double Quarter = 1.5707963267948966;
constexpr double Plaza = 150., FootX = 176.45, FreightX = 180.05;
constexpr mill::House Lots[] = {
    {"packing shed", 165, 134, 5, 4},      {"north cottage", 166, 153, 4, 4},
    {"press house", 191, 137, 4.5, 4.5},   {"orchard store", 190, 152, 5, 4},
    {"parish hall", 177, 164, 5.5, 4.5},   {"west apple rows", 162, 144, 5, 3.5},
    {"east apple rows", 192, 144, 4.5, 2.}};

constexpr mill::House Cut{"washout", 178, 71, 8, 2};
constexpr Point Gate{FootX, Plaza - .45};
constexpr Point Desk{FreightX, Plaza};
// Feather the previous transverse slope into a level orchard. Never alter a
// playable Mill Road coordinate. The two shoulders taper outside the study.
inline double height(Point p) {
    const double blend = mill::feather((p.y - 4.) / 121.) * mill::feather((p.x - 132.) / 20.) *
                         mill::feather((217. - p.x) / 17.) * mill::feather((215. - p.y) / 43.);
    // The existing Mill hamlet reaches y=18 east of the bend. Keep it untouched.
    const double apron =
        1. - mill::feather((p.x - 186.) / 10.) * (1. - mill::feather((p.y - 19.) / 35.));
    const double old = mill::height(p.x, p.y);
    return old + apron * blend * (mill::height(FootX, 10.) + 5.65 - old);
}
struct Track {
    double start, direction, radius, base;
    constexpr double tangent() const { return start + direction * radius; }
    constexpr double length() const { return radius * Quarter + Plaza - base - radius; }
    Point at(double s, double side = 0.) const {
        if (s < 0)
            return {start + direction * s, base + side};
        const double a = std::min(Quarter, s / radius);
        return {start + direction * (radius - side) * std::sin(a),
                base + radius - (radius - side) * std::cos(a) + std::max(0., s - Quarter * radius)};
    }
    double angle(double s) const {
        return direction > 0 ? std::clamp(s / radius, 0., Quarter)
                             : 2 * Quarter - std::clamp(s / radius, 0., Quarter);
    }
};
constexpr Track Foot{Fork.x + .45, 1., 10., 0.}, Cart{FreightX + 8., -1., 8., -2.43};
constexpr double Spur = 231.5 - Cart.start;
constexpr int PaceTicks = int(Foot.length() * Hz / 3.3) + 1;
constexpr int HaulTicks = int((Spur + Cart.length()) * Hz / 1.58) + 1;

inline double station(int k) { return k * Foot.length() / PaceTicks; }
inline Point center(int k) { return Foot.at(station(k) - .45); }
inline std::vector<Point> seats(const Village &v, int tick) {
    int rows[3] = {};
    std::vector<Point> positions;
    for (const auto &m : v.people)
        if (company::personal(m)) {
            const int file = ((m.id - 1) % 6) / 2;
            positions.push_back(Foot.at(station(tick) - 1.30 * rows[file]++, 1.30 * (file - 1)));
        }
    return positions;
}
} // namespace rev::ridge
