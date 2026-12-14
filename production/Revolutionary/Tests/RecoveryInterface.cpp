#include "../Source/Revolutionary/Interface/StoryDesk.h"
#include "../Source/Revolutionary/Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace rev;
using namespace rev::desk;
using namespace rev::disk;
using Text = std::string;
using Phase = recovery::Phase;
int checks = 0, path = -1;
#define VERIFY(expr)                                                                                         \
    do {                                                                                                     \
        ++checks;                                                                                            \
        if (!(expr)) {                                                                                       \
            std::fprintf(stderr, "FAIL path %d line %d: %s\n", path, __LINE__, #expr);                       \
            std::exit(1);                                                                                    \
        }                                                                                                    \
    } while (false)
struct Memory {
    Text slot[2];
    Record read(int i) const { return slot[i].empty() ? Record{} : unpack(slot[i]); }
    bool write(int i, const Text &data) {
        slot[i] = data;
        return true;
    }
};
bool contains(const Frame &f, const Text &piece) {
    for (const auto &row : f.items)
        if (row.text.find(piece) != Text::npos)
            return true;
    return false;
}
bool legal(const Frame &f) {
    for (const auto &item : f.items) {
        const auto r = item.box;
        if (r.x < 0 || r.y < 0 || r.w < 0 || r.h < 0 || r.x + r.w > 1600 || r.y + r.h > 900)
            return false;
    }
    for (const auto &b : f.buttons) {
        auto r = b.box;
        if (f.hit(r.x + r.w / 2, r.y + r.h / 2) != &b)
            return false;
    }
    return true;
}
struct Driver {
    Story s;
    StoryDesk ui;
    bool mouse = false;
    bool send(const Text &key) {
        if (!mouse)
            return ui.key(s, key);
        const auto f = ui.paint(s);
        for (const auto &b : f.buttons)
            if (b.key == key)
                return ui.click(s, b.box.x + b.box.w / 2, b.box.y + b.box.h / 2);
        std::fprintf(stderr, "No button '%s' at page %d, phase %d event %d\n", key.c_str(), s.page,
                     int(s.recovery.phase), s.recovery.event);
        return false;
    }
    void raid() {
        VERIFY(send("Enter") && s.recovery.enabled && send("1"));
        for (int j = 0; j < 4; ++j) {
            if (j == 1)
                VERIFY(send("R"));
            if (j == 3)
                s.step(haul::Leg);
            VERIFY(send("N") && send("1") && s.page == j + 1);
        }
        s.step(s.hold);
        VERIFY(send("B") && s.defense == Defense::Approaching);
    }
    void resume() {
        Memory store;
        StoryJournal<Memory> journal(store);
        const auto before = s.save();
        VERIFY(journal.save(s) == Result::Saved && store.slot[0] == before);
        VERIFY(unpack(before).body.compare(0, 6, "ALDER2") == 0);
        Story next;
        VERIFY(journal.restore(next) == Result::Loaded && next.save() == before);
        s = std::move(next);
        ui.reset();
        VERIFY(legal(ui.paint(s)));
    }
    void petition(int event, int option) {
        VERIFY(s.recovery.event == event);
        if (!ui.holdsClock())
            VERIFY(send("N"));
        const auto f = ui.paint(s);
        VERIFY(ui.page() == StoryDesk::Page::Ledger && legal(f));
        VERIFY(contains(f, recovery::events[event].title));
        for (size_t i = 0; i < f.items.size(); ++i)
            for (size_t j = 0; j < i; ++j) {
                if (f.items[i].text.empty() || f.items[j].text.empty())
                    continue;
                const auto a = f.items[i].box, b = f.items[j].box;
                if (a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h) {
                    std::fprintf(stderr, "Overlap: %s / %s\n", f.items[i].text.c_str(),
                                 f.items[j].text.c_str());
                    VERIFY(false);
                }
            }
        for (int i = 0; i < 2; ++i) {
            const auto quote = s.recoveryOffer(event, i);
            VERIFY(contains(f, quote.label) && contains(f, quote.cost));
            if (!quote.reason.empty())
                VERIFY(contains(f, quote.reason));
        }
        VERIFY(send(std::to_string(option + 1)) && !ui.holdsClock());
        VERIFY(s.recovery.event != event || s.recovery.shiftRemaining > 0);
    }
};
void journalChecks() {
    Driver d;
    Memory store;
    StoryJournal<Memory> journal(store);
    const auto legacy = d.s.save();
    VERIFY(unpack(legacy).body.compare(0, 6, "ALDER1") == 0);
    VERIFY(journal.save(d.s) == Result::Saved);
    d.raid();
    VERIFY(d.send("N") && d.send("U") && d.s.occupied());
    auto damaged = d.s;
    damaged.recovery.enabled = false;
    VERIFY(journal.save(damaged) == Result::InvalidState && store.slot[1].empty());
    const auto latest = d.s.save();
    VERIFY(journal.save(d.s) == Result::Saved && unpack(store.slot[1]).generation == 2);
    VERIFY(journal.restore(d.s, true) == Result::Previous && d.s.save() == legacy && !d.s.recovery.enabled);
    VERIFY(journal.restore(d.s) == Result::Loaded && d.s.save() == latest);
    const auto body = unpack(latest).body;
    auto foreign = body;
    foreign[7] = foreign[7] == '1' ? '2' : '1';
    store.slot[1] = pack(2, foreign);
    VERIFY(journal.restore(d.s) == Result::Unsupported && journal.save(d.s) == Result::Unsupported);
    VERIFY(store.slot[1] == pack(2, foreign) && d.s.save() == latest);
    store.slot[1] = pack(2, body.substr(0, body.size() - 8));
    VERIFY(journal.restore(d.s) == Result::Recovered && d.s.save() == legacy);
    store.slot[0] = "bad";
    VERIFY(journal.restore(d.s) == Result::Corrupt && d.s.save() == legacy);
    store.slot[0] = legacy;
    store.slot[1] = pack(2, "ALDER3 future");
    VERIFY(journal.restore(d.s) == Result::Unsupported && journal.save(d.s) == Result::Unsupported);
    VERIFY(d.s.save() == legacy && store.slot[0] == legacy);
}
void recovered(int mask) {
    Driver d;
    d.mouse = mask >= 64;
    d.raid();
    auto &s = d.s;
    s.pack.food = 120;
    s.pack.ammunition = 600;
    if (mask % 2 == 0) {
        s.step(45 * Hz);
        VERIFY(s.defense == Defense::Lost && s.occupied());
    } else {
        VERIFY(d.send("N") && d.send("U") && s.occupied() && d.send("N"));
    }
    const auto before = s.save();
    for (auto key : {"1", "2", "3", "4", "R", "T", "G", "L", "U", "V"})
        VERIFY(d.ui.key(s, key));
    VERIFY(before == s.save() && !d.ui.holdsClock());
    VERIFY(d.send("I") && contains(d.ui.paint(s), "Village stores sealed") && d.send("I"));
    for (int i = 0; i < 4; ++i) {
        d.petition(i, (mask >> i) & 1);
        if (mask == 0 || mask == 64)
            d.resume();
    }
    VERIFY(s.recovery.phase == Phase::Retake);
    VERIFY(d.send("B") && s.recovery.returning && d.send("C"));
    if (mask == 0 || mask == 64) {
        s.step(10);
        VERIFY(d.send("B") && !s.recovery.returning && !s.recovery.returnTicks);
        VERIFY(d.send("N") && d.send("B") && d.send("N") && d.send("C"));
        for (int i = 0; i < 90 * Hz && !s.recovery.returnTicks; ++i)
            s.step();
        VERIFY(s.recovery.returnTicks > 0);
        d.resume();
    }
    s.step(90 * Hz);
    VERIFY(!s.occupied() && s.recovery.recovered && s.recovery.phase == Phase::ReturnHome);
    d.petition(4, (mask >> 4) & 1);
    d.petition(5, (mask >> 5) & 1);
    if (mask & 32) {
        VERIFY(s.blocked && s.recovery.repairHold == 16 * Hz);
        s.step(4 * Hz);
        if (mask == 32 || mask == 96)
            d.resume();
        s.step(12 * Hz);
    }
    VERIFY(!s.blocked && s.page == 5 && s.recovery.phase == Phase::Complete);
    VERIFY(d.send("Y") && contains(d.ui.paint(s), "After the Crossing") && d.send("N"));
    VERIFY(d.send("N") && d.send("2") && s.page == 6 && !s.leader);
    if (mask == 0 || mask == 64)
        d.resume();
}
void legacyLoss() {
    Driver d;
    d.raid();
    const auto old = d.s.saveLegacy();
    StoryCodec codec;
    VERIFY(codec.decode(unpack(old).body, d.s) == Status::Valid && !d.s.recovery.enabled);
    d.ui.reset();
    d.s.step(45 * Hz);
    VERIFY(d.s.defense == Defense::Lost && !d.s.recovery.active());
    VERIFY(d.send("N") && d.send("Esc") && !d.s.recovery.enabled);
    VERIFY(d.send("N") && d.send("U") && d.s.recovery.enabled && d.s.occupied());
    d.resume();
}
void staleAndAbsent() {
    Driver d;
    d.raid();
    VERIFY(d.send("N") && d.send("U"));
    auto &s = d.s;
    const auto &event = recovery::events[0];
    auto &speaker = s.people[event.speaker - 1];
    const auto pos = speaker.pos;
    speaker.pos = Camp;
    VERIFY(!s.recoverySpeaker());
    const auto page = d.ui.paint(s);
    VERIFY(contains(page, Text(event.fallback).substr(0, 35)));
    VERIFY(!contains(page, Text(event.line).substr(0, 22)));
    speaker.pos = pos;
    VERIFY(s.recoverySpeaker() && contains(d.ui.paint(s), Text(event.line).substr(0, 22)));
    VERIFY(s.chooseRecovery(0, 0));
    const auto snapshot = s.save();
    VERIFY(d.send("1") && s.save() == snapshot && contains(d.ui.paint(s), "ledger changed"));
}
void shortfall() {
    Driver d;
    d.mouse = true;
    d.raid();
    auto &s = d.s;
    s.pack.food = 0;
    VERIFY(d.send("N") && d.send("U"));
    for (int i = 0; i < 4; ++i) {
        if (!d.ui.holdsClock())
            VERIFY(d.send("N"));
        const auto before = s.save();
        VERIFY(d.send("1") && d.ui.holdsClock() && s.save() == before);
        d.petition(i, 2);
        if (i < 2)
            continue;
        VERIFY(s.recovery.shiftRemaining == 90 * Hz);
        for (int id : {1, 2})
            if (s.busy(id)) {
                VERIFY(d.send(id == 1 ? "Tab" : "Q") && s.officer != id);
            }
        VERIFY(d.send("Space"));
        s.step(99);
        VERIFY(s.recovery.shiftRemaining == 90 * Hz && d.send("Space"));
        s.step(11 * Hz);
        d.resume();
        VERIFY(s.recovery.shiftRemaining == 79 * Hz);
        s.step(79 * Hz);
    }
    VERIFY(s.recovery.phase == Phase::Retake);
}
} // namespace
int main() {
    journalChecks();
    legacyLoss();
    staleAndAbsent();
    shortfall();
    Driver friendly;
    friendly.raid();
    VERIFY(friendly.send("N") && friendly.send("Y") && !friendly.s.occupied());
    friendly.resume();
    friendly.petition(0, 0);
    friendly.petition(1, 0);
    VERIFY(friendly.s.recovery.phase == Phase::Retake && friendly.send("B") && friendly.send("C"));
    friendly.s.step(90 * Hz);
    friendly.petition(4, 0);
    friendly.petition(5, 0);
    VERIFY(friendly.send("N") && friendly.send("1") && friendly.s.page == 6 && friendly.s.leader == 2);
    VERIFY(friendly.send("Y") && friendly.s.reply);
    friendly.resume();
    VERIFY(friendly.send("Y") && contains(friendly.ui.paint(friendly.s), "The retreat ledger"));
    VERIFY(friendly.send("N") && friendly.send("B") && friendly.s.defense == Defense::Approaching);
    friendly.resume();
    for (path = 0; path < 128; ++path)
        recovered(path);
    std::printf("PASS recovery ledger, clock and journals | %d checks | 64 keyboard and 64 mouse paths\n",
                checks);
}
