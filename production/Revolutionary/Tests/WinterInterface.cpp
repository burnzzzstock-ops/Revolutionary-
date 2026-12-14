#include "Private/Tests/WinterSmoke.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
using namespace rev::desk;
static int checks = 0;
#define CHECK(x)                                                                                               \
    do {                                                                                                       \
        ++checks;                                                                                              \
        if (!(x)) {                                                                                            \
            std::fprintf(stderr, "WinterInterface line %d %s\n", __LINE__, #x);                                \
            std::exit(1);                                                                                      \
        }                                                                                                      \
    } while (false)
struct Slots {
    std::string data[2];
    disk::Record read(int i) const { return data[i].empty() ? disk::Record{} : disk::unpack(data[i]); }
    bool write(int i, const std::string &text) {
        data[i] = text;
        return true;
    }
};
static void hit(Story &s, desk::StoryDesk &ui, const std::string &key) {
    const auto frame = ui.paint(s);
    for (const auto &b : frame.buttons)
        if (b.key == key) {
            const auto &box = b.box;
            CHECK(ui.click(s, box.x + box.w / 2, box.y + box.h / 2));
            return;
        }
    CHECK(false);
}
static void layout(const Story &s, const desk::StoryDesk &ui) {
    const auto f = ui.paint(s);
    CHECK(ui.holdsClock() && ui.page() == desk::StoryDesk::Page::Winter && f.buttons.size() >= 1);
    for (const auto &item : f.items) {
        const auto &b = item.box;
        CHECK(b.x >= 0 && b.y >= 0 && b.x + b.w <= 1600 && b.y + b.h <= 900);
    }
    for (const auto &one : f.buttons)
        for (const auto &two : f.buttons)
            if (&one != &two) {
                const auto &a = one.box;
                const auto &b = two.box;
                CHECK(one.key != two.key &&
                      (a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y));
            }
}

using disk::Result;
using disk::Status;
static void reject(const Story &active, const std::string &body, Status expected) {
    Story live = active;
    const auto before = live.save();
    CHECK(disk::StoryCodec{}.decode(body, live) == expected);
    CHECK(live.save() == before);
    CHECK(!live.load(disk::pack(1, body)) && live.save() == before);

    // Recompute the outer CRC. The inner failure must still be detected.
    Slots memory;
    memory.data[0] = disk::pack(10, disk::StoryCodec{}.encode(Story{}));
    memory.data[1] = disk::pack(11, body);
    disk::StoryJournal<Slots> journal(memory);
    if (expected == Status::Unsupported) {
        CHECK(journal.save(active) == Result::Unsupported);
        CHECK(journal.restore(live) == Result::Unsupported);
        CHECK(live.save() == before);
    } else {
        CHECK(journal.restore(live) == Result::Recovered);
        CHECK(live.save() == Story{}.save());
    }
}

static void roundTrip(Story &s) {
    const auto bytes = s.save();
    CHECK(!bytes.empty());
    Story next;
    CHECK(next.load(bytes) && next.save() == bytes);
    const auto body = disk::StoryCodec{}.encode(s);
    CHECK(disk::StoryCodec{}.decode(body, next) == Status::Valid && next.save() == bytes);
    s = std::move(next);
}
int main() {
    Story g;
    StoryDesk ui;
    Slots slots;
    disk::StoryJournal<Slots> journal(slots);
    CHECK(wintertest::writeWinter(journal, g, ui));
    CHECK(wintertest::readWinter(journal, g, ui));
    roundTrip(g);
    const auto wrap = [&g](const std::string &line) {
        return std::string(Story::WinterTag) + std::to_string(line.size()) + "\n" + line + g.savePromise();
    };
    auto ledger = winter::encode(g.winterShare);
    auto bad = ledger;
    bad.replace(13, 1, "2");
    reject(g, wrap(bad), Status::Unsupported);
    reject(g, wrap(ledger) + "!", Status::Invalid);
    auto future = wrap(ledger);
    future.replace(14, 1, "2");
    reject(g, future, Status::Unsupported);
    const auto prefix = wrap(ledger).substr(0, wrap(ledger).size() - g.savePromise().size());
    reject(g, prefix + disk::pack(1, "ALDER10 NEW\n"), Status::Unsupported);
    for (int code = 0; code < 10; ++code) {
        auto e = g.winterShare;
        int *fields[] = {&e.sponsor, &e.month, &e.first, &e.missed, &e.missedMonth,
                         &e.finish,  &e.loss,  &e.gain,  &e.support};
        if (code < 9)
            *fields[code] = 99999999;
        else
            e.choice = winter::Choice::Decline;
        reject(g, wrap(winter::encode(e)), Status::Invalid);
    }
    for (int hands : {1, 3}) {
        Story seed;
        StoryDesk book;
        CHECK(wintertest::harvest(seed, book, hands));
        CHECK(!seed.winterShare.active());
        layout(seed, book);
        const auto first = seed.save();
        hit(seed, book, "Esc");
        hit(seed, book, "P");
        CHECK(first == seed.save());
        for (int mode = 0; mode < 5; ++mode) {
            auto s = seed;
            auto page = book;
            hit(s, page, mode == 0 ? "X" : mode == 2 ? "2" : "1");
            layout(s, page);
            roundTrip(s);
            CHECK(!winter::decide(s, winter::Choice::Mill));
            if (!mode) {
                CHECK(!s.contracts.active() && s.winterShare.choice == winter::Choice::Decline);
                CHECK(s.find(1)->loyalty == 81 && s.support == 88);
                continue;
            }
            if (mode == 3) {
                CHECK(s.warMonth() && s.warMonth());
                roundTrip(s);
                CHECK(s.winterShare.missed == 0 && s.find(1)->loyalty == 75);
            }
            if (mode == 4) {
                hit(s, page, "Esc");
                hit(s, page, "3");
                hit(s, page, "P");
                CHECK(s.contracts.priority == harvestcontract::Priority::Independent);
            }
            hit(s, page, "F");
            CHECK(page.takeFreightView() && !page.holdsClock());
            const auto shipments = s.contracts.receipts.size();
            for (int sec = 0; sec < 700 && !s.winterShare.finish; ++sec) {
                s.step(Hz);
                if (sec % 30 == 0)
                    roundTrip(s);
                if (mode == 4 && s.winterShare.missed >= 0)
                    break;
            }
            roundTrip(s);
            const auto &b = s.winterShare;
            CHECK(s.contracts.receipts.size() > shipments);
            if (mode == 1)
                CHECK(b.finish == 1 && b.missed == -1 && s.find(1)->loyalty == 86 && b.gain == 5);
            if (mode == 2 && hands == 3)
                CHECK(b.finish && b.loss == 3 && b.support == 3 && s.support == 91 && s.find(1)->loyalty == 78);
            if (mode == 3)
                CHECK(b.finish == 1 && b.missed == 0 && b.gain == 3 && s.find(1)->loyalty == 78);
            if (mode == 4 && hands == 3)
                CHECK(!b.finish && b.missed == 3 && s.find(1)->loyalty == 75);
            if ((mode == 2 || mode == 4) && hands == 1)
                CHECK(!b.finish && !b.loss && !b.support && s.find(1)->loyalty == 81);
            CHECK(wintertest::agenda(s, page));
            layout(s, page);
            const auto before = s.save();
            winter::settle(s);
            CHECK(before == s.save());
        }
    }
    std::printf("PASS WinterInterface %d checks including lean and full harvest, receipt, refusal, diversion, "
                "deadline and recovery.\n",
                checks);
}
