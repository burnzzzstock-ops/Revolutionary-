#pragma once
#include <climits>
#include <vector>

// C++17. Stock is the host's five signed int fields, in Village.h order.
// No globals, transport state, identities, clocks or engine dependencies.
namespace rev::economy {
template<class Stock>
constexpr bool affordable(const Stock& store, const Stock& price) {
    return price.food >= 0 && store.food >= price.food
        && price.timber >= 0 && store.timber >= price.timber
        && price.funds >= 0 && store.funds >= price.funds
        && price.arms >= 0 && store.arms >= price.arms
        && price.ammunition >= 0 && store.ammunition >= price.ammunition;
}

template<class Stock>
constexpr bool spend(Stock& store, Stock price) {
    if (!affordable(store, price)) return false;
    store.food -= price.food;
    store.timber -= price.timber;
    store.funds -= price.funds;
    store.arms -= price.arms;
    store.ammunition -= price.ammunition;
    return true;
}

struct Plan { int timber, funds, jobs; };

template<class Kind>
constexpr Plan plan(Kind kind) {
    switch (kind) {
        case Kind::Farm:     return {35,20,3};
        case Kind::Lumber:   return {25,15,4};
        case Kind::Workshop: return {55,45,4};
        case Kind::House:    return {30,15,0};
    }
    return {-1,-1,-1};
}

template<class Stock, class Kind>
constexpr bool construct(Stock& town, Kind kind) {
    const Plan p = plan(kind);
    return spend(town, {0,p.timber,p.funds,0,0});
}

struct Population {
    int residents = 96; // Includes living locals in all forces.
    int mobilized = 0;  // Living locals only.
    constexpr bool valid() const { return mobilized >= 0 && residents >= mobilized; }
    constexpr int workers() const { return valid() ? residents - mobilized : 0; }
};

struct Staffing {
    int idle = 0, farmers = 0, lumberers = 0, artisans = 0;
    constexpr int employed() const { return farmers + lumberers + artisans; }
};

// Visit once per lot, in stable placement order. A negative result rejects bad input.
template<class Kind>
constexpr int assign(Staffing& crew, Kind kind, int target = -1) {
    const int capacity = plan(kind).jobs;
    if (target < -1 || target > capacity) return -1;
    const int jobs = target < 0 ? capacity : target;
    if (jobs < 0 || crew.idle < 0) return -1;
    const int count = crew.idle < jobs ? crew.idle : jobs;
    crew.idle -= count;
    switch (kind) {
        case Kind::Farm: crew.farmers += count; break;
        case Kind::Lumber: crew.lumberers += count; break;
        case Kind::Workshop: crew.artisans += count; break;
        case Kind::House: break;
    }
    return count;
}

template<class Stock>
constexpr Stock recruitPrice(bool local) { return {2,0,local ? 2 : 12,1,6}; }

// One pre-approved candidate. The company caller owns eligibility, cap and identity.
// Provisions move to the personal army. One arm is equipped and funds are spent.
template<class Stock>
bool enlist(Stock& town, Stock& army, Population& pop, bool local) {
    if (&town == &army || !pop.valid() || (local && !pop.workers())
        || !affordable(army,{}) || army.food > INT_MAX-2 || army.ammunition > INT_MAX-6)
        return false;
    if (!spend(town,recruitPrice<Stock>(local))) return false;
    army.food += 2;
    army.ammunition += 6;
    if (local) ++pop.mobilized;
    return true;
}

// Fractions stay at their owner. Serialize all six in [0,999] alongside stocks.
// Whole goods alone can be issued, shipped or spent through the host.
struct Carry {
    int food = 0, timber = 0, funds = 0, arms = 0, ammunition = 0, armyFood = 0;
    constexpr bool valid() const {
        return food >= 0 && food < 1000 && timber >= 0 && timber < 1000
            && funds >= 0 && funds < 1000 && arms >= 0 && arms < 1000
            && ammunition >= 0 && ammunition < 1000 && armyFood >= 0 && armyFood < 1000;
    }
};

// Computed from the current shift just before production. Never saved as another worker.
struct CartHelp {
    int lot = -1;
    int food = 0, timber = 0; // thousandths per second on this lot
    int dependents = 0; // an absent worker and two builders still eat at home
};
struct LotYield {
    int assigned=0, present=0, enRoute=0, productive=0;
    long long food=0, timber=0, funds=0, arms=0, ammunition=0;
    bool shortTimber=false, shortFunds=false;
};
struct Report {
    Staffing crew;
    int workshopSeconds = 0; // Paid artisan-seconds this tick.
    bool townHungry = false, armyHungry = false;
    std::vector<LotYield> lots;
    // Thousandths per simulation second. Food demand includes idle and travelling
    // civilians. Net rates are before the empty-store clamp and exclude transport.
    long long foodProduced=0, civilianFood=0, personalFood=0, taxes=0;
    long long food=0, timber=0, funds=0, arms=0, ammunition=0;
};

namespace detail {
// Older standalone probes use a minimal lot without a staffing field.
template<class Lot> constexpr auto requested(const Lot& lot, int) -> decltype(lot.target) { return lot.target; }
template<class Lot> constexpr int requested(const Lot&, long) { return -1; }
inline bool split(long long amount, int& whole, int& fraction) {
    if (amount < 0 || amount / 1000 > INT_MAX) return false;
    whole = static_cast<int>(amount / 1000);
    fraction = static_cast<int>(amount % 1000);
    return true;
}
}

// One simulation second. No mutation on invalid state or overflow. Occupation
// closes worksites and tax collection, but both groups continue eating.
template<class Stock, class Lots>
bool second(Stock& town, Stock& army, Carry& carry, Population pop, int personal,
            const Lots& lots, bool occupied, Report& report, CartHelp help = {},
            const std::vector<int>* presence=nullptr) {
    if (&town == &army || !pop.valid() || personal < 0 || !carry.valid()
        || !affordable(town,{}) || !affordable(army,{})) return false;
    Report next{};
    next.crew.idle = pop.workers();
    Staffing reservations=next.crew;
    long long food = town.food*1000LL + carry.food;
    long long timber = town.timber*1000LL + carry.timber;
    long long funds = town.funds*1000LL + carry.funds;
    long long arms = town.arms*1000LL + carry.arms;
    long long ammo = town.ammunition*1000LL + carry.ammunition;
    long long armyFood = army.food*1000LL + carry.armyFood;
    int plot = -1;
    if (help.food < 0 || help.timber < 0 || help.dependents<0 || help.dependents>3) return false;
    for (const auto& lot : lots) {
        ++plot;
        using K = decltype(lot.kind);
        const int assigned=assign(reservations,lot.kind,detail::requested(lot,0));
        if(assigned<0 || (presence && plot>=int(presence->size())))return false;
        const int hands=presence?(*presence)[plot]:assigned;
        if(hands<0 || hands>assigned)return false;
        LotYield output;output.assigned=assigned;output.present=hands;output.enRoute=assigned-hands;
        output.productive=occupied?0:hands;
        if (!occupied && lot.kind == K::Farm) output.food=220LL*hands + (hands && plot == help.lot ? help.food : 0);
        if (!occupied && lot.kind == K::Lumber) output.timber=120LL*hands + (hands && plot == help.lot ? help.timber : 0);
        if (!occupied && lot.kind == K::Workshop) {
            output.shortTimber=timber<80LL*hands;output.shortFunds=funds<18LL*hands;
            int paid=hands;
            while (paid > 0 && (timber < paid*80 || funds < paid*18)) --paid;
            output.productive=paid;output.timber=-80LL*paid;output.funds=-18LL*paid;
            output.arms=25LL*paid;output.ammunition=120LL*paid;
            next.workshopSeconds += paid;
        }
        food+=output.food;timber+=output.timber;funds+=output.funds;
        arms+=output.arms;ammo+=output.ammunition;
        next.foodProduced+=output.food;next.timber+=output.timber;next.funds+=output.funds;
        next.arms+=output.arms;next.ammunition+=output.ammunition;
        next.lots.push_back(output);
    }
    if(presence && int(presence->size())!=plot+1)return false;
    if(!occupied)next.crew=reservations;
    next.taxes=occupied?0:pop.workers()*4LL;
    next.civilianFood=(pop.workers()+help.dependents)*3LL;next.personalFood=personal*4LL;
    next.food=next.foodProduced-next.civilianFood;next.funds+=next.taxes;
    funds+=next.taxes;food-=next.civilianFood;armyFood-=next.personalFood;
    next.townHungry = food < 0;
    next.armyHungry = armyFood < 0;
    Stock t = town, a = army;
    Carry c{};
    if (!detail::split(food < 0 ? 0 : food, t.food,c.food)
        || !detail::split(timber,t.timber,c.timber)
        || !detail::split(funds,t.funds,c.funds)
        || !detail::split(arms,t.arms,c.arms)
        || !detail::split(ammo,t.ammunition,c.ammunition)
        || !detail::split(armyFood < 0 ? 0 : armyFood,a.food,c.armyFood)) return false;
    town = t;
    army = a;
    carry = c;
    report = next;
    return true;
}
} // namespace rev::economy
