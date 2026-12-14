#pragma once
#include "MillRoad.h"
#include "Yard.h"

namespace rev::regionalfarm {
struct Layout {
    Point barn{};
    home::Rect yard{}, field{};
    std::vector<Point> crowns;
};
struct Plan {
    Layout layout;
    std::vector<Point> delivery;
    int deliveryTicks = 0;
    bool valid = false;
};
inline Layout geometry(Point b) {
    Layout p;
    p.barn = b;
    p.yard = {b.x - 5.5, b.y - 4.75, b.x + 5.5, b.y + 4.1};
    p.field = {b.x - 5.5, b.y + 4.1, b.x + 5.5, b.y + 9.4};
    for (double y : {5.18, 6.26, 7.12, 7.98, 8.84})
        for (int j = -9; j <= 9; ++j) {
            const double x = .55 * j;
            if (std::abs(x + .76) < .56 || std::abs(x - .76) < .56 ||
                (y > 5.72 && std::abs(x + 2.96) < .56))
                continue;
            p.crowns.push_back({b.x + x, b.y + y});
        }
    return p;
}
inline Plan survey(Point center) {
    Plan p;
    if (!std::isfinite(center.x) || !std::isfinite(center.y) || center.y != -13 ||
        center.x != std::round(center.x) || center.x < 215 || center.x > 219)
        return p;
    p.layout = geometry(center);
    for (auto r : {p.layout.yard, p.layout.field}) {
        if (r.left < 196 || r.right > 244 || r.low < -18 || r.high > -3.3)
            return p;
        for (auto b : mill::Buildings)
            if (home::overlaps(r, {b.x - b.halfX, b.y - b.halfY, b.x + b.halfX, b.y + b.halfY}, .3))
                return p;
    }
    p.delivery = {{231.5, -2.43}, {center.x + 7.2, -2.43}, {center.x + 7.2, -13}};
    for (size_t i = 1; i < p.delivery.size(); ++i) {
        auto a = p.delivery[i - 1], b = p.delivery[i];
        if (!mill::clear(a, b, 1.5))
            return p;
        for (auto r : {p.layout.yard, p.layout.field})
            if (cast::housepath::hits(a, b, {r.left - 1.5, r.low - 1.5, r.right + 1.5, r.high + 1.5}))
                return p;
        for (int n = 0; n <= 100; ++n) {
            const double t = n / 100.;
            Point q{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
            if (!mill::permits(q.x, q.y, 1.5))
                return p;
        }
    }
    p.deliveryTicks = yard::deliveryTicks(p.delivery);
    p.valid = p.deliveryTicks > 0 && p.deliveryTicks <= 180 * Hz;
    return p;
}
// Valid sites are immutable. Cache geometry for frequent state and drawing queries.
inline const Plan &plan(int site) {
    static const std::array<Plan, 5> sites = {survey({215, -13}), survey({216, -13}), survey({217, -13}),
                                              survey({218, -13}), survey({219, -13})};
    static const Plan invalid;
    return site >= 215 && site <= 219 ? sites[size_t(site - 215)] : invalid;
}
inline Point routePosition(const std::vector<Point> &route, double fraction) {
    if (route.empty())
        return {};
    double left = yard::pathLength(route) * std::clamp(fraction, 0., 1.);
    for (size_t i = 1; i < route.size(); ++i) {
        const auto a = route[i - 1], b = route[i];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        if (left <= length && length > 0)
            return {a.x + (b.x - a.x) * left / length, a.y + (b.y - a.y) * left / length};
        left -= length;
    }
    return route.back();
}
} // namespace rev::regionalfarm
