#include "Private/Tests/StorySmoke.h"
#include <cstdio>
using namespace rev;
using namespace rev::disk;
using namespace rev::desk;
using Text = std::string;
static int assertions = 0;
#define EXPECT(expr)                                                                                           \
    do {                                                                                                       \
        ++assertions;                                                                                          \
        if (!(expr)) {                                                                                         \
            std::fprintf(stderr, "FAIL line %d path %d: %s\n", __LINE__, path, #expr);                         \
            return 1;                                                                                          \
        }                                                                                                      \
    } while (false)

struct Memory {
    Text slot[2];
    bool fail = false;
    Record read(int i) const { return slot[i].empty() ? Record{} : unpack(slot[i]); }
    bool write(int i, const Text &data) {
        slot[i] = fail ? data.substr(0, 15) : data;
        return true;
    }
};
bool contains(const Frame &frame, const Text &value) {
    for (const auto &row : frame.items)
        if (row.text.find(value) != Text::npos)
            return true;
    return false;
}
bool legal(const Frame &frame) {
    for (const auto &item : frame.items) {
        const auto r = item.box;
        if (r.x < 0 || r.y < 0 || r.w < 0 || r.h < 0 || r.x + r.w > 1600 || r.y + r.h > 900)
            return false;
    }
    for (const auto &b : frame.buttons) {
        auto r = b.box;
        if (r.x < 0 || r.y < 0 || r.x + r.w > 1600 || r.y + r.h > 900 ||
            frame.hit(r.x + r.w / 2, r.y + r.h / 2) != &b)
            return false;
    }
    return true;
}
bool click(StoryDesk &ui, Story &g, const Text &key) {
    const auto frame = ui.paint(g);
    for (const auto &b : frame.buttons)
        if (b.key == key)
            return ui.click(g, b.box.x + b.box.w / 2, b.box.y + b.box.h / 2);
    return false;
}
int main() {
    int path = -1;
    Story g;
    StoryDesk ui;
    EXPECT(runStorySmoke(g, ui));
    EXPECT(g.page == 6 && g.trail == "AAAAAA" && g.answer.size());
    Memory disk;
    StoryJournal<Memory> journal(disk);
    const auto final = g.save();
    EXPECT(journal.restore(g) == Result::Empty && g.save() == final);
    EXPECT(journal.save(g) == Result::Saved && disk.slot[0] == final);
    const auto first = disk.slot[0];
    g = Story{};
    const auto fresh = g.save();
    EXPECT(journal.save(g) == Result::Saved && unpack(disk.slot[1]).generation == 2);
    EXPECT(journal.restore(g, true) == Result::Previous && g.save() == final && !g.answer.empty());
    EXPECT(journal.restore(g) == Result::Loaded && g.save() == fresh);
    disk.slot[1].back() ^= 1;
    EXPECT(journal.restore(g) == Result::Recovered && g.save() == final);
    EXPECT(journal.restore(g, true) == Result::NoPrevious && g.save() == final);
    disk.fail = true;
    EXPECT(journal.save(g) == Result::IoError && disk.slot[0] == first);
    disk.fail = false;
    disk.slot[1] = pack(2, "ALDER2 - 0 0 0\n" + g.Village::save());
    EXPECT(journal.restore(g) == Result::Unsupported && journal.save(g) == Result::Unsupported);
    disk.slot[1] = pack(1, unpack(fresh).body);
    EXPECT(journal.restore(g) == Result::Conflict && journal.save(g) == Result::Conflict);
    disk.slot[1] = pack(2, "ALDER1 BBB 0 2 1\n" + g.Village::save());
    EXPECT(journal.restore(g) == Result::Recovered && g.save() == final);
    disk.slot[0] = g.Village::save();
    EXPECT(journal.restore(g) == Result::Corrupt && g.save() == final);
    g.page = 5;
    EXPECT(journal.save(g) == Result::InvalidState);
    g = Story{};
    ui = StoryDesk{};
    const auto key = [&](Text k) { return ui.key(g, k); };
    const auto tap = [&](Text k) { return click(ui, g, k); };
    EXPECT(ui.atTitle() && ui.holdsClock() && legal(ui.paint(g)));
    EXPECT(key("1") && ui.click(g, 0, 0) && g.save() == fresh);
    EXPECT(tap("Enter") && !ui.holdsClock());
    EXPECT(tap("B") && ui.holdsClock() && g.defense == Defense::Quiet);
    EXPECT(key("1") && g.page == 0 && g.recovery.enabled && g.saveLegacy() == fresh);
    EXPECT(key("Esc") && tap("X") && ui.holdsClock() && !g.blocked);
    EXPECT(key("Esc") && tap("P") && tap("I") && key("Enter") && g.forces.empty() &&
           ui.page() == StoryDesk::Page::Petition);
    EXPECT(key("Esc") && tap("I") && ui.selectedId() == 1 && contains(ui.paint(g), "Nathaniel Mercer") &&
           tap("E") && contains(ui.paint(g), "Isaac Ward"));
    EXPECT(tap("E") && ui.selectedId() == 3 && contains(ui.paint(g), "William Cooper"));
    EXPECT(tap("1") && !ui.holdsClock() && g.officerId(Role::Lieutenant) == 3);
    EXPECT(key("Tab") && g.officer == 3 && key("Q") && g.officer == 2);
    EXPECT(key("N") && key("Space") && ui.holdsClock() && !g.paused && g.officer == 2);
    EXPECT(key("Esc") && key("Tab") && g.officer == 0);
    EXPECT(key("Space") && key("N") && key("Esc") && g.paused);
    EXPECT(key("Space") && !g.paused);
    EXPECT(key("G") && ui.holdsClock() && key("Esc") && g.forces.empty());
    EXPECT(key("P") && key("I") && key("Enter") && g.forces.empty());
    ui.reset();
    EXPECT(!ui.holdsClock() && ui.selectedId() == 2);

    g = Story{};
    g.town.timber = g.town.funds = 1000;
    // Populate legacy fixed lots without using the live timber-yard survey.
    for (int i = 0; i < 9; ++i)
        EXPECT(g.build(Kind::Lumber));
    EXPECT(g.buildings.size() == 15 && tap("4") && key("3") && g.buildings.size() == 15);
    EXPECT(tap("1") && g.buildings.size() == 16 && g.hasFarm());

    for (path = 0; path < 128; ++path) {
        g = Story{};
        ui = StoryDesk{};
        const bool mouse = path & 64;
        const auto send = [&](Text token) { return mouse ? tap(token) : key(token); };
        EXPECT(send("Enter") && send("1"));
        Memory slots;
        StoryJournal<Memory> campaign(slots);
        for (int j = 0; j < 6; ++j) {
            if (j == 1)
                EXPECT(send(mouse ? "R" : "T"));
            if (j == 3) {
                EXPECT(send("X") && g.blocked);
                g.step(50);
                EXPECT(!g.wagon && send("X") && !g.blocked);
                g.step(haul::Leg);
                EXPECT(g.waitingCart());
            }
            if (j == 4) {
                if (g.hold) {
                    EXPECT(send("B") && ui.holdsClock() && g.defense == Defense::Quiet);
                    EXPECT(send("N") && !ui.holdsClock());
                    g.step(g.hold);
                }
                if (path == 0 || path == 64) {
                    // Keep the pre-0.6 retry path covered; RecoveryInterface exercises new losses.
                    EXPECT(g.load(g.saveLegacy()) && !g.recovery.enabled);
                    EXPECT(send("B"));
                    g.step(45 * Hz);
                    EXPECT(g.defense == Defense::Lost && g.blocked && send("X"));
                    g.step(3);
                    EXPECT(!g.blocked && !g.closed() && !ui.holdsClock());
                    EXPECT(campaign.save(g) == Result::Saved && campaign.restore(g) == Result::Loaded);
                }
                EXPECT(send("C") && send("B") && g.blocked);
                g.step(45 * Hz);
                EXPECT(g.defense == Defense::Won && send("X") && g.blocked && ui.holdsClock());
                EXPECT(send("N") && !ui.holdsClock());
            }
            EXPECT(send("N") && ui.holdsClock());
            auto frame = ui.paint(g);
            EXPECT(legal(frame) && contains(frame, g.scene().title));
            if (j == 5) {
                EXPECT(send("Q") && ui.selectedId() == 1 && send("E") && ui.selectedId() == 2);
                EXPECT(contains(frame, "Isaac Ward") && contains(frame, "Leaving with this commission"));
            }
            const int choice = (path >> j) & 1;
            const auto quote = g.offer(choice, 2);
            EXPECT(quote.reason.empty() && contains(frame, quote.label) && contains(frame, quote.cost));
            EXPECT(send(choice ? "2" : "1") && g.page == j + 1 && ui.holdsClock() == (j == 5));
            EXPECT(legal(ui.paint(g)));
            const auto before = g.save();
            EXPECT(campaign.save(g) == Result::Saved);
            Story copy;
            EXPECT(campaign.restore(copy) == Result::Loaded && copy.save() == before &&
                   copy.receipt == g.receipt);
        }
        EXPECT(contains(ui.paint(g), "The village record") && contains(ui.paint(g), "A name in flour"));
        if (path & 32) {
            EXPECT(!g.leader && g.forces.empty() && !tap("Y") && g.count() == 25);
        } else {
            EXPECT(g.leader == 2 && g.count() == 18 && send("Y") && !g.answer.empty());
            const auto answer = g.answer;
            EXPECT(key("Y") && !tap("Y") && g.answer == answer && g.forces.size() == 1);
            EXPECT(campaign.save(g) == Result::Saved && campaign.restore(g) == Result::Loaded &&
                   g.answer == answer);
        }
        EXPECT(send("N") && !ui.holdsClock());
        EXPECT(send("P") && ui.holdsClock() && contains(ui.paint(g), "Review commission"));
    }
    std::printf("PASS Return Fare UI and rotating saves | %d checks | 64 keyboard and 64 mouse paths\n",
                assertions);
}
