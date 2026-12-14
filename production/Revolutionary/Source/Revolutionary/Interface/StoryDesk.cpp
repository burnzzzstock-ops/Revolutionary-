#include "StoryDesk.h"
#include "FieldStatus.h"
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
void titlePage(PageArt &a) {
    a.panel({310, 142, 980, 616}, pine);
    a.block({310, 142, 980, 4}, gold);
    a.line(384, 206, 832, "ALDER BROOK     /     MASSACHUSETTS", 18, gold, true);
    a.line(382, 254, 826, "The Return Fare", 52, white, true);
    a.prose(384, 350, 808,
            "A teamster has a promise for both halves of the road. Only one fare is in the book. Six petitions "
            "will decide who pays, who crosses and who leaves your company.",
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
    a.button({1210, 72, 132, 44}, records ? "N" : "I", records ? "Petition" : "Records");
    a.button({1354, 72, 120, 44}, records ? "I" : "N", "Close");
    a.line(138, 180, 322, "VILLAGE STORES", 16, gold, true);
    a.line(138, 222, 330, number(s.town.food) + " food      " + number(s.town.timber) + " timber", 19, white);
    a.line(138, 257, 330, number(s.town.funds) + " funds      " + number(s.army.food) + " camp food", 19,
           white);
    a.line(138, 292, 330, number(s.count()) + " of 100 in your company", 17, muted);
    a.block({138, 351, 320, 1}, 0x50716a);
    a.line(138, 388, 320, "LAST DISPATCH", 16, gold, true);
    a.prose(138, 432, 310, s.receipt.empty() ? "The flour account is open at the mill." : s.receipt, 18, white);
    a.line(138, 731, 312, "Clock held", 18, gold, true);
    a.line(138, 766, 320, "Esc   Return to the village", 17, muted);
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
           m->relation + "    /    Health " + number(m->health) + "    /    Loyalty " + number(m->loyalty), 18,
           ink);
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
    const Text reason = s.defense == Defense::Approaching ? "Wait until the defense is over."
                        : m->role != Role::Companion      ? "Choose a companion to fill an office."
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
    else if (panel != Page::Village) {
        binding(a, s, panel == Page::Records);
        if (panel == Page::Records)
            recordsPage(a, s, selected);
        else
            petitionPage(a, s, selected);
    } else {
        a.f = field.paint(s, mx, my, s.page < 6, s.closed());
        if (!field.holdsClock()) {
            const float y = s.officer ? 21.f : 125.f;
            a.panel({398, y, 825, 86}, pine);
            a.block({398, y, 4, 86}, gold);
            a.line(420, y + 12, 462,
                   s.page == 6 ? "The village record" : Text("The Return Fare    /    ") + s.scene().title, 18,
                   gold, true);
            a.button({906, y + 8, 147, 34}, "N", "Petitions");
            a.button({1061, y + 8, 146, 34}, "I", "Records");
            const auto objective = s.objective();
            a.line(420, y + 50, 787,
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
    panel = next;
}
bool StoryDesk::key(Story &s, const Text &k) {
    if (k.empty())
        return false;
    notice.clear();
    if (atTitle()) {
        if (k == "Enter")
            reset();
        return true;
    }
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
                if (member && member->role == Role::Companion &&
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
        if (!b->key.empty())
            return key(s, b->key);
        if (panel == Page::Village)
            return field.click(s, x, y);
    }
    return holdsClock() || frame.covered(x, y);
}
} // namespace rev::desk
