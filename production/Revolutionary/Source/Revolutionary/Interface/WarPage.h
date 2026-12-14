#pragma once
#include "Domain/Story.h"
#include "FieldDesk.h"
#include "FieldStatus.h"
#include <algorithm>
#include <utility>

namespace rev::desk::council {
using Label = std::string;
constexpr unsigned night = 0x102928, green = 0x1e443e, moss = 0x356a58, wheat = 0xf2c475,
                   cream = 0xfff8e9, linen = 0xf3e6cc, parchment = 0xe9dabe, pale = 0xbad1c6,
                   umber = 0x74532e, red = 0x903f27, coral = 0xffac85, hairline = 0xc9b494;
constexpr war::Stock provisions{40, 0, 20}, materials{0, 18, 24};
inline Label date(const war::Campaign& c, bool shortName = false) {
    constexpr const char* months[] = {"January", "February", "March", "April", "May", "June",
                                      "July", "August", "September", "October", "November", "December"};
    Label name = months[c.calendarMonth() - 1];
    return (shortName ? name.substr(0, 3) : name) + " " + number(c.year());
}
inline Label summary(const Story& s) {
    if (!s.warActive()) return "Chapter closed";
    if (s.war.outcome == war::Outcome::Independence) return "Independence";
    if (s.war.outcome == war::Outcome::CrownVictory) return "Crown victory";
    return date(s.war, true);
}
inline Label priority(war::Policy policy) {
    return policy == war::Policy::Investment ? "Invest" : policy == war::Policy::Relief ? "Relief" : "Sustain";
}
inline Label standing(const war::Region& r) {
    return r.occupied ? "Occupied" : r.control >= 60 ? "Secure" : "Contested";
}
inline bool closed(const Story& s, int target) {
    if (s.blocked) return true;
    for (int i = std::min(s.war.home, target); i <= std::max(s.war.home, target); ++i)
        if (s.war.regions[i].occupied) return true;
    return false;
}
inline Label shortage(const Story& s, war::Stock cost) {
    if (s.town.food < cost.food) return "Alder Brook needs " + number(cost.food - s.town.food) + " more food.";
    if (s.town.timber < cost.timber) return "Alder Brook needs " + number(cost.timber - s.town.timber) + " more timber.";
    if (s.town.funds < cost.funds) return "Alder Brook needs " + number(cost.funds - s.town.funds) + " more funds.";
    if (s.war.shipments.size() >= 128) return "Wait for a shipment to arrive first.";
    return {};
}
inline void action(Story& s, const Label& k, int& district, int& envoy, Label& note) {
    const int count = int(s.war.companies.size());
    if (k.size() == 1 && k[0] >= '1' && k[0] <= '7') { district = k[0] - '1'; return; }
    if (k == "Q" || k == "E") {
        district = (district + (k == "Q" ? 6 : 1)) % 7;
        return;
    }
    if (k == "G") { envoy = count ? (envoy + 1) % count : 0; return; }
    if (s.war.outcome != war::Outcome::Ongoing) return;
    if (k == "Enter" || k == "Space") {
        int delivered = 0, shortfall = 0;
        const int months = k == "Space" ? 3 : 1;
        const int start = s.war.month;
        for (int i = 0; i < months && s.war.outcome == war::Outcome::Ongoing; ++i) {
            if (!s.warMonth()) { note = s.message; return; }
            delivered += s.war.report.delivered;
            shortfall += s.war.report.shortage;
        }
        note = "Months closed   " + number(s.war.month - start) + "      Deliveries   " + number(delivered) +
               "      Food shortfall   " + number(shortfall);
    } else if (k == "H" || k == "R" || k == "I") {
        if (district == s.war.home && k == "I") { note = "Build farms locally in Alder Brook."; return; }
        const auto p = k == "H" ? war::Policy::Sustain : k == "R" ? war::Policy::Relief : war::Policy::Investment;
        note = s.warPolicy(district, p) ? Label(war::RegionNames[district]) + " will follow " + priority(p) + "." : s.message;
    } else if (k == "B" || k == "U") {
        Story next = s;
        for (int i = 0; i < war::RegionCount; ++i) {
            if (k == "B" && i == next.war.home) continue;
            if (!next.warPolicy(i, k == "B" ? war::Policy::Investment : war::Policy::Relief)) {
                note = next.message;
                return;
            }
        }
        s = std::move(next);
        note = k == "B" ? "All six outlying regions will invest from their own stores."
                         : "All seven regions will fund relief when they can afford it.";
    } else if (k == "F" || k == "T") {
        if (k == "T" && district == s.war.home) {
            note = "Keep timber in Alder Brook for local construction.";
            return;
        }
        const auto cargo = k == "F" ? provisions : materials;
        note = shortage(s, cargo);
        if (!note.empty()) return;
        if (!s.warSend(district, cargo)) { note = s.message; return; }
        note = Label(war::RegionNames[district]) + (closed(s, district) ? " shipment is waiting for the road." :
               " shipment left the village stores.");
    } else if (k == "Y" && count) {
        const int commander = s.war.companies[envoy % count].commander;
        s.warPetition(commander, district);
        note = s.message;
    }
}

template<class Art>
void registerRows(Art& a, const war::Campaign& c, int district) {
    a.line(74, 155, 242, "REGIONS   /   Q   E", 16, wheat, true);
    a.line(343, 155, 103, "CONTROL", 16, pale, true);
    for (int i = 0; i < war::RegionCount; ++i) {
        const auto& r = c.regions[i];
        const float y = 193.f + 69.f * i;
        const Bounds row{66, y, 380, 63};
        const bool active = district == i;
        a.f.buttons.push_back({row, number(i + 1), Act::Chapter, i, {}});
        a.block(row, active ? linen : row.has(a.mx, a.my) ? moss : green);
        if (active) a.block({66, y, 5, 63}, wheat);
        a.line(83, y + 17, 24, number(i + 1), 18, active ? umber : wheat, true);
        a.line(115, y + 6, 239, war::RegionNames[i], 19, active ? night : cream, true);
        a.line(115, y + 33, 242, standing(r) + "   /   " + priority(r.policy), 16,
               r.occupied ? (active ? red : coral) : active ? umber : pale);
        a.line(371, y + 6, 61, number(r.control), 20, active ? night : cream, true);
        a.block({356, y + 42, 68, 5}, active ? hairline : night);
        if (r.control) a.block({356, y + 42, .68f * r.control, 5}, r.occupied ? coral : active ? moss : wheat);
    }
    a.line(74, 687, 372, "Secure at 60. Occupied below 25.", 17, pale);
}

template<class Art, class Stores>
void balances(Art& a, float x, float y, const Stores& stock) {
    const int values[] = {stock.food, stock.timber, stock.funds};
    const char* labels[] = {"Food", "Timber", "Funds"};
    for (int i = 0; i < 3; ++i) {
        const float left = x + 153.f * i;
        a.line(left, y, 142, labels[i], 16, umber, true);
        a.line(left, y + 23, 144, number(values[i]), 21, night, true);
    }
}

template<class Art>
void policyPage(Art& a, const Story& s, int district, bool ended) {
    const auto& c = s.war;
    const auto& r = c.regions[district];
    const bool home = district == c.home;
    a.line(495, 155, 469, "REGIONAL STORES", 16, umber, true);
    a.line(495, 184, 468, war::RegionNames[district], 30, night, true);
    a.line(495, 230, 462, "Support   " + number(r.support) + "      Control   " + number(r.control) +
           "      " + standing(r), 18, r.occupied ? red : green, true);
    balances(a, 495, 272, r.stores);
    const int farms = home ? int(std::count_if(s.buildings.begin(), s.buildings.end(),
        [](const Building& b) { return b.kind == Kind::Farm; })) : r.farms;
    const int month = c.calendarMonth() % 12 + 1;
    const int food = r.occupied ? 0 : farms * ((month == 12 || month <= 2) ? 7 : 14);
    a.line(495, 338, 465, ended ? number(farms) + " farms at the close of the war." : home ? number(farms) + " village farms. Send goods to fill this reserve."
        : number(farms) + " farms   /   " + number(food) + " food next month   /   22 needed", 16, green);
    a.block({495, 375, 462, 1}, hairline);
    a.line(495, 392, 462, "MONTHLY PRIORITY    /    " + priority(r.policy), 17, umber, true);
    const Label stop = ended ? "The war is over." : "";
    a.button({495, 428, 146, 43}, "H", "Sustain", stop);
    a.button({650, 428, 145, 43}, "R", "Relief", stop);
    a.button({804, 428, 153, 43}, "I", "Invest", home ? "Build locally in Alder Brook." : stop);
    a.line(495, 486, 465, "Sustain keeps stores for people and companies.", 17, night);
    a.line(495, 517, 465, "Relief spends 8 food and 4 funds for +7 support.", 17, night);
    a.line(495, 548, 465, "Invest spends 18 timber and 24 funds per farm.", 17, night);
    a.line(495, 580, 465, "Regions pay monthly. Support of 65 lifts control.", 16, umber, true);
    a.button({495, 618, 462, 42}, "B", "Invest in all six outlying regions", stop);
    a.button({495, 669, 462, 42}, "U", "Give relief in all seven regions", stop);
}

template<class Art>
void dispatchPage(Art& a, const Story& s, int district, int envoy, bool ended) {
    const auto& c = s.war;
    const Label stop = ended ? "The war is over." : "";
    a.line(1021, 155, 480, "ALDER BROOK    /    VILLAGE STORES", 16, umber, true);
    balances(a, 1021, 192, s.town);
    const bool held = closed(s, district);
    int shipments = 0, eta = 7;
    for (const auto& cargo : c.shipments) if (cargo.to == district) {
        ++shipments;
        eta = std::min(eta, cargo.remaining);
    }
    if (!shipments) eta = std::max(1, std::abs(district - c.home));
    const Label journey = ended ? "Final record" : held ? "Road blocked" : number(eta) + (eta == 1 ? " month" : " months");
    a.block({1021, 257, 493, 1}, hairline);
    a.line(1021, 273, 494, Label("To ") + war::RegionNames[district] + "    /    " + journey,
           19, held ? red : green, true);
    a.line(1021, 306, 494, "On this route   " + number(shipments) + "      All shipments   " +
           number(int(c.shipments.size())), 16, umber, true);
    a.button({1021, 344, 493, 43}, "F", "Send provisions     40 food  +  20 funds",
             ended ? stop : shortage(s, provisions));
    const bool local = district == c.home;
    a.button({1021, 396, 493, 43}, "T", local ? "Materials for outlying regions only" :
             "Send materials      18 timber  +  24 funds",
             local ? "Keep timber in Alder Brook." : ended ? stop : shortage(s, materials));
    a.line(1021, 451, 494, ended ? "The final ledger is closed." :
           s.blocked ? "Esc to village, then X to reopen the supply road." :
           held ? "Cargo waits for the occupied route to clear." :
           "Each shipment leaves village stores immediately.", 16, held ? red : umber);
    a.block({1021, 491, 493, 1}, hairline);
    a.line(1021, 508, 482, "INDEPENDENT COMMAND", 16, umber, true);
    if (c.companies.empty()) {
        a.line(1021, 550, 480, "No independent company", 23, night, true);
        a.line(1021, 600, 480, "Return to the village and open the company", 17, green);
        a.line(1021, 632, 480, "book with P to review commissions.", 17, green);
        return;
    }
    const auto& force = c.companies[envoy % c.companies.size()];
    const auto* leader = s.find(force.commander);
    const bool portrait = force.commander > 0 && force.commander <= 24;
    if (portrait) a.picture({1021, 543, 85, 85}, force.commander);
    const float left = portrait ? 1123.f : 1021.f;
    a.line(left, 540, 1514 - left, leader ? leader->name : "Acting commander", 21, night, true);
    a.line(left, 572, 1514 - left, Label(war::RegionNames[force.region]) + "   /   " +
           number(force.people) + " serving", 17, green);
    a.line(left, 600, 1514 - left, "Loyalty " + number(force.loyalty) + "    /    Readiness " +
           number(force.readiness), 16, umber, true);
    const bool more = c.companies.size() > 1;
    a.button({1021, 639, more ? 336.f : 493.f, 41}, "Y", "Request regional support", stop);
    if (more) a.button({1367, 639, 147, 41}, "G", "Next");
    a.line(1021, 691, 493, ended ? "Service at the close of the war." : force.request < 0 ? Label("They may decline or change course.") :
           Label("Considering support for ") + war::RegionNames[force.request] + ".", 16, green);
}

template<class Art>
void paint(Art& a, const Story& s, int district, int envoy, const Label& note) {
    const auto& c = s.war;
    const bool ended = c.outcome != war::Outcome::Ongoing;
    int secure = 0, occupied = 0;
    for (const auto& r : c.regions) {
        secure += r.control >= 60;
        occupied += r.occupied;
    }
    a.panel({42, 30, 1516, 840}, night);
    a.block({42, 30, 1516, 4}, wheat);
    a.block({467, 131, 526, 604}, linen);
    a.block({993, 131, 565, 604}, parchment);
    a.block({991, 131, 2, 604}, hairline);
    a.line(73, 48, 360, "War Council", 33, cream, true);
    a.line(75, 94, 360, "ALDER BROOK    /    CLOCK HELD", 16, wheat, true);
    a.line(495, 51, 267, date(c), 25, cream, true);
    a.line(495, 90, 275, number(c.month) + " of 96 months closed", 17, pale);
    a.line(787, 53, 285, "Secure   " + number(secure) + " of 7", 21, wheat, true);
    a.line(787, 90, 285, "Five held    " + number(c.goodMonths) + " / 12 months", 16, pale);
    a.line(1074, 53, 243, "Occupied   " + number(occupied), 21, occupied ? coral : cream, true);
    a.line(1074, 90, 249, "Five lost    " + number(c.badMonths) + " / 12 months", 16, pale);
    a.button({1343, 58, 176, 48}, "Esc", "Village");
    registerRows(a, c, district);
    policyPage(a, s, district, ended);
    dispatchPage(a, s, district, envoy, ended);
    if (ended) {
        const bool victory = c.outcome == war::Outcome::Independence;
        a.line(74, 753, 549, victory ? "Independence" : "Crown victory", 32, victory ? wheat : coral, true);
        a.line(74, 807, 625, "The war has ended. Village life continues.", 19, cream);
        const Label result = c.month == 96 && c.goodMonths < 12 && c.badMonths < 12 ?
            "The final count was " + number(secure) + " secure regions. Four were needed." :
            victory ? "Five or more regions stayed secure for twelve months." :
                      "Five or more regions stayed occupied for twelve months.";
        a.line(733, 766, 774, result, 19, cream, true);
        a.line(733, 809, 774, note.empty() ? "Esc   Return to Alder Brook" : note, 17, pale);
        return;
    }
    const Label advice = s.blocked ? "The supply road is closed. Return to the village and press X to reopen it." :
        "Prepare for winter. Invest in farms, then fund relief to build support.";
    a.line(74, 751, 924, note.empty() ? advice : note, note.size() > 84 ? 16 : 19, wheat, true);
    a.line(74, 793, 929, "Hold five regions for 12 months to win. Lose five that long and the Crown wins.", 17, cream);
    a.line(74, 824, 929, "First verdict after 24 months. At month 96, four secure regions win.", 17, pale);
    a.button({1021, 766, 238, 56}, "Enter", "Next month");
    a.button({1269, 766, 245, 56}, "Space", "Next season");
    a.line(1021, 834, 492, "One or three months. The village stays still.", 16, pale);
}
} // namespace rev::desk::council
