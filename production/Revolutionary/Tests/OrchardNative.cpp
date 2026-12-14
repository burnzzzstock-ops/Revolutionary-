#include "OrchardLedger.h"
#include "Private/Tests/HarvestSmoke.h"
#include <cstdlib>
#include <cstdio>

using namespace rev;
using namespace rev::ridge;
static int checks = 0, reloads = 0;
#define CHECK(x)                                                                                       \
    do {                                                                                               \
        ++checks;                                                                                      \
        if (!(x)) {                                                                                    \
            std::printf("FAIL %d: %s\n", __LINE__, #x);                                                \
            std::exit(1);                                                                              \
        }                                                                                              \
    } while (false)
static double gap = 10., speed = 0.;
static void same(Point a, Point b) { CHECK(a.x == b.x && a.y == b.y); }
static void reopen(Story &s, int version = 12) {
    disk::VillageCodec village;
    const auto raw = village.encode(s);
    if (raw.empty())
        printf("encode empty at %.4f %.4f tick %d route %d\n", s.band.x, s.band.y, s.ticks,
               s.ridgeTick);
    CHECK(raw.find("RV-VILLAGE " + std::to_string(version) + " ") == 0);
    Village simple;
    CHECK(village.decode(raw, simple) == disk::Status::Valid && village.encode(simple) == raw);
    same(simple.band, s.band);
    same(simple.destination, s.destination);
    same(simple.pending, s.pending);
    if (version == 12) {
        auto bad = raw;
        bad.replace(11, 2, "11");
        CHECK(village.decode(bad, simple) == disk::Status::Invalid && village.encode(simple) == raw);
        bad = raw;
        const auto mark = bad.find("RIDGE 1 ") + 8;
        bad.replace(mark, bad.find(' ', mark) - mark, "999999");
        CHECK(village.decode(bad, simple) == disk::Status::Invalid && village.encode(simple) == raw);
        bad = raw;
        bad.replace(11, 2, "13");
        CHECK(village.decode(bad, simple) == disk::Status::Unsupported &&
              village.encode(simple) == raw);
    }
    Story next;
    disk::StoryCodec codec;
    auto data = codec.encode(s);
    CHECK(!data.empty() && codec.decode(data, next) == disk::Status::Valid && next.save() == s.save());
    CHECK(next.people.size() == s.people.size() && next.ticks == s.ticks && next.officer == s.officer);
    CHECK(next.delay == s.delay && next.ridgeTick == s.ridgeTick &&
          next.ridgeReturning == s.ridgeReturning);
    for (const auto &m : s.people) {
        auto *p = next.find(m.id);
        CHECK(p && p->health == m.health && p->name == m.name);
        same(m.pos, p->pos);
        same(m.pos, simple.find(m.id)->pos);
    }
    Story live = s, replayed = next;
    live.step(53);
    replayed.step(53);
    CHECK(!live.save().empty() && live.save() == replayed.save());
    ++reloads;
    s = std::move(next);
}
static void tick(Story &s) {
    const Point start = s.band;
    std::vector<Point> positions;
    for (const auto &m : s.people)
        if (company::personal(m))
            positions.push_back(m.pos);
    const int old = s.ridgeTick;
    s.step();
    CHECK(march::distance(start, s.band) <= 3.5 / Hz + 1e-8);
    if (!old && !s.ridgeTick && !s.ridgeReturning)
        return;
    size_t n = 0;
    for (const auto &m : s.people)
        if (company::personal(m)) {
            Point a = positions[n++], b = m.pos;
            speed = std::max(speed, march::distance(a, b));
            CHECK(march::distance(a, b) <= march::Stride + 1e-8);
            CHECK(clear(a, b, s.ridgeClosed));
            size_t j = 0;
            for (const auto &other : s.people)
                if (company::personal(other)) {
                    if (other.id == m.id)
                        break;
                    const auto p = positions[j++];
                    if (std::abs(p.x - a.x) < 1.2 && std::abs(p.y - a.y) < 1.2)
                        gap = std::min(gap, march::swept(a, b, p, other.pos));
                }
        }
}
static void reach(Story &s, Point dest) {
    for (int i = 0; i < 4300; ++i) {
        tick(s);
        if (s.delay || s.ridgeReturning || march::distance(s.band, dest) > .001)
            continue;
        if (s.ridgeTick)
            return;
        const auto poses = march::targets(s);
        size_t k = 0;
        bool all = true;
        for (const auto &m : s.people)
            if (company::personal(m) && march::distance(poses[k++], m.pos) > .005)
                all = false;
        if (all)
            return;
    }
    printf("Wanted %.1f %.1f now %.3f %.3f cursor=%d officer=%d join=%d delay=%d\n", dest.x, dest.y,
           s.band.x, s.band.y, s.ridgeTick, s.officer, s.ridgeReturning, s.delay);
    CHECK(false);
}
static void trip(int count) {
    Story s;
    s.town = {5000, 5000, 5000, 5000, 5000};
    while (s.count() < count)
        CHECK(s.recruit(false));
    reopen(s, 10);
    CHECK(s.order(Gate));
    reopen(s);
    CHECK(!s.order({165, 134}) && !s.order({182, 55}));
    reach(s, Gate);
    printf("Native %d reached %.2f %.2f lead %.2f %.2f tail %.2f %.2f tick %d\n", s.count(), s.band.x,
           s.band.y, s.people[0].pos.x, s.people[0].pos.y, s.people.back().pos.x, s.people.back().pos.y,
           s.ticks);
    CHECK(s.ridgeTick == PaceTicks && s.away() && !s.recruit(false) && !s.defend() && !s.commission(8));
    const auto actual = march::targets(s);
    for (const auto &m : s.people) {
        CHECK(m.pos.y > 104. && m.pos.x > 174.);
        same(m.pos, actual[m.id - 1]);
    }
    auto malformed = s;
    malformed.people[0].pos.y -= .2;
    CHECK(malformed.save().empty());
    malformed = s;
    CHECK(malformed.control(1));
    malformed.people[0].pos = malformed.people[1].pos;
    CHECK(malformed.save().empty());
    reopen(s);
    CHECK(s.order(mill::Square) && s.delay > 200);
    reopen(s);
    s.step(s.delay - 1);
    CHECK(s.ridgeTick == PaceTicks);
    tick(s);
    CHECK(s.ridgeTick == PaceTicks - 1);
    for (int n = 0; n < 330; ++n)
        tick(s);
    CHECK(s.order(Gate));
    reopen(s);
    const auto marker = s.ridgeTick;
    s.step(s.delay - 1);
    CHECK(s.ridgeTick < marker);
    const int turn = s.ridgeTick;
    tick(s);
    CHECK(s.ridgeTick == turn + 1);
    reach(s, Gate);
    CHECK(s.order(mill::Square));
    reach(s, mill::Square);
    reopen(s, 11);
    CHECK(s.order({12, 0}));
    reach(s, {12, 0});
    reopen(s, 10);
}
static void possession() {
    Story s;
    CHECK(s.order(Gate));
    reach(s, Gate);
    CHECK(s.control(1));
    const Point former = s.find(1)->pos;
    for (int n = 0; n < 12; ++n)
        CHECK(s.walk({.16, 0}));
    const auto officer = s.find(1)->pos;
    CHECK(s.order(Fork));
    s.step(s.delay);
    for (int i = 0; i < 225; ++i)
        tick(s);
    CHECK(s.band.y < 115 && s.officer == 1);
    same(s.find(1)->pos, officer);
    reopen(s);
    s.paused=true;
    CHECK(s.setRidgeClosed(true));
    s.paused=false;
    CHECK(s.control(0) && s.ridgeReturning == 1 && !s.ridgePath.empty());
    CHECK(s.setRidgeClosed(false));
    CHECK(!s.setRidgeClosed(true));
    reopen(s);
    CHECK(!s.control(2));
    for (int i = 0; i < 80; ++i)
        tick(s);
    CHECK(march::distance(former, s.find(1)->pos) > 10.);
    reopen(s);
    reach(s, Fork);
    reopen(s, 11);
    CHECK(s.control(1));
    const auto pose = s.find(1)->pos;
    for (int k = 1; k <= PaceTicks; ++k) {
        auto goal = Foot.at(station(k), pose.y);
        auto p = s.find(1)->pos;
        CHECK(s.walk({goal.x - p.x, goal.y - p.y}));
        s.step();
        if (k == 444)
            reopen(s);
    }
    CHECK(s.find(1)->pos.y > 149. && s.band.y == 0);
    CHECK(s.control(0) && s.ridgeReturning == 1);
    reopen(s);
    reach(s, Fork);
    reopen(s, 11);
}
static void harvest() {
    Story s;
    desk::StoryDesk ui;
    CHECK(desk::surveyFarm(s, ui) && desk::startFarm(s, ui) && desk::plantFarm(s, ui));
    CHECK(desk::toAugust(s, ui) && desk::dispatchHarvest(s, ui));
    s.step(s.farm.cart);
    CHECK(s.farm.bin == 24 && s.farm.depot == 12 && s.count() == 18);
    Ledger supply;
    CHECK(!supply.cart.send(s) && s.assignFarm(2));
    CHECK(s.order(Gate));
    CHECK(supply.cart.send(s) && !supply.cart.send(s));
    auto restore = [&]() {
        const auto data = supply.save(s);
        CHECK(!data.empty());
        Story next;
        Ledger trip;
        CHECK(trip.restore(data, next) && trip.save(next) == data);
        same(next.band, s.band);
        same(next.people.front().pos, s.people.front().pos);
        same(trip.cart.at(), supply.cart.at());
        same(trip.crew.worker(1), supply.crew.worker(1));
        auto bad = data;
        bad.back() ^= 8;
        CHECK(!trip.restore(bad, next) && trip.save(next) == data);
        ++reloads;
        s = std::move(next);
        supply = trip;
    };
    restore();
    auto walk = [&](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            const auto before = s.band, axle = supply.cart.at();
            CHECK(supply.tick(s));
            CHECK(march::distance(s.band, before) <= 3.5 / Hz + 1e-7);
            CHECK(march::distance(supply.cart.at(), axle) < .081);
            for (auto &m : s.people)
                if (company::personal(m)) {
                    const double angle = Cart.angle(supply.cart.station(supply.cart.distanceTicks));
                    convoy::Pose pose;
                    pose.visible = true;
                    pose.axle = supply.cart.at();
                    pose.forward = {-std::cos(angle), -std::sin(angle)};
                    CHECK(!convoy::occupies(pose, m.pos, .30));
                    CHECK(!s.ridgeClosed || !mill::inside(Cut, m.pos.x, m.pos.y, .38));
                    CHECK(march::distance(m.pos, supply.crew.worker(0)) > .60 &&
                          march::distance(m.pos, supply.crew.worker(1)) > .60);
                }
        }
    };
    walk(430);
    CHECK(supply.close(s) && !supply.close(s));
    walk(1430);
    CHECK(s.ridgeClosed && s.band.y > 65. && s.band.y < 69. && supply.cart.at().y > 66. &&
          supply.cart.aboard == 12);
    const auto wait = s.band, cart = supply.cart.at();
    walk(30);
    same(s.band, wait);
    same(cart, supply.cart.at());
    CHECK(supply.crew.assign() && !supply.crew.assign() && supply.crew.timber == 2);
    walk(Washout::Journey);
    CHECK(supply.crew.phase == Washout::Repair);
    restore();
    reopen(s);
    s.paused = true;
    const int t = s.ticks;
    walk(30);
    CHECK(s.ticks == t && !supply.crew.elapsed);
    s.paused = false;
    walk(Washout::Work - 1);
    same(s.band, wait);
    same(cart, supply.cart.at());
    walk(1);
    CHECK(!s.ridgeClosed && s.band.y > wait.y && supply.cart.at().y > cart.y);
    restore();
    for (int i = 0; i < 2000 && supply.cart.leg == 1; ++i)
        walk(1);
    CHECK(supply.cart.leg == 2 && supply.cart.received == 12 && !supply.cart.aboard);
    CHECK(s.ridgeTick == PaceTicks && supply.crew.phase == Washout::Reopened);
    restore();
    CHECK(s.order(mill::Square));
    walk(HaulTicks);
    CHECK(!s.ridgeTick && !s.delay && march::distance(s.band, mill::Square) < 1e-8);
    CHECK(supply.cart.leg == 3 && supply.cart.received == 12 && s.farm.bin == 24 &&
          s.farm.produced == 36 && s.farm.collected == 12);
    restore();
    reopen(s, 11);
    printf("Harvest at native closure %.3f vs loaded cart %.3f; 36 grain = %d bin + %d received; empty "
           "cart at Mill.\n",
           wait.y, cart.y, s.farm.bin, supply.cart.received);
}
static void releaseAfterReturn() {
    Story s;
    CHECK(s.order({FootX, 52.}));
    reach(s, s.pending);
    reopen(s);
    CHECK(s.ridgeTick > 0 && s.ridgeTick < PaceTicks);
    CHECK(s.order(Gate));
    reach(s, Gate);
    CHECK(s.control(1));
    for (int i = 0; i < 12; ++i)
        CHECK(s.walk({.16, 0.}));
    const auto person = s.find(1)->pos;
    CHECK(s.order({12, 0}));
    s.step(2900);
    CHECK(s.band.x == 12. && s.ridgeTick == 0 && s.away());
    same(person, s.find(1)->pos);
    reopen(s);
    CHECK(s.control(0) && s.ridgeReturning == 1);
    reopen(s);
    s.step(2650);
    CHECK(!s.away() && s.find(1)->pos.x < 20.);
    reopen(s, 10);
}
int main() {
    trip(24);
    trip(100);
    possession();
    releaseAfterReturn();
    harvest();
    CHECK(gap >= march::Gap - 1e-8 && speed <= march::Stride + 1e-8);
    printf("PASS %d checks %d reopens min gap %.5fm peak %.5fm/tick\n", checks, reloads, gap, speed);
}
