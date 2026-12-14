#pragma once
#include "GrainPage.h"

namespace rev::desk::reserve {
inline void action(Story &s, const std::string &k, std::string &note) {
    using winter::Choice;
    const auto &b = s.winterShare;
    if (b.active()) {
        if (b.settled())
            return;
        if (k == "1" && b.choice == Choice::Mill) {
            note = s.setOrders(harvestcontract::Priority::Households)
                       ? "Thomas will finish the current trip, then take grain to Ruth."
                       : s.message;
        }
        return;
    }
    if (k != "1" && k != "2" && k != "X")
        return;
    const auto c = k == "1" ? Choice::Mill : k == "2" ? Choice::Home : Choice::Decline;
    if (!winter::decide(s, c)) {
        note = winter::problem(s);
        if (note.empty())
            note = "Thomas cannot take that order yet.";
    }
}
template <class Art> void paint(Art &a, const Story &s, const std::string &note) {
    using winter::Choice;
    const auto &b = s.winterShare;
    const auto who = b.active() ? b.sponsor : s.promise.companion;
    const auto *m = s.find(who);
    const auto n = [](int v) { return std::to_string(v); };
    const auto counts = b.active() ? winter::received(b, s) : winter::Totals{};
    const bool home = b.choice == Choice::Home, late = b.missed >= 0, declined = b.choice == Choice::Decline;
    constexpr unsigned fir = 0x102c29, linen = 0xf4e8d2, ochre = 0xf7c475, chalk = 0xfff4dd, pen = 0x173a31,
                       clay = 0x883f20, divider = 0xc1aa78;
    a.panel({64, 48, 1472, 804}, fir);
    a.block({64, 48, 1472, 4}, ochre);
    a.line(115, 87, 930, "MILL HOLLOW      /      " + council::date(s.war), 18, ochre, true);
    a.line(115, 126, 950, "A winter share", 36, chalk, true);
    a.button({1194, 96, 286, 50}, "Esc", "Grain orders");
    a.line(115, 216, 385, "YOUR ORCHARD SPONSOR", 16, ochre, true);
    if (m && who <= 24)
        a.picture({116, 257, 230, 230}, who);
    else
        a.line(116, 351, 397, "Alder Brook", 26, chalk, true);
    a.line(115, 512, 382, m ? m->name : "Unavailable", 26, chalk, true);
    a.line(115, 564, 390, "Loyalty    " + n(m ? m->loyalty : 0) + "     /     Support    " + n(s.support), 18,
           ochre);
    a.line(115, 631, 390, "Standing order", 16, ochre, true);
    a.line(115, 672, 395, grain::orderName(s), 21, chalk, true);
    a.block({524, 201, 956, 528}, linen);
    a.line(571, 231, 857, "Ruth Bell's winter stores", 26, pen, true);
    const std::string letter =
        !b.active() ? "I gave my word at Orchard Ridge. Let Ruth put 11 food by for the Mill families before "
                      "we send grain away. She needs it by November."
        : declined ? "You left the harvest unpledged. Thomas will follow the orders already in his book."
        : home
            ? (b.finish
                   ? "The first home shipment reached Alder Brook. Ruth saw the wagon leave with the surplus."
                   : "Alder Brook comes first after Thomas secures the Mill's minimum reserve. The village "
                     "rewards an actual delivery.")
        : b.finish ? (late ? "The grain came late, but Ruth has the full share. I told her you made good."
                           : "Ruth counted the whole share before any grain went west. We kept our word.")
        : late ? "I spoke for you. Ruth is still waiting. Put the Mill first to make good, even if we have to "
                 "wait for the next harvest."
               : "Deliver 11 food to the Mill before November. If another recipient gets grain first, I will "
                 "have to answer to Ruth.";
    a.prose(571, 284, 852, letter, 19, pen);
    a.block({571, 372, 856, 2}, divider);
    a.line(571, 395, 838,
           "Field   " + n(s.farm.bin) + "     Depot   " + n(s.farm.depot) + "     Mill store   " +
               n(s.millBook.food) + "     Town   " + n(s.town.food),
           19, pen, true);
    if (!b.active()) {
        const auto why = winter::problem(s);
        a.button({571, 462, 316, 52}, "1", "Promise Ruth 11", why);
        a.line(917, 476, 504, "+5 loyalty on time. A miss costs 6.", 18, pen);
        a.button({571, 532, 316, 52}, "2", "Send surplus home", why);
        a.line(917, 546, 505, "Up to +3 support and -3 loyalty on arrival.", 18, pen);
        a.button({571, 602, 316, 52}, "X", "Decline both", why);
        a.line(917, 616, 504, "Keep your current orders and standing.", 18, pen);
        a.line(571, 681, 840, "Each trip costs 2 funds. The carter eats from the load.", 17, clay);
    } else {
        a.line(571, 459, 850,
               declined   ? "No commitment"
               : b.finish ? (home   ? "Home delivery recorded"
                             : late ? "Late delivery accepted"
                                    : "Promise kept")
               : late     ? "Promise missed"
               : home     ? "Awaiting the first home delivery"
                          : "Ruth is waiting",
               25, clay, true);
        if (!declined) {
            a.line(571, 514, 842,
                   "Delivered since signing     /     Mill families   " + n(counts.local) +
                       "     Alder Brook   " + n(counts.home),
                   18, pen);
            a.line(571, 559, 852,
                   "Loyalty   -" + n(b.loss) + "   +" + n(b.gain) + "          Support   +" + n(b.support), 18,
                   pen, true);
            if (!home && !b.finish) {
                a.button({571, 619, 320, 52}, "1", "Put the Mill first");
                a.line(916, 631, 509,
                       late ? "Recover up to 3 loyalty on delivery." : "Orders apply after the current trip.",
                       17, clay);
            } else
                a.line(571, 635, 857,
                       b.finish ? "The signed result stays with your company."
                                : "Eight food stays at the Mill before surplus goes home.",
                       18, pen);
        }
    }
    if (b.active() && !declined)
        a.button({1194, 767, 286, 51}, "F", "Follow Thomas");
    a.prose(115, 771, 1047,
            !note.empty()                                ? note
            : !b.active() && !winter::problem(s).empty() ? winter::problem(s)
            : !b.active() ? "A signed choice sets standing orders. You can change the route later, but your "
                            "sponsor remembers."
            : declined ? "Esc returns to grain orders."
                       : grain::account(s) + "   /   Reopen with 9, O, P.",
            17, ochre);
}
} // namespace rev::desk::reserve
