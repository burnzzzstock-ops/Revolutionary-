#pragma once
#include "OrchardRoad.h"
#include <sstream>
namespace rev::orchardeconomy {
inline constexpr int Journey = 44 * Hz, Work = 30 * Hz, OpenAt = Journey + Work,
                     Duration = 2 * Journey + Work, Interval = 120 * Hz;
struct Person {
    int id;
    const char *name;
    const char *family;
    const char *job;
};
inline constexpr Person People[] = {{21001, "Amos Reed", "Reed", "grower"},
                                    {21002, "Esther Reed", "Reed", "cooper"},
                                    {21003, "Hannah Vale", "Vale", "storekeeper"},
                                    {21004, "Caleb Vale", "Vale", "packer"}};
struct State {
    int started = -1, lastTick = -1, elapsed = 0, choice = 0, repair = -1;
    bool visited = false, unloaded = false;
    int food = 2, timber = 10, funds = 6, eaten = 0, hungry = 0, madeTimber = 0, madeFunds = 0;
    int importTimber = 0, importFunds = 0, spentTimber = 0, spentFunds = 0, packFood = 0;
    int exportTimber = 0, exportFunds = 0, returnedTimber = 0, returnedFunds = 0, trades = 0,
        lastTrade = -1;
    bool active() const { return started >= 0; }
};
inline bool busy(const State &s) { return s.repair >= 0 && s.repair < Duration; }
inline int reedTrust(const State &s) {
    return s.choice == 1 ? 68 : s.choice == 2 ? 63 : s.choice == 3 ? 52 : 60;
}
inline int valeTrust(const State &s) {
    return s.choice == 1 || s.choice == 3 ? 65 : s.choice == 2 ? 58 : 60;
}
inline Point workerPosition(const State &s, int seat) {
    const double x = seat ? 183.7 : 172.4;
    double t = 0.;
    if (s.repair >= 0 && s.repair < Journey)
        t = double(s.repair) / Journey;
    else if (s.repair >= Journey && s.repair < OpenAt)
        t = 1.;
    else if (s.repair >= OpenAt && s.repair < Duration)
        t = 1. - double(s.repair - OpenAt) / Journey;
    return {x, 137. - 62. * t};
}
template <class Game> inline bool arrived(const Game &g) {
    return g.ridgeTick == ridge::PaceTicks && !g.delay && !g.ridgeReturning &&
           milltrade::assembled(g, ridge::Gate);
}
inline std::string encode(const State &s) {
    std::ostringstream o;
    o.imbue(std::locale::classic());
    o << "ORCHARD 1 " << s.started << ' ' << s.lastTick << ' ' << s.elapsed << ' ' << s.choice << ' '
      << s.repair << ' ' << s.visited << ' ' << s.unloaded << ' ' << s.food << ' ' << s.timber << ' '
      << s.funds << ' ' << s.eaten << ' ' << s.hungry << ' ' << s.madeTimber << ' ' << s.madeFunds << ' '
      << s.importTimber << ' ' << s.importFunds << ' ' << s.spentTimber << ' ' << s.spentFunds << ' '
      << s.packFood << ' ' << s.exportTimber << ' ' << s.exportFunds << ' ' << s.returnedTimber << ' '
      << s.returnedFunds << ' ' << s.trades << ' ' << s.lastTrade;
    return o.str();
}
template <class Game> inline bool valid(const State &s, const Game &g) {
    if (!s.active())
        return encode(s) == encode(State{});
    if (s.started > g.ticks || s.lastTick != g.ticks || s.elapsed < 0 || s.elapsed > g.ticks - s.started ||
        s.choice < 0 || s.choice > 3 || s.repair < -1 || s.repair > Duration || s.food < 0 || s.food > 24 ||
        s.timber < 0 || s.timber > 24 || s.funds < 0 || s.funds > 24 || s.trades < 0 ||
        s.trades > 1000000 || s.lastTrade < -1 || s.lastTrade > s.elapsed)
        return false;
    const int bounded[] = {s.eaten,        s.hungry,      s.madeTimber,     s.madeFunds,    s.packFood,
                           s.exportTimber, s.exportFunds, s.returnedTimber, s.returnedFunds};
    for (int n : bounded)
        if (n < 0 || n > 100000000)
            return false;
    if (s.importTimber < 0 || s.importTimber > 4 || s.importFunds < 0 || s.importFunds > 12 ||
        s.spentTimber < 0 || s.spentTimber > 4 || s.spentFunds < 0 || s.spentFunds > 12 ||
        s.importTimber + s.spentTimber != 4 || s.importFunds + s.spentFunds != 12)
        return false;
    if (!s.visited && (s.choice || s.repair != -1 || s.elapsed || s.unloaded))
        return false;
    if (s.visited && g.ridgeClosed != (s.repair < OpenAt))
        return false;
    if ((s.choice == 0 && (s.repair != -1 || s.trades || s.unloaded)) || (s.choice == 2 && s.repair < 0))
        return false;
    const int ration = s.choice == 1 ? 6 : s.choice == 2 ? 4 : s.choice == 3 ? 2 : 0;
    const int fee = s.choice == 1 ? 4 : s.choice == 2 ? 8 : s.choice == 3 ? 12 : 0;
    return s.eaten + s.hungry == s.elapsed / (60 * Hz) && s.madeTimber <= s.elapsed / (20 * Hz) &&
           s.madeFunds <= s.elapsed / (30 * Hz) && s.food == 2 + s.packFood - s.eaten &&
           s.timber == 10 + s.madeTimber - s.exportTimber - s.returnedTimber - (s.repair >= 0 ? 2 : 0) &&
           s.funds == 6 + s.madeFunds - s.exportFunds - s.returnedFunds &&
           s.packFood == ration + 4 * s.trades && s.spentFunds == fee &&
           s.spentTimber == (s.choice == 2 ? 2 : 0) &&
           s.exportTimber + s.returnedTimber == (s.choice == 3 ? 8 : 0) + 4 * s.trades &&
           s.exportFunds + s.returnedFunds == (s.choice == 3 ? 6 : 0) + 2 * s.trades &&
           (s.trades ? s.lastTrade >= 0 : s.lastTrade == -1) && s.repair <= s.elapsed;
}
template <class Game> inline bool decode(const std::string &text, State &out, const Game &g) {
    State s;
    std::string tag;
    int version = 0, visited = 0, unloaded = 0;
    std::istringstream in(text);
    in.imbue(std::locale::classic());
    if (!(in >> tag >> version >> s.started >> s.lastTick >> s.elapsed >> s.choice >> s.repair >> visited >>
          unloaded >> s.food >> s.timber >> s.funds >> s.eaten >> s.hungry >> s.madeTimber >> s.madeFunds >>
          s.importTimber >> s.importFunds >> s.spentTimber >> s.spentFunds >> s.packFood >>
          s.exportTimber >> s.exportFunds >> s.returnedTimber >> s.returnedFunds >> s.trades >>
          s.lastTrade) ||
        tag != "ORCHARD" || version != 1 || visited < 0 || visited > 1 || unloaded < 0 || unloaded > 1)
        return false;
    s.visited = visited != 0;
    s.unloaded = unloaded != 0;
    if (!valid(s, g) || encode(s) != text)
        return false;
    out = s;
    return true;
}
} // namespace rev::orchardeconomy
