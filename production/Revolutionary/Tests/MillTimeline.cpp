#include "Private/Tests/StorySmoke.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks = 0, reopens = 0;
static std::string outputDir = ".";
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "MillTimeline line%d %s\n", __LINE__, #x);                                \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void key(desk::StoryDesk &ui, Story &s, const char *k) { CHECK(ui.key(s, k)); }
static void click(desk::StoryDesk &ui, Story &s, const char *key) {
    for (const auto &b : ui.paint(s).buttons)
        if (b.key == key && b.reason.empty()) {
            CHECK(ui.click(s, b.box.x + b.box.w * .5f, b.box.y + b.box.h * .5f));
            return;
        }
    CHECK(false);
}
static std::string diskSave(const Story &s, const char *file) {
    disk::StoryCodec codec;
    const auto body = codec.encode(s);
    CHECK(!body.empty());
    const auto bytes = disk::pack(23, body);
    std::ofstream out(outputDir + "/" + file, std::ios::binary);
    out.write(bytes.data(), std::streamsize(bytes.size()));
    CHECK(bool(out));
    return bytes;
}
static void reopen(Story &s, const char *file) {
    const auto expected = s.save();
    diskSave(s, file);
    std::ifstream in(outputDir + "/" + file, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), {});
    auto record = disk::unpack(bytes);
    CHECK(record.status == disk::Status::Valid && record.generation == 23);
    disk::StoryCodec codec;
    Story next;
    CHECK(codec.decode(record.body, next) == disk::Status::Valid && next.save() == expected);
    s = std::move(next);
    ++reopens;
}
static void travel(Story &s, desk::StoryDesk &ui, Point to) {
    CHECK(!ui.holdsClock());
    for (int n = 0; n < 2400; ++n) {
        s.step();
        CHECK(milltrade::valid(s.millBook, s.ticks));
        if (n == 500)
            reopen(s, "timeline-road.sav");
        if (!s.delay && inventory::nearby(s.band, to, .03) && milltrade::assembled(s, to))
            return;
    }
    CHECK(false);
}
int main(int argc, char **argv) {
    if (argc > 1)
        outputDir = argv[1];
    Story s;
    desk::StoryDesk ui;
    CHECK(desk::runStorySmoke(s, ui));
    key(ui, s, "7");
    CHECK(s.warActive());
    click(ui, s, "F");
    CHECK(s.war.shipments.size() == 1);
    const auto oldCouncil = s.save();
    CHECK(disk::unpack(oldCouncil).body.find(Story::WarTag) == 0);
    const auto oldTown = s.town;
    click(ui, s, "Esc");
    key(ui, s, "8");
    click(ui, s, "H");
    travel(s, ui, milltrade::HomeSquare);
    key(ui, s, "8");
    click(ui, s, "Enter");
    CHECK(s.millBook.active());
    const auto ledger = milltrade::encode(s.millBook);
    const auto native = s.Village::save();
    const int ticks = s.ticks;
    click(ui, s, "Esc");
    key(ui, s, "7");
    click(ui, s, "Enter");
    CHECK(s.war.shipments.empty() && s.war.report.delivered == 1);
    CHECK(s.ticks == ticks && milltrade::encode(s.millBook) == ledger && s.Village::save() == native);
    reopen(s, "timeline-council-month.sav");
    click(ui, s, "Esc");
    key(ui, s, "8");
    click(ui, s, "E");
    travel(s, ui, mill::Square);
    // Tactical pause at arrival survives disk reload and cannot feed either economy.
    key(ui, s, "Space");
    CHECK(s.paused);
    const auto paused = s.save();
    s.step(500);
    CHECK(s.save() == paused);
    reopen(s, "timeline-arrival-paused.sav");
    key(ui, s, "Space");
    CHECK(!s.paused);
    key(ui, s, "8");
    const auto beforeTrade = s.save();
    const int carried = s.pack.food;
    click(ui, s, "Enter");
    CHECK(s.millBook.trades == 1 && s.millBook.carrying() && s.pack.food == carried - 4);
    const auto afterTrade = s.save();
    key(ui, s, "Enter");
    CHECK(s.save() == afterTrade);
    reopen(s, "timeline-after-trade.sav");
    click(ui, s, "Esc");
    // Keep the real officer at Ruth's door, then place the public calendar one second before a turn.
    key(ui, s, "Tab");
    CHECK(s.officer == 1);
    for (int n = 0; n < 200 && !inventory::nearby(s.find(1)->pos, mill::Door, 1.4); ++n) {
        const auto p = s.find(1)->pos;
        const double dx = mill::Door.x - p.x, dy = mill::Door.y - p.y, d = std::hypot(dx, dy);
        CHECK(s.walk({dx / d * .12, dy / d * .12}));
        s.step();
    }
    CHECK(inventory::nearby(s.find(1)->pos, mill::Door, 1.5));
    CHECK(s.warAdvanceSeconds(int(war::MonthSeconds) - s.war.seconds - 1));
    const int month = s.war.month, nativeTicks = s.ticks;
    const auto millBefore = s.millBook;
    const auto packBefore = s.pack;
    reopen(s, "timeline-before-calendar.sav");
    Story replay = s;
    s.step(3);
    replay.step(3);
    CHECK(s.save() == replay.save() && s.war.month == month + 1 && s.ticks == nativeTicks + 3 &&
          s.officer == 1);
    CHECK(s.millBook.lastTick == s.ticks && s.millBook.trades == 1 && s.millBook.returns == 0 &&
          s.pack.food == packBefore.food);
    CHECK(s.millBook.eaten - millBefore.eaten <= 1 && s.millBook.timberMade - millBefore.timberMade <= 1 &&
          s.millBook.fundsMade - millBefore.fundsMade <= 1);
    reopen(s, "timeline-after-calendar.sav");
    std::string book, inner;
    const auto outer = disk::unpack(s.save());
    CHECK(Story::splitRoad(outer.body, book, inner) == disk::Status::Valid &&
          inner.find(Story::WarTag) == 0);
    CHECK(!book.empty());
    // Rolling back restores every owner and its balance, rather than retaining the later return
    // entitlement.
    CHECK(s.load(beforeTrade));
    ui.reset();
    key(ui, s, "8");
    CHECK(s.pack.food == carried && s.millBook.trades == 0 && !s.millBook.carrying());
    click(ui, s, "Enter");
    CHECK(s.save() == afterTrade);
    click(ui, s, "H");
    travel(s, ui, milltrade::HomeSquare);
    key(ui, s, "8");
    const int boards = s.town.timber, funds = s.town.funds;
    click(ui, s, "Enter");
    CHECK(s.town.timber == boards + 12 && s.town.funds == funds + 8 && s.millBook.returns == 1);
    const auto final = s.save();
    key(ui, s, "Enter");
    CHECK(s.town.timber == boards + 12 && s.town.funds == funds + 8 && s.millBook.returns == 1);
    reopen(s, "timeline-unloaded.sav");
    // A real pre-road ALDER3 remains standalone and keeps its pending Council shipment.
    CHECK(s.load(oldCouncil) && !s.millBook.active() && s.war.shipments.size() == 1 &&
          s.town.food == oldTown.food);
    ui.reset();
    key(ui, s, "7");
    click(ui, s, "Enter");
    CHECK(s.war.shipments.empty() && s.war.report.delivered == 1 && !s.millBook.active());
    reopen(s, "timeline-old-council.sav");
    CHECK(s.load(final) && s.millBook.returns == 1 && !s.millBook.carrying());
    reopen(s, "timeline-restored-road.sav");
    std::printf("PASS MillTimeline %d checks %d disk reopens. Council summaries leave native Mill time "
                "unchanged, POV month boundary replays, and full rollback preserves owners.\n",
                checks, reopens);
}
