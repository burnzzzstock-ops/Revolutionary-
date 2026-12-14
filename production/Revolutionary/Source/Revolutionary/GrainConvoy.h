#pragma once
#include "Domain/HarvestContracts.h"
#include "Characters/FarmTraffic.h"
#include "Domain/MillRoad.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace rev::convoy {
namespace ledger = harvestcontract;
constexpr double Pi = 3.14159265358979323846;
constexpr double Hub = .563, Radius = .395, Pull = 1.30;
constexpr Point Store{231.5, -2.43}, Home{12.5, -5.5}, Cottage{227., 4.10};
constexpr int Pivot = 3 * Hz;
struct Pose {
    bool visible = false, waiting = false, homebound = false, local = false, loaded = false;
    bool field = false;
    int serial = 0, worker = 0, cargo = 0;
    Point axle{}, carrier{}, forward{};
    double workerYaw = 0, yaw = 0, pitch = 0, roll = 0, height = 0, walked = 0, leftWheel = 0,
           rightWheel = 0;
};
struct Knot {
    double x, y, slope;
};
// Travel along the side of the road. The camp's full-size freight team
// loops south of the depot. Keep its swept turning circle free at all times.
inline constexpr Knot Grades[] = {{Home.x, Home.y, 0.}, {27., -2.55, 0.},     {43.50, -2.55, 0.},
                                  {47.20, -4.05, -.94}, {50.60, -7.08, -.75}, {53.20, -8.15, -.30},
                                  {56., -8.72, 0.},     {70., Store.y, 0.},   {Store.x, Store.y, 0.}};
inline Knot verge(double x) {
    for (size_t i = 1; i < std::size(Grades); ++i) {
        const auto a = Grades[i - 1], b = Grades[i];
        if (x > b.x)
            continue;
        const double h = b.x - a.x, u = std::clamp((x - a.x) / h, 0., 1.), v = 1. - u;
        return {x, a.y + (b.y - a.y) * u * u * (3. - 2. * u) + h * u * v * (v * a.slope - u * b.slope),
                6. * u * v * (b.y - a.y) / h + v * (1. - 3. * u) * a.slope +
                    u * (3. * u - 2.) * b.slope};
    }
    return Grades[std::size(Grades) - 1];
}
struct Road {
    static constexpr int Count = 1752;
    std::array<double, Count + 1> d{};
    Road() {
        Knot prev = Grades[0];
        for (int i = 1; i <= Count; ++i) {
            const auto next = verge(Home.x + i * .125);
            d[i] = d[i - 1] + std::hypot(next.x - prev.x, next.y - prev.y);
            prev = next;
        }
    }
    Knot along(double travelled) const {
        const double remaining = std::clamp(d.back() - travelled, 0., d.back());
        const auto i =
            std::clamp(int(std::lower_bound(d.begin(), d.end(), remaining) - d.begin()), 1, Count);
        const double x = Home.x + .125 * ((i - 1) + (remaining - d[i - 1]) / (d[i] - d[i - 1]));
        return verge(x);
    }
};
inline const Road &road() {
    static const Road value;
    return value;
}
struct Course {
    Point axle;
    double angle;
};
constexpr double Bend = 1.60, CornerX = 235.0, South = Store.y + Bend, North = Cottage.y - Bend;
constexpr double LocalLength = CornerX - Store.x + Pi * Bend + North - South + CornerX - Cottage.x;
inline Course localCourse(double travel) {
    double t = std::clamp(travel, 0., LocalLength);
    if (t < CornerX - Store.x)
        return {{Store.x + t, Store.y}, 0.};
    t -= CornerX - Store.x;
    if (t < Pi * Bend * .5) {
        const double a = t / Bend;
        return {{CornerX + Bend * std::sin(a), South - Bend * std::cos(a)}, a};
    }
    t -= Pi * Bend * .5;
    if (t < North - South)
        return {{CornerX + Bend, South + t}, Pi * .5};
    t -= North - South;
    if (t < Pi * Bend * .5) {
        const double a = t / Bend + Pi * .5;
        return {{CornerX + Bend * std::sin(a), North - Bend * std::cos(a)}, a};
    }
    t -= Pi * Bend * .5;
    return {{CornerX - t, Cottage.y}, Pi};
}
inline double ease(double t, double duration) { return mill::feather(t / duration); }
// Half-second acceleration and deceleration. Keep the ledger's own clock.
inline double progress(double tick, double duration) {
    constexpr double ramp = Hz * .5;
    const double t = std::clamp(tick, 0., duration);
    const double run = t < ramp ? t * t / (2 * ramp)
                       : t > duration - ramp
                           ? duration - ramp - (duration - t) * (duration - t) / (2 * ramp)
                           : t - ramp * .5;
    return run / (duration - ramp);
}
inline Point shift(Point origin, Point forward, double fore, double lateral) {
    return {origin.x + fore * forward.x - lateral * forward.y,
            origin.y + fore * forward.y + lateral * forward.x};
}
// Sample after the contract tick. No animation step or route state exists
// outside the receipt. Saved seconds, waiting and pause cannot drift apart.
inline Pose sample(const ledger::Receipt &r) {
    using Status = ledger::Status;
    using Target = ledger::Target;
    const bool local = r.target == Target::Households;
    const bool returning = r.status == Status::Returning || r.status == Status::Delivered;
    const int duration = local ? ledger::LocalTicks : ledger::RoadTicks;
    if (r.serial <= 0 || r.remaining < 0 || r.remaining > duration || r.status == Status::Returned ||
        (r.status == Status::Delivered && r.remaining == 0))
        return {};
    const int elapsed = duration - r.remaining;
    const int pre = returning || !local ? Pivot : 0, post = returning && local ? Pivot : 0;
    const double run = progress(elapsed - pre, duration - pre - post);
    const double length = local ? LocalLength : road().d.back();
    const double distance = (returning ? 1. - run : run) * length;
    const double start = ease(elapsed, Pivot);
    Pose result;
    result.visible = true;
    result.waiting = r.remaining == 0;
    result.homebound = returning;
    result.local = local;
    result.loaded = r.status != Status::Delivered;
    result.serial = r.serial;
    result.worker = milltrade::Residents[3].id;
    result.cargo = result.loaded ? ledger::payload(r) : 0;
    double theta = 0.;
    if (local) {
        const auto curve = localCourse(distance);
        result.axle = curve.axle;
        theta = curve.angle;
        const double end = ease(elapsed - duration + Pivot, Pivot);
        result.workerYaw = (theta + Pi * (returning ? start - end : 0.)) * 180. / Pi;
    } else {
        const auto station = road().along(distance);
        result.axle = {station.x, station.y};
        theta = std::atan(station.slope);
        result.workerYaw = (theta + Pi * (returning ? 1. - start : start)) * 180. / Pi;
    }
    result.forward = {std::cos(theta), std::sin(theta)};
    result.yaw = theta * 180. / Pi;
    result.carrier = shift(result.axle, result.forward, Pull, 0.);
    const auto ground = [&](double ahead, double side) {
        const Point q = shift(result.axle, result.forward, ahead, side);
        return mill::height(q.x, q.y);
    };
    const double left = ground(0., -Hub), right = ground(0., Hub);
    result.height = .5 * (left + right);
    result.roll = std::atan2(left - right, 2. * Hub) * 180. / Pi;
    result.pitch = std::atan2(ground(.5, 0.) - ground(-.5, 0.), 1.) * 180. / Pi;
    result.walked = (returning ? 1. + run : run) * length;
    // Start with Thomas at the same grips as the incoming harvest cart. Only Thomas changes facing in
    // each bay.
    const double roll = local ? distance : -distance;
    result.leftWheel = -(roll + Hub * theta) / Radius;
    result.rightWheel = -(roll - Hub * theta) / Radius;
    return result;
}
// Portable clearance check. Test people against the cart bed, grips and Thomas.
// Do not mutate the ledger or invent a second route clock when dealing with congestion.
inline bool occupies(const Pose &pose, Point person, double radius = .24) {
    if (!pose.visible)
        return false;
    const auto d = Point{person.x - pose.axle.x, person.y - pose.axle.y};
    const auto x = d.x * pose.forward.x + d.y * pose.forward.y;
    const auto y = d.y * pose.forward.x - d.x * pose.forward.y;
    auto touches = [&](double center, double length, double width) {
        return std::hypot(std::max(0., std::abs(x - center) - length),
                          std::max(0., std::abs(y) - width)) <= radius;
    };
    return touches(0., 1.04, .68) || touches(1.17, .20, .44) || touches(Pull, .23, .23);
}
inline Pose sample(const ledger::State &state) {
    return state.active() && !state.receipts.empty() ? sample(state.receipts.back()) : Pose{};
}
// An automatic collection starts at the depot. Push the empty cart to the field
// along the incoming track, without creating a second load or a second driver.
inline Pose fieldPose(const farmtraffic::Cart &cart, int grain, bool approaching) {
    Pose result;
    result.field = result.visible = true;
    result.cargo = grain;
    result.loaded = grain > 0;
    result.worker = milltrade::Residents[3].id;
    result.axle = cart.at;
    result.forward = cart.forward;
    result.yaw = farmtraffic::yaw(cart.forward);
    result.workerYaw = result.yaw + (approaching ? 180. : 0.);
    result.height = mill::height(result.axle.x, result.axle.y);
    result.carrier = shift(result.axle, result.forward, Pull, 0.);
    result.walked = cart.travel;
    result.leftWheel = result.rightWheel = (approaching ? 1. : -1.) * cart.travel / Radius;
    return result;
}
inline Pose sample(const ledger::State &state, const regionalfarm::State &farm) {
    if (farm.cart > 0)
        return {}; // Farmer's loaded cart is already on the road.
    if (state.fieldApproach <= 0) {
        auto result = sample(state);
        // The ledger intentionally leaves a tick between consecutive receipts.
        // Keep the cart and the follow camera at the grips while Thomas waits.
        if (!result.visible && ledger::reserved(state)) {
            result = fieldPose({true, false, Store, {1., 0.}, 0.}, 0, false);
            result.field = false;
            result.waiting = true;
        }
        return result;
    }
    const auto &plan = regionalfarm::plan(farm.site);
    if (!plan.valid || plan.deliveryTicks < 1 || state.fieldApproach > plan.deliveryTicks)
        return {};
    const double t = 1. - double(state.fieldApproach) / plan.deliveryTicks;
    const auto at = regionalfarm::routePosition(plan.delivery, t);
    const double angle = Pi * .5 * craft::smooth((plan.delivery[1].y - at.y) / 1.8);
    auto pose = fieldPose(
        {true, false, at, {std::cos(angle), std::sin(angle)}, yard::pathLength(plan.delivery) * t}, 0,
        true);
    const auto turn = std::min(state.fieldApproach, plan.deliveryTicks - state.fieldApproach);
    pose.workerYaw = pose.yaw + 180. * ease(turn, 2. * Hz);
    return pose;
}
// Camera-only projection. The farm owns the loaded field rig during its leg.
inline Pose tracked(const ledger::State &state, const regionalfarm::State &farm) {
    if (farm.cart > 0)
        return fieldPose(farmtraffic::cart(farm), farm.transit, false);
    return sample(state, farm);
}

// Keep the western patrol single file along the outer verge of the freight
// course. The original double column would share the southern wheel track.
// Preserve the leader's station at the bridge, including on the way home.
inline Point southFile(double lead, int seat) {
    const double head = lead + 1.72 * mill::feather((22. - lead) / 11.3);
    const double x = head - .625 * seat;
    return {x, verge(x).y - 1.34};
}
inline void reserveLane(std::vector<cast::Figure> &figures) {
    int seat = 0;
    double lead = 0.;
    for (auto &figure : figures) {
        if (!figure.independent || figure.at.y >= 0.)
            continue;
        if (!seat)
            lead = figure.at.x;
        figure.at = southFile(lead, seat++);
    }
}

// Reuse resident 20004. Departing the eastern streaming range must not hide
// him during a road contract or create a second actor at the field.
inline cast::Figure teamster(const Pose &freight) {
    if (!freight.visible)
        return farmtraffic::person(3, {Store.x + Pull, Store.y}, 0., false);
    return farmtraffic::person(3, freight.carrier, freight.workerYaw, !freight.waiting);
}
} // namespace rev::convoy
