// Standalone seeded action and endurance test. Build separately from VillageTests.cpp.
// No renderer, system clock, network, disk saves or external test dependencies.
#include "../Source/Revolutionary/Domain/Village.h"
#include "../Source/Revolutionary/Domain/Inventory.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_set>
#include <utility>

namespace {
using namespace rev;

struct Sequence {
    std::uint32_t state;
    int pick(int bound) {
        // Fixed algorithm so a reported seed replays across standard libraries.
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<int>(state % static_cast<std::uint32_t>(bound));
    }
};
struct Totals {
    int actions=0, saves=0, corruptions=0, active=0, resolved=0, commissions=0, appointments=0;
    int simulated=0;
};

bool nonnegative(Stock s) {
    return s.food >= 0 && s.timber >= 0 && s.funds >= 0 && s.arms >= 0 && s.ammunition >= 0;
}
bool validPoint(Point p) { return std::isfinite(p.x) && std::isfinite(p.y); }
bool officerRole(Role r) { return r == Role::Lieutenant || r == Role::Sergeant; }

#define VERIFY(test) do { if (!(test)) return failed(#test,__LINE__); } while (false)

struct Scenario {
    int seed;
    Sequence sequence;
    Totals& totals;
    Village v;
    int iteration=-1, action=-1;

    Scenario(int seedIn, Totals& collected)
        : seed(seedIn), sequence{static_cast<std::uint32_t>(seedIn)}, totals(collected) {}

    bool failed(const char* condition, int line) const {
        std::fprintf(stderr,
            "FAIL Stress.cpp:%d seed=%d iteration=%d action=%d tick=%d band=%d people=%zu "
            "forces=%zu officer=%d | %s\n",
            line,seed,iteration,action,v.ticks,v.count(),v.people.size(),v.forces.size(),v.officer,condition);
        return false;
    }
    bool invariants() const {
        VERIFY(v.ticks >= 0 && v.delay >= 0 && v.cooldown >= 0 && v.workers() >= 0);
        VERIFY(v.support >= 0 && v.support <= 100);
        VERIFY(nonnegative(v.town) && nonnegative(v.army) && nonnegative(v.cargo) && nonnegative(v.pack) && inventory::valid(v));
        VERIFY(v.wagon >= 0 && v.wagon < 44*Hz && validPoint(v.wagonPosition()));
        VERIFY(v.carry.valid() && v.trips >= 0 && v.priority >= 0 && v.priority <= 2);
        VERIFY(validPoint(v.band) && validPoint(v.destination) && validPoint(v.pending));
        VERIFY(std::isfinite(v.enemyX()));
        for (const auto& b : v.buildings) VERIFY(validPoint(b.pos));

        std::unordered_set<int> ids, leaders;
        for (const auto& f : v.forces) {
            VERIFY(f.leader > 0 && leaders.insert(f.leader).second && nonnegative(f.stores));
            const auto* general = v.find(f.leader);
            VERIFY(general && general->role == Role::General && general->force == f.leader);
            VERIFY(f.founded >= 0 && f.founded <= v.ticks);
            const auto& s = f.strategy;
            VERIFY(s.force == f.leader && s.lastTick >= f.founded && s.lastTick <= v.ticks);
            VERIFY(s.metres >= 0 && s.metres <= generals::RoadLength);
            VERIFY(s.foodDebt >= 0 && s.foodDebt < generals::PersonSecondsPerFood);
            VERIFY(s.hireClock >= 0 && s.hireClock <= generals::MusterSeconds);
        }
        int lieutenant=0, sergeant=0, direct=0;
        for (const auto& p : v.people) {
            VERIFY(p.id > 0 && !p.name.empty() && ids.insert(p.id).second);
            VERIFY(p.health >= 0 && p.health <= 100 && p.loyalty >= 0 && p.loyalty <= 100 && validPoint(p.pos));
            if (p.force) {
                VERIFY(leaders.count(p.force) && !officerRole(p.role));
                VERIFY((p.role == Role::General) == (p.id == p.force));
            } else {
                VERIFY(p.role != Role::General);
                if (p.health > 0) ++direct;
                if (p.role == Role::Lieutenant) { VERIFY(!lieutenant); lieutenant = p.id; }
                if (p.role == Role::Sergeant) { VERIFY(!sergeant); sergeant = p.id; }
            }
        }
        VERIFY(direct <= BandCap && v.count() == direct);
        VERIFY(v.officerId(Role::Lieutenant) == lieutenant && v.officerId(Role::Sergeant) == sergeant);
        if (v.officer) {
            const auto* p = v.find(v.officer);
            VERIFY(p && p->health > 0 && !p->force && officerRole(p->role));
        }
        return true;
    }

    // Simulate a restart. Compare continued play against an uninterrupted copy
    // advanced in two smaller batches. Then use the reloaded copy for later actions.
    bool checkpoint(int ticks) {
        if (!invariants()) return false;
        const auto record = v.save();
        Village restored;
        VERIFY(!record.empty() && restored.load(record) && restored.save() == record);
        ++totals.saves;
        if (v.defense == Defense::Approaching) ++totals.active;
        if (v.defense == Defense::Lost || v.defense == Defense::Won) ++totals.resolved;

        std::string damaged = record;
        const auto offset = static_cast<std::size_t>(sequence.pick(static_cast<int>(record.size())));
        damaged[offset] ^= 1;
        VERIFY(!restored.load(damaged) && restored.save() == record);
        VERIFY(!restored.load(record.substr(0,record.size()/2)) && restored.save() == record);
        totals.corruptions += 2;

        const int before = v.ticks;
        const bool paused = v.paused;
        const int first = sequence.pick(ticks+1);
        v.step(first);
        v.step(ticks-first);
        restored.step(ticks);
        VERIFY(v.ticks == before + (paused ? 0 : ticks) && restored.save() == v.save());
        if (paused) VERIFY(v.save() == record);
        v = std::move(restored);
        return invariants();
    }
    bool takeAction() {
        ++totals.actions;
        const int id = v.people[static_cast<std::size_t>(sequence.pick(static_cast<int>(v.people.size())))].id;
        const auto role = sequence.pick(2) ? Role::Sergeant : Role::Lieutenant;
        action = sequence.pick(18);
        switch (action) {
        case 0: v.paused = !v.paused; break;
        case 1: v.blocked = !v.blocked; break;
        case 2: v.slow = !v.slow; break;
        case 3: v.control(v.officerId(role)); break;
        case 4: {
            const auto* p = v.find(id);
            const bool eligible = p && !p->force && p->health > 0 && officerRole(p->role);
            const bool granted = v.control(id);
            VERIFY(!granted || (eligible && v.officer == id));
            break;
        }
        case 5: {
            const int before = v.officer;
            const bool walked = v.walk({(sequence.pick(21)-10)*0.06,(sequence.pick(21)-10)*0.06});
            VERIFY(!walked || (before && !v.paused));
            break;
        }
        case 6: v.order(Crossing); break;
        case 7: v.order({static_cast<double>(sequence.pick(90)-25),static_cast<double>(sequence.pick(51)-25)}); break;
        case 8: v.build(static_cast<Kind>(sequence.pick(4))); break;
        case 9: v.council(static_cast<Policy>(sequence.pick(3))); break;
        case 10: v.defend(); break;
        case 11:
        case 12: {
            const bool local = action == 11;
            const int count = v.count(), workers = v.workers();
            const bool hired = v.recruit(local);
            VERIFY(v.count() == count + (hired ? 1 : 0));
            VERIFY(v.workers() == workers - (hired && local ? 1 : 0));
            break;
        }
        case 13:
        case 14:
            for (int i=0; i<4; ++i) {
                const int candidate = v.people[static_cast<std::size_t>(sequence.pick(static_cast<int>(v.people.size())))].id;
                if (v.appoint(candidate,role)) {
                    ++totals.appointments;
                    VERIFY(v.officerId(role) == candidate);
                }
                if (!invariants()) return false;
            }
            break;
        case 15: {
            const int count = v.count(), workers = v.workers();
            const auto people = v.people.size(), forces = v.forces.size();
            const int candidate = sequence.pick(2) ? v.officerId(role) : id;
            if (!candidate) break;
            const bool departed = v.commission(candidate);
            VERIFY(v.people.size() == people && v.workers() == workers);
            VERIFY(v.count() == count - (departed ? 7 : 0));
            VERIFY(v.forces.size() == forces + (departed ? 1u : 0u));
            if (departed) {
                ++totals.commissions;
                VERIFY(!v.control(candidate) && !v.commission(candidate));
            }
            break;
        }
        case 16:
            if (!v.forces.empty()) {
                const auto index = static_cast<std::size_t>(sequence.pick(static_cast<int>(v.forces.size())));
                v.fund(v.forces[index].leader,!v.forces[index].funded);
            }
            break;
        default: v.control(0); break;
        }
        return invariants();
    }

    bool run() {
        // These are the only artificial budgets. Every later cost goes through
        // the gameplay API, including unsupported independent recruitment.
        if (seed % 4 == 0) {
            v.town = {};
            v.army = {};
            v.pack = {};
            for(auto& m:v.people) m.issuedAmmo=0;
            VERIFY(!v.recruit(false) && !v.recruit(true) && !v.commission(2) && !v.build(Kind::Farm));
        } else if (seed % 4 == 1) {
            v.town = {5000,5000,5000,5000,5000};
        }
        if (seed % 4 != 0) {
            VERIFY(v.commission(2));
            ++totals.commissions;
        }
        VERIFY(v.defend() && v.order(Crossing) && v.delay > 0);
        v.paused = true;
        VERIFY(v.control(1) && !v.walk({0.1,0}) && v.control(0));
        if (!checkpoint(90*Hz)) return false;
        v.paused = false;
        if (!checkpoint(5*Hz+7) || !checkpoint(55*Hz) || !checkpoint(1)) return false;

        for (iteration=0; iteration<480; ++iteration) {
            if (!takeAction()) return false;
            const int elapsed = sequence.pick(7*Hz);
            if (iteration % 17 == 0) {
                if (!checkpoint(elapsed)) return false;
            } else {
                v.step(elapsed);
                if (!invariants()) return false;
            }
        }
        // Endurance tail includes a multi-hour uninterrupted simulation on one
        // funded seed and a shorter recovery period on all other campaigns.
        v.paused = false;
        v.blocked = false;
        if (!checkpoint((seed == 1 ? 4*3600 : 180)*Hz) || !checkpoint(1)) return false;
        totals.simulated += v.ticks;
        return true;
    }
};
} // namespace

int main() {
    Totals totals;
    constexpr int seeds = 16;
    for (int seed=1; seed<=seeds; ++seed)
        if (!Scenario(seed,totals).run()) return 1;
    std::printf("Stress: %d seeds, %d actions, %d ticks, %d appointments, %d commissions, "
                "%d restarts (%d active, %d resolved), %d corrupted inputs rejected.\n",
                seeds,totals.actions,totals.simulated,totals.appointments,totals.commissions,
                totals.saves,totals.active,totals.resolved,totals.corruptions);
    return totals.appointments && totals.active && totals.resolved && totals.commissions ? 0 : 1;
}
