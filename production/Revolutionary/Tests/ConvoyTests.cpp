#include "GrainConvoy.h"

#include "Characters/FarmTraffic.h"
#include "Characters/AlliedPatrol.h"
#include "Characters/CartPath.h"
#include "Characters/WoodlandPlan.h"
#include "Private/Tests/HarvestSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
namespace c = convoy;
namespace h = harvestcontract;
int checks = 0;
#define CHECK(x)                                                                                       \
    do {                                                                                               \
        ++checks;                                                                                      \
        if (!(x)) {                                                                                    \
            std::printf("FAIL %d: %s\n", __LINE__, #x);                                                \
            std::exit(1);                                                                              \
        }                                                                                              \
    } while (false)
struct Box {
    Point center, forward;
    double half, length;
};
double gap(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
double separation(const Box &a, const Box &b) {
    double d = -1e10;
    for (const auto f : {a.forward, b.forward})
        for (const auto axis : {f, Point{-f.y, f.x}}) {
            auto projection = [&](Box r) {
                return r.half * std::abs(axis.x * r.forward.x + axis.y * r.forward.y) +
                       r.length * std::abs(axis.y * r.forward.x - axis.x * r.forward.y);
            };
            d = std::max(
                d, std::abs((a.center.x - b.center.x) * axis.x + (a.center.y - b.center.y) * axis.y) -
                       projection(a) - projection(b));
        }
    return d;
}
double circle(const Box &a, Point b, double radius) {
    const double x = b.x - a.center.x, y = b.y - a.center.y;
    return std::hypot(std::max(0., std::abs(a.forward.x * x + a.forward.y * y) - a.half),
                      std::max(0., std::abs(a.forward.x * y - a.forward.y * x) - a.length)) -
           radius;
}
struct Measure {
    double minimum = 1000;
    Point at{};
    Point hit{};
    void test(double d, Point a, Point b) {
        if (d < minimum) {
            minimum = d;
            at = a;
            hit = b;
        }
    }
    void log(const char *k) {
        printf("%s %.5fm at %.2f %.2f vs %.2f %.2f\n", k, minimum, at.x, at.y, hit.x, hit.y);
    }
};
void roundtrip() {
    Story story;
    auto &ledger = story.contracts;
    desk::StoryDesk ui;
    CHECK(desk::surveyFarm(story, ui) && desk::startFarm(story, ui) && desk::plantFarm(story, ui));
    CHECK(desk::toAugust(story, ui) && desk::dispatchHarvest(story, ui));
    story.step(story.farm.cart - 1);
    const auto harvest = farmtraffic::cart(story.farm);
    story.step();
    CHECK(story.setOrders(h::Priority::Home));
    story.step();
    CHECK(h::busy(ledger));
    const auto start = c::sample(ledger);
    CHECK(start.visible && start.local && start.cargo > 0 && start.worker == 20004 && !start.homebound);
    CHECK(gap(harvest.at, start.axle) < .1 &&
          gap(farmtraffic::offset(harvest.at, harvest.forward, c::Pull), start.carrier) < .1);
    auto replay = [&]() {
        const auto before = c::tracked(ledger, story.farm);
        Story next;
        const auto disk = story.save();
        CHECK(!disk.empty() && next.load(disk) && next.save() == disk);
        const auto after = c::tracked(next.contracts, next.farm);
        CHECK(before.serial == after.serial && before.visible == after.visible &&
              gap(before.axle, after.axle) == 0 && gap(before.carrier, after.carrier) == 0 &&
              before.yaw == after.yaw && before.workerYaw == after.workerYaw &&
              before.cargo == after.cargo && before.leftWheel == after.leftWheel &&
              before.rightWheel == after.rightWheel);
        story = std::move(next);
    };
    replay();
    int roadSerial = 0;
    bool fieldPickup = false;
    for (int tick = 0; tick < 8000; ++tick) {
        const auto view = c::tracked(ledger, story.farm);
        if (view.serial && view.visible && !view.field && !view.local && !view.homebound) {
            CHECK(view.cargo > 0 && gap(view.axle, c::Store) < .01);
            roadSerial = view.serial;
            break;
        }
        if (view.field && !fieldPickup) {
            replay();
            fieldPickup = true;
        }
        story.step();
    }
    CHECK(roadSerial > 1);
    story.step(1300);
    const auto mid = c::sample(ledger);
    story.paused = true;
    story.step(45);
    CHECK(gap(c::sample(ledger).axle, mid.axle) == 0);
    story.paused = false;
    story.blocked = true;
    story.step(30);
    CHECK(gap(c::sample(ledger).axle, mid.axle) == 0);
    story.blocked = false;
    replay();
    story.step(1300);
    const auto unloaded = c::sample(ledger);
    CHECK(unloaded.homebound && !unloaded.loaded && !unloaded.cargo &&
          gap(c::Home, unloaded.axle) < 1e-9);
    replay();
    story.step(1300);
    CHECK(h::busy(ledger));
    replay();
    story.step(1299);
    CHECK(gap(start.axle, c::sample(ledger).axle) < .006);
    story.step();
    CHECK(int(ledger.receipts.size()) == roadSerial && !c::sample(ledger).visible);
    const auto parked = c::tracked(ledger, story.farm);
    CHECK(parked.waiting && parked.visible && !parked.cargo && gap(parked.axle, c::Store) < .001);
    replay();
    auto previous = parked;
    bool pickup = false, loaded = false;
    for (int tick = 0; tick < 7000; ++tick) {
        story.step();
        const auto view = c::tracked(ledger, story.farm);
        CHECK(view.visible && view.worker == 20004);
        CHECK(gap(view.axle, previous.axle) < .10 && gap(view.carrier, previous.carrier) < .17);
        if (view.field && !view.loaded && !pickup) {
            replay();
            pickup = true;
        }
        if (view.field && view.loaded && !loaded) {
            replay();
            loaded = true;
        }
        if (loaded && !view.field)
            break;
        previous = view;
    }
    CHECK(pickup && loaded);
    CHECK(story.setOrders(h::Priority::Off));
    CHECK(!c::tracked(ledger, story.farm).visible);
}
void fieldLegs() {
    h::State orders;
    orders.lastTick = 0;
    orders.priority = h::Priority::Home;
    CHECK(h::reserved(orders));
    const auto parked = c::teamster({});
    CHECK(parked.key == 30004 && !parked.working);
    for (int site = 215; site <= 219; ++site) {
        regionalfarm::State farm;
        farm.site = site;
        farm.stage = 2;
        const int duration = regionalfarm::plan(site).deliveryTicks;
        c::Pose previous;
        for (int tick = duration; tick > 0; --tick) {
            orders.fieldApproach = tick;
            const auto drive = c::tracked(orders, farm);
            CHECK(drive.visible && drive.field && !drive.loaded && drive.worker == 20004);
            CHECK(c::teamster(drive).key == parked.key);
            if (tick == duration)
                CHECK(gap(parked.at, drive.carrier) < .001);
            else {
                CHECK(gap(previous.axle, drive.axle) < .06 &&
                      gap(previous.carrier, drive.carrier) < .16);
                CHECK(std::abs(drive.workerYaw - previous.workerYaw) < 8.);
            }
            previous = drive;
        }
        orders.fieldApproach = 0;
        farm.transit = 12;
        for (int tick = duration; tick > 0; --tick) {
            farm.cart = tick;
            const auto drive = c::tracked(orders, farm);
            CHECK(drive.visible && drive.field && drive.loaded && drive.cargo == 12);
            CHECK(!c::sample(orders, farm).visible);
            CHECK(gap(previous.axle, drive.axle) < .06 && gap(previous.carrier, drive.carrier) < .16);
            CHECK(std::abs(drive.workerYaw - previous.workerYaw) < 8.);
            previous = drive;
        }
        CHECK(gap(previous.carrier, parked.at) < .06);
    }
    orders.priority = h::Priority::Off;
    CHECK(!h::reserved(orders));
}
int main() {
    Measure wagon, trees, company, staticWorld, shoulder;
    std::vector<Box> fixed;
    auto add = [&](mill::House b) { fixed.push_back({{b.x, b.y}, {1, 0}, b.halfX, b.halfY}); };
    for (const auto &b : mill::Buildings)
        add(b);
    for (const auto &b : mill::Roadside)
        add(b);
    add({"bridge", 38, -4.5, 5.1, .13});
    add({"bridge", 38, 4.5, 5.1, .13});
    add({"smithy", 15, -12, 4.8, 4.5});
    add({"depot", 237.65, -5.85, 1., 1.1});
    for (int i = 215; i <= 219; ++i)
        add({"farm", double(i), -10.675, 5.5, 7.075});
    std::vector<woods::Specimen> vegetation;
    for (const auto &w : woods::plant())
        if (w.kind != woods::Species::Grass && w.x > 9 && w.y > -14 && w.y < 8)
            vegetation.push_back(w);
    std::vector<Point> army;
    Village v;
    for (const auto &person : v.people)
        army.push_back(person.pos);
    CHECK(v.order(mill::Square));
    v.step(1400);
    for (const auto &person : v.people)
        army.push_back(person.pos);
    army.push_back({233.8, -3.43});
    std::vector<Point> southern;
    for (int n = 0; n <= 380; ++n) {
        std::vector<cast::Figure> convoy;
        convoy.push_back(c::teamster({}));
        for (int col = 0; col < 2; ++col)
            for (int i = 0; i < 12; ++i)
                convoy.push_back({1 + 12 * col + i, cast::Look::Militia,
                                  cast::patrol::place(n * .1, col, i), 0., true, -1, true});
        c::reserveLane(convoy);
        CHECK(convoy[0].at.x == c::teamster({}).at.x);
        for (int seat = 0; seat < 12; ++seat) {
            const auto at = convoy[seat + 13].at;
            CHECK(gap(convoy[seat + 1].at, cast::patrol::place(n * .1, 0, seat)) == 0);
            CHECK(convoy[seat + 13].key == 13 + seat);
            if (seat)
                CHECK(gap(at, convoy[seat + 12].at) > .60);
            for (const auto &building : fixed)
                CHECK(circle(building, at, .24) > 0.);
            southern.push_back(at);
        }
    }
    bool southConflict = false;
    double speed = 0, pace = 0, steer = 0, height = 0;
    for (const auto target : {h::Target::Home, h::Target::Households, h::Target::Independent}) {
        const bool local = target == h::Target::Households;
        const int duration = local ? h::LocalTicks : h::RoadTicks;
        h::Receipt record;
        record.serial = 1;
        record.gross = 12;
        record.ration = local ? 1 : 2;
        record.target = target;
        c::Pose last;
        for (int leg = 0; leg < 2; ++leg) {
            record.status = !leg                               ? h::Status::Outbound
                            : target == h::Target::Independent ? h::Status::Returning
                                                               : h::Status::Delivered;
            for (int t = duration; t >= 0; --t) {
                record.remaining = t;
                auto sample = c::sample(record);
                if (!t && record.status == h::Status::Delivered) {
                    CHECK(!sample.visible);
                    break;
                }
                CHECK(sample.visible && sample.worker == 20004 && sample.homebound == bool(leg));
                CHECK(sample.cargo == (record.status == h::Status::Delivered ? 0 : h::payload(record)));
                if (last.visible) {
                    CHECK(std::abs(sample.workerYaw - last.workerYaw) < 5.);
                    CHECK(std::abs(sample.leftWheel - last.leftWheel) < .31 &&
                          std::abs(sample.rightWheel - last.rightWheel) < .31);
                    speed = std::max(speed, gap(last.axle, sample.axle) * Hz);
                    pace = std::max(pace, gap(last.carrier, sample.carrier) * Hz);
                    steer = std::max(steer, std::abs(last.yaw - sample.yaw));
                    height = std::max(height, std::abs(last.height - sample.height));
                }
                const auto p = sample.axle;
                CHECK(c::occupies(sample, p) && c::occupies(sample, sample.carrier));
                if (p.x > 30 && p.x < 38 && !local) {
                    CHECK(!c::occupies(sample, cast::patrol::place(p.x, 0, 0)));
                    southConflict |= c::occupies(sample, cast::patrol::place(p.x, 1, 0));
                }
                if (p.x < 41 && target == h::Target::Home)
                    for (const auto &point : southern)
                        if (std::abs(point.x - p.x) < 2.2)
                            CHECK(!c::occupies(sample, point, .30));
                const auto forward = sample.forward;
                const auto pull = sample.carrier;
                if (!local && p.x > 86 && p.x <= 196) {
                    CHECK(std::abs(p.y) + .68 <= mill::Shoulder);
                    CHECK(std::abs(pull.y) + .23 <= mill::Shoulder);
                }
                for (auto part :
                     {Box{p, forward, 1.04, .68}, Box{c::shift(p, forward, 1.17, 0), forward, .20, .44},
                      Box{pull, forward, .23, .23}}) {
                    for (const auto &b : fixed)
                        staticWorld.test(separation(part, b), p, b.center);
                    for (const auto &w : vegetation)
                        if (std::abs(w.x - p.x) < 8 && std::abs(w.y - p.y) < 7)
                            trees.test(circle(part, {w.x, w.y},
                                              w.sx * (w.kind == woods::Species::Shrub ? .70 : .52)),
                                       p, {w.x, w.y});
                    for (auto member : army)
                        company.test(circle(part, member, .24), p, member);
                    if (p.x < 67 && target == h::Target::Home)
                        for (int tick = 0; tick < draft::Lap; tick++) {
                            const auto &a = draft::cartPose(tick);
                            if (std::abs(a.at.x - p.x) > 8.)
                                continue;
                            wagon.test(separation(part, {a.world(1.6, 0.), {a.c, a.s}, 3.7, 1.30}), p,
                                       a.at);
                        }
                    if (p.x >= 31.5 && p.x <= 44.5)
                        shoulder.test(std::abs(part.center.y) - part.length - 1.5, p, p);
                }
                last = sample;
            }
            CHECK(gap(last.axle, leg ? c::Store : local ? c::Cottage : c::Home) < .006);
        }
    }
    printf("Long %.3f local %.3f. Max axle %.4fm/s step %.4fm/s yaw %.4fdeg/tick rise %.4fm/tick\n",
           c::road().d.back(), c::LocalLength, speed, pace, steer, height);
    staticWorld.log("Buildings & railing");
    trees.log("Woodland");
    company.log("Default ranks and Ruth");
    wagon.log("All draft phases");
    shoulder.log("Infantry lane");
    CHECK(staticWorld.minimum > 0 && trees.minimum > 0 && company.minimum > 0 && wagon.minimum > 0 &&
          shoulder.minimum > 0);
    CHECK(speed < 1.9 && pace < 2.3 && steer < 5 && height < .01);
    CHECK(southConflict); // Negative control reproduces the unmodified second column conflict.
    fieldLegs();
    roundtrip();
    printf("%d checks\n", checks);
}
