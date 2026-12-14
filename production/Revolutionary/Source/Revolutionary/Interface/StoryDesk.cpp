#include "StoryDesk.h"
#include "FieldStatus.h"
#include "WorkBook.h"
#include "FieldWatch.h"
#include <sstream>
#include <utility>

namespace rev::desk {
namespace {
using Text = std::string;
constexpr unsigned pine = 0x142c2c, dark = 0x0e2020, paper = 0xf3e6cc, gold = 0xf3c379, white = 0xfff8e9,
                   leaf = 0x28534b, lit = 0x3e7161, muted = 0xb7d0c7, rust = 0x8a3821, sepia = 0x755432,
                   ink = 0x1c3533, rule = 0xc5b391;

struct PageArt {
    Frame f;
    float mx, my;
    void block(Bounds r, unsigned color) { f.items.push_back({r, color, {}, 0, false}); }
    void panel(Bounds r, unsigned color) {
        f.panels.push_back(r);
        block(r, color);
    }
    void line(float x, float y, float w, const Text &text, int px = 18, unsigned color = ink,
              bool bold = false) {
        if (!text.empty())
            f.items.push_back({{x, y, w, float(px + 7)}, color, text, px, bold});
    }
    void prose(float x, float y, float w, const Text &copy, int px = 18, unsigned color = ink) {
        std::istringstream input(copy);
        const auto limit = size_t(w / (px * .60f));
        Text row, word;
        while (input >> word) {
            if (!row.empty() && row.size() + word.size() + 1 > limit) {
                line(x, y, w, row, px, color);
                row.clear();
                y += px + 8;
            }
            if (!row.empty())
                row += " ";
            row += word;
        }
        line(x, y, w, row, px, color);
    }
    void button(Bounds r, const Text &token, const Text &name, const Text &reason = {}) {
        f.buttons.push_back({r, token, Act::Chapter, 0, reason});
        const bool enabled = reason.empty();
        block(r, enabled ? (r.has(mx, my) ? lit : leaf) : 0xdcccb0);
        const float keyWidth = token.size() == 1 ? 33.f : 68.f;
        const float ty = r.y + (r.h - 22) / 2;
        line(r.x + 12, ty, keyWidth - 3, token, 16, enabled ? gold : rust, true);
        line(r.x + 12 + keyWidth, ty, r.w - keyWidth - 20, name, 17, enabled ? white : sepia, true);
    }
};
Text personName(const Member *m) { return m ? m->name : "Village clerk"; }
Text roleLabel(Role r) {
    return r == Role::Lieutenant ? "Lieutenant" : r == Role::Sergeant ? "Sergeant" : "Companion";
}

using Phase = recovery::Phase;
bool recovering(const Story &s) {
    return s.recovery.active() && (s.recovery.phase != Phase::Complete || s.recovery.repairHold > 0);
}
bool openingRaid(const Story &s) {
    return s.page == 4 && s.defense == Defense::Approaching && !s.recovery.active();
}
bool lostOpening(const Story &s) { return s.page == 4 && s.defense == Defense::Lost && !s.recovery.active(); }
Text phaseLabel(const Story &s) {
    switch (s.recovery.phase) {
    case Phase::Withdrawal:
        return "Withdrawal";
    case Phase::WinterCamp:
        return "Ridge camp";
    case Phase::Retake:
        return s.recovery.returning ? "Hold the crossing" : "Return to the brook";
    case Phase::ReturnHome:
        return "Back in Alder Brook";
    case Phase::Complete:
        return "The road home";
    default:
        return "After the crossing";
    }
}
Text recoveryHint(const Story &s) {
    const auto &r = s.recovery;
    if (r.shiftRemaining)
        return "Camp hands at work   /   " + seconds(r.shiftRemaining) + " left";
    if (r.repairHold)
        return "Road closed for repairs   /   " + seconds(r.repairHold) + " left";
    if (r.returning)
        return "Move to the crossing [C]. Stay within 7 m for 12 seconds.   " + number(r.returnTicks / Hz) +
               " / 12 s";
    return s.recoveryObjective();
}
void ledger(PageArt &a, const Story &s) {
    const auto &r = s.recovery;
    const auto &c = s.occupied() ? r.camp : s.pack;
    a.panel({100, 54, 1400, 792}, pine);
    a.block({100, 54, 1400, 3}, gold);
    a.block({498, 133, 1002, 713}, paper);
    a.block({498, 133, 4, 713}, rule);
    a.line(138, 78, 350, "After the Crossing", 25, white, true);
    a.line(540, 84, 448, phaseLabel(s), 20, gold, true);
    a.line(994, 85, 210, "Support   " + number(s.support), 17, muted, true);
    a.button({1210, 72, 132, 44}, "I", "Records");
    a.button({1354, 72, 120, 44}, "N", "Close");
    a.line(138, 167, 330, s.occupied() ? "VILLAGE OCCUPIED" : "ALDER BROOK", 16, gold, true);
    if (s.occupied())
        a.line(138, 206, 330, "Village stores are sealed.", 18, white);
    else {
        a.line(138, 206, 330, number(s.town.food) + " food    " + number(s.town.timber) + " timber", 18,
               white);
        a.line(138, 236, 330, number(s.town.funds) + " funds", 18, white);
    }
    a.line(138, 288, 330, s.occupied() ? "RIDGE CAMP" : "COMPANY PACK", 16, gold, true);
    a.line(138, 327, 330, number(c.food) + " food    " + number(c.ammunition) + " rounds", 18, white);
    a.line(138, 363, 330,
           r.members.empty() ? number(s.count()) + " in the company"
                             : number(int(r.members.size())) + " names on the retreat roll",
           16, muted);
    a.block({138, 411, 320, 1}, 0x50716a);
    a.line(138, 444, 314, "LAST DISPATCH", 16, gold, true);
    const Text last = s.recoveryReceipt();
    a.prose(138, 486, 315, last.empty() ? "No decisions recorded yet." : last, 17, white);
    a.line(138, 734, 324, "Clock held", 18, gold, true);
    a.line(138, 770, 330, "Esc   Return to the field", 17, muted);
    if (openingRaid(s) || lostOpening(s)) {
        a.line(544, 172, 890, "Leave the crossing", 31, ink, true);
        const Text retry = s.recovery.enabled
                               ? "If the defense falls, the village will be occupied."
                               : "Choosing a retreat upgrades this chapter to the new recovery ledger.";
        a.prose(544, 246, 880,
                openingRaid(s) ? "Leave the bridge now or close this ledger to continue the defense. " + retry
                               : "The crossing has fallen. Choose a retreat to open the new ledger, or close "
                                 "this page to retry the defense.",
                20);
        a.button({544, 416, 894, 55}, "Y", "Withdraw while the village is still friendly");
        a.button({544, 523, 894, 55}, "U", "Leave the village and regroup at the ridge");
        a.prose(544, 606, 862,
                "Leaving Alder Brook gives up access to its stores until your company returns.", 18, sepia);
        return;
    }
    if (!recovering(s)) {
        a.line(544, 169, 880, "The retreat ledger", 31, ink, true);
        int row = 0;
        for (int i = 0; i < 6; ++i) {
            const int choice = r.choices[i];
            if (choice < 0)
                continue;
            const auto &event = recovery::events[i];
            const float y = 240.f + row++ * 88;
            a.line(544, y, 891, event.title, 17, sepia, true);
            a.line(544, y + 32, 888,
                   choice < 2    ? event.options[choice].label
                   : choice == 2 ? "Obligation left unmet"
                                 : "Camp hands completed a work shift",
                   17, ink);
            a.block({544, y + 66, 880, 1}, rule);
        }
        a.line(544, 783, 887, "Close the ledger to resume the chapter.", 17, leaf);
        return;
    }
    if (r.event < 0 || r.event >= 6 || r.shiftRemaining || r.repairHold) {
        a.line(544, 177, 886, phaseLabel(s), 30, ink, true);
        a.prose(544, 252, 864, recoveryHint(s), 20);
        if (r.phase == Phase::Retake) {
            a.button({544, 419, 416, 52}, "B", r.returning ? "Fall back to the ridge" : "Start the return");
            if (r.returning)
                a.button({976, 419, 446, 52}, "C", "Move to the crossing");
            a.prose(544, 510, 866,
                    "One survivor must hold the crossing for 12 continuous seconds. Leaving the crossing "
                    "resets the count.",
                    18, sepia);
        }
        if (r.shiftRemaining && r.event >= 2 && r.event <= 3) {
            a.line(544, 432, 800, "ON CAMP DUTY", 16, sepia, true);
            int row = 0;
            for (const int id : r.shiftWorkers[r.event - 2])
                if (const auto *member = s.find(id))
                    a.line(544, 478 + row++ * 37, 860, member->name, 18, ink);
        }
        a.line(544, 736, 882, "Close the ledger to let time pass.", 17, sepia);
        return;
    }
    const auto &event = recovery::events[r.event];
    const auto *speaker = s.recoverySpeaker();
    a.line(544, 158, 690, event.title, 29, ink, true);
    a.line(1250, 168, 195, event.council ? "COUNCIL" : "FIELD", 16, sepia, true);
    a.prose(544, 211, 900, speaker ? event.situation : event.fallback, 17);
    if (speaker) {
        a.line(544, 306, 890, speaker->name, 17, sepia, true);
        a.prose(544, 336, 897, "\"" + Text(event.line) + "\"", 17, leaf);
    }
    for (int i = 0; i < 2; ++i) {
        const auto offer = s.recoveryOffer(r.event, i);
        const float y = 409.f + 149.f * i;
        a.button({544, y, 902, 44}, number(i + 1), offer.label, offer.reason);
        a.line(548, y + 49, 894, offer.cost, 16, ink, true);
        a.line(548, y + 76, 894, offer.reactions, 16, leaf);
        a.line(548, y + 103, 894, offer.reason, 16, rust, true);
    }
    if (s.canCampShift()) {
        a.button({544, 709, 902, 45}, "3", "Assign a 90-second camp shift");
        a.line(548, 769, 892,
               "Up to three hands work for 90 seconds. Food used   " + number(std::min(2, r.camp.food)) +
                   "     Support +1",
               17, sepia);
    } else if (r.phase == Phase::Withdrawal && s.recoveryOffer(r.event, 2).reason.empty()) {
        const auto third = s.recoveryOffer(r.event, 2);
        a.button({544, 709, 902, 45}, "3", third.label);
        a.line(548, 765, 893, third.cost, 16, ink, true);
        a.line(548, 793, 893, third.reactions, 16, leaf);
    } else
        a.prose(546, 725, 884, recoveryHint(s), 17, sepia);
}
void campFrame(PageArt &a, const Story &s) {
    const auto &r = s.recovery;
    a.panel({24, 20, 1552, 82}, pine);
    a.line(44, 31, 286, "RIDGE CAMP", 19, gold, true);
    a.line(44, 63, 306, "Alder Brook occupied", 16, white);
    a.line(372, 34, 462, number(r.camp.food) + " food      " + number(r.camp.ammunition) + " rounds", 21,
           white, true);
    a.line(372, 66, 535, "Carried stores only. Village and wagon sealed.", 15, muted);
    a.line(929, 47, 254, number(s.count()) + " in company", 17, white, true);
    a.button({1235, 39, 161, 44}, "Space", s.paused ? "Resume" : "Pause");
    a.button({1405, 39, 150, 44}, "Z", s.slow ? "Normal" : "Slow");
    a.panel({24, 130, 352, 218}, pine);
    a.line(44, 151, 305, "FIELD OFFICERS", 16, gold, true);
    for (int i = 0; i < 2; ++i) {
        const auto id = s.officerId(i ? Role::Sergeant : Role::Lieutenant);
        const bool leave = !i && s.officer;
        const Text reason = leave ? "" : !id ? "Office vacant" : s.busy(id) ? "On camp duty" : "";
        a.button({40, 190.f + i * 55, 320, 45}, i ? "Q" : "Tab",
                 leave            ? "Return to command"
                 : reason.empty() ? personName(s.find(id))
                                  : reason,
                 reason);
    }
    a.line(44, 309, 308, s.paused ? "Paused" : dispatch(s), 16, muted);
    if (r.phase == Phase::Retake) {
        a.panel({1244, 130, 332, 206}, pine);
        a.line(1260, 151, 298, "RETURN TO THE BROOK", 16, gold, true);
        a.button({1260, 190, 300, 44}, "B", r.returning ? "Fall back" : "Start return");
        if (r.returning) {
            a.button({1260, 246, 300, 44}, "C", "Move to crossing");
            a.block({1260, 310, 300, 5}, muted);
            a.block({1260, 310, 300.f * r.returnTicks / (12 * Hz), 5}, gold);
        }
    }
}

void titlePage(PageArt &a) {
    a.panel({310, 142, 980, 616}, pine);
    a.block({310, 142, 980, 4}, gold);
    a.line(384, 206, 832, "ALDER BROOK     /     MASSACHUSETTS", 18, gold, true);
    a.line(382, 254, 826, "The Return Fare", 52, white, true);
    a.prose(
        384, 350, 808,
        "A teamster has a promise for both halves of the road. Only one fare is in the book. Six petitions "
        "decide who pays. If the crossing falls, lead the survivors home.",
        22, white);
    a.button({384, 524, 318, 56}, "Enter", "Begin in the village");
    a.line(738, 539, 476, "F9   Continue a saved chapter", 18, muted, true);
    a.line(384, 633, 818, "N   Petitions         I   Service records         P   Company and council", 18,
           gold);
    a.line(384, 674, 818, "F5   Save          F9   Load          Shift + F9   Previous save", 17, muted);
}
void binding(PageArt &a, const Story &s, bool records) {
    a.panel({100, 54, 1400, 792}, pine);
    a.block({100, 54, 1400, 3}, gold);
    a.block({498, 133, 1002, 713}, paper);
    a.block({498, 133, 4, 713}, rule);
    a.line(138, 78, 354, "The Return Fare", 25, white, true);
    a.line(540, 85, 460,
           records       ? "SERVICE RECORDS"
           : s.page == 6 ? "VILLAGE CHRONICLE"
                         : "PETITION    " + number(s.page + 1) + "   /   6",
           17, gold, true);
    a.line(986, 85, 215, "Support    " + number(s.support), 17, muted, true);
    a.button({1210, 72, 132, 44}, records ? "N" : "I",
             records ? (recovering(s) ? "Ledger" : "Petition") : "Records");
    a.button({1354, 72, 120, 44}, records ? "I" : "N", "Close");
    const bool sealed = s.occupied();
    a.line(138, 180, 322, sealed ? "RIDGE CAMP" : "VILLAGE STORES", 16, gold, true);
    a.line(138, 222, 330,
           sealed
               ? number(s.recovery.camp.food) + " food    " + number(s.recovery.camp.ammunition) + " rounds"
               : number(s.town.food) + " food      " + number(s.town.timber) + " timber",
           19, white);
    a.line(138, 257, 330,
           sealed ? "Village stores sealed"
                  : number(s.town.funds) + " funds      " + number(s.army.food) + " camp food",
           19, white);
    a.line(138, 292, 330, number(s.count()) + " of 100 in your company", 17, muted);
    a.block({138, 351, 320, 1}, 0x50716a);
    a.line(138, 388, 320, "LAST DISPATCH", 16, gold, true);
    a.prose(138, 432, 310,
            recovering(s)       ? s.recoveryReceipt()
            : s.receipt.empty() ? "The flour account is open at the mill."
                                : s.receipt,
            18, white);
    a.line(138, 731, 312, "Clock held", 18, gold, true);
    a.line(138, 766, 320, sealed ? "Esc   Return to camp" : "Esc   Return to the village", 17, muted);
}
void recordsPage(PageArt &a, const Story &s, int selected) {
    const auto *m = s.present(selected);
    if (!m) {
        a.line(544, 188, 848, "No serving companions.");
        return;
    }
    a.line(544, 172, 882, m->name, 33, ink, true);
    a.line(544, 230, 886, roleLabel(m->role) + "    /    " + m->trade + "    /    " + m->trait, 20, sepia);
    a.line(544, 270, 886,
           m->relation + "    /    Health " + number(m->health) + "    /    Loyalty " + number(m->loyalty),
           18, ink);
    if (m->id >= 1 && m->id <= 24) {
        const auto &profile = story::profiles[m->id - 1];
        a.prose(544, 326, 870, number(profile.age) + " years old.   " + profile.line, 19, leaf);
    }
    a.line(544, 422, 850, "RECENT SERVICE", 16, sepia, true);
    const int n = int(m->history.size());
    for (int j = std::max(0, n - 3); j < n; ++j)
        a.line(544, 466 + 34 * (j - std::max(0, n - 3)), 886, m->history[j], 17);
    a.button({544, 610, 224, 50}, "Q", "Previous");
    a.button({782, 610, 224, 50}, "E", "Next");
    a.line(1044, 624, 360, "Member   " + number(m->id), 18, sepia);
    const Text reason = s.busy(m->id)                       ? "This member is on camp duty."
                        : s.defense == Defense::Approaching ? "Wait until the defense is over."
                        : m->role != Role::Companion        ? "Choose a companion to fill an office."
                                                            : "";
    a.button({544, 698, 426, 52}, "1", "Appoint lieutenant", reason);
    a.button({984, 698, 426, 52}, "2", "Appoint sergeant", reason);
    a.line(544, 772, 890, reason.empty() ? "The current officer returns to the ranks." : reason, 17,
           reason.empty() ? sepia : rust);
}
void chronicle(PageArt &a, const Story &s) {
    a.line(544, 166, 910, "The village record", 32, ink, true);
    for (int j = 0; j < 6; ++j) {
        const auto &scene = story::scenes[j];
        const int choice = s.trail[j] - 'A';
        a.line(544, 232 + j * 49, 264, scene.title, 16, sepia, true);
        a.line(816, 232 + j * 49, 644, scene.options[choice].label, 16, ink);
    }
    a.block({544, 538, 899, 1}, rule);
    if (!s.leader) {
        a.line(544, 574, 868, "The company stays together.", 23, ink, true);
        a.prose(544, 637, 855, s.receipt, 19);
        return;
    }
    a.line(544, 569, 882, "Independent command    /    " + personName(s.find(s.leader)), 21, leaf, true);
    if (!s.answer.empty())
        a.prose(544, 632, 868, "\"" + s.answer + "\"", 22);
    else {
        a.prose(544, 627, 868, "Will you put the home road first when you next set out?", 21);
        a.line(544, 694, 862, "The general decides whether to help.", 18, sepia);
        a.button({544, 749, 382, 52}, "Y", "Send a letter");
    }
}
void petitionPage(PageArt &a, const Story &s, int selected) {
    if (s.page == 6) {
        chronicle(a, s);
        return;
    }
    const auto &scene = s.scene();
    a.line(544, 156, 880, scene.title, 31, ink, true);
    a.prose(544, 209, 904, scene.situation, 18);
    if (s.speaker()) {
        a.line(544, 304, 890, s.speaker()->name, 17, sepia, true);
        a.prose(544, 335, 900, "\"" + Text(scene.line) + "\"", 18, leaf);
    }
    const auto need = s.objective();
    if (!need.empty()) {
        a.block({544, 452, 890, 1}, rule);
        a.line(544, 494, 896, "BEFORE THIS PETITION", 16, sepia, true);
        a.prose(544, 546, 870, need, 22);
        a.line(544, 732, 884, "Close this page to resume village time.", 18, sepia);
        return;
    }
    const bool nominate = s.page == 5;
    if (nominate) {
        const auto *candidate = s.present(selected);
        a.button({544, 405, 144, 40}, "Q", "Previous");
        a.button({1286, 405, 144, 40}, "E", "Next");
        a.line(722, 414, 550,
               candidate ? candidate->name + "    /    Loyalty " + number(candidate->loyalty) : "No nominee",
               18, ink, true);
        const Text group = s.offer(0, selected).group;
        a.prose(544, 457, 890,
                group.empty() ? "The leader and six volunteers will leave your command."
                              : "Leaving with this commission    " + group,
                15, sepia);
    }
    for (int j = 0; j < 2; ++j) {
        const auto o = s.offer(j, selected);
        const float y = (nominate ? 516.f : 435.f) + j * (nominate ? 155.f : 183.f);
        a.button({544, y, 902, 46}, number(j + 1), o.label, o.reason);
        a.line(548, y + 54, 892, o.cost, 17, ink, true);
        a.line(548, y + 82, 896, o.reactions, 16, leaf);
        if (!o.reason.empty())
            a.line(548, y + 108, 890, o.reason, 16, rust, true);
    }
}
} // namespace

Frame StoryDesk::paint(const Story &s, float mx, float my) const {
    PageArt a{{}, mx, my};
    if (atTitle())
        titlePage(a);
    else if (panel == Page::Jobs)
        jobs::paint(a, s, workLot, workSeat);
    else if (panel == Page::Ledger)
        ledger(a, s);
    else if (panel != Page::Village) {
        binding(a, s, panel == Page::Records);
        if (panel == Page::Records)
            recordsPage(a, s, selected);
        else
            petitionPage(a, s, selected);
    } else {
        const bool current = recovering(s);
        const bool retreat = openingRaid(s) || lostOpening(s);
        if (s.occupied())
            campFrame(a, s);
        else
            a.f = field.paint(s, mx, my, s.page < 6, s.closed() || current, true);
        if (!field.holdsClock()) {
            watch::paint(a.f, s);
            const float y = s.officer && !s.occupied() ? 21.f : 125.f;
            const bool history = s.recovery.active() && !current;
            // Keep the existing right-hand controls in the friendly village.
            // Their click boxes stay in place while the ledger owns their behavior.
            if (!s.occupied() && current) {
                for (auto &button : a.f.buttons) {
                    if (button.act != Act::Defend && button.act != Act::Reopen)
                        continue;
                    const bool attempt = button.act == Act::Defend && s.recovery.phase == Phase::Retake;
                    for (auto &item : a.f.items)
                        if (!item.text.empty() && item.text != button.key &&
                            button.box.has(item.box.x, item.box.y))
                            item.text = attempt ? (s.recovery.returning ? "Fall back" : "Start return")
                                                : "Open retreat ledger";
                }
            }
            a.panel({398, y, 825, 104}, pine);
            a.block({398, y, 4, 104}, gold);
            a.line(420, y + 12, history ? 336 : 465,
                   current       ? phaseLabel(s)
                   : retreat     ? "Alder Brook Bridge"
                   : s.page == 6 ? "The village record"
                   : history     ? Text(s.scene().title)
                                 : Text("The Return Fare    /    ") + s.scene().title,
                   18, gold, true);
            if (history)
                a.button({759, y + 8, 137, 34}, "Y", "Ledger");
            a.button({906, y + 8, 147, 34}, "N", current ? "Ledger" : retreat ? "Retreat" : "Petitions");
            a.button({1061, y + 8, 146, 34}, "I", "Records");
            a.button({1061, y + 62, 146, 34}, "J", "Jobs");
            const auto objective = current ? recoveryHint(s) : s.objective();
            a.prose(420, y + 50, 618,
                    !objective.empty()     ? objective
                    : s.page < 6           ? "A petition awaits your decision."
                    : s.leader && !s.reply ? "Send a letter to the independent command."
                                           : "Chapter complete. The village continues.",
                    16, white);
        }
    }
    if (!notice.empty()) {
        const float y = field.holdsClock() ? 831.f : holdsClock() ? 8.f : 764.f;
        a.panel({544, y, 652, 40}, dark);
        a.line(561, y + 8, 621, notice, 16, gold, true);
    }
    return std::move(a.f);
}
void StoryDesk::open(const Story &s, Page next) {
    field.reset();
    if (!s.present(selected))
        selected = s.nextCandidate(0, 1);
    if (next == Page::Petition && (recovering(s) || openingRaid(s) || lostOpening(s)))
        next = Page::Ledger;
    expectedEvent = next == Page::Ledger ? s.recovery.event : -1;
    panel = next;
}
bool StoryDesk::jobsKey(Story &s, const Text &k) {
    const int count = int(s.buildings.size());
    workLot = count ? std::clamp(workLot, 0, count - 1) : 0;
    if (k == "J" || k == "Esc") {
        if (k == "J" && count) focusLot = workLot;
        open(s, Page::Village);
        return true;
    }
    if (k == "N" || k == "I") {
        open(s, k == "N" ? Page::Petition : Page::Records);
        return true;
    }
    if (!count) return true;
    if (k == "Left" || k == "Right") {
        workLot = std::clamp(workLot + (k == "Left" ? -1 : 1), 0, count - 1);
        workSeat = std::clamp(workSeat, 0, std::max(0, economy::plan(s.buildings[workLot].kind).jobs - 1));
    } else if (k == "Up" || k == "Down") {
        workSeat = std::clamp(workSeat + (k == "Up" ? -1 : 1), 0,
            std::max(0, economy::plan(s.buildings[workLot].kind).jobs - 1));
    } else if (k == "Minus" || k == "Equals") {
        const bool fill = k == "Equals";
        const auto reason = jobs::refusal(s, workLot, fill);
        if (!reason.empty()) {
            notice = reason;
            return true;
        }
        const int hands = s.handsAt(workLot);
        const int oldId = fill ? s.nextVolunteer() : s.workerAt(workLot, hands - 1);
        if (s.setStaffing(workLot, hands + (fill ? 1 : -1))) {
            const int id = fill ? s.workerAt(workLot, hands) : oldId;
            notice = (id ? s.civilianName(id) : "The worker") +
                (fill ? " joined this shift." : " was released from this shift.");
            workSeat = std::clamp(fill ? hands : hands - 2, 0,
                std::max(0, economy::plan(s.buildings[workLot].kind).jobs - 1));
        } else notice = s.message.empty() ? "This work assignment is currently locked." : s.message;
    }
    return true;
}
bool StoryDesk::ledgerKey(Story &s, const Text &k) {
    if (k == "Esc" || k == "N") {
        open(s, Page::Village);
    } else if (k == "I") {
        open(s, Page::Records);
    } else if (expectedEvent != s.recovery.event) {
        open(s, Page::Ledger);
        notice = "The ledger changed. Review the new terms.";
    } else if (openingRaid(s) || lostOpening(s)) {
        if (k == "Y" || k == "U") {
            const bool occupied = k == "U";
            // Legacy saves retain the old retry until the player explicitly withdraws.
            Story next = s;
            next.enableRecovery();
            if (openingRaid(s) ? next.retreat(occupied) : next.beginRecovery(occupied)) {
                s = std::move(next);
                open(s, Page::Ledger);
            } else
                notice = "The company cannot withdraw now.";
        }
    } else if (s.recovery.phase == Phase::Retake && (k == "B" || k == "C")) {
        if (k == "B" ? (s.recovery.returning ? s.fallBack() : s.startReturn())
                     : (s.recovery.returning && s.order(Crossing)))
            open(s, Page::Village);
        else
            notice = "The company cannot move yet.";
    } else if (recovering(s) && expectedEvent >= 0 && !s.recovery.shiftRemaining && !s.recovery.repairHold &&
               (k == "1" || k == "2" || k == "3")) {
        const int option = k[0] - '1';
        if (option == 2 && s.canCampShift()) {
            if (s.startCampShift())
                open(s, Page::Village);
            else
                notice = "Camp hands are unavailable.";
        } else if (option != 2 || s.recovery.phase == Phase::Withdrawal) {
            const auto quote = s.recoveryOffer(expectedEvent, option);
            if (!quote.reason.empty())
                notice = quote.reason;
            else if (s.chooseRecovery(expectedEvent, option))
                open(s, Page::Village);
            else
                notice = "The proposal could not be settled.";
        }
    }
    return true;
}
bool StoryDesk::key(Story &s, const Text &k) {
    if (k.empty())
        return false;
    notice.clear();
    if (atTitle()) {
        if (k == "Enter") {
            s.enableRecovery();
            reset();
        }
        return true;
    }
    if (panel == Page::Jobs)
        return jobsKey(s, k);
    if (k == "J" && !field.reviewing()) {
        focusLot = -1;
        open(s, Page::Jobs);
        return true;
    }
    if (panel == Page::Ledger)
        return ledgerKey(s, k);
    if (field.holdsClock()) {
        if (!field.reviewing() && (k == "N" || (k == "I" && s.page < 6))) {
            selected = field.selectedId();
            open(s, Page::Petition);
            return true;
        }
        return field.key(s, k);
    }
    if (k == "N" || k == "I") {
        const auto dest = k == "N" ? Page::Petition : Page::Records;
        open(s, panel == dest ? Page::Village : dest);
        return true;
    }
    if (panel != Page::Village) {
        if (k == "Esc")
            panel = Page::Village;
        else if ((k == "Q" || k == "E") && (panel == Page::Records || s.page == 5))
            selected = s.nextCandidate(selected, k == "Q" ? -1 : 1);
        else if (k == "Y" && panel == Page::Petition && s.page == 6 && s.leader && !s.reply) {
            if (!s.letter())
                notice = "No reply is available from this command.";
        } else if (k == "1" || k == "2") {
            if (panel == Page::Records) {
                const auto *member = s.present(selected);
                if (member && !s.busy(member->id) && member->role == Role::Companion &&
                    s.appoint(selected, k == "1" ? Role::Lieutenant : Role::Sergeant))
                    panel = Page::Village;
                else
                    notice = "Choose an eligible companion between defenses.";
            } else if (s.page < 6) {
                const int option = k == "1" ? 0 : 1;
                const auto quote = s.offer(option, selected);
                if (!quote.reason.empty())
                    notice = quote.reason;
                else if (s.choose(s.page, option, selected)) {
                    if (s.page < 6)
                        panel = Page::Village;
                } else
                    notice = "The petition could not be settled.";
            }
        }
        return true;
    }
    if (k == "Y" && s.recovery.active()) {
        open(s, Page::Ledger);
        return true;
    }
    if (recovering(s)) {
        if ((k == "C" || k == "H") && !s.recovery.recovered) {
            if (!s.order(k == "C" ? Crossing : Depot))
                notice = "Start the return before ordering a march.";
            return true;
        }
        if (k == "B" && s.recovery.phase == Phase::Retake) {
            if (!(s.recovery.returning ? s.fallBack() : s.startReturn()))
                notice = "No survivor is ready to return.";
            return true;
        }
        if (k == "X" || k == "B") {
            open(s, Page::Ledger);
            return true;
        }
        if (s.occupied()) {
            // The inherited FieldDesk dispatches nonvirtual Village actions.
            // Route only the allowed camp actions and never pass through to it.
            if (k == "Space")
                s.paused = !s.paused;
            else if (k == "Z")
                s.slow = !s.slow;
            else if (k == "P")
                open(s, Page::Records);
            else if ((k == "Tab" || k == "Esc") && s.officer)
                s.control(0);
            else if (k == "Q" || k == "Tab") {
                const int id = s.officerId(k == "Q" ? Role::Sergeant : Role::Lieutenant);
                if (!id || s.busy(id) || !s.control(id))
                    notice = id && s.busy(id) ? "This officer is on camp duty." : "No officer is available.";
            } else if (k != "Esc")
                notice = "The village is occupied. Open the ledger with N.";
            return true;
        }
    }
    // Village methods are nonvirtual. Never pass these actions to its base HUD.
    if (!s.officer && k.size() == 1 && k[0] >= '1' && k[0] <= '4') {
        constexpr Kind lots[] = {Kind::Farm, Kind::Lumber, Kind::Workshop, Kind::House};
        if (!s.build(lots[k[0] - '1']))
            notice = s.message;
        return true;
    }
    if (k == "B") {
        if (!s.defend() && s.defense != Defense::Approaching)
            open(s, Page::Petition);
        return true;
    }
    if (k == "X") {
        if (s.closed())
            open(s, Page::Petition);
        else
            s.toggleRoute();
        return true;
    }
    if (k == "G" && s.page < 6) {
        open(s, Page::Petition);
        return true;
    }
    if (s.officer && k == "C") {
        s.order(Crossing);
        return true;
    }
    if (s.officer && k == "Q") {
        const int id =
            s.officerId(s.officer == s.officerId(Role::Lieutenant) ? Role::Sergeant : Role::Lieutenant);
        if (id)
            s.control(id);
        else
            notice = "Appoint both officers first.";
        return true;
    }
    return field.key(s, k);
}
bool StoryDesk::click(Story &s, float x, float y) {
    const auto frame = paint(s, x, y);
    if (const auto *b = frame.hit(x, y)) {
        if (panel == Page::Jobs && (b->act == Act::JobLot || b->act == Act::JobSeat)) {
            notice.clear();
            if (b->act == Act::JobLot) {
                workLot = b->id;
                workSeat = std::clamp(workSeat, 0, std::max(0, economy::plan(s.buildings[workLot].kind).jobs - 1));
            } else workSeat = b->id;
            return true;
        }
        if (!b->key.empty())
            return key(s, b->key);
        if (panel == Page::Village && !s.occupied())
            return field.click(s, x, y);
    }
    return holdsClock() || frame.covered(x, y);
}
} // namespace rev::desk
