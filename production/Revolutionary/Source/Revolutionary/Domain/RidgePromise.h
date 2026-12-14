#pragma once
#include "OrchardEconomy.h"
#include "GeneralBridge.h"
namespace rev::ridgepromise {
enum class Outcome { Pending, Refused, Delivered, Declined };
enum class Pledge { None, Personal, Treasury, General };
struct State {
    int opened = -1, attempts = 0, companion = 0, hungerAt = 0, reed = 0, vale = 0;
    Outcome outcome = Outcome::Pending;
    Pledge pledge = Pledge::None;
    int baselineTrades = 0, receiptTrade = 0, supportBefore = 0, supportAward = 0, paidFunds = 0,
        paidLoyalty = 0;
    int general = 0, generalForce = 0, generalSerial = 0, generalReply = 0;
    bool active() const { return opened >= 0; }
};
inline int bonus(Pledge p) {
    return p == Pledge::Personal ? 12 : p == Pledge::Treasury || p == Pledge::General ? 20 : 0;
}
inline std::string encode(const State &s) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << "RIDGE-PROMISE 1 " << s.opened << ' ' << s.attempts << ' ' << s.companion << ' ' << s.hungerAt
      << ' ' << s.reed << ' ' << s.vale << ' ' << int(s.outcome) << ' ' << int(s.pledge) << ' '
      << s.baselineTrades << ' ' << s.receiptTrade << ' ' << s.supportBefore << ' ' << s.supportAward << ' '
      << s.paidFunds << ' ' << s.paidLoyalty << ' ' << s.general << ' ' << s.generalForce << ' '
      << s.generalSerial << ' ' << s.generalReply;
    return o.str();
}
template <class Game> inline bool present(const Game &g) {
    return g.ridgeArrived() && g.ridgeBook.unloaded && !g.occupied() && g.defense != Defense::Approaching &&
           g.ridgeBook.repair == orchardeconomy::Duration;
}
template <class Game> inline bool open(State &s, const Game &g) {
    if (s.active() || !present(g) || !g.ridgeBook.choice)
        return false;
    s.opened = g.ticks;
    s.baselineTrades = g.ridgeBook.trades;
    return true;
}
template <class Game> inline bool stocked(const Game &g) {
    const auto &s = g.ridgeBook;
    return present(g) && g.pack.food >= 4 && s.food <= 20 && s.timber >= 4 && s.funds >= 2 &&
           s.trades < 1000000 && (s.lastTrade < 0 || s.elapsed - s.lastTrade >= orchardeconomy::Interval);
}
template <class Game> inline void record(Game &g, int id, const char *text) {
    for (auto &person : g.people)
        if (person.id == id) {
            company::recordEvent(person, text);
            break;
        }
}
template <class Game> inline bool attempt(State &s, Game &g) {
    if (!s.active() || s.attempts >= 2 || s.outcome == Outcome::Delivered ||
        s.outcome == Outcome::Declined || !stocked(g) || (s.attempts == 1 && s.pledge == Pledge::None))
        return false;
    if (s.pledge == Pledge::General) {
        const auto *p = g.find(s.general);
        if (!p || p->health <= 0 || p->force != s.generalForce)
            return false;
        bool current = false;
        for (const auto &f : g.forces)
            if (f.leader == s.generalForce && f.strategy.leader == s.general)
                current = true;
        if (!current)
            return false;
    }
    const int add = bonus(s.pledge), penalty = std::min(12, g.ridgeBook.hungry * 2);
    const int re = orchardeconomy::reedTrust(g.ridgeBook) - penalty + add,
              va = orchardeconomy::valeTrust(g.ridgeBook) - penalty + add;
    if (re >= 60 && va >= 60) {
        if (!g.tradeRidge())
            return false;
        s.receiptTrade = g.ridgeBook.trades;
        s.supportBefore = g.support;
        s.supportAward = std::min(4, 100 - g.support);
        g.support += s.supportAward;
        g.syncWar();
        if (s.companion)
            record(g, s.companion, "Orchard families accepted the backed delivery.");
    }
    ++s.attempts;
    s.hungerAt = g.ridgeBook.hungry;
    s.reed = re;
    s.vale = va;
    s.outcome = re >= 60 && va >= 60 ? Outcome::Delivered : Outcome::Refused;
    return true;
}
template <class Game> inline bool vouch(State &s, Game &g, int id, Pledge kind) {
    if (!s.active() || s.outcome != Outcome::Refused || s.attempts != 1 || s.pledge != Pledge::None ||
        !stocked(g) || kind < Pledge::Personal || kind > Pledge::General)
        return false;
    const auto *p = g.find(id);
    if (!p || p->health <= 0)
        return false;
    if (kind == Pledge::General) {
        if (s.general || !p->force)
            return false;
        for (auto &f : g.forces)
            if (f.leader == p->force && f.strategy.leader == id) {
                const int serial = 1;
                int living = 0, ready = 0;
                for (const auto &person : g.people)
                    if (person.force == f.leader && person.health > 0) {
                        ++living;
                        if (person.health >= generals::MinHealth)
                            ++ready;
                    }
                const auto reply = generals::consider(generals::Petition::ProtectRoute, living, ready,
                                                      f.stores.food, p->loyalty, g.blocked);
                if (reply == generals::Reply::None)
                    return false;
                s.general = id;
                s.generalForce = f.leader;
                s.generalSerial = serial;
                s.generalReply = int(reply);
                if (reply == generals::Reply::Agreed) {
                    s.pledge = kind;
                    s.companion = id;
                }
                record(g, id,
                       reply == generals::Reply::Agreed
                           ? "Backed the Orchard families' second request."
                           : "Declined to back the Orchard request while the company had other needs.");
                g.syncWar();
                return true;
            }
        return false;
    }
    if (!company::personal(*p) || p->loyalty < 70 || !inventory::nearby(p->pos, g.band, 40.) ||
        (kind == Pledge::Treasury && g.town.funds < 6))
        return false;
    if (kind == Pledge::Personal) {
        for (auto &person : g.people)
            if (person.id == id)
                person.loyalty -= 8;
        s.paidLoyalty = 8;
    } else {
        g.town.funds -= 6;
        s.paidFunds = 6;
    }
    s.companion = id;
    s.pledge = kind;
    record(g, id,
           kind == Pledge::Personal ? "Staked personal trust on the Orchard families. Loyalty cost 8."
                                    : "Vouched for the Orchard families with 6 village funds.");
    g.syncWar();
    return true;
}
inline bool decline(State &s) {
    if (!s.active() || s.outcome == Outcome::Delivered || s.outcome == Outcome::Declined)
        return false;
    s.outcome = Outcome::Declined;
    return true;
}
template <class Game> inline bool valid(const State &s, const Game &g) {
    if (!s.active())
        return encode(s) == encode(State{});
    if (s.opened > g.ticks || !g.ridgeBook.unloaded || g.ridgeBook.repair != orchardeconomy::Duration ||
        s.attempts < 0 || s.attempts > 2 || s.hungerAt < 0 || s.hungerAt > g.ridgeBook.hungry ||
        int(s.outcome) < 0 || int(s.outcome) > 3 || int(s.pledge) < 0 || int(s.pledge) > 3 ||
        s.baselineTrades < 0 || s.baselineTrades > g.ridgeBook.trades)
        return false;
    if ((s.pledge == Pledge::None) != (s.companion == 0) || (s.companion && !g.find(s.companion)) ||
        (s.attempts == 2 && s.pledge == Pledge::None) ||
        s.paidFunds != (s.pledge == Pledge::Treasury ? 6 : 0) ||
        s.paidLoyalty != (s.pledge == Pledge::Personal ? 8 : 0))
        return false;
    if (!s.general) {
        if (s.generalForce || s.generalSerial || s.generalReply || s.pledge == Pledge::General)
            return false;
    } else {
        const auto *p = g.find(s.general);
        if (!p || p->force != s.generalForce || s.generalSerial != 1 || s.generalReply < 1 ||
            s.generalReply > 5 || !s.attempts)
            return false;
        bool force = false;
        for (const auto &f : g.forces)
            if (f.leader == s.generalForce)
                force = true;
        if (!force || (s.generalReply == 1) != (s.pledge == Pledge::General) ||
            (s.pledge == Pledge::General && s.companion != s.general))
            return false;
    }
    if (!s.attempts)
        return (s.outcome == Outcome::Pending || s.outcome == Outcome::Declined) &&
               s.pledge == Pledge::None && !s.hungerAt && !s.reed && !s.vale && !s.receiptTrade &&
               !s.supportBefore && !s.supportAward;
    const int add = s.attempts == 2 ? bonus(s.pledge) : 0, penalty = std::min(12, s.hungerAt * 2);
    if (s.reed != orchardeconomy::reedTrust(g.ridgeBook) - penalty + add ||
        s.vale != orchardeconomy::valeTrust(g.ridgeBook) - penalty + add || s.outcome == Outcome::Pending)
        return false;
    if (s.outcome == Outcome::Delivered)
        return s.reed >= 60 && s.vale >= 60 && s.receiptTrade > s.baselineTrades &&
               s.receiptTrade <= g.ridgeBook.trades && s.supportBefore >= 0 && s.supportBefore <= 100 &&
               s.supportAward == std::min(4, 100 - s.supportBefore);
    return !s.receiptTrade && !s.supportBefore && !s.supportAward &&
           (s.outcome == Outcome::Declined || s.reed < 60 || s.vale < 60);
}
template <class Game> inline bool decode(const std::string &text, State &out, const Game &g) {
    State s;
    std::string tag;
    int version = 0, result = 0, pledge = 0;
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    if (!(in >> tag >> version >> s.opened >> s.attempts >> s.companion >> s.hungerAt >> s.reed >> s.vale >>
          result >> pledge >> s.baselineTrades >> s.receiptTrade >> s.supportBefore >> s.supportAward >>
          s.paidFunds >> s.paidLoyalty >> s.general >> s.generalForce >> s.generalSerial >>
          s.generalReply) ||
        tag != "RIDGE-PROMISE" || version != 1)
        return false;
    s.outcome = Outcome(result);
    s.pledge = Pledge(pledge);
    if (!valid(s, g) || encode(s) != text)
        return false;
    out = s;
    return true;
}
} // namespace rev::ridgepromise
