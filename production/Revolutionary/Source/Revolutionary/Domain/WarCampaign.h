#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

// The strategic simulation takes elapsed game time from its caller.
namespace rev::war {
constexpr std::int64_t MonthSeconds = 30LL * 24 * 60 * 60;
constexpr int RegionCount = 7, LastMonth = 96;
inline constexpr std::array<const char *, 7> RegionIds = {
    "massachusetts", "hudson", "pennsylvania", "virginia", "north_carolina", "south_carolina", "georgia"};
inline constexpr std::array<const char *, 7> RegionNames = {
    "Massachusetts",  "Hudson Valley",  "Pennsylvania", "Virginia",
    "North Carolina", "South Carolina", "Georgia"};
struct Stock {
    int food = 0, timber = 0, funds = 0;
};
inline bool valid(Stock s) {
    return s.food >= 0 && s.food <= 1000000 && s.timber >= 0 && s.timber <= 1000000 && s.funds >= 0 &&
           s.funds <= 1000000;
}
inline bool enough(Stock s, Stock cost) {
    return s.food >= cost.food && s.timber >= cost.timber && s.funds >= cost.funds;
}
inline void add(Stock &s, Stock n) {
    s.food += n.food;
    s.timber += n.timber;
    s.funds += n.funds;
}
inline void debit(Stock &s, Stock n) {
    s.food -= n.food;
    s.timber -= n.timber;
    s.funds -= n.funds;
}
enum class Policy { Sustain, Relief, Investment };
enum class Outcome { Ongoing, Independence, CrownVictory };
struct Region {
    Stock stores{60, 35, 70};
    int support = 50, control = 50, farms = 2, yards = 1, houses = 1;
    Policy policy = Policy::Sustain;
    bool occupied = false;
};
struct Company {
    int commander = 0, region = 0, people = 7, loyalty = 70, readiness = 70, request = -1,
        requestSerial = 0;
    bool independent = true;
};
struct Consignment {
    int serial = 0, from = 0, to = 0, remaining = 0;
    Stock cargo{};
};
struct MonthReport {
    int producedFood = 0, consumedFood = 0, shortage = 0, delivered = 0, aid = 0;
};
class Campaign {
  public:
    int home = 0, month = 0, seconds = 0, goodMonths = 0, badMonths = 0, lastShipment = 0,
        lastEncounter = 0;
    Outcome outcome = Outcome::Ongoing;
    std::array<Region, RegionCount> regions{};
    std::vector<Company> companies;
    std::vector<Consignment> shipments;
    std::vector<int> personalIds;
    std::string legacyBoundary; // Unmodified opaque record, validated by its native decoder.
    MonthReport report{};
    Campaign() {
        const int control[7] = {58, 45, 55, 50, 43, 40, 35};
        for (int i = 0; i < 7; ++i)
            regions[i].control = control[i];
        regions[0].support = 65;
    }
    int year() const { return 1775 + (4 + month) / 12; }
    int calendarMonth() const { return 1 + (4 + month) % 12; }
    bool attachLegacy(const std::string &validatedRecord, int selected, const std::vector<int> &personal,
                      const std::vector<Company> &existing) {
        if (!legacyBoundary.empty() || validatedRecord.empty() || validatedRecord.size() > 2000000 ||
            selected < 0 || selected >= 7)
            return false;
        Campaign next = *this;
        next.home = selected;
        next.legacyBoundary = validatedRecord;
        next.personalIds = personal;
        next.companies = existing;
        // Live village produces its own resources. Its proxy starts empty and never produces.
        next.regions[selected].stores = {};
        if (!next.valid())
            return false;
        *this = next;
        return true;
    }
    bool setPolicy(int index, Policy p) {
        if (outcome != Outcome::Ongoing || index < 0 || index >= 7 || int(p) < 0 || int(p) > 2 ||
            (index == home && p == Policy::Investment))
            return false;
        regions[index].policy = p;
        return true;
    }
    // Caller supplies real current stores. Commit both this ledger and the village together.
    bool send(Stock &actual, int destination, Stock amount, int serial) {
        if (outcome != Outcome::Ongoing || actual.food < 0 || actual.timber < 0 || actual.funds < 0 ||
            !war::valid(amount) || !enough(actual, amount) || destination < 0 || destination >= 7 ||
            serial != lastShipment + 1 || lastShipment >= 1000000 ||
            amount.food + amount.timber + amount.funds == 0 || shipments.size() >= 128)
            return false;
        Consignment c{serial, home, destination, std::max(1, std::abs(home - destination)), amount};
        debit(actual, amount);
        shipments.push_back(c);
        lastShipment = serial;
        return true;
    }
    // Political request only. A hungry or distrustful independent commander can refuse it.
    bool petition(int commander, int region, int serial) {
        if (outcome != Outcome::Ongoing || region < 0 || region >= 7)
            return false;
        for (auto &c : companies)
            if (c.commander == commander) {
                if (serial != c.requestSerial + 1 || c.requestSerial >= 1000000)
                    return false;
                c.requestSerial = serial;
                if (c.loyalty < 60 || c.readiness < 35)
                    return false;
                c.request = region;
                return true;
            }
        return false;
    }
    // Results are delivered by the real encounter exactly once, never inferred from a UI timer.
    bool encounter(int serial, int region, bool won) {
        if (outcome != Outcome::Ongoing || serial != lastEncounter + 1 || lastEncounter >= 1000000 ||
            region < 0 || region >= 7)
            return false;
        auto &r = regions[region];
        r.control = std::clamp(r.control + (won ? 18 : -24), 0, 100);
        r.support = std::clamp(r.support + (won ? 4 : -8), 0, 100);
        r.occupied = r.control < 25;
        lastEncounter = serial;
        if (std::count_if(regions.begin(), regions.end(), [](const Region &a) { return a.control >= 60; }) <
            5)
            goodMonths = 0;
        if (std::count_if(regions.begin(), regions.end(), [](const Region &a) { return a.occupied; }) < 5)
            badMonths = 0;
        return true;
    }
    bool valid() const {
        if (home < 0 || home >= 7 || month < 0 || month > LastMonth || seconds < 0 ||
            seconds >= MonthSeconds || goodMonths < 0 || goodMonths > 12 || badMonths < 0 ||
            badMonths > 12 || (outcome != Outcome::Ongoing && month < 24) ||
            (outcome == Outcome::Ongoing && month >= LastMonth) || lastShipment < 0 ||
            lastShipment > 1000000 || lastEncounter < 0 || lastEncounter > 1000000 || int(outcome) < 0 ||
            int(outcome) > 2 || personalIds.size() > 100 || companies.size() > 100 ||
            shipments.size() > 128 || legacyBoundary.size() > 2000000)
            return false;
        std::vector<int> ids;
        for (int id : personalIds) {
            if (id <= 0 || std::find(ids.begin(), ids.end(), id) != ids.end())
                return false;
            ids.push_back(id);
        }
        for (const auto &c : companies) {
            if (c.commander <= 0 || std::find(ids.begin(), ids.end(), c.commander) != ids.end() ||
                !c.independent || c.region < 0 || c.region >= 7 || c.people < 1 || c.people > 5000 ||
                c.loyalty < 0 || c.loyalty > 100 || c.readiness < 0 || c.readiness > 100 ||
                c.request < -1 || c.request >= 7 || c.requestSerial < 0 || c.requestSerial > 1000000)
                return false;
            ids.push_back(c.commander);
        }
        for (const auto &r : regions)
            if (!war::valid(r.stores) || r.support < 0 || r.support > 100 || r.control < 0 ||
                r.control > 100 || r.farms < 1 || r.farms > 8 || r.yards < 1 || r.yards > 8 ||
                r.houses < 1 || r.houses > 8 || int(r.policy) < 0 || int(r.policy) > 2 ||
                r.occupied != (r.control < 25))
                return false;
        const int secured = int(
            std::count_if(regions.begin(), regions.end(), [](const Region &r) { return r.control >= 60; }));
        const int occupied =
            int(std::count_if(regions.begin(), regions.end(), [](const Region &r) { return r.occupied; }));
        if (goodMonths > month || badMonths > month || (goodMonths && secured < 5) ||
            (badMonths && occupied < 5) || (goodMonths && badMonths) || lastShipment > 128 * (month + 1))
            return false;
        if (outcome == Outcome::Ongoing && month >= 24 && (goodMonths == 12 || badMonths == 12))
            return false;
        if (outcome == Outcome::Independence && (month < LastMonth ? goodMonths != 12 : secured < 4))
            return false;
        if (outcome == Outcome::CrownVictory && (month < LastMonth ? badMonths != 12 : secured >= 4))
            return false;
        if (month == 0 && lastShipment != int(shipments.size()))
            return false;
        std::vector<int> serials;
        int previousSerial = 0;
        for (const auto &c : shipments) {
            if (c.serial <= previousSerial || c.serial <= 0 || c.serial > lastShipment ||
                std::find(serials.begin(), serials.end(), c.serial) != serials.end() || c.from != home ||
                c.to < 0 || c.to >= 7 || c.remaining < 1 ||
                c.remaining > std::max(1, std::abs(c.to - home)) || !war::valid(c.cargo) ||
                c.cargo.food + c.cargo.timber + c.cargo.funds == 0)
                return false;
            serials.push_back(c.serial);
            previousSerial = c.serial;
        }
        return true;
    }
    // Already-converted world seconds. Paused input is explicitly inert. No 12x conversion here.
    bool advance(std::int64_t worldSeconds, bool paused = false, bool roadBlocked = false) {
        if (worldSeconds < 0 || worldSeconds > MonthSeconds * LastMonth || !valid())
            return false;
        if (paused || outcome != Outcome::Ongoing)
            return true;
        const auto total = worldSeconds + seconds;
        const int turns = int(total / MonthSeconds);
        seconds = int(total % MonthSeconds);
        for (int n = 0; n < turns && outcome == Outcome::Ongoing; ++n)
            advanceMonth(roadBlocked);
        if (outcome != Outcome::Ongoing)
            seconds = 0;
        return true;
    }
    std::string save() const {
        if (!valid())
            return {};
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << "REV-WAR 1 " << home << ' ' << month << ' ' << seconds << ' ' << goodMonths << ' '
            << badMonths << ' ' << lastShipment << ' ' << lastEncounter << ' ' << int(outcome) << '\n';
        out << std::quoted(legacyBoundary) << '\n' << personalIds.size();
        for (int id : personalIds)
            out << ' ' << id;
        out << '\n';
        for (const auto &r : regions)
            out << r.stores.food << ' ' << r.stores.timber << ' ' << r.stores.funds << ' ' << r.support
                << ' ' << r.control << ' ' << r.farms << ' ' << r.yards << ' ' << r.houses << ' '
                << int(r.policy) << ' ' << r.occupied << '\n';
        out << companies.size() << '\n';
        for (const auto &c : companies)
            out << c.commander << ' ' << c.region << ' ' << c.people << ' ' << c.loyalty << ' '
                << c.readiness << ' ' << c.request << ' ' << c.requestSerial << ' ' << c.independent
                << '\n';
        out << shipments.size() << '\n';
        for (const auto &c : shipments)
            out << c.serial << ' ' << c.from << ' ' << c.to << ' ' << c.remaining << ' ' << c.cargo.food
                << ' ' << c.cargo.timber << ' ' << c.cargo.funds << '\n';
        return out.str();
    }
    bool load(const std::string &bytes) {
        if (bytes.size() > 2200000)
            return false;
        Campaign next;
        std::istringstream in(bytes);
        in.imbue(std::locale::classic());
        std::string tag;
        int version = 0, value = 0;
        size_t size = 0;
        if (!(in >> tag >> version >> next.home >> next.month >> next.seconds >> next.goodMonths >>
              next.badMonths >> next.lastShipment >> next.lastEncounter >> value) ||
            tag != "REV-WAR" || version != 1)
            return false;
        next.outcome = Outcome(value);
        if (!(in >> std::quoted(next.legacyBoundary) >> size) || size > 100)
            return false;
        next.personalIds.resize(size);
        for (auto &id : next.personalIds)
            if (!(in >> id))
                return false;
        for (auto &r : next.regions) {
            if (!(in >> r.stores.food >> r.stores.timber >> r.stores.funds >> r.support >> r.control >>
                  r.farms >> r.yards >> r.houses >> value >> r.occupied))
                return false;
            r.policy = Policy(value);
        }
        if (!(in >> size) || size > 100)
            return false;
        next.companies.resize(size);
        for (auto &c : next.companies)
            if (!(in >> c.commander >> c.region >> c.people >> c.loyalty >> c.readiness >> c.request >>
                  c.requestSerial >> c.independent))
                return false;
        if (!(in >> size) || size > 128)
            return false;
        next.shipments.resize(size);
        for (auto &c : next.shipments)
            if (!(in >> c.serial >> c.from >> c.to >> c.remaining >> c.cargo.food >> c.cargo.timber >>
                  c.cargo.funds))
                return false;
        if (!next.valid() || next.save() != bytes)
            return false;
        *this = next;
        return true;
    }

  private:
    void advanceMonth(bool roadBlocked) {
        report = {};
        ++month;
        for (auto it = shipments.begin(); it != shipments.end();) {
            bool clear = !roadBlocked;
            for (int i = std::min(it->from, it->to); i <= std::max(it->from, it->to); ++i)
                if (regions[i].occupied)
                    clear = false;
            if (clear && --it->remaining == 0) {
                auto &stock = regions[it->to].stores;
                if (stock.food <= 1000000 - it->cargo.food && stock.timber <= 1000000 - it->cargo.timber &&
                    stock.funds <= 1000000 - it->cargo.funds) {
                    add(stock, it->cargo);
                    ++report.delivered;
                    it = shipments.erase(it);
                    continue;
                }
                it->remaining = 1;
            }
            ++it;
        }
        std::array<int, 7> aid{};
        for (auto &c : companies) {
            auto &current = regions[c.region];
            const int ration = 3 + (c.people + 9) / 10;
            const bool supplied = current.stores.food >= ration && current.stores.funds >= 2;
            if (supplied) {
                current.stores.food -= ration;
                current.stores.funds -= 2;
                c.readiness = std::min(100, c.readiness + 8);
                report.consumedFood += ration;
            } else
                c.readiness = std::max(0, c.readiness - 12);
            int destination = c.region;
            if (c.readiness >= 35 && c.loyalty >= 60 && c.request >= 0)
                destination = c.request;
            else {
                int need = -10000;
                for (int i = 0; i < 7; ++i) {
                    const int score =
                        70 - regions[i].control + regions[i].stores.food / 10 - std::abs(i - c.region) * 8;
                    if (score > need) {
                        need = score;
                        destination = i;
                    }
                }
            }
            // Only one neighboring region per month. Strategic relationship, not a 3D teleport API.
            c.region += destination > c.region ? 1 : destination < c.region ? -1 : 0;
            if (c.readiness >= 35) {
                aid[c.region] += 3;
                report.aid += 3;
            }
            c.request = -1;
        }
        int secured = 0, occupied = 0;
        for (int i = 0; i < 7; ++i) {
            auto &r = regions[i];
            int produced = 0;
            const int need = i == home ? 0 : 22;
            if (i != home && !r.occupied) {
                const bool winter = calendarMonth() == 12 || calendarMonth() <= 2;
                produced = r.farms * (winter ? 7 : 14);
                r.stores.food = std::min(1000000, r.stores.food + produced);
                r.stores.timber = std::min(1000000, r.stores.timber + 6 * r.yards);
                r.stores.funds = std::min(1000000, r.stores.funds + 8);
            }
            // The home region's actual civilian economy runs in Village. No duplicate home harvest or food
            // drain.
            const int eaten = std::min(need, r.stores.food);
            r.stores.food -= eaten;
            report.producedFood += produced;
            report.consumedFood += eaten;
            report.shortage += need - eaten;
            const bool hunger = eaten < need;
            bool helped = false;
            if (r.policy == Policy::Relief && enough(r.stores, {8, 0, 4})) {
                debit(r.stores, {8, 0, 4});
                r.support = std::min(100, r.support + 7);
                helped = true;
                report.consumedFood += 8;
            }
            if (i != home && r.policy == Policy::Investment && r.farms < 8 &&
                enough(r.stores, {0, 18, 24})) {
                debit(r.stores, {0, 18, 24});
                ++r.farms;
                r.support = std::min(100, r.support + 2);
            }
            if (hunger)
                r.support = std::max(0, r.support - 8);
            else if (!helped)
                r.support = std::max(0, r.support - 1);
            // Abstract endurance contest. No tactical plans or equipment simulation.
            const int change = (r.support >= 65   ? 3
                                : r.support >= 45 ? 0
                                                  : -3) +
                               aid[i] - (hunger ? 4 : 0) - (r.occupied ? 1 : 0);
            r.control = std::clamp(r.control + change, 0, 100);
            r.occupied = r.control < 25;
            secured += r.control >= 60;
            occupied += r.occupied;
        }
        goodMonths = secured >= 5 ? std::min(12, goodMonths + 1) : 0;
        badMonths = occupied >= 5 ? std::min(12, badMonths + 1) : 0;
        if (month >= 24 && goodMonths == 12)
            outcome = Outcome::Independence;
        else if (month >= 24 && badMonths == 12)
            outcome = Outcome::CrownVictory;
        else if (month == LastMonth)
            outcome = secured >= 4 ? Outcome::Independence : Outcome::CrownVictory;
    }
};
} // namespace rev::war
