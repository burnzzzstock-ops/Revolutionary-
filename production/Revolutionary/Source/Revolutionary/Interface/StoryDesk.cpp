#include "StoryDesk.h"
#include "FieldStatus.h"
#include "WorkBook.h"
#include "FieldWatch.h"
#include "HomesteadPage.h"
#include "YardPage.h"
#include "ResidentsPage.h"
#include "WarPage.h"
#include "MillPage.h"
#include "FarmPage.h"
#include "GrainPage.h"
#include "RidgePage.h"
#include "PromisePage.h"
#include "WinterPage.h"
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
    void picture(Bounds r, int plate) {
        f.items.push_back({r, leaf, {}, 0, false, plate});
    }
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
bool campCommand(const Story &s) {
    return !s.officer && !s.occupied() && !recovering(s) && s.defense!=Defense::Approaching;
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
    a.panel({0, 0, 1600, 900}, dark);
    a.picture({0,0,1600,900},25);
    a.block({68,72,596,756},pine);
    a.block({68,72,596,5},gold);
    a.line(114,123,502,"R E V O L U T I O N A R Y",20,gold,true);
    a.line(112,197,506,"The Return Fare",49,white,true);
    a.line(115,276,504,"ALDER BROOK    /    MASSACHUSETTS    /    MAY 1775",15,muted,true);
    a.block({115,326,494,1},0x50716a);
    a.prose(115,366,484,"Your son signed for a wagon to make the trip home. The village book shows just one fare. Who will pay the Sawyers?",22,white);
    a.button({115,535,490,62},"Enter","Begin in the village");
    a.line(115,622,498,"F9     Continue a saved chapter",19,white,true);
    a.line(115,668,504,"Shift + F9     Return to the previous save",17,muted);
    a.button({115,701,490,48},"P","The Long Watch   /   Defend the bridge");
    a.button({115,758,490,48},"H","Birch Road   /   Ambush the supply wagon");
}

Text workPlace(const Story& s) {
    if(s.shift.duty==Duty::Shelter)return "At home    /    Away from plot "+number(s.shift.lot+1);
    if(s.shift.duty==Duty::Hurt)return "Injured    /    Resting at home";
    if(s.site.active() && (s.site.crew[0]==Story::Jonas || s.site.crew[1]==Story::Jonas))
        return (s.site.kind==Kind::Lumber?"Timber yard crew    /    ":"Homestead crew    /    ")+homestead::stage(s);
    const int lot=s.jonasLot();
    if(lot>=0)return jobs::kindName(s.buildings[lot].kind)+"   /   Plot "+number(lot+1);
    if(std::find(s.laborOrder.begin(),s.laborOrder.begin()+s.workers(),Story::Jonas)!=s.laborOrder.begin()+s.workers())
        return "Available for work";
    return "Left for service";
}
Text fareStatus(const Story& s) {
    if(!s.fare())return "The fare is still before the council.";
    if(s.occupied())return "The village is occupied. Work has stopped.";
    if(!s.fareDelivered())return "The first load must reach the far bank.";
    if(s.shift.away()) {
        if(s.shift.cover) {
            for(int n=0;n<s.handsAt(s.shift.lot);++n)if(s.workerAt(s.shift.lot,n)==s.shift.cover)
                return s.civilianName(s.shift.cover)+" is covering the shift. The family cart stays home.";
            return s.civilianName(s.shift.cover)+" has left the relief shift. Check the Work Book.";
        }
        return "Plot "+number(s.shift.lot+1)+" has "+number(s.handsAt(s.shift.lot))+" hands. The family cart stays home.";
    }
    if(s.shift.duty==Duty::Late && s.defense==Defense::Approaching && s.lateSite())
        return "Total extra output    /    "+jobs::amount(s.fareBonus(s.jonasLot()))+
            (s.buildings[s.jonasLot()].kind==Kind::Farm?" food per second":" timber per second");
    if(s.fareBonus(s.jonasLot()))return s.fare()==1?"The harvest cart adds 0.05 food per second.":"The timber team adds 0.04 timber per second.";
    return s.fare()==1?"The extra harvest needs Jonas on a farm.":"The extra haul needs Jonas in a timber yard.";
}
Text familyTrust(const Story& s) {
    const auto* daniel=s.find(Story::Sawyer);
    if(!daniel || !daniel->health)return "Daniel is no longer able to serve.";
    if(s.busy(daniel->id))return "Daniel is occupied with camp duties.";
    if(daniel->force && s.roadLeader()!=daniel->id)return "Daniel answers to a separate command.";
    if(s.roadLeader()==daniel->id && s.reply)
        return s.reply==2?"Daniel agreed to a watch at the bridge.":s.reply==1?"His people need relief before they can help.":"Daniel declined the request for a watch.";
    if(s.page==6 && !daniel->force)return "The committee has closed its roll.";
    return !s.fare()?"The agreement will shape his trust in you.":
        "To agree to a watch as general, Daniel needs "+number(s.roadTrust(daniel->id))+" loyalty and a fit, supplied crew.";
}
void familyPage(PageArt &a,const Story& s) {
    const auto* daniel=s.find(Story::Sawyer);
    const int lot=s.jonasLot();
    a.panel({100,54,1400,792},pine);
    a.block({100,54,1400,4},gold);
    a.block({560,137,940,709},paper);
    a.line(146,80,385,"The Sawyer household",25,white,true);
    a.line(606,85,480,"ALDER BROOK     /     FAMILY BOOK",16,gold,true);
    a.button({1258,73,204,44},"K","Back to village");
    a.block({165,157,330,330},gold);
    a.picture({168,160,324,324},Story::Sawyer);
    a.line(164,519,360,"Daniel Sawyer",30,white,true);
    a.line(165,571,365,daniel && daniel->health?
           (daniel->force?Text("Separate command"):roleLabel(daniel->role))+"   /   Loyalty "+number(daniel->loyalty):
           "Out of service",18,gold,true);
    a.prose(166,633,334,familyTrust(s),18,white);
    a.line(166,789,364,"Clock held    /    Esc to close",16,muted);
    const bool deciding=s.canPlanShift(), away=s.shift.away();
    if(deciding || s.shift.duty!=Duty::Normal) {
        const Text headline=deciding?"Who comes home?":s.shift.duty==Duty::Shelter?"A place at the table":
            s.shift.duty==Duty::Late?"The late shift":s.shift.duty==Duty::Hurt?"A cart left by the road":"The watch is over";
        a.line(612,174,816,headline,32,ink,true);
        const Text terms=s.fare()==1?"16 funds paid for both fares":"16 food issued in place of fares";
        a.line(614,235,812,terms,17,sepia,true);
        Text story;
        if(deciding) {
            story="Daniel's daughter waits at the door. Bring Jonas home and Daniel gains 6 loyalty. A relief hand can take the empty place.";
            a.prose(614,361,810,s.lateSite()?
                "Working late adds 0.12 food/s on a farm or 0.08 timber/s at a yard. Below 25 progress with 20s left, or on retreat, he risks injury. Close for a regular shift.":
                "Late work needs a farm or timber yard. You can leave Jonas on his regular shift by closing the book.",18,leaf);
            a.button({614,487,393,55},"H","Send Jonas home");
            if(s.lateSite())a.button({1022,487,422,55},"U","Ask him to work late");
        } else if(away) {
            story=s.shift.duty==Duty::Shelter?
                "The family have barred the door. Jonas can return when the crossing is safe. His relief hand will go back to the available workers.":
                "When Jonas hurt his leg, Daniel lost 6 loyalty. Jonas can recover once the village holds the crossing.";
            if(s.occupied())a.line(614,398,810,"The village is occupied. Work and care must wait.",18,rust,true);
            else if(s.canTend()) {
                a.line(614,388,810,"Recovery in "+number((s.shift.rest+Hz-1)/Hz)+"s. The village has "+number(s.town.food)+" food.",18,leaf,true);
                a.button({s.canCover()?1022.f:614.f,487,422,55},"H","Care for Jonas     /     4 food",s.town.food>=4?"":"Need 4 food");
            }
            if(s.canCover()){
                a.line(614,434,820,"A relief hand can cover this shift at no fee.",17,leaf);
                a.button({614,487,393,55},"Y","Call "+s.civilianName(s.nextVolunteer()));
            }
            else if(!s.occupied() && !s.shift.cover)
                a.line(614,434,820,"Check the crew size and available hands in the Work Book.",16,leaf);
        } else if(s.shift.duty==Duty::Late) {
            story=s.lateSite()?"Keep 25 progress when the defense clock reaches 20s. If the road gives way or the company retreats, Jonas may be hurt. A safe finish earns 2 loyalty.":
                "Jonas has left the farm or timber crew. The extra shift needs him working at one of those sites.";
            a.line(614,437,806,s.defense==Defense::Quiet?"Extra work begins with the defense.":"The crossing is contested.",20,leaf,true);
        } else {
            story=s.shift.duty==Duty::Returned?"Jonas came home before the alarm. The family remember it. He is available for work again.":
                  s.shift.duty==Duty::Healed?"Jonas can put weight on his leg again. Check the village register to see where he is needed.":
                  "The late shift is over. Ordinary work resumes as the village opens.";
            if(s.shift.cover)a.line(614,432,814,s.civilianName(s.shift.cover)+" stood in for Jonas.",19,leaf,true);
        }
        a.prose(614,282,807,story,18,leaf);
    } else {
        a.line(612,182,816,"The price of a promise",33,ink,true);
        a.prose(614,250,790,"Daniel keeps the hire book. His brother Eli drives the team. At dusk Daniel's daughter cuts one notch for every trip. Her husband, Jonas Fiske, has a place in the village register.",19,leaf);
        a.block({614,361,830,1},rule);
        a.line(614,393,836,"THE RETURN FARE",16,sepia,true);
        a.line(614,430,834,s.fare()==1?"16 funds paid    /    The signed slip is public":
            s.fare()==2?"16 food issued    /    Grain in place of wages":"No terms signed yet",22,ink,true);
        a.prose(614,481,796,!s.fare()?"Pay both fares for harvest work, or supply feed for help hauling timber.":
            s.fare()==1?"The Sawyers lend Jonas their small harvest cart. Daniel remembers who kept Nathaniel's word.":
            "The Sawyers put the extra feed toward timber work. Daniel's daughter keeps the signed slip.",18,leaf);
    }
    a.block({614,576,830,116},0xe9d9b9);
    a.block({614,576,5,116},s.fareBonus(lot)?leaf:0xac7643);
    a.line(639,598,782,"Jonas Fiske     /     "+workPlace(s),20,ink,true);
    a.line(639,644,779,fareStatus(s),18,leaf);
    const auto label=s.page==5 && s.present(Story::Sawyer)?"Review Daniel":s.page>=6?"Village record":"Petitions";
    a.button({614,742,263,53},"J",lot>=0?"Jonas's shift":"Work Book");
    a.button({895,742,266,53},"N",label);
    a.button({1179,742,264,53},"I","Service records");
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
    a.button({138,646,312,48},"K","Sawyer household");
    a.line(138, 731, 312, "Clock held", 18, gold, true);
    a.line(138, 766, 320, sealed ? "Esc   Return to camp" : "Esc   Return to the village", 17, muted);
}
void recordsPage(PageArt &a, const Story &s, int selected) {
    const auto *m = s.find(selected);
    if (!m) {
        a.line(544, 188, 848, "No serving companions.");
        return;
    }
    if(m->id<=24) {
        a.block({1235,157,207,207},0xb79054);
        a.picture({1238,160,201,201},m->id);
    }
    a.line(544, 172, 674, m->name, 33, ink, true);
    a.line(544, 230, 886, roleLabel(m->role) + "    /    " + m->trade + "    /    " + m->trait, 20, sepia);
    a.line(544, 270, 886,
           m->relation + "    /    Health " + number(m->health) + "    /    Loyalty " + number(m->loyalty),
           18, ink);
    if (m->id >= 1 && m->id <= 24) {
        const auto &profile = story::profiles[m->id - 1];
        a.prose(544, 326, 655, number(profile.age) + " years old.   " + profile.line, 19, leaf);
    }
    a.line(544, 422, 850, "RECENT SERVICE", 16, sepia, true);
    const int n = int(m->history.size());
    for (int j = std::max(0, n - 3); j < n; ++j)
        a.line(544, 466 + 34 * (j - std::max(0, n - 3)), 886, m->history[j], 17);
    if(m->id==Story::Sawyer)
        a.line(544,564,896,s.fare()==1?"Paid both fares. Jonas has the harvest cart.  /  K   Household":
            s.fare()==2?"Took feed instead of pay. Jonas has the timber team.  /  K   Household":
            "The return slip is unsigned in the public book.  /  K   Household",16,leaf,true);
    a.button({544, 610, 224, 50}, "Q", "Previous");
    a.button({782, 610, 224, 50}, "E", "Next");
    a.line(1044, 624, 360, "Member   " + number(m->id), 18, sepia);
    const Text reason = !m->health                          ? "This service record is closed."
                        : m->force                          ? "Independent service. Appointment is unavailable."
                        : s.busy(m->id)                       ? "This member is on camp duty."
                        : s.defense == Defense::Approaching ? "Wait until the defense is over."
                        : m->role != Role::Companion        ? "Choose a companion to fill an office."
                                                            : "";
    a.button({544, 698, 426, 52}, "1", "Appoint lieutenant", reason);
    a.button({984, 698, 426, 52}, "2", "Appoint sergeant", reason);
    a.line(544, 772, 890, reason.empty() ? "The current officer returns to the ranks." : reason, 17,
           reason.empty() ? sepia : rust);
}
void chronicle(PageArt &a, const Story &s) {
    a.line(544, 166, 550, "The village record", 32, ink, true);
    if (campCommand(s))
        a.button({1120, 155, 322, 52}, "7", s.warActive() ? "Return to War Council" : "Open War Council");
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
    const auto *commander=s.find(s.roadLeader());
    a.line(544, 569, 882, "Independent command    /    " + personName(commander), 21, leaf, true);
    for(const auto& force:s.forces) if(force.leader==s.leader) {
        int living=0,ready=0;
        for(const auto& m:s.people) if(m.force==force.leader && m.health>0) {
            ++living;
            if(m.health>=generals::MinHealth)++ready;
        }
        const Text account="Their own stores    /    Food "+number(force.stores.food)+" of "+number(living)+
            " needed    /    Fit "+number(ready)+" of "+number((living+1)/2)+" needed";
        a.line(544,713,874,account,16,sepia,true);
    }
    if (!s.answer.empty()) {
        if(commander && commander->health && !s.occupied())
            a.button({1162,741,282,54},"G","Follow command");
        a.prose(544, 615, 856, '"'+s.answer+'"', 20);
        for(const auto& force:s.forces) if(force.leader==s.leader && force.strategy.lastSerial) {
            const auto& road=force.strategy;
            const Text status=road.commitment?"Bridge watch   /   "+number(road.commitment)+" s left of 25":
                Text(generals::objective(road.mission));
            a.line(544,755,604,status+"     /     Road "+number(road.metres)+" of 38 m",18,leaf,true);
        }
    }
    else {
        a.prose(544, 619, 868, "Will you put the home road first when you next set out?", 21);
        a.line(544, 667, 862, "Watch includes travel   /   25 seconds   /   Loyalty "+number(commander?commander->loyalty:0)+
            " of "+number(s.roadTrust(s.roadLeader()))+" needed", 18, leaf,true);
        a.button({544, 749, 382, 52}, "Y", "Send a letter",commander && commander->health?"":"No acting leader");
    }
}
void petitionPage(PageArt &a, const Story &s, int selected) {
    if (s.page == 6) {
        chronicle(a, s);
        return;
    }
    const auto &scene = s.scene();
    a.line(544, 156, 880, scene.title, 31, ink, true);
    a.prose(544,209,904,s.page==2?
        "Daniel Sawyer holds Nathaniel's promise. His brother Eli is waiting with the wagon. The family can lend a cart to Daniel's son-in-law, Jonas Fiske. Where do you need his help?":
        scene.situation,18);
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
        if(s.page==2) {
            a.line(548,y+110,892,j?"After delivery, Jonas adds 0.04 timber/s at a yard. A watch needs 85 loyalty.":
                "After delivery, Jonas adds 0.05 food/s on a farm. A watch needs 60 loyalty.",16,leaf,true);
        }
        if (!o.reason.empty())
            a.line(548, y + (s.page==2?136:108), 890, o.reason, 16, rust, true);
        else if(nominate && !j && selected==Story::Sawyer)
            a.line(548,y+108,890,"Daniel needs "+number(s.roadTrust(selected))+" loyalty to consider a later request for a watch.",16,leaf,true);
    }
}
} // namespace

Frame StoryDesk::paint(const Story &s, float mx, float my) const {
    PageArt a{{}, mx, my};
    if (placing) {
        if(survey==Kind::Lumber)timberyard::preview(a,s,houseCenter,int(yardSites.size()));
        else homestead::preview(a,s,houseCenter);
        return std::move(a.f);
    }
    if (atTitle())
        titlePage(a);
    else if (panel == Page::Winter) {
        reserve::paint(a,s,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Promise) {
        appeal::paint(a,s,guarantor,petitioner,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Ridge) {
        hills::paint(a,s,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Orders) {
        grain::paint(a,s,grainLeader,receiptPage,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Farm) {
        harvest::paint(a,s,farmSite,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Mill) {
        road::book(a,s,notice);
        return std::move(a.f);
    }
    else if (panel == Page::War) {
        council::paint(a, s, district, delegation, notice);
        return std::move(a.f);
    }
    else if (panel == Page::Call) {
        homes::callPage(a,s,callHistory,callHistoryPage,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Residents) {
        homes::paint(a,s,residentLot,residentSeat,residentWork,enlistReview,notice);
        return std::move(a.f);
    }
    else if (panel == Page::Jobs)
        jobs::paint(a, s, workLot, workSeat);
    else if (panel == Page::Ledger)
        ledger(a, s);
    else if (panel == Page::Household)
        familyPage(a,s);
    else if (panel != Page::Village) {
        binding(a, s, panel == Page::Records);
        if (panel == Page::Records)
            recordsPage(a, s, selected);
        else
            petitionPage(a, s, selected);
    } else {
        const bool current = recovering(s);
        const bool retreat = openingRaid(s) || lostOpening(s);
        const bool battle = s.defense==Defense::Approaching && !current && !s.occupied() && !field.holdsClock();
        if (s.occupied())
            campFrame(a, s);
        else
            a.f = field.paint(s, mx, my, s.page < 6, s.closed() || current, true, battle, campCommand(s));
        if (battle) {
            const float y = s.officer ? 20.f : 125.f;
            const float x = s.officer ? 194.f : 24.f;
            a.panel({x,y,1199,74},pine);
            a.block({x,y,4,74},gold);
            a.line(x+18,y+9,390,"Alder Brook Bridge",19,gold,true);
            const auto objective=s.objective();
            a.line(x+18,y+39,542,objective.empty()?"Keep the company together at the crossing.":objective,16,white);
            if(s.recovery.active())a.button({x+417,y+5,133,32},"Y","Ledger");
            a.button({x+570,y+15,147,44},"N",retreat?"Retreat":"Petitions");
            a.button({x+725,y+15,145,44},"I","Records");
            a.button({x+878,y+15,148,44},"K","Household");
            a.button({x+1034,y+15,148,44},"J","Jobs");
            watch::paint(a.f,s);
            if(!s.officer)a.button({1038,813,162,44},"O","Crossing");
            else a.button({1038,813,162,44},"C","Rally");
            // Paint feedback inside the footer. No dispatch over the terrain.
            if(!notice.empty())a.line(46,846,942,notice,15,gold,true);
            else if(s.message.find("British column approaching")!=0 && s.message!="Defense already underway.")
                a.line(46,846,942,s.message,15,muted);
            return std::move(a.f);
        } else if (!field.holdsClock()) {
            if(campCommand(s) && homes::latest(s)>=0)
                a.button({210,140,150,37},"L","Residents");
            watch::paint(a.f, s);
            if(!current && !s.occupied())road::strip(a,s);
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
            const bool councilOpen = s.page == 6 && campCommand(s);
            if (councilOpen) {
                a.line(420, y + 12, 151, council::summary(s), 16, gold, true);
                a.button({574, y + 8, 175, 34}, "7", "War Council");
            } else a.line(420, y + 12, history ? 336 : 465,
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
            a.button({906, y + 62, 147, 34}, "K", "Household");
            a.button({1061, y + 62, 146, 34}, "J", "Jobs");
            const auto objective = current ? recoveryHint(s) : s.objective();
            if(!s.officer && jobs::careVisible(s)) {
                a.button({420,y+52,225,37},"U","A Call Home");
                a.line(665,y+62,226,s.care.phase==care::Phase::None?"A household asks for help.":
                    "Read the household account.",14,white);
            } else a.prose(420, y + 50, 472,
                    councilOpen && !s.warActive() ? "Open the War Council to decide the fate of the seven regions."
                    : councilOpen && s.war.outcome != war::Outcome::Ongoing
                        ? "The war is over. Review the final record or keep building."
                    : councilOpen && s.blocked ? "Reopen the road [X] for regional shipments."
                    : councilOpen && (!s.leader || s.reply) ? "Open the War Council [7] to settle the next month."
                    : !objective.empty()     ? objective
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
bool StoryDesk::promiseKey(Story& s,const std::string& k){
    using namespace ridgepromise;
    auto& p=s.promise;
    if(k=="Esc" || k=="0" || k=="P"){open(s,Page::Ridge);return true;}
    if(!campCommand(s) || p.outcome==Outcome::Delivered || p.outcome==Outcome::Declined || p.attempts==2)return true;
    if(k=="X")decline(p);
    else if(k=="Enter"){
        if(!attempt(p,s)){
            notice=appeal::need(s);
            if(notice.empty())notice=p.pledge==Pledge::None?"The families need someone to vouch for you.":"Your witness is no longer available.";
        }
    }else if(p.attempts && p.pledge==Pledge::None){
        if(k=="Q" || k=="E")guarantor=s.nextCandidate(guarantor,k=="Q"?-1:1);
        else if(k=="1" || k=="2" || k=="G"){
            const auto kind=k=="G"?Pledge::General:k=="1"?Pledge::Personal:Pledge::Treasury;
            if(!vouch(p,s,k=="G"?petitioner:guarantor,kind)){
                notice=k=="G"?"No new answer from an independent general.":appeal::witness(s,guarantor);
                if(notice.empty())notice="The village needs six funds.";
            }else if(p.pledge==Pledge::None)notice="The general declined. You can still make a local pledge.";
        }
    }
    return true;
}
bool StoryDesk::ridgeKey(Story& s,const std::string& k) {
    const auto& r=s.ridgeBook;
    if(k=="Esc" || k=="0")open(s,Page::Village);
    else if(k=="8")open(s,Page::Mill);
    else if(!campCommand(s))notice="Return to company command first.";
    else if(k=="F" || k=="E" || k=="H"){
        if(k=="H" && s.ridgeClosed)notice=s.ridgeStatus();
        else if(k=="E" && (!r.active() || s.ridgeArrived()))notice=s.ridgeStatus();
        else if(k=="F" || s.order(k=="H"?milltrade::HomeSquare:ridge::Gate)){
            companyView=true;
            open(s,Page::Village);
        }else notice=s.message;
    }else if(k=="Enter"){
        if(!r.active()){s.prepareRidge();notice=s.message;}
        else if(!milltrade::assembled(s,milltrade::HomeSquare))notice="Return to Alder Brook to receive supplies.";
        else if(hills::due(r))notice=s.unloadRidge()?s.message:"No delivery accepted.";
        else{
            notice=milltrade::problem(s.millBook,s,true,s.occupied());
            if(notice.empty() && milltrade::home(s.millBook,s,s.occupied()))notice=s.message;
        }
    }else if(k=="1" || k=="2" || k=="3"){
        const int offer=k[0]-'0';
        notice=s.ridgeProblem(offer);
        if(notice.empty())notice=s.chooseRidge(offer)?s.message:"Wait for the company to assemble.";
    }else if(k=="R" && r.choice){
        if(r.repair<0)notice=s.repairRidge()?s.message:"Return to the ridge to request help.";
        else if(orchardeconomy::busy(r)){
            ridgeView=true;
            open(s,Page::Village);
        }else notice=s.ridgeStatus();
    }else if(k=="P"){
        if(s.promise.active() || ridgepromise::open(s.promise,s)){
            guarantor=s.nextCandidate(0,1);
            petitioner=s.roadLeader();
            open(s,Page::Promise);
        }else notice="Unload at home, then return to Orchard Ridge once the Reeds finish the repairs.";
    }else if(k=="T" && r.choice){
        s.tradeRidge();
        notice=s.message;
    }
    return true;
}
void StoryDesk::open(const Story &s, Page next) {
    field.reset();
    if (!s.present(selected) && !(next==Page::Records && selected==Story::Sawyer && s.find(selected)))
        selected = s.nextCandidate(0, 1);
    if (next == Page::Petition && (recovering(s) || openingRaid(s) || lostOpening(s)))
        next = Page::Ledger;
    expectedEvent = next == Page::Ledger ? s.recovery.event : -1;
    panel = next;
}
bool StoryDesk::openResidents(Story& s,int lot) {
    if(holdsClock() || !campCommand(s) || !homes::finished(s,lot))return false;
    residentLot=lot;
    residentSeat=0;
    residentWork=homes::firstJob(s);
    followResident=focusLot=-1;
    houseView=roadView=crossingView=false;
    notice.clear();
    enlistReview.clear();
    open(s,Page::Residents);
    return true;
}
bool StoryDesk::openCall(Story& s) {
    if(atTitle() || placing || field.holdsClock() || s.officer || !enlistReview.empty())return false;
    if(s.care.phase==care::Phase::None) {
        const int id=s.careRequestCandidate();
        if(!id || !s.requestCare(id))return false;
    }
    callReturn=panel==Page::Residents || panel==Page::Jobs?panel:Page::Village;
    callHistory=false;callHistoryPage=0;
    callReview=s.save();notice.clear();
    open(s,Page::Call);
    return true;
}
bool StoryDesk::callKey(Story& s,const Text& k) {
    if(k=="Esc" || k=="U") {
        open(s,s.occupied() && callReturn==Page::Residents?Page::Village:callReturn);
    } else if(k=="I") {callHistory=!callHistory;callHistoryPage=0;}
    else if(callHistory) {
        if(k=="Up")callHistoryPage=std::min(31,callHistoryPage+1);
        if(k=="Down")callHistoryPage=std::max(0,callHistoryPage-1);
    } else if(k=="1" || k=="2" || k=="3") {
        if(callReview!=s.save()) {
            notice="The village has changed. Close and reopen this account before deciding.";
        } else {
            const auto choice=static_cast<care::Choice>(k[0]-'0');
            notice=s.careProblem(choice);
            if(notice.empty()) {
                if(s.chooseCare(choice)) {notice=s.message;callReview=s.save();}
                else notice="The household decision could not be recorded. No goods were spent.";
            }
        }
    } else if(k=="F" || k=="G") {
        const int id=k=="F"?s.care.worker:s.care.cover;
        const auto* r=s.resident(id);
        if(r && !r->member && !s.occupied()) {
            followResident=id;open(s,Page::Village);
        } else notice="This civilian cannot be followed from the village now.";
    } else if(k=="J") {
        workLot=std::clamp(s.care.lot,0,int(s.buildings.size())-1);
        workSeat=0;focusLot=-1;open(s,Page::Jobs);
    } else if(k=="L") {
        const auto* r=s.resident(s.care.worker);
        if(r && campCommand(s)) {
            panel=Page::Village;
            if(openResidents(s,r->home)) {
                const auto ids=s.household(r->home);
                residentSeat=int(std::find(ids.begin(),ids.end(),r->id)-ids.begin());
            }
        } else notice="The household register is unavailable while the village is occupied.";
    }
    return true;
}
bool StoryDesk::residentsKey(Story& s,const Text& k) {
    if(!campCommand(s) || !homes::finished(s,residentLot)) {
        enlistReview.clear();
        open(s,Page::Village);
        return true;
    }
    const int id=s.household(residentLot)[residentSeat];
    if(!enlistReview.empty()) {
        if(k=="Esc")enlistReview.clear();
        else if(k=="Enter") {
            const bool changed=enlistReview!=s.save();
            enlistReview.clear();
            if(changed) notice="The terms have changed. Review the offer again.";
            else if(!s.enlistResident(id)) {
                notice=s.enlistProblem(id);
                if(notice.empty())notice="The enlistment could not be recorded. No stores were spent.";
            }
        }
        return true;
    }
    if(k=="Esc" || k=="L")open(s,Page::Village);
    else if(k=="Q" || k=="E") {
        residentLot=homes::cycle(s,residentLot,k=="Q"?-1:1,true);
        residentSeat=0;
        residentWork=homes::firstJob(s);
    } else if(k=="Up" || k=="Down")
        residentSeat=(residentSeat+(k=="Up"?3:1))%4;
    else if(k.size()==1 && k[0]>='1' && k[0]<='4')residentSeat=k[0]-'1';
    else if(k=="Left" || k=="Right")
        residentWork=homes::cycle(s,residentWork,k=="Left"?-1:1,false);
    else if(k=="Enter") {
        notice=s.assignmentProblem(id,residentWork);
        if(notice.empty())notice=s.assignResident(id,residentWork)?
            s.civilianName(id)+" assigned to "+homes::job(s,residentWork)+". F to follow, End for close view.":
            "The shift could not change. Try another plot or release a hand in the Work Book.";
    } else if(k=="R") {
        notice=s.enlistProblem(id);
        if(notice.empty())enlistReview=s.save();
    } else if(k=="F") {
        notice=homes::cannotFollow(s,id);
        if(notice.empty()) {
            followResident=id;
            open(s,Page::Village);
        }
    }
    return true;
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
    if (placing) {
        if (k=="Esc") {
            placing=houseView=false;
        } else if(survey==Kind::Lumber && (k=="Q" || k=="E") && !yardSites.empty()) {
            int current=-1;
            for(size_t i=0;i<yardSites.size();++i)
                if(yardSites[i].x==houseCenter.x && yardSites[i].y==houseCenter.y)current=int(i);
            const int count=int(yardSites.size());
            const int next=current<0?(k=="E"?0:count-1):(current+count+(k=="E"?1:-1))%count;
            houseCenter=yardSites[next];houseView=true;
        } else if (k=="Enter" && placementProblem(s).empty()) {
            if (survey==Kind::Lumber?s.startYard(houseCenter):s.startHouse(houseCenter)) {
                placing=false;
                houseCenter=s.site.pos;
                if(survey==Kind::Lumber)workLot=pendingYardLot=int(s.buildings.size());
                houseView=true;
            }
        }
        return true;
    }
    if (atTitle()) {
        if (k == "P" || k == "H") {
            s.enableRecovery();
            reset();
            birchRequested=k=="H";
            return s.switchWatch();
        }
        if (k == "Enter") {
            s.enableRecovery();
            reset();
        }
        return true;
    }
    if(panel==Page::Promise)return promiseKey(s,k);
    if(panel==Page::Ridge)return ridgeKey(s,k);
    if(k=="0" && (panel==Page::Village || panel==Page::Mill) && !field.holdsClock() &&
       !s.occupied() && !recovering(s) && s.defense!=Defense::Approaching) {
        if(s.officer){notice="Return to command to speak with the families.";return true;}
        open(s,Page::Ridge);
        return true;
    }
    if(panel==Page::Winter) {
        if(k=="Esc" || k=="P")open(s,Page::Orders);
        else if(k=="F" && s.winterShare.active() && s.winterShare.choice!=winter::Choice::Decline){
            freightView=true;open(s,Page::Village);
        }else if(campCommand(s))reserve::action(s,k,notice);
        return true;
    }
    if(panel==Page::Orders) {
        if(k=="P" && (s.winterShare.active() || (s.promise.companion &&
           s.promise.outcome==ridgepromise::Outcome::Delivered))) {
            open(s,Page::Winter);
            return true;
        }
        if(k=="Esc" || k=="O" || k=="9")open(s,Page::Farm);
        else if(k=="F") { freightView=true;open(s,Page::Village); }
        else if(!s.occupied() && !recovering(s) && s.defense!=Defense::Approaching && !s.officer)
            grain::action(s,k,grainLeader,receiptPage,notice);
        return true;
    }
    if(panel==Page::Farm) {
        if(k=="O" && s.farm.stage==2 && !s.occupied() && !s.officer) {
            receiptPage=0;
            grainLeader=grain::preferred(s);
            open(s,Page::Orders);
            return true;
        }
        if(k=="Esc" || k=="9" || k=="F") {
            companyView=k!="F" && (!s.farm.active() || !s.farm.stage || road::west(s));
            open(s,Page::Village);
        } else if(k=="8")open(s,Page::Mill);
        else if(!s.occupied() && !recovering(s) && s.defense!=Defense::Approaching && !s.officer)
            harvest::action(s,k,farmSite,notice);
        return true;
    }
    if(k=="9" && (panel==Page::Village || panel==Page::Mill) && !field.holdsClock() &&
       !s.occupied() && !recovering(s) && s.defense!=Defense::Approaching) {
        if(s.officer){notice="Return to command to survey the farm.";return true;}
        if(s.farm.active())farmSite=s.farm.site-215;
        open(s,Page::Farm);
        return true;
    }
    if (panel == Page::Mill) {
        if(k=="Esc" || k=="8")open(s,Page::Village);
        else if(k=="F" || k=="H" || k=="E") {
            if(k!="F" && s.officer)notice="Return to command before sending a courier.";
            else if(k=="F" && s.officer)notice="Return to command to follow the company.";
            else if(k=="F" || s.order(k=="H"?milltrade::HomeSquare:mill::Square)) {
                companyView=true;
                open(s,Page::Village);
            } else notice=s.message;
        } else if(k=="Enter") {
            const bool home=road::west(s);
            notice=milltrade::problem(s.millBook,s,home,s.occupied());
            if(notice.empty()) {
                const bool done=home?milltrade::home(s.millBook,s,s.occupied()):
                                     milltrade::exchange(s.millBook,s,s.occupied());
                notice=done?s.message:"No trade made. Recheck the company and the stores.";
            }
        }
        return true;
    }
    if(k=="8" && panel==Page::Village && !field.holdsClock() && !s.occupied() &&
       !recovering(s) && s.defense!=Defense::Approaching) {
        open(s,Page::Mill);
        return true;
    }
    if (panel == Page::War) {
        if (k == "Esc" || !s.warActive()) open(s, Page::Village);
        else council::action(s, k, district, delegation, notice);
        return true;
    }
    if (k == "7" && (panel == Page::Village || panel == Page::Petition) &&
        !field.holdsClock() && campCommand(s) && s.page == 6) {
        if (!s.warActive() && !s.beginWar()) {
            notice = s.warProblem();
            return true;
        }
        district = s.war.home;
        delegation = 0;
        open(s, Page::War);
        return true;
    }
    if(panel==Page::Call)return callKey(s,k);
    if(k=="U" && (panel==Page::Village || panel==Page::Residents || panel==Page::Jobs) &&
        !field.holdsClock() && enlistReview.empty() && jobs::careVisible(s)) {
        openCall(s);return true;
    }
    if(panel==Page::Residents)return residentsKey(s,k);
    if (k == "K" && !field.holdsClock()) {
        open(s,panel==Page::Household?Page::Village:Page::Household);
        return true;
    }
    if (panel==Page::Household) {
        if(k=="Esc")open(s,Page::Village);
        else if(k=="H" || k=="U" || k=="Y") {
            bool done=false;
            if(k=="Y")done=s.relief();
            else if(k=="H" && s.canTend())done=s.tend();
            else done=s.planShift(k=="H");
            if(done)notice=s.message;
            else if(s.canTend() && k=="H")notice="Care needs four food from the village.";
        }
        else if(k=="J") {
            focusLot=-1;
            const auto lot=s.jonasLot();
            if(s.shift.away()) {
                workLot=s.shift.lot;
                workSeat=std::max(0,s.handsAt(workLot)-1);
                for(int n=0;n<s.handsAt(workLot);++n)if(s.workerAt(workLot,n)==s.shift.cover)workSeat=n;
            } else if(lot>=0) {
                workLot=lot;
                for(int n=0;n<s.handsAt(lot);++n)if(s.workerAt(lot,n)==Story::Jonas)workSeat=n;
            }
            open(s,Page::Jobs);
        } else if(k=="N" || k=="I") {
            if(k=="I" || s.present(Story::Sawyer))selected=Story::Sawyer;
            open(s,k=="N"?Page::Petition:Page::Records);
        }
        return true;
    }
    if ((k=="4" || (k=="2" && s.site.kind==Kind::Lumber)) && (panel==Page::Village || panel==Page::Jobs) &&
        !field.holdsClock() && !s.officer && !s.occupied() && s.site.active()) {
        if(panel==Page::Jobs)open(s,Page::Village);
        focusLot=-1;
        houseCenter=s.site.pos;
        survey=s.site.kind;
        houseView=true;
        return true;
    }
    if (panel == Page::Jobs)
        return jobsKey(s, k);
    if (k == "J" && !field.reviewing()) {
        focusLot = -1;
        if(pendingYardLot>=0 && !s.site.active() && pendingYardLot<int(s.buildings.size()) &&
           s.buildings[pendingYardLot].kind==Kind::Lumber) {
            workLot=pendingYardLot;workSeat=0;pendingYardLot=-1;
        }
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
        return s.afterWarAction(field.key(s, k));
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
        else if(k=="G" && panel==Page::Petition && s.page==6 && s.reply && !s.occupied()) {
            const auto* commander=s.find(s.roadLeader());
            if(commander && commander->health && commander->force==s.leader) {
                roadView=true;
                panel=Page::Village;
            }
        }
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
    if(k=="L") {
        if(campCommand(s) && !openResidents(s,homes::latest(s)))
            notice="Finish a new house first. Press 4 to choose a plot.";
        return true;
    }
    if (k=="M") {
        if (campCommand(s)) {
            if (!s.count()) notice="Recruit volunteers first.";
            else if (s.order(Camp)) s.message="Courier sent. The company will collect available stores at camp.";
        }
        return true;
    }
    if (k=="O" && !s.officer && s.defense==Defense::Approaching) {
        crossingView=true;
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
    if (!s.officer && (k=="4" || k=="2")) {
        survey=k=="2"?Kind::Lumber:Kind::House;
        notice=survey==Kind::Lumber?timberyard::locked(s):homestead::locked(s);
        if(notice.empty()){
            focusLot=-1;
            if(survey==Kind::Lumber) {
                yardSites=timberyard::clearSites(s);
                houseCenter=yardSites.empty()?Point{27,-14}:yardSites.front();
            } else houseCenter=homestead::initial(s);
            placing=houseView=true;
        }
        return true;
    }
    if (!s.officer && (k=="1" || k=="3")) {
        if (!s.build(k=="1"?Kind::Farm:Kind::Workshop))
            notice = s.message;
        return true;
    }
    if (k == "B") {
        if(s.away())notice="Recall your company from Mill Road before defending the brook.";
        else if (!s.defend() && s.defense != Defense::Approaching)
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
    return s.afterWarAction(field.key(s, k));
}
std::string StoryDesk::placementProblem(const Story& s) const {
    if(frontier::blocks(s.works,survey,houseCenter))return "Keep the Long Watch structures clear.";
    return survey==Kind::Lumber?timberyard::problem(s,houseCenter):homestead::problem(s,houseCenter);
}
// Only a footprint already shown to the player can spend village stocks.
// A click during a pan or a fast cursor jump selects the new location first.
bool StoryDesk::groundHouse(Story& s,Point terrain,bool click) {
    if(!placing)return false;
    const Point snapped{std::round(terrain.x),std::round(terrain.y)};
    if(!homestead::onGrid(snapped))return click;
    const bool shown=houseCenter.x==snapped.x && houseCenter.y==snapped.y;
    aimHouse(snapped);
    if(click && shown)return key(s,"Enter");
    return click;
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
            return s.afterWarAction(field.click(s, x, y));
    }
    // During preview the host owns terrain clicks, including invalid positions.
    return (!placing && holdsClock()) || frame.covered(x, y);
}
} // namespace rev::desk
