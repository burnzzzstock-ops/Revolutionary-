#pragma once
#include "HarvestContracts.h"
#include "RidgePromise.h"

namespace rev::winter {
// Only signed terms create a save layer. Food is accounted for by actual freight receipts.
constexpr int Share = 11;
enum class Choice { None, Mill, Home, Decline };
struct State {
    Choice choice = Choice::None;
    int sponsor = 0, month = 0, first = 0;
    int missed = -1, missedMonth = 0, finish = 0, loss = 0, gain = 0, support = 0;
    bool active() const { return choice != Choice::None; }
    bool settled() const { return finish || choice == Choice::Decline; }
    int deadline() const { return month + 11 - regionalfarm::calendar(month); }
};
struct Totals {
    int local = 0, home = 0, firstExport = 0, firstHome = 0, filled = 0;
};
template <class Game> Totals received(const State &s, const Game &g, int limit = 324) {
    using namespace harvestcontract;
    Totals t;
    const auto &rows = g.contracts.receipts;
    for (int i = s.first; i < std::min(limit, int(rows.size())); ++i) {
        const auto &r = rows[size_t(i)];
        if (r.status != Status::Delivered)
            continue;
        if (r.target == Target::Households) {
            t.local += payload(r);
            if (!t.filled && t.local >= Share)
                t.filled = i + 1;
        } else {
            if (!t.firstExport)
                t.firstExport = i + 1;
            if (r.target == Target::Home) {
                t.home += payload(r);
                if (!t.firstHome)
                    t.firstHome = i + 1;
            }
        }
    }
    return t;
}
template <class Game> std::string problem(const Game &g) {
    if (g.winterShare.active())
        return "The household has already answered.";
    if (g.promise.outcome != ridgepromise::Outcome::Delivered || !g.promise.companion)
        return "Bring a backed offer to the Orchard families first.";
    const auto *p = g.find(g.promise.companion);
    if (!p || p->health <= 0)
        return "Your Orchard sponsor is unavailable.";
    const auto cause = g.warProblem();
    if (!cause.empty())
        return cause;
    const int cal = regionalfarm::calendar(g.war.month);
    if (g.farm.stage != 2 || cal < 9 || cal > 10 || g.farm.harvestYear != regionalfarm::year(g.war.month))
        return "Open after the harvest in September or October.";
    if (g.ordersBusy())
        return "Wait for Thomas and the cart to return.";
    if (g.farm.bin + g.farm.depot < 2)
        return "The field and depot need grain for a trip.";
    return {};
}
template <class Game> int adjust(Game &g, int amount, const char *note) {
    for (auto &m : g.people)
        if (m.id == g.winterShare.sponsor) {
            const int previous = m.loyalty;
            if (m.health > 0)
                m.loyalty = std::clamp(m.loyalty + amount, 0, 100);
            company::recordEvent(m, note);
            return m.loyalty - previous;
        }
    return 0;
}
template <class Game> bool decide(Game &g, Choice choice) {
    if (choice < Choice::Mill || choice > Choice::Decline || !problem(g).empty())
        return false;
    if (choice != Choice::Decline && !g.setOrders(choice == Choice::Mill ? harvestcontract::Priority::Households
                                                                         : harvestcontract::Priority::Home))
        return false;
    auto &s = g.winterShare;
    s.choice = choice;
    s.sponsor = g.promise.companion;
    s.month = g.war.month;
    s.first = int(g.contracts.receipts.size());
    adjust(g, 0,
           choice == Choice::Mill   ? "Promised Ruth Bell the winter grain before any exports."
           : choice == Choice::Home ? "Alder Brook took priority over Ruth Bell's winter share."
                                    : "Declined to bind the harvest to another promise.");
    return true;
}
template <class Game> void settle(Game &g) {
    auto &s = g.winterShare;
    if (!s.active() || s.settled())
        return;
    const auto t = received(s, g);
    if (s.choice == Choice::Home) {
        if (!t.firstHome)
            return;
        s.finish = t.firstHome;
        s.support = std::min(3, 100 - g.support);
        g.support += s.support;
        s.loss = -adjust(g, -3, "The village took the surplus. Ruth's household must wait.");
    } else if (t.filled) {
        s.finish = t.filled;
        s.gain = adjust(g, s.missed < 0 ? 5 : 3,
                        s.missed < 0 ? "Kept the winter share for Ruth Bell."
                                     : "Made good a late delivery to Ruth Bell.");
    } else if (s.missed < 0 && (t.firstExport || g.war.month >= s.deadline())) {
        s.missedMonth = g.war.month;
        // Count only settled rows. A cart still travelling at the deadline may later make good.
        s.missed = int(g.contracts.receipts.size());
        if (s.missed && harvestcontract::pending(g.contracts.receipts.back()))
            --s.missed;
        s.loss = -adjust(g, -6,
                         t.firstExport ? "Grain left Mill Hollow before the promised share arrived."
                                       : "November arrived without Ruth Bell's winter share.");
    } else
        return;
    g.syncWar();
}
inline std::string encode(const State &s) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << "WINTER-SHARE 1 " << int(s.choice) << ' ' << s.sponsor << ' ' << s.month << ' ' << s.first << ' '
      << s.missed << ' ' << s.missedMonth << ' ' << s.finish << ' ' << s.loss << ' ' << s.gain << ' '
      << s.support;
    return o.str();
}
template <class Game> bool valid(const State &s, const Game &g) {
    if (!s.active())
        return encode(s) == encode(State{});
    if (s.choice < Choice::Mill || s.choice > Choice::Decline || s.sponsor < 1 ||
        g.promise.outcome != ridgepromise::Outcome::Delivered || g.promise.companion != s.sponsor ||
        !g.find(s.sponsor) || !g.warActive() || s.month < 0 || s.month > g.war.month || g.farm.stage != 2 ||
        regionalfarm::calendar(s.month) < 9 || regionalfarm::calendar(s.month) > 10 || s.first < 0 ||
        s.first > int(g.contracts.receipts.size()) || s.loss < 0 || s.gain < 0 || s.support < 0)
        return false;
    const int y = regionalfarm::year(s.month);
    if (y < 1775 || y > 1783 || !(g.farm.harvested & (1 << (y - 1775))))
        return false;
    for (const auto &r : g.contracts.receipts)
        if (r.serial <= s.first ? r.year > y : r.year < y)
            return false;
    if (s.choice == Choice::Decline)
        return s.missed == -1 && !s.missedMonth && !s.finish && !s.loss && !s.gain && !s.support;
    if (!g.contracts.active())
        return false;
    const auto t = received(s, g);
    if (s.choice == Choice::Home)
        return s.missed == -1 && !s.missedMonth && s.finish == t.firstHome && !s.gain &&
               s.loss <= (s.finish ? 3 : 0) && s.support <= (s.finish ? 3 : 0);
    if (s.finish != t.filled || s.support || s.gain > (s.finish ? (s.missed < 0 ? 5 : 3) : 0))
        return false;
    if (s.missed == -1)
        return !s.missedMonth && !s.loss && (!t.firstExport || (s.finish && s.finish < t.firstExport)) &&
               (s.finish || g.war.month < s.deadline());
    if (s.missed < s.first || s.missed > int(g.contracts.receipts.size()) || s.missedMonth < s.month ||
        s.missedMonth > g.war.month || s.missedMonth > s.deadline() || s.loss > 6 ||
        (s.finish && s.finish <= s.missed))
        return false;
    if (s.missed && harvestcontract::pending(g.contracts.receipts[size_t(s.missed - 1)]))
        return false;
    return s.missedMonth == s.deadline() || (t.firstExport && t.firstExport == s.missed);
}
template <class Game> bool decode(const std::string &text, State &target, const Game &g) {
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    std::string tag;
    int version = 0, choice = 0;
    State s;
    if (!(in >> tag >> version >> choice >> s.sponsor >> s.month >> s.first >> s.missed >> s.missedMonth >>
          s.finish >> s.loss >> s.gain >> s.support) ||
        tag != "WINTER-SHARE" || version != 1)
        return false;
    s.choice = Choice(choice);
    if (!s.active() || !valid(s, g) || encode(s) != text)
        return false;
    target = s;
    return true;
}
} // namespace rev::winter
