#pragma once
#include "Domain/OrchardRoad.h"
#include "GrainConvoy.h"
#include "Interface/StoryJournal.h"
namespace rev::ridge {
// Fixture ledger for the native road test, separate from production contracts.
struct Washout {
    enum Phase { Open, Closed, Approach, Repair, Returning, Reopened };
    int phase = Open, elapsed = 0, timber = 4;
    static constexpr int Journey = 44 * Hz, Work = 30 * Hz;
    static constexpr int Names[2] = {21001, 21002}; // unique Orchard workers, no loaned Mill staff
    bool shut() const { return phase >= Closed && phase <= Repair; }
    bool busy() const { return phase >= Approach && phase <= Returning; }
    bool assign() {
        if (phase != Closed || timber < 2)
            return false;
        timber -= 2;
        phase = Approach;
        return true;
    }
    Point worker(int i) const {
        const double t = phase == Approach    ? double(elapsed) / Journey
                         : phase == Repair    ? 1.
                         : phase == Returning ? 1. - double(elapsed) / Journey
                                              : 0.;
        return {i ? 183.7 : 172.4, 137. - 62. * t};
    }
    void step() {
        if (!busy())
            return;
        if (++elapsed == (phase == Repair ? Work : Journey)) {
            elapsed = 0;
            ++phase;
        }
    }
    bool valid() const {
        return phase >= Open && phase <= Reopened && timber == (phase < Approach ? 4 : 2) &&
               elapsed >= 0 && (busy() ? elapsed < (phase == Repair ? Work : Journey) : elapsed == 0);
    }
};
struct Freight {
    int distanceTicks = 0, leg = 0, aboard = 0, received = 0, baseline = 0;
    bool send(Story &s) {
        if (leg || s.farm.cart || s.farm.stage != 2 || s.farm.depot < 12 || s.farm.crew > 2 ||
            harvestcontract::reserved(s.contracts) || s.paused || s.occupied() || s.blocked)
            return false;
        baseline = s.farm.collected;
        s.farm.collected += 12;
        s.farm.depot -= 12;
        aboard = 12;
        leg = 1;
        return true;
    }
    double station(int t) const { return -Spur + (Cart.length() + Spur) * t / HaulTicks; }
    Point at() const { return Cart.at(station(distanceTicks)); }
    Point driver() const {
        const double a = Cart.angle(station(distanceTicks));
        return convoy::shift(at(), {std::cos(a), std::sin(a)}, -convoy::Pull, 0.);
    }
    void step(bool shut) {
        if (leg != 1 && leg != 2)
            return;
        const int next = distanceTicks + (leg == 1 ? 1 : -1);
        if (shut && mill::intersects(Cut, at(), Cart.at(station(next)), 1.70))
            return;
        distanceTicks = next;
        if (leg == 1 && distanceTicks == HaulTicks) {
            received = aboard;
            aboard = 0;
            leg = 2;
        }
        if (leg == 2 && !distanceTicks)
            leg = 3;
    }
    bool valid(const Story &s) const {
        return !leg ? (!distanceTicks && !aboard && !received && !baseline)
                    : leg >= 1 && leg <= 3 && baseline >= 0 && baseline <= 312 &&
                          s.farm.collected == baseline + 12 && distanceTicks >= 0 &&
                          distanceTicks <= HaulTicks &&
                          (leg == 1
                               ? (distanceTicks < HaulTicks && aboard == 12 && !received)
                               : (!aboard && received == 12 && ((leg == 2) == (distanceTicks > 0))));
    }
};

struct Ledger {
    Washout crew;
    Freight cart;
    bool close(Story &s) {
        if (crew.phase != Washout::Open || mill::inside(Cut, cart.at().x, cart.at().y, 1.70) ||
            !s.setRidgeClosed(true))
            return false;
        crew.phase = Washout::Closed;
        return true;
    }
    bool tick(Story &s) {
        if (s.paused)
            return true;
        crew.step();
        if (!crew.shut() && s.ridgeClosed && !s.setRidgeClosed(false))
            return false;
        s.step();
        if (!s.blocked && !s.occupied())
            cart.step(s.ridgeClosed);
        return true;
    }
    std::string save(const Story &s) const {
        if (!crew.valid() || !cart.valid(s) || crew.shut() != s.ridgeClosed ||
            (s.ridgeClosed && mill::inside(Cut, cart.at().x, cart.at().y, 1.70)))
            return {};
        auto state = disk::StoryCodec{}.encode(s);
        if (state.empty())
            return {};
        std::ostringstream out;
        out << "RIDGE-TEST 1 " << crew.phase << ' ' << crew.elapsed << ' ' << crew.timber << ' '
            << cart.distanceTicks << ' ' << cart.leg << ' ' << cart.aboard << ' ' << cart.received
            << ' ' << cart.baseline << '\n'
            << state;
        return disk::pack(1, out.str());
    }
    bool restore(const std::string &bytes, Story &s) {
        auto record = disk::unpack(bytes);
        const auto split = record.body.find('\n');
        if (record.status != disk::Status::Valid || split > 160)
            return false;
        Ledger next;
        Story restored;
        std::istringstream in(record.body.substr(0, split));
        std::string tag;
        int ver = 0;
        auto &a = next.crew;
        auto &b = next.cart;
        if (!(in >> tag >> ver >> a.phase >> a.elapsed >> a.timber >> b.distanceTicks >> b.leg >>
              b.aboard >> b.received >> b.baseline) ||
            tag != "RIDGE-TEST" || ver != 1 ||
            disk::StoryCodec{}.decode(record.body.substr(split + 1), restored) != disk::Status::Valid ||
            next.save(restored) != bytes)
            return false;
        *this = next;
        s = std::move(restored);
        return true;
    }
};
} // namespace rev::ridge
