#pragma once
// Include after Story.h and Overlay.h. The host owns the modal, inputs, clock and portrait GL texture.
namespace ui
{
namespace correspondence
{
constexpr Color paper = 0xf1e5c9, ink = 0x242f2c, sepia = 0x765a30, seam = 0xc5ad83;
constexpr Color pineInk = 0x162d2a, brick = 0x8a3928;

inline std::vector<string> wrap(const Font &font, const string &copy, double width)
{
    std::vector<string> lines;
    string line;
    for (size_t p = 0; p < copy.size();)
    {
        if (copy[p] == '\n')
        {
            if (!line.empty())
                lines.push_back(line);
            line.clear();
            ++p;
            continue;
        }
        if (copy[p] == ' ' || copy[p] == '\r')
        {
            ++p;
            continue;
        }
        const size_t end = copy.find_first_of(" \n\r", p);
        const string word = copy.substr(p, end - p);
        string next = line.empty() ? word : line + " " + word;
        if (!line.empty() && font.width(next) > width)
        {
            lines.push_back(line);
            line = word;
        }
        else
            line = next;
        p = end;
    }
    if (!line.empty())
        lines.push_back(line);
    return lines;
}

// Text y coordinates in Overlay.h denote the centre of each line.
inline void prose(const Font &font, const string &text, double x, double y, double width, double height,
                  double leading, Color color)
{
    if (text.empty() || height <= 0)
        return;
    auto rows = wrap(font, text, width);
    if (rows.empty())
        return;
    double factor = 1;
    if (rows.size() * leading > height)
    {
        // Reserve space for every name or condition rather than dropping the last line.
        factor = std::min(1., std::sqrt(height / (rows.size() * leading)));
        rows = wrap(font, text, width / factor);
        factor = std::min(factor, height / (rows.size() * leading));
    }
    for (const auto &row : rows)
        factor = std::min(factor, width / std::max(1., font.width(row)));
    glPushMatrix();
    glTranslated(x, y, 0);
    glScaled(factor, factor, 1.);
    for (size_t i = 0; i < rows.size(); ++i)
        font.draw(0, (i + .5) * leading, rows[i], color);
    glPopMatrix();
}

inline void likeness(Overlay &h, GLuint atlas, const rev::Member *who, double x, double y, double side)
{
    rect(x - 5, y - 5, side + 10, side + 10, 0x0c1917);
    rect(x - 3, y - 3, side + 6, side + 6, 0xb29861);
    if (atlas && who && who->id >= 1 && who->id <= 24)
    {
        const int tile = (who->id - 1)%12;
        // Half-texel inset in each square of the 1152 x 864 sheet.
        const double inset = .5 / 288., u = (tile % 4 + inset) / 4., v = (tile / 4 + inset) / 3.;
        const double u1 = (tile % 4 + 1 - inset) / 4., v1 = (tile / 4 + 1 - inset) / 3.;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, atlas);
        paint(0xffffff);
        glBegin(GL_QUADS);
        glTexCoord2d(u, v);
        glVertex2d(x, y);
        glTexCoord2d(u1, v);
        glVertex2d(x + side, y);
        glTexCoord2d(u1, v1);
        glVertex2d(x + side, y + side);
        glTexCoord2d(u, v1);
        glVertex2d(x, y + side);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
    else
    {
        rect(x, y, side, side, 0x223e36);
        const double cx = x + side * .5, cy = y + side * .5;
        h.star(cx, cy - 20);
        h.head.draw(cx, cy + 23, who ? who->name : "Massachusetts", cream, 1, 0, side - 20);
        h.small.draw(cx, cy + 58, who ? "COMPANY ROLL" : "VILLAGE RECORD", antique, 1, 1.5);
    }
}
} // namespace correspondence

inline void storyPanel(Overlay &h, const rev::Story &g, GLuint portraits, int selected)
{
    using namespace correspondence;
    h.buttons.clear();
    start(h.w, h.h);
    rect(0, 0, h.w, h.h, 0x050d0c, 186);
    const double width = std::min(1260., h.w - 36), height = std::min(748., h.h - 30);
    const double left = (h.w - width) / 2, top = (h.h - height) / 2, right = left + width, bottom = top + height;
    const double rail = 326, mid = left + rail * .5, x = left + rail + 32, w = right - x - 32;
    const bool done = g.page >= 6;
    const string objective = done ? string{} : g.objective();
    const bool choosing = !done && objective.empty(), nomination = choosing && g.page == 5;
    const auto *who = done ? (g.leader ? g.find(g.leader) : nullptr) : g.speaker();

    // A dark binding holds the likeness and last dispatch beside the current sheet.
    rect(left + 6, top + 9, width, height, 0x050b09, 135);
    rect(left, top, width, height, pineInk);
    rect(left + rail, top + 68, width - rail, height - 68, paper);
    rect(left + rail, top + 68, 4, height - 68, 0xc7ae7d);
    rect(left, top, width, 2, antique);
    rect(left, top + 66, width, 2, 0x937646);
    h.star(left + 36, top + 34);
    h.head.draw(left + 69, top + 33, "The Return Fare", cream);
    h.small.draw(x, top + 34, done ? "VILLAGE CHRONICLE" : "DECISION   " + to_string(g.page + 1) + "   /   6",
                 antique, 0, 1.8);
    const double track = x + 212;
    for (int i = 0; i < 6; ++i)
    {
        if (i < 5)
            rect(track + 36 * i, top + 34, 36, 1, 0x8d815f);
        diamond(track + 36 * i, top + 34, i == g.page ? 7 : 4, i <= g.page ? antique : 0x657770);
        if (i == g.page)
            diamond(track + 36 * i, top + 34, 3, pineInk);
    }
    h.small.draw(right - 190, top + 34, "SUPPORT   " + to_string(g.support) + "%", mint, 2, 1);
    h.button(right - 162, top + 13, 137, "N", "Close", 'N');

    const double side = std::min(278., height * .404), py = top + 98, by = py + side;
    likeness(h, portraits, who, mid - side / 2, py, side);
    h.head.draw(mid, by + 33,
                who    ? who->name
                : done ? "Village record"
                       : "Council minutes",
                cream, 1, 0, rail - 30);
    string sub = who ? (done ? "Independent command" : who->trade + "    /    " + who->trait) : "Massachusetts";
    h.regular.draw(mid, by + 60, sub, antique, 1, 0, rail - 32);
    rect(left + 26, by + 85, rail - 52, 1, 0x5d705d);
    diamond(mid, by + 85, 4, antique);
    if (!done && !g.receipt.empty())
    {
        h.small.draw(left + 27, by + 109, "LAST DISPATCH", antique, 0, 1.6);
        prose(h.regular, g.receipt, left + 27, by + 128, rail - 54, bottom - by - 179, 20, silver);
    }
    else
    {
        h.small.draw(left + 27, by + 109, "VILLAGE STORES", antique, 0, 1.6);
        prose(h.caption,
              to_string(g.town.food) + " food     /     " + to_string(g.town.funds) + " funds\n" +
                  to_string(g.town.timber) + " timber     /     " + to_string(g.town.ammunition) + " supplies",
              left + 27, by + 128, rail - 54, bottom - by - 179, 25, cream);
    }
    h.small.draw(mid, bottom - 25,
                 g.hold > 0 ? "WAGON HELD    /    " + to_string((g.hold + rev::Hz - 1) / rev::Hz) + "s"
                            : "COMPANY    /    " + to_string(g.count()) + " OF 100",
                 g.hold > 0 ? red : sage, 1, 1.3);

    if (done)
    {
        // No scene or offer lookup past the final decision.
        h.title.draw(x, top + 118, "The village record", ink);
        rect(x, top + 151, w, 1, seam);
        h.small.draw(x, top + 181, "OUTCOME", sepia, 0, 1.8);
        prose(h.head, g.receipt, x, top + 205, w, 124, 31, ink);
        if (g.leader || !g.answer.empty())
        {
            rect(x, top + 355, w, 1, seam);
            h.small.draw(x, top + 390, "INDEPENDENT COMMAND", sepia, 0, 1.5);
            if (!g.answer.empty())
            {
                prose(h.body, g.answer, x, top + 417, w, 150, 26, ink);
            }
            else
            {
                prose(h.head, "\"Will you put the home road first when you next set out?\"", x, top + 417, w, 65,
                      31, ink);
                h.regular.draw(x, top + 507, "The general decides whether to help. Your request gives no orders.",
                               sepia);
                h.button(x, bottom - 85, 331, "Y", "Send the request for aid", 'Y', true);
            }
        }
        return;
    }
    const auto &s = g.scene();
    h.title.draw(x, top + 110, s.title, ink, 0, 0, w);
    rect(x, top + 137, w, 1, seam);
    prose(h.body, s.situation, x, top + 153, w, 74, 24, ink);
    if (who && s.line && s.line[0])
    {
        rect(x, top + 241, 3, 55, 0xb99153);
        prose(h.head, "\"" + string(s.line) + "\"", x + 20, top + 238, w - 24, 62, 29, 0x45594b);
    }
    if (!choosing)
    {
        rect(x, top + 332, w, 1, seam);
        h.small.draw(x, top + 370, "BEFORE THE NEXT DECISION", sepia, 0, 1.6);
        prose(h.head, objective, x, top + 397, w, 145, 32, ink);
        h.caption.draw(x, bottom - 50, "Close this record to continue in the village.", sepia);
        return;
    }

    const auto a = g.offer(0, selected), b = g.offer(1, selected);
    const double startY = top + (nomination ? 399. : 320.);
    if (nomination)
    {
        const auto *candidate = g.find(selected);
        h.button(x, top + 314, 139, "Q", "Previous", 'Q');
        h.button(x + w - 133, top + 314, 133, "E", "Next", 'E');
        h.body.draw(x + w / 2, top + 334, candidate ? "Nominee     " + candidate->name : "Choose a nominee", ink,
                    1, 0, w - 300);
        const string &group = a.group.empty() ? b.group : a.group;
        if (!group.empty())
            prose(h.regular, group, x, top + 361, w, 35, 17, ink);
        else
            h.regular.draw(x, top + 377, "The general and six volunteers will leave your direct command.", sepia);
    }
    const double row = (bottom - startY - 18) / 2;
    for (int i = 0; i < 2; ++i)
    {
        const auto &offer = i ? b : a;
        const double y = startY + i * row;
        const int code = '1' + i;
        const string key(1, char(code));
        const bool blocked = !offer.reason.empty();
        if (blocked)
        {
            // Keep the caption readable, without registering a live mouse target.
            rect(x, y, w, 41, 0xddd0b1);
            rect(x, y, 4, 41, brick);
            h.small.draw(x + 21, y + 20, key, brick, 1);
            h.caption.draw(x + 44, y + 20, offer.label, ink, 0, 0, w - 60);
        }
        else
            h.button(x, y, w, key, offer.label, code);
        const double available = row - 49;
        const double band = available / (blocked ? 3. : 2.);
        auto detail = [&](int n, const char *label, const string &value, Color c) {
            const double cy = y + 45 + band * n;
            h.small.draw(x + 3, cy + band * .5, label, c == brick ? brick : sepia, 0, 1.);
            auto rows = wrap(h.caption, value, w - 118);
            if (rows.size() == 1)
                h.caption.draw(x + 114, cy + band * .5, value, c, 0, 0, w - 118);
            else
                prose(h.regular, value, x + 114, cy, w - 118, band, 17, c);
        };
        detail(0, "COST", offer.cost, ink);
        detail(1, "REACTIONS", offer.reactions, ink);
        if (blocked)
            detail(2, "BLOCKED", offer.reason, brick);
    }
}
} // namespace ui
