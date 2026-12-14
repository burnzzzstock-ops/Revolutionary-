#pragma once
#include "SeasonFarm.h"
#include "GeneralBridge.h"
namespace rev::harvestcontract {
enum class Priority { Households, Home, Independent, Off };
enum class Target { Households, Home, Independent };
enum class Status { Outbound, Returning, Delivered, Returned };
constexpr int Capacity = 12, Fare = 2, HouseholdFloor = 8, ForceLimit = 12, LocalTicks = 20 * Hz,
              RoadTicks = 130 * Hz;
struct Receipt {
    int serial = 0, year = 1775, gross = 0, ration = 0, remaining = 0, wait = 0, force = 0, leader = 0;
    Target target = Target::Home;
    Status status = Status::Outbound;
    int petition = 0;
    bool broken = false;
};
struct State {
    int lastTick = -1, baseline = 0, baselineDonated = 0, force = 0, leader = 0, fieldApproach = 0;
    Priority priority = Priority::Off;
    bool refused = false;
    std::vector<Receipt> receipts;
    bool active() const { return lastTick >= 0; }
};
inline const Force *forceOf(const Village &g, int id) {
    for (const auto &f : g.forces)
        if (f.strategy.force == id)
            return &f;
    return nullptr;
}
inline Force *forceOf(Village &g, int id) {
    for (auto &f : g.forces)
        if (f.strategy.force == id)
            return &f;
    return nullptr;
}
inline bool pending(const Receipt &r) {
    return r.status == Status::Outbound || r.status == Status::Returning;
}
inline int payload(const Receipt &r) { return r.gross - r.ration; }
inline bool busy(const State &s) {
    if (s.fieldApproach)
        return true;
    for (const auto &r : s.receipts)
        if (pending(r) || r.remaining)
            return true;
    return false;
}
inline bool reserved(const State &s) { return s.active() && (s.priority != Priority::Off || busy(s)); }
inline int toGeneral(const State &s, int y, int force) {
    int n = 0;
    for (const auto &r : s.receipts)
        if (r.year == y && r.force == force && r.target == Target::Independent &&
            r.status == Status::Delivered)
            n += payload(r);
    return n;
}
template <class Game> bool unsafe(const Game &g) {
    return g.blocked || g.occupied() || g.defense == Defense::Lost || g.defense == Defense::Approaching;
}
template <class Game> bool valid(const State &s, const Game &g) {
    if (!s.active())
        return s.lastTick == -1 && s.baseline == 0 && s.baselineDonated == 0 && !s.force && !s.leader &&
               !s.fieldApproach && s.priority == Priority::Off && !s.refused && s.receipts.empty();
    if (s.lastTick < 0 || s.lastTick > g.ticks || s.baseline < 0 || s.baseline > 324 ||
        s.baselineDonated < 0 || s.baselineDonated > g.millBook.donatedFood || s.force < 0 ||
        s.leader < 0 || (s.force == 0) != (s.leader == 0) || int(s.priority) < 0 || int(s.priority) > 3 ||
        s.fieldApproach < 0 || s.fieldApproach > regionalfarm::plan(g.farm.site).deliveryTicks ||
        s.receipts.size() > 324 || g.farm.stage != 2 || !g.millBook.active() ||
        (reserved(s) && g.farm.crew > 2) || (s.fieldApproach && (g.farm.cart || g.farm.bin <= 0)))
        return false;
    if (s.priority == Priority::Independent && !s.force)
        return false;
    if (s.refused && !s.force)
        return false;
    if (s.force) {
        const auto *f = forceOf(g, s.force);
        const auto *p = g.find(s.leader);
        if (!f || !p || p->force != s.force)
            return false;
    }
    int outstanding = s.fieldApproach ? 1 : 0, exported = 0, returned = 0, rations = 0, settled = 0,
        donated = 0, serial = 0;
    for (const auto &r : s.receipts) {
        if (r.serial != ++serial || r.year < 1775 || r.year > g.farm.harvestYear || r.gross < 2 ||
            r.gross > Capacity || int(r.target) < 0 || int(r.target) > 2 || int(r.status) < 0 ||
            int(r.status) > 3 || r.ration != (r.target == Target::Households ? 1 : 2) || payload(r) < 1 ||
            r.remaining < 0 || r.remaining > (r.target == Target::Households ? LocalTicks : RoadTicks) ||
            r.wait < 0 || r.wait > 60 * Hz || r.petition < 0 || r.petition > 1000000 || r.force < 0 ||
            r.leader < 0)
            return false;
        if (r.target == Target::Independent) {
            const auto *f = forceOf(g, r.force);
            const auto *p = g.find(r.leader);
            if (!f || !p || p->force != r.force || toGeneral(s, r.year, r.force) > ForceLimit)
                return false;
        } else if (r.force || r.leader || r.petition || r.broken || r.wait)
            return false;
        if (r.target != Target::Independent &&
            (r.status == Status::Returning || r.status == Status::Returned))
            return false;
        if (r.status == Status::Outbound && r.remaining > 0 && r.wait > 0)
            return false;
        if (r.status != Status::Delivered && (r.petition || r.broken))
            return false;
        if (r.status == Status::Returned && r.remaining)
            return false;
        if (pending(r) || r.remaining) {
            ++outstanding;
            if (r.serial != int(s.receipts.size()))
                return false;
        }
        if (pending(r))
            settled += payload(r);
        if (r.status == Status::Returned)
            returned += payload(r);
        if (r.status == Status::Delivered) {
            settled += payload(r);
            if (r.target == Target::Households)
                donated += payload(r);
        }
        exported += r.gross;
        rations += r.ration;
    }
    return outstanding <= 1 && (!outstanding || !g.farm.cart) &&
           g.farm.collected >= s.baseline + exported - returned &&
           g.millBook.donatedFood == s.baselineDonated + donated &&
           exported - returned == rations + settled;
}
template <class Game> bool start(State &s, const Game &g) {
    if (s.active() || g.farm.stage != 2 || !g.validFarm())
        return false;
    State next;
    next.lastTick = g.ticks;
    next.baseline = g.farm.collected;
    next.baselineDonated = g.millBook.donatedFood;
    s = next;
    return true;
}
template <class Game> bool bind(State &s, const Game &g, int id) {
    const auto *p = g.find(id);
    if (!s.active() || !p || !p->force || p->health <= 0)
        return false;
    const auto *f = forceOf(g, p->force);
    if (!f || f->strategy.leader != id)
        return false;
    s.force = p->force;
    s.leader = id;
    s.refused = false;
    return true;
}
inline bool priority(State &s, Priority p) {
    if (!s.active() || int(p) < 0 || int(p) > 3)
        return false;
    s.priority = p;
    return true;
}
template <class Game> bool readyGeneral(const State &s, const Game &g) {
    const auto *p = g.find(s.leader);
    const auto *f = forceOf(g, s.force);
    return !s.refused && p && f && p->health > 0 && p->loyalty >= generals::Trust &&
           f->strategy.leader == p->id && f->stores.food < 40 &&
           toGeneral(s, g.farm.harvestYear, s.force) < ForceLimit;
}
template <class Game> bool dispatch(State &s, Game &g) {
    if (s.priority == Priority::Off || busy(s) || unsafe(g) || g.paused || g.farm.cart || g.farm.crew > 2 ||
        g.farm.depot < 2 || g.town.funds < Fare || s.receipts.size() >= 324)
        return false;
    const bool reserve = g.millBook.food < HouseholdFloor;
    std::array<Target, 2> choices = {reserve || s.priority == Priority::Households ? Target::Households
                                     : s.priority == Priority::Independent         ? Target::Independent
                                                                                   : Target::Home,
                                     Target::Home};
    for (auto target : choices) {
        int need = 0;
        const int ration = target == Target::Households ? 1 : 2;
        if (target == Target::Households) {
            need = (s.priority == Priority::Households ? milltrade::FoodCap : HouseholdFloor) -
                   g.millBook.food;
            if (need > 0)
                need = std::min(milltrade::FoodCap - g.millBook.food, std::max(3, need));
        }
        if (target == Target::Home)
            need = 1000000000 - g.town.food;
        if (target == Target::Independent && readyGeneral(s, g))
            need = std::min(40 - forceOf(g, s.force)->stores.food,
                            ForceLimit - toGeneral(s, g.farm.harvestYear, s.force));
        int gross = std::min({Capacity, g.farm.depot, need + ration});
        if (need <= 0 || gross <= ration)
            continue;
        Receipt r;
        r.serial = int(s.receipts.size()) + 1;
        r.year = g.farm.harvestYear;
        r.gross = gross;
        r.ration = ration;
        r.target = target;
        r.remaining = target == Target::Households ? LocalTicks : RoadTicks;
        if (target == Target::Independent) {
            r.force = s.force;
            r.leader = s.leader;
        }
        g.farm.depot -= gross;
        g.farm.collected += gross;
        g.town.funds -= Fare;
        s.receipts.push_back(r);
        return true;
    }
    return false;
}
// Called once per native tick before the Mill clock so arriving relief can feed that tick's meal.
template <class Game> bool advance(State &state, Game &g) {
    if (!valid(state, g))
        return false;
    if (!state.active() || state.lastTick == g.ticks)
        return true;
    if (g.paused)
        return false;
    State s = state;
    const int delta = g.ticks - s.lastTick;
    const bool wasBusy = busy(s) || g.farm.cart;
    for (auto &r : s.receipts)
        if (r.status == Status::Delivered && r.target == Target::Independent && r.petition && !r.broken) {
            const auto *p = g.find(r.leader);
            if (!p || !p->health || p->loyalty < generals::Trust)
                r.broken = true;
        }
    if (!unsafe(g)) {
        if (s.fieldApproach) {
            s.fieldApproach = std::max(0, s.fieldApproach - delta);
            if (!s.fieldApproach) {
                // Farm's own tick still follows this hook. Start against its previous canonical cursor.
                if (!regionalfarm::dispatchHarvest(g.farm, g.farm.lastTick))
                    return false;
            }
        } else {
            for (auto &r : s.receipts)
                if (r.status == Status::Delivered && r.remaining) {
                    r.remaining = std::max(0, r.remaining - delta);
                    break;
                }
            for (auto &r : s.receipts)
                if (pending(r)) {
                    r.remaining = std::max(0, r.remaining - delta);
                    if (r.remaining)
                        break;
                    if (r.status == Status::Returning) {
                        const int room =
                            regionalfarm::Capacity - g.farm.bin - g.farm.depot - g.farm.transit;
                        if (room < payload(r))
                            break;
                        g.farm.depot += payload(r);
                        g.farm.collected -= payload(r);
                        r.status = Status::Returned;
                        break;
                    }
                    if (r.target == Target::Households) {
                        if (!milltrade::donate(g.millBook, payload(r), g.ticks))
                            break;
                        r.status = Status::Delivered;
                        r.remaining = LocalTicks;
                    } else if (r.target == Target::Home) {
                        if (g.town.food > 1000000000 - payload(r))
                            break;
                        g.town.food += payload(r);
                        r.status = Status::Delivered;
                        r.remaining = RoadTicks;
                    } else {
                        auto *f = forceOf(g, r.force);
                        const auto *p = g.find(r.leader);
                        if (!f || !p || !p->health || p->loyalty < generals::Trust ||
                            f->strategy.leader != r.leader || f->stores.food > 40 - payload(r)) {
                            r.status = Status::Returning;
                            r.remaining = RoadTicks;
                            if (s.force == r.force)
                                s.refused = true;
                            break;
                        }
                        if (f->strategy.metres > 4) {
                            r.wait = std::min(60 * Hz, r.wait + delta);
                            if (r.wait == 60 * Hz) {
                                r.status = Status::Returning;
                                r.remaining = RoadTicks;
                                if (s.force == r.force)
                                    s.refused = true;
                            }
                            break;
                        }
                        f->stores.food += payload(r);
                        r.status = Status::Delivered;
                        r.remaining = RoadTicks;
                        if (g.warPetition(r.leader, 1))
                            for (const auto &company : g.war.companies)
                                if (company.commander == r.leader)
                                    r.petition = company.requestSerial;
                    }
                    break;
                }
        }
        if (!wasBusy && !busy(s) && !g.farm.cart && s.priority != Priority::Off) {
            if (g.farm.depot >= 2 && dispatch(s, g)) {
            } else if (g.farm.bin > 0)
                s.fieldApproach = regionalfarm::plan(g.farm.site).deliveryTicks;
        }
    }
    s.lastTick = g.ticks;
    if (!valid(s, g))
        return false;
    state = std::move(s);
    return true;
}
inline std::string encode(const State &s) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << "HARVEST-CONTRACT 2 " << s.lastTick << ' ' << s.baseline << ' ' << s.baselineDonated << ' '
      << s.force << ' ' << s.leader << ' ' << s.fieldApproach << ' ' << int(s.priority) << ' '
      << int(s.refused) << ' ' << s.receipts.size();
    for (const auto &r : s.receipts)
        o << ' ' << r.serial << ' ' << r.year << ' ' << r.gross << ' ' << r.ration << ' ' << r.remaining
          << ' ' << r.wait << ' ' << r.force << ' ' << r.leader << ' ' << int(r.target) << ' '
          << int(r.status) << ' ' << r.petition << ' ' << int(r.broken);
    return o.str();
}
template <class Game> bool decode(const std::string &bytes, State &out, const Game &g) {
    if (bytes.size() > 24000)
        return false;
    State s;
    std::string tag;
    int version = 0, p = 0, refused = 0, n = 0;
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    if (!(in >> tag >> version >> s.lastTick >> s.baseline >> s.baselineDonated >> s.force >> s.leader >>
          s.fieldApproach >> p >> refused >> n) ||
        tag != "HARVEST-CONTRACT" || version != 2 || n < 0 || n > 324 || refused < 0 || refused > 1)
        return false;
    s.priority = Priority(p);
    s.refused = refused != 0;
    for (int i = 0; i < n; ++i) {
        Receipt r;
        int t = 0, status = 0, b = 0;
        if (!(in >> r.serial >> r.year >> r.gross >> r.ration >> r.remaining >> r.wait >> r.force >>
              r.leader >> t >> status >> r.petition >> b) ||
            b < 0 || b > 1)
            return false;
        r.target = Target(t);
        r.status = Status(status);
        r.broken = b != 0;
        s.receipts.push_back(r);
    }
    if (!valid(s, g) || s.lastTick != g.ticks || encode(s) != bytes)
        return false;
    out = std::move(s);
    return true;
}
} // namespace rev::harvestcontract
