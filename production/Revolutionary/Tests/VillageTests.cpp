// Headless C++17 tests of the production village rules. No renderer, Unreal headers,
// test framework or user save files. Checks remain enabled in release builds.
#include "../Source/Revolutionary/Domain/Village.h"
#include "../Source/Revolutionary/Domain/MorrowCrossing.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <string>

namespace {
using namespace rev;

int checks = 0;
#define REQUIRE(expr) do { \
    ++checks; \
    if (!(expr)) { \
        std::fprintf(stderr, "FAIL %s at %s:%d | %s\n", __func__, __FILE__, __LINE__, #expr); \
        return false; \
    } \
} while (false)

bool same(Point a, Point b) {
    return std::abs(a.x - b.x) < 1e-7 && std::abs(a.y - b.y) < 1e-7;
}
bool same(Stock a, Stock b) {
    return a.food == b.food && a.timber == b.timber && a.funds == b.funds &&
           a.arms == b.arms && a.ammunition == b.ammunition;
}

// A declined action may explain the failure on the HUD.
std::string campaign(Village v) {
    v.message.clear();
    return v.save();
}

bool distinct(const Village& v) {
    std::set<int> ids;
    std::set<std::string> names;
    for (const auto& person : v.people) {
        if (person.id <= 0 || person.name.empty() || !ids.insert(person.id).second ||
            !names.insert(person.name).second || v.find(person.id) != &person) return false;
    }
    return true;
}

int followers(const Village& v, int leader) {
    return static_cast<int>(std::count_if(v.people.begin(), v.people.end(),
        [leader](const Member& person) { return person.force == leader; }));
}

bool officers() {
    Village v;
    REQUIRE(BandCap == 100 && BattleTarget == 5000); // design constants only
    REQUIRE(v.count() == 24 && v.people.size() == 24 && distinct(v));
    REQUIRE(v.officer == 0 && !v.find(0) && !v.find(-1));
    REQUIRE(v.officerId(Role::Lieutenant) == 1 && v.officerId(Role::Sergeant) == 2);
    REQUIRE(v.find(1) && v.find(1)->name == "Nathaniel Mercer");
    REQUIRE(v.find(2) && v.find(2)->name == "Isaac Ward");
    REQUIRE(!v.control(3) && !v.control(-1) && !v.control(9999) && !v.walk({0.1,0}));
    const auto before = campaign(v);
    REQUIRE(v.control(1) && v.officer == 1 && v.control(2) && v.officer == 2);
    REQUIRE(v.control(0) && campaign(v) == before);
    REQUIRE(!v.appoint(1,Role::Sergeant) && !v.appoint(3,Role::General));
    REQUIRE(v.appoint(3,Role::Sergeant) && v.officerId(Role::Sergeant) == 3);
    REQUIRE(v.find(2)->role == Role::Companion && !v.control(2));
    REQUIRE(v.control(3));
    const Point old = v.find(3)->pos;
    REQUIRE(v.walk({0.1,0}) && !same(old,v.find(3)->pos));
    REQUIRE(v.appoint(4,Role::Sergeant) && v.officer == 0 && !v.control(3));
    REQUIRE(v.control(4) && v.count() == 24);
    REQUIRE(v.commission(4) && v.officer == 0 && !v.control(4));
    REQUIRE(!v.walk({0.1,0}) && v.count() == 17);
    return true;
}

bool hireOutside(Village& v, int count) {
    for (int i = 0; i < count; ++i) if (!v.recruit(false)) return false;
    return true;
}

bool recruitment() {
    Village v;
    const int workers = v.workers();
    REQUIRE(v.recruit(true) && v.count() == 25 && v.workers() == workers - 1);
    REQUIRE(v.people.back().local && v.people.back().role == Role::Companion);
    REQUIRE(same(v.town,{198,180,258,59,1194}) && same(v.army,{}) && same(v.pack,{38,0,0,0,294}));
    REQUIRE(v.recruit(false) && v.count() == 26 && v.workers() == workers - 1);
    REQUIRE(!v.people.back().local && distinct(v));
    REQUIRE(same(v.town,{196,180,246,58,1188}) && same(v.army,{}) && same(v.pack,{40,0,0,0,300}));

    for (int Stock::* resource : {&Stock::food, &Stock::arms, &Stock::ammunition, &Stock::funds}) {
        Village shortfall;
        shortfall.town.*resource = 0;
        const auto before = campaign(shortfall);
        REQUIRE(!shortfall.recruit(true) && !shortfall.recruit(false) && campaign(shortfall) == before);
    }
    Village local;
    local.town = {5000,5000,5000,5000,5000};
    for (int i=0; i<BandCap && local.workers()>0; ++i) {
        if (!local.recruit(true)) break;
    }
    REQUIRE(local.workers() == 0 && local.count() < BandCap);
    const auto depleted = campaign(local);
    REQUIRE(!local.recruit(true) && campaign(local) == depleted);
    REQUIRE(local.recruit(false) && local.workers() == 0);

    Village full;
    full.town = {5000,5000,5000,5000,5000};
    REQUIRE(hireOutside(full,76));
    REQUIRE(full.count() == 100 && full.people.size() == 100 && distinct(full));
    const auto capped = campaign(full);
    REQUIRE(!full.recruit(true) && !full.recruit(false) && campaign(full) == capped);
    REQUIRE(full.commission(2) && full.count() == 93);
    REQUIRE(hireOutside(full,7));
    REQUIRE(full.count() == 100 && full.people.size() == 107 && distinct(full));
    Village restored;
    REQUIRE(restored.load(full.save()) && campaign(restored) == campaign(full));
    return true;
}

bool settlement() {
    Village v;
    v.blocked = true;
    const auto initial = v.buildings.size();
    for (Kind kind : {Kind::Farm, Kind::Lumber, Kind::Workshop, Kind::House}) {
        const auto money = v.town.funds, wood = v.town.timber;
        REQUIRE(v.build(kind) && v.buildings.back().kind == kind);
        REQUIRE(v.town.timber < wood && v.town.funds < money);
        for (std::size_t i=0; i+1<v.buildings.size(); ++i)
            REQUIRE(!same(v.buildings[i].pos, v.buildings.back().pos));
    }
    REQUIRE(v.buildings.size() == initial+4 && v.workers() == 76);
    Village lots;
    lots.town.timber = 1000;
    for (int i=0; i<10; ++i) REQUIRE(lots.build(Kind::House));
    const auto full = campaign(lots);
    REQUIRE(!lots.build(Kind::House) && campaign(lots) == full);
    v.town.timber = 0;
    const auto before = campaign(v);
    REQUIRE(!v.build(Kind::Farm) && campaign(v) == before);
    Village producing;
    producing.blocked = true;
    Village expanded = producing;
    REQUIRE(expanded.build(Kind::Farm));
    const auto food = producing.town.food, arms = producing.town.arms;
    producing.step(60*Hz);
    expanded.step(60*Hz);
    REQUIRE(producing.town.food > food && producing.town.arms > arms);
    REQUIRE(expanded.town.food > producing.town.food);
    return true;
}

bool council() {
    Village harvest, levy, relief;
    REQUIRE(harvest.council(Policy::Harvest) && levy.council(Policy::Levy) && relief.council(Policy::Relief));
    REQUIRE(harvest.support > 65 && levy.support < 65 && relief.support > harvest.support);
    REQUIRE(harvest.town.funds < 260 && levy.town.funds > 260 && relief.town.food < 200);
    REQUIRE(levy.find(1)->loyalty != harvest.find(1)->loyalty);
    const auto saved = campaign(relief);
    REQUIRE(relief.cooldown > 0 && !relief.council(Policy::Levy) && campaign(relief) == saved);
    relief.step(60*Hz);
    REQUIRE(relief.cooldown == 0 && relief.council(Policy::Levy));
    return true;
}

bool commission() {
    Village v;
    const int workers = v.workers();
    v.people[1].health = 63;
    const Member ward = *v.find(2);
    REQUIRE(v.commission(2) && v.count() == 17 && v.people.size() == 24 && distinct(v));
    REQUIRE(v.forces.size() == 1 && v.forces[0].leader == 2 && followers(v,2) == 7);
    REQUIRE(v.workers() == workers && v.officerId(Role::Sergeant) == 0 && v.officerId(Role::Lieutenant) == 1);
    REQUIRE(same(v.town,{172,180,203,60,1158}) && same(v.army,{}) && same(v.pack,{36,0,0,0,204}));
    REQUIRE(v.forces.front().stores.food == 28 && v.forces.front().stores.ammunition == 126);
    REQUIRE(v.find(2)->force == 2 && v.find(2)->role == Role::General);
    REQUIRE(v.find(2)->health == ward.health && v.find(2)->name == ward.name && v.find(2)->relation == ward.relation);
    REQUIRE(v.find(2)->history.size() > ward.history.size());
    const auto released = campaign(v);
    REQUIRE(!v.commission(2) && !v.control(2) && !v.appoint(2,Role::Sergeant));
    REQUIRE(!v.fund(9999,false) && campaign(v) == released);
    for (const auto& person : v.people) {
        if (person.force != 0) REQUIRE(!v.control(person.id) && !v.appoint(person.id,Role::Sergeant));
    }

    Village unsupported = v;
    REQUIRE(unsupported.fund(2,false) && !unsupported.forces[0].funded);
    v.step(60*Hz);
    unsupported.step(60*Hz);
    REQUIRE(followers(v,2) == 8 && followers(unsupported,2) == 7);
    REQUIRE(v.count() == 17 && distinct(v) && !v.people.back().local && v.people.back().force == 2);
    REQUIRE(!v.forces[0].objective.empty() && v.town.funds < unsupported.town.funds);
    REQUIRE(unsupported.fund(2,true));
    unsupported.step(60*Hz);
    REQUIRE(followers(unsupported,2) == 8 && unsupported.count() == 17);
    Village denied;
    denied.people[1].loyalty = 59;
    const auto disloyal = campaign(denied);
    REQUIRE(!denied.commission(2) && campaign(denied) == disloyal);
    denied.people[1].loyalty = 85;
    denied.town.food = 27;
    const auto unfunded = campaign(denied);
    REQUIRE(!denied.commission(2) && campaign(denied) == unfunded);
    denied.town = {28,0,57,0,42};
    denied.people[1].loyalty = 60;
    REQUIRE(denied.commission(2) && same(denied.town,{}));
    return true;
}

bool wagon() {
    // A second instance with its route stopped isolates transfers from simultaneous
    // production and consumption, even when delivery falls on an economy tick.
    Village moving, docked;
    docked.blocked = true;
    moving.step(5*Hz);
    docked.step(5*Hz);
    const Stock freight = moving.cargo;
    REQUIRE(freight.food > 0 && freight.ammunition > 0 && moving.wagon > 0);
    REQUIRE(docked.town.food - moving.town.food == freight.food);
    REQUIRE(docked.town.ammunition - moving.town.ammunition == freight.ammunition);
    REQUIRE(same(docked.army,moving.army));
    const int progress = moving.wagon;
    const Point stopped = moving.wagonPosition();
    moving.blocked = true;
    moving.step(35*Hz);
    REQUIRE(moving.wagon == progress && same(stopped,moving.wagonPosition()) && same(freight,moving.cargo));
    Village resumed;
    REQUIRE(resumed.load(moving.save()) && resumed.blocked && resumed.wagon == progress && same(resumed.cargo,freight));
    resumed.blocked = false;
    Village stranded = resumed;
    stranded.blocked = true;
    const int remaining = 22*Hz - progress;
    REQUIRE(remaining > 0);
    resumed.step(remaining);
    stranded.step(remaining);
    REQUIRE(same(resumed.cargo,{}) && same(resumed.wagonPosition(),Camp));
    REQUIRE(resumed.army.food - stranded.army.food == freight.food);
    REQUIRE(resumed.army.ammunition - stranded.army.ammunition == freight.ammunition);
    resumed.step(5*Hz);
    stranded.step(5*Hz);
    REQUIRE(same(resumed.cargo,{}) && resumed.wagonPosition().x < Camp.x);
    REQUIRE(resumed.army.ammunition - stranded.army.ammunition == freight.ammunition);
    return true;
}

bool orders() {
    Village v;
    v.paused = true;
    REQUIRE(v.order(Crossing) && v.delay > 0 && same(v.pending,Crossing));
    const int wait = v.delay;
    const auto staged = campaign(v);
    v.step(60*Hz);
    REQUIRE(campaign(v) == staged && v.delay == wait && v.ticks == 0);
    REQUIRE(v.control(1) && !v.walk({0.1,0}) && v.control(0));
    REQUIRE(v.delay == wait && campaign(v) == staged);
    REQUIRE(!v.order({38,12}) && !v.order({9999,0}));
    REQUIRE(!v.order({std::numeric_limits<double>::quiet_NaN(),0}) && campaign(v) == staged);
    v.paused = false;
    const auto frozen = campaign(v);
    v.step(-1);
    v.step(0);
    REQUIRE(campaign(v) == frozen);
    const Point original = v.band;
    v.step(wait-1);
    REQUIRE(v.delay == 1 && same(v.band,original));
    v.step();
    REQUIRE(v.delay == 0 && same(v.destination,Crossing));
    v.step(20*Hz);
    REQUIRE(same(v.band,Crossing));
    REQUIRE(v.order(Depot) && v.delay > wait); // courier travels farther to reach the band
    return true;
}

bool bridge() {
    Village v;
    REQUIRE(!v.order({38,3}) && !v.order({37,-2}));
    for (Point target : {Point{38,1},Point{65,19},Point{37,-1},Point{20,-18}}) {
        REQUIRE(v.order(target));
        for (int i=0; i<30*Hz; ++i) {
            v.step();
            for(const auto& m:v.people) REQUIRE(terrain::MorrowCrossing::permits(m.pos.x,m.pos.y));
            if (!terrain::MorrowCrossing::permits(v.band.x,v.band.y)) {
                std::fprintf(stderr,"Band entered river at (%f,%f)\n",v.band.x,v.band.y);
                return false;
            }
        }
        REQUIRE(same(v.band,target));
    }
    return true;
}

bool defense() {
    Village held;
    REQUIRE(held.defend() && held.defense == Defense::Approaching);
    REQUIRE(!held.defend() && held.order(Crossing));
    REQUIRE(!held.commission(2) && !held.appoint(3,Role::Lieutenant));
    Village switched = held;
    held.step(60*Hz);
    for (int i=0; i<12; ++i) {
        REQUIRE(switched.control(1) && switched.control(2) && switched.control(0));
        switched.step(5*Hz);
    }
    REQUIRE(held.defense == Defense::Won && campaign(held) == campaign(switched));
    Village lost;
    REQUIRE(lost.defend());
    lost.step(60*Hz);
    REQUIRE(lost.defense == Defense::Lost && lost.count() == 24 && distinct(lost));
    REQUIRE(std::any_of(lost.people.begin(),lost.people.end(),
                        [](const Member& m) { return m.health > 0 && m.health < 100; }));
    Village resumed;
    REQUIRE(resumed.load(lost.save()) && resumed.defense == Defense::Lost);
    for (const auto& person : lost.people)
        REQUIRE(resumed.find(person.id) && resumed.find(person.id)->health == person.health);
    REQUIRE(resumed.blocked);
    resumed.blocked = false;
    REQUIRE(resumed.defend() && resumed.order(Crossing));
    resumed.step(60*Hz);
    REQUIRE(resumed.defense == Defense::Won);
    return true;
}

bool continuation() {
    Village source;
    REQUIRE(source.council(Policy::Harvest) && source.recruit(false) && source.commission(2));
    REQUIRE(source.build(Kind::Farm) && source.defend());
    source.step(5*Hz+3);
    source.blocked = true;
    source.slow = true;
    source.priority = 2;
    REQUIRE(source.order(Crossing) && source.control(1));
    source.paused = true;
    const auto save = source.save();
    Village next;
    REQUIRE(!save.empty() && next.load(save));
    REQUIRE(campaign(next) == campaign(source));
    REQUIRE(next.paused && next.slow && next.blocked && next.delay > 0 && next.officer == 1);
    REQUIRE(next.forces.size() == 1 && next.forces[0].leader == 2 && next.officerId(Role::Sergeant) == 0);
    REQUIRE(next.find(2) && next.find(2)->history == source.find(2)->history);
    REQUIRE(next.defense == Defense::Approaching && next.raid == source.raid);
    REQUIRE(next.priority == 2 && next.trips == source.trips);
    next.step(300);
    REQUIRE(campaign(next) == campaign(source));
    next.paused = source.paused = false;
    next.blocked = source.blocked = false;
    REQUIRE(next.control(0) && source.control(0));
    // Two cadences, crossing delivery, end of defense and two recruitment cycles.
    source.step(120*Hz);
    for (int i=0; i<120*Hz; ++i) next.step();
    REQUIRE(campaign(next) == campaign(source));
    REQUIRE(next.recruit(true) && source.recruit(true));
    REQUIRE(campaign(next) == campaign(source) && distinct(next));
    return true;
}

// A canonical byte-for-byte round trip alone can miss a field omitted by both
// writer and reader. Compare the public state independently at varied checkpoints.
bool equivalent(const Village& a, const Village& b) {
    if (!same(a.town,b.town) || !same(a.army,b.army) || !same(a.cargo,b.cargo) || !same(a.pack,b.pack) ||
        !same(a.band,b.band) || !same(a.destination,b.destination) || !same(a.pending,b.pending) ||
        a.delay != b.delay || a.ticks != b.ticks || a.officer != b.officer ||
        a.support != b.support || a.cooldown != b.cooldown || a.paused != b.paused ||
        a.slow != b.slow || a.blocked != b.blocked || a.wagon != b.wagon ||
        a.trips != b.trips || a.priority != b.priority ||
        a.carry.food != b.carry.food || a.carry.timber != b.carry.timber || a.carry.funds != b.carry.funds ||
        a.carry.arms != b.carry.arms || a.carry.ammunition != b.carry.ammunition || a.carry.armyFood != b.carry.armyFood ||
        a.defense != b.defense || a.raid != b.raid || a.pressure != b.pressure ||
        a.buildings.size() != b.buildings.size() || a.people.size() != b.people.size() ||
        a.forces.size() != b.forces.size()) return false;
    for (std::size_t i=0; i<a.buildings.size(); ++i) {
        const auto& x = a.buildings[i];
        const auto& y = b.buildings[i];
        if (x.kind != y.kind || !same(x.pos,y.pos)) return false;
    }
    for (std::size_t i=0; i<a.people.size(); ++i) {
        const auto& x = a.people[i];
        const auto& y = b.people[i];
        if (x.id != y.id || x.name != y.name || x.local != y.local || x.health != y.health ||
            x.loyalty != y.loyalty || x.force != y.force || x.role != y.role || !same(x.pos,y.pos) ||
            x.trade != y.trade || x.trait != y.trait || x.relation != y.relation ||
            x.history != y.history || x.issuedAmmo != y.issuedAmmo) return false;
    }
    for (std::size_t i=0; i<a.forces.size(); ++i) {
        const auto& x = a.forces[i];
        const auto& y = b.forces[i];
        if (x.leader != y.leader || !same(x.stores,y.stores) || x.founded != y.founded ||
            x.funded != y.funded || x.objective != y.objective) return false;
        const auto& s = x.strategy;
        const auto& t = y.strategy;
        if (s.force != t.force || s.leader != t.leader || s.lastTick != t.lastTick || s.metres != t.metres ||
            s.returning != t.returning || s.foodDebt != t.foodDebt || s.hireClock != t.hireClock ||
            s.mission != t.mission || s.need != t.need || s.lastSerial != t.lastSerial ||
            s.petition != t.petition || s.answer != t.answer || s.commitment != t.commitment) return false;
    }
    return true;
}

bool checkpoints() {
    Village game;
    REQUIRE(game.commission(2) && game.defend() && game.order(Crossing));
    for (int i = 0; i < 96; ++i) {
        // Actions which lack goods or are on cooldown may legitimately fail.
        if (i % 13 == 2) game.recruit(i % 2 == 0);
        if (i % 19 == 3) game.build(Kind::Farm);
        if (i % 21 == 4) game.council(Policy::Levy);
        if (i % 26 == 0) game.defend();
        if (i % 29 == 7) game.order(i % 2 == 0 ? Camp : Crossing);
        if (i % 34 == 9) game.fund(2, i % 68 == 9);
        game.paused = i % 11 == 0;
        game.slow = i % 9 == 1;
        game.blocked = i % 16 < 4;
        game.priority = i % 3;
        game.control(i % 3 == 2 ? 1 : 0);
        if (game.officer) game.walk({0.1,0.03});
        Village restored;
        const int span = 3 + ((i * 43) % 113);
        if (!restored.load(game.save()) || !equivalent(restored,game)) {
            std::fprintf(stderr,"Save mismatch at checkpoint %d, tick %d\n",i,game.ticks);
            return false;
        }
        game.step(span);
        restored.step(1);
        restored.step(span-1);
        if (!equivalent(restored,game) || !distinct(restored)) {
            std::fprintf(stderr,"Continuation mismatch at checkpoint %d, tick %d\n",i,game.ticks);
            return false;
        }
    }
    REQUIRE(game.ticks > 120*Hz);
    return true;
}

bool rejectSaves() {
    Village live;
    REQUIRE(live.order(Crossing));
    live.step(12);
    const auto baseline = campaign(live);
    const auto rejects = [&](const std::string& data) {
        return !live.load(data) && campaign(live) == baseline;
    };
    Village original;
    REQUIRE(original.commission(2));
    const auto good = original.save();
    REQUIRE(!good.empty() && rejects("") && rejects("no campaign\n"));
    REQUIRE(rejects(good.substr(0,good.size()/2)) && rejects(good+"trailing junk"));
    auto damaged = good;
    damaged[damaged.size()/2] ^= 1;
    REQUIRE(rejects(damaged));

    // Re-encode inconsistent object graphs to exercise semantic validation even
    // when the record checksum matches. No hand-coded copy of the file format.
    auto invalid = original;
    invalid.people.back().id = invalid.people.front().id;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.officer = 2; // would restore direct control of a general
    REQUIRE(rejects(invalid.save()));
    invalid.officer = invalid.people.back().id; // unappointed companion
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.people.back().role = Role::Lieutenant;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.forces.clear();
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.forces.push_back(original.forces.front());
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.forces.front().leader = 1;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.town.food = -1;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.people.front().health = 101;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.wagon = 44*Hz;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.wagon = 30*Hz;
    invalid.cargo.food = 1; // on the return leg
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.carry.armyFood = 1000;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.forces[0].strategy.force = 1;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.forces[0].strategy.lastTick = invalid.ticks + Hz;
    REQUIRE(rejects(invalid.save()));
    invalid = original;
    invalid.band.x = std::numeric_limits<double>::infinity();
    REQUIRE(rejects(invalid.save()));
    REQUIRE(live.load(good) && campaign(live) == campaign(original));
    return true;
}

} // namespace

int main() {
    struct Case { const char* label; bool (*run)(); };
    const Case cases[] = {
        {"Officer eligibility and appointments", officers},
        {"Paid recruitment, labor and the personal cap", recruitment},
        {"Construction and production", settlement},
        {"Council consequences", council},
        {"Independent commission and funding", commission},
        {"Interrupted shipment and exact delivery", wagon},
        {"Delayed orders and pause", orders},
        {"Off-center bridge orders from either bank", bridge},
        {"Crossing defense and recovery", defense},
        {"Save continuity across different tick batches", continuation},
        {"96 mixed gameplay checkpoints with independent field comparison", checkpoints},
        {"Atomic rejection of corrupt and inconsistent saves", rejectSaves}
    };
    int total = 0, passed = 0;
    for (const auto& c : cases) {
        const bool ok = c.run();
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", c.label);
        ++total;
        if (ok) ++passed;
    }
    std::printf("Village domain: %d/%d scenarios passed, %d checks executed.\n", passed, total, checks);
    return passed == total ? 0 : 1;
}
