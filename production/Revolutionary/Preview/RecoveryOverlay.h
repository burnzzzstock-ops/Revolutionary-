#pragma once
// Modal for the 0.6 chapter. Host owns time, mutations, image lifetime and keyboard focus.
namespace ui
{
inline bool openingDecision(const rev::Story &g)
{
    return g.recovery.enabled && g.page == 4 && !g.hold && !g.recovery.active() &&
           (g.defense == rev::Defense::Quiet || g.defense == rev::Defense::Approaching);
}
inline bool unfinishedRecovery(const rev::Story &g)
{
    return g.recovery.active() &&
           (g.recovery.phase != rev::recovery::Phase::Complete || g.recovery.repairHold > 0);
}
inline string recoveryStage(const rev::Story &g)
{
    using Phase = rev::recovery::Phase;
    switch (g.recovery.phase)
    {
    case Phase::Withdrawal:
        return "Withdrawal";
    case Phase::WinterCamp:
        return "The ridge camp";
    case Phase::Retake:
        return g.recovery.returning ? "Hold the crossing" : "The road home";
    case Phase::ReturnHome:
        return "Opening the village";
    case Phase::Complete:
        return g.recovery.repairHold ? "Repairs underway" : "The road is open";
    default:
        return "At the crossing";
    }
}
inline void recoveryPanel(Overlay &h, const rev::Story &g, GLuint image, GLuint atlas, GLuint second,
                          const string &message)
{
    using namespace correspondence;
    using Phase = rev::recovery::Phase;
    h.buttons.clear();
    start(h.w, h.h);
    const auto &r = g.recovery;
    const bool opening = openingDecision(g);
    const double width = std::min(h.w - 36, 1260.), height = std::min(h.h - 30, 754.);
    const double l = (h.w - width) / 2, t = (h.h - height) / 2, b = t + height, right = l + width;
    const double rail = 397, x = l + rail + 30, w = right - 30 - x;
    rect(0, 0, h.w, h.h, 0x060e11, 192);
    rect(l + 6, t + 9, width, height, 0x050b09, 150);
    rect(l, t, width, height, 0x152d32);
    rect(l, t, width, 2, antique);
    h.star(l + 34, t + 33);
    h.head.draw(l + 65, t + 33, "After the Crossing");
    h.small.draw(x, t + 33, r.event >= 0 ? "ENTRY   " + to_string(r.event + 1) + "   /   6" : "ALDER BROOK",
                 antique, 0, 1.5);
    h.small.draw(x + 198, t + 33, "SUPPORT   " + to_string(g.support) + "%", mint, 0, 1);
    h.button(right - 393, t + 12, 116, "F5", "Save", VK_F5);
    h.button(right - 266, t + 12, 116, "F9", "Load", VK_F9);
    h.button(right - 139, t + 12, 116, "N", "Close", 'N');
    rect(l, t + 65, width, 2, 0xb59962);
    rect(l + rail, t + 67, width - rail, height - 67, paper);
    // Preserve the whole painting, including the camp lantern and bridge.
    const double iy = t + 67, ih = rail * 9. / 16., base = iy + ih;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, image);
    paint(0xffffff);
    glBegin(GL_QUADS);
    glTexCoord2d(0, 0);
    glVertex2d(l, iy);
    glTexCoord2d(1, 0);
    glVertex2d(l + rail, iy);
    glTexCoord2d(1, 1);
    glVertex2d(l + rail, base);
    glTexCoord2d(0, 1);
    glVertex2d(l, base);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    rect(l, base, rail, 2, 0xba975b);
    h.small.draw(l + 24, base + 27, g.occupied() ? "OCCUPIED    /    VILLAGE SEALED" : "VILLAGE STORES", antique,
                 0, 1.3);
    if (!g.occupied())
    {
        h.caption.draw(l + 24, base + 55,
                       to_string(g.town.food) + " food    " + to_string(g.town.timber) + " timber    " +
                           to_string(g.town.funds) + " funds",
                       cream, 0, 0, rail - 44);
    }
    else
        h.caption.draw(l + 24, base + 55,
                       to_string(r.members.size()) + " escaped    /    " + to_string(r.occupiedTicks / rev::Hz) +
                           "s away",
                       cream);
    auto line = [&](double y, const string &label, const rev::Stock &stock, Color color) {
        h.small.draw(l + 24, y, label, color, 0, .6);
        h.regular.draw(l + 159, y,
                       to_string(stock.food) + " food   /   " + to_string(stock.ammunition) + " supplies", cream,
                       0, 0, rail - 174);
    };
    line(base + 94, "REFUGE", r.camp, mint);
    line(base + 121, "COMPANY PACK", g.pack, silver);
    line(base + 148, "ARMY STORE", g.army, silver);
    line(base + 175, "WAGON", g.cargo, silver);
    rect(l + 24, base + 201, rail - 48, 1, 0x597276);
    const string receipt = g.recoveryReceipt();
    h.small.draw(l + 24, base + 223, "LAST DISPATCH", antique, 0, 1.4);
    prose(h.regular, receipt.empty() ? g.receipt : receipt, l + 24, base + 242, rail - 48, b - base - 285, 19,
          cream);
    h.small.draw(l + 24, b - 23, g.paused ? "TACTICAL PAUSE    /    SPACE IN FIELD" : "CLOCK HELD WHILE READING",
                 sage, 0, 1);

    const auto heading = [&](const string &text) {
        h.title.draw(x, t + 106, text, ink, 0, 0, w);
        rect(x, t + 134, w, 1, seam);
    };
    const auto foot = [&](const string &hint) {
        rect(x, b - 52, w, 1, seam);
        prose(h.caption, message.empty() ? hint : message, x, b - 45, w, 39, 19, message.empty() ? sepia : brick);
    };
    if (opening)
    {
        heading("The road behind us");
        prose(h.head, "The crossing is threatened. Who stays behind, and who takes the road to the ridge?", x,
              t + 155, w, 82, 30, ink);
        const bool started = g.defense == rev::Defense::Approaching;
        if (!started)
            h.button(x, t + 257, w, "B", "Stand at the crossing", 'B', true);
        else
            h.button(x, t + 257, w, "N", "Continue the defense", 'N', true);
        prose(h.regular,
              "Hold the bridge for 60 points in 45 seconds. Losing the defense leaves the village occupied.", x,
              t + 307, w, 48, 21, ink);
        h.button(x, t + 363, w, "1", "Withdraw the company", '1');
        prose(h.caption, "Leave the bridge. The village stays friendly, but the wagon is stranded.", x, t + 414,
              w, 51, 22, ink);
        h.button(x, t + 474, w, "2", "Evacuate to the ridge", '2');
        prose(h.caption, "Leave the village under occupation. Survive on carried goods until you can return.", x,
              t + 524, w, 62, 22, ink);
        foot("Choose once. Close with N to return to the field without deciding.");
        return;
    }
    const string objective = g.recoveryObjective();
    if (r.phase == Phase::Complete && !r.repairHold)
    {
        heading("The recovery record");
        const double lineHeight = (height - 214) / 6;
        for (int index = 0; index < 6; ++index)
        {
            const auto &entry = rev::recovery::events[index];
            const int choice = r.choices[index];
            const double y = t + 149 + index * lineHeight;
            h.small.draw(x, y + 10, to_string(index + 1) + "    " + entry.title, sepia, 0, .7);
            const string detail = choice < 0    ? "Village remained friendly. No winter camp was needed."
                                  : choice == 2 ? "The company could not meet this obligation."
                                  : choice == 3 ? "Camp hands worked a full shift in place of a payment."
                                                : entry.options[choice].receipt;
            prose(h.regular, detail, x, y + 24, w, lineHeight - 27, 19, ink);
        }
        foot("Close this record with N. Press N again to open the current petition.");
        return;
    }
    if (r.shiftRemaining > 0 || r.repairHold > 0 || r.event < 0 || r.event >= 6)
    {
        heading(recoveryStage(g));
        prose(h.head, objective, x, t + 159, w, 112, 30, ink);
        if (r.phase == Phase::Retake)
        {
            prose(h.body,
                  "Keep a living member of your company within seven metres of the crossing for 12 seconds "
                  "without interruption.",
                  x, t + 289, w, 80, 25, ink);
            if (r.returning)
            {
                h.button(x, t + 401, w, "C", "Send the company to the crossing", 'C', true);
                h.button(x, t + 460, w, "F", "Fall back to the ridge and reset the hold", 'F');
            }
            else
                h.button(x, t + 401, w, "B", "Start the return to Alder Brook", 'B', true);
            foot("B orders the return. Use C to rally again or F to fall back. N checks progress.");
        }
        else
        {
            const bool shift = r.shiftRemaining > 0;
            const int left = shift ? r.shiftRemaining : r.repairHold;
            if (shift && r.event >= 2 && r.event <= 3)
            {
                string hands;
                for (int id : r.shiftWorkers[r.event - 2])
                    if (const auto *worker = g.find(id))
                    {
                        if (!hands.empty())
                            hands += ", ";
                        hands += worker->name;
                    }
                prose(h.caption, "Working     " + hands, x, t + 368, w, 51, 21, ink);
            }
            if (left > 0)
            {
                h.head.draw(x, t + 311, to_string((left + rev::Hz - 1) / rev::Hz) + " seconds remaining", sepia);
                rect(x, t + 346, w, 7, seam);
                rect(x, t + 346, w * std::clamp(1. - left / ((shift ? 90. : 16.) * rev::Hz), 0., 1.), 7,
                     0x46635c);
            }
            h.button(x, t + 426, w, "N", "Return to the field", 'N', true);
            foot("Close the journal to advance time. Space resumes a paused field.");
        }
        return;
    }

    const auto &event = rev::recovery::events[r.event];
    heading(event.title);
    const auto *speaker = g.recoverySpeaker();
    prose(h.body, speaker ? event.situation : event.fallback, x, t + 146, w, 77, 24, ink);
    if (speaker)
    {
        likeness(h, speaker->id > 12 ? second : atlas, speaker, x + 4, t + 238, 67);
        h.small.draw(x + 91, t + 242, speaker->name + "   /   " + (event.council ? "COUNCIL" : "FIELD"), sepia, 0,
                     .7);
        prose(h.body, "\"" + string(event.line) + "\"", x + 91, t + 257, w - 91, 58, 23, ink);
    }
    else
        prose(h.caption, objective, x, t + 244, w, 61, 23, sepia);
    const double row = (height - 323 - 119) / 2.;
    for (int i = 0; i < 2; ++i)
    {
        const auto offer = g.recoveryOffer(r.event, i);
        const double y = t + 323 + row * i;
        const string key = to_string(i + 1);
        if (offer.reason.empty())
            h.button(x, y, w, key, offer.label, '1' + i);
        else
        {
            rect(x, y, w, 41, 0xddd0b1);
            rect(x, y, 4, 41, brick);
            h.small.draw(x + 20, y + 20, key, brick, 1);
            h.caption.draw(x + 44, y + 20, offer.label, ink, 0, 0, w - 58);
        }
        const double space = row - 45;
        const double band = space / (offer.reason.empty() ? 2 : 3);
        auto detail = [&](int n, const string &label, const string &value, Color c) {
            h.small.draw(x + 2, y + 42 + band * (n + .5), label, c == brick ? brick : sepia, 0, .6);
            string copy = value.empty() ? "No change to anyone present" : value;
            for (size_t pos = 0; (pos = copy.find("  ", pos)) != string::npos;)
            {
                const size_t end = copy.find_first_not_of(' ', pos);
                if (end == string::npos)
                {
                    copy.resize(pos);
                    break;
                }
                copy.replace(pos, end - pos, "   /   ");
                pos += 7;
            }
            if (h.regular.width(copy) <= w - 107)
                h.regular.draw(x + 105, y + 42 + band * (n + .5), copy, c);
            else
                prose(h.regular, copy, x + 105, y + 42 + band * n, w - 107, band, std::min(20., band), c);
        };
        detail(0, "COST", offer.cost, ink);
        detail(1, "REACTIONS", offer.reactions, ink);
        if (!offer.reason.empty())
            detail(2, "BLOCKED", offer.reason, brick);
    }
    if (g.canCampShift())
        h.button(x, b - 107, w, "3", "Assign up to three hands for 90 seconds. Uses up to two food", '3', true);
    else if (r.phase == Phase::Withdrawal && g.recoveryOffer(r.event, 2).reason.empty())
    {
        const auto alt = g.recoveryOffer(r.event, 2);
        h.button(x, b - 107, w, "3", alt.label, '3');
        foot(alt.cost + "   " + alt.reactions);
        return;
    }
    else if (speaker)
        prose(h.caption, objective, x, b - 103, w, 46, 21, sepia);
    foot("Choices spend only the named stores. Close the journal to advance time.");
}
} // namespace ui
