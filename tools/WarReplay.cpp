#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"
#include "Domain/Homestead.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
static int checks = 0, saves = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "Replay line%d %s\n", __LINE__, #x);                                      \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void reopen(Story &s, const char *name) {
    disk::StoryCodec codec;
    const auto body = codec.encode(s);
    CHECK(!body.empty());
    const auto bytes = disk::pack(11, body);
    const std::string path = std::string(name) + ".sav";
    {
        std::ofstream out(path, std::ios::binary);
        out.write(bytes.data(), std::streamsize(bytes.size()));
        CHECK(bool(out));
    }
    std::ifstream in(path, std::ios::binary);
    const std::string read((std::istreambuf_iterator<char>(in)), {});
    const auto record = disk::unpack(read);
    CHECK(record.status == disk::Status::Valid && record.generation == 11);
    Story loaded;
    CHECK(codec.decode(record.body, loaded) == disk::Status::Valid);
    CHECK(codec.encode(loaded) == body);
    CHECK(loaded.save() == s.save());
    s = std::move(loaded);
    ++saves;
}
static void key(desk::StoryDesk &ui, Story &s, const char *token) { CHECK(ui.key(s, token)); }
static void click(desk::StoryDesk &ui, Story &s, const char *token) {
    const auto frame = ui.paint(s);
    for (const auto &b : frame.buttons)
        if (b.key == token && b.reason.empty()) {
            CHECK(ui.click(s, b.box.x + b.box.w * .5f, b.box.y + b.box.h * .5f));
            return;
        }
    CHECK(false);
}
static Story recovered(bool occupation) {
    Story s;
    s.enableRecovery();
    CHECK(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(false) && s.choose(1, 0) && s.choose(2, 0));
    s.step(haul::Leg);
    CHECK(s.choose(3, 0));
    s.step(s.hold);
    s.step(haul::Leg + 56);
    CHECK(s.defend() && s.retreat(occupation));
    CHECK(s.occupied() == occupation);
    reopen(s, "retreat");
    const auto before = s.town;
    const auto report = s.workReport();
    s.step(Hz);
    if (occupation) {
        CHECK(s.town.food == before.food && s.town.timber == before.timber && report.foodProduced == 0);
    }
    for (int event = 0; event < (occupation ? 4 : 2); ++event) {
        CHECK(s.chooseRecovery(event, 0));
        reopen(s, "recovery-choice");
    }
    CHECK(s.startReturn());
    for (int n = 0; n < 60 * Hz && !s.recovery.recovered; ++n)
        s.step();
    CHECK(s.recovery.recovered && !s.occupied());
    reopen(s, "retaken");
    CHECK(s.chooseRecovery(4, 0) && s.chooseRecovery(5, 0));
    s.step(s.recovery.repairHold);
    CHECK(s.choose(5, 1) && s.page == 6 && s.defense == Defense::Won);
    reopen(s, "chapter-finished");
    return s;
}
static void laborAndRoad(Story &s) {
    desk::StoryDesk ui;
    ui.reset();
    key(ui, s, "7");
    CHECK(s.warActive() && ui.holdsClock());
    const auto held = s.save();
    for (int i = 0; i < 20; ++i) {
        const auto frame = ui.paint(s);
        CHECK(!frame.items.empty());
        if (!ui.holdsClock())
            s.step();
    }
    CHECK(s.save() == held);
    click(ui, s, "Esc");
    CHECK(!ui.holdsClock());
    if (!s.blocked)
        key(ui, s, "X");
    CHECK(s.blocked);
    key(ui, s, "J");
    const int hands = s.handsAt(0), id = s.workerAt(0, hands - 1), workers = s.workers();
    const auto output = s.workReport().lots[0].food;
    click(ui, s, "Minus");
    const auto released = s.workReport().lots[0].food;
    CHECK(s.handsAt(0) == hands - 1 && released < output);
    key(ui, s, "Esc");
    key(ui, s, "R");
    CHECK(s.workers() == workers - 1 && s.people.back().local);
    CHECK(s.civilianName(id) == s.people.back().name);
    key(ui, s, "J");
    click(ui, s, "Equals");
    CHECK(s.handsAt(0) == hands);
    std::printf("named volunteer %s farm output %.3f -> %.3f -> %.3f food/s\n",
                s.people.back().name.c_str(), output / 1000., released / 1000.,
                s.workReport().lots[0].food / 1000.);
    key(ui, s, "Esc");
    const auto rate = s.nextWorkReport().food;
    const auto food = 1000LL * s.town.food + s.carry.food;
    s.step(Hz - s.ticks % Hz);
    CHECK(1000LL * s.town.food + s.carry.food - food == rate);
    CHECK(rate > 0);
    reopen(s, "working-village");
    const int workersBeforeHouse = s.workers(), lots = int(s.buildings.size());
    CHECK(s.startHouse({-11, -12}));
    CHECK(s.workers() == workersBeforeHouse - 2);
    reopen(s, "house-delivery");
    s.step(home::duration(s.site) - s.site.elapsed);
    CHECK(!s.site.active() && int(s.buildings.size()) == lots + 1 && s.workers() == workersBeforeHouse + 4);
    const auto family = s.household(lots);
    CHECK(family.size() == 4);
    CHECK(s.assignResident(family.front(), 0));
    CHECK(!s.residentWorking(family.front()));
    const int walk = s.resident(family.front())->journeyDuration;
    CHECK(walk > 0);
    reopen(s, "resident-commute");
    s.step(walk);
    CHECK(s.residentWorking(family.front()) && s.productiveAt(0) == s.handsAt(0));
    reopen(s, "resident-working");
    std::printf("home completed with four residents, worker%d arrived after%d ticks\n", family.front(),
                walk);
    key(ui, s, "X");
    CHECK(!s.blocked);
    const int trips = s.trips;
    CHECK(s.order(Camp));
    s.step(80 * Hz);
    CHECK(s.trips > trips);
    CHECK(s.workReport().foodProduced > 0);
    reopen(s, "live-wagon");
    std::printf("closed council workers%d farmHands%d netFoodPerSecond%.3f wagonTrips%d->%d\n", s.workers(),
                s.handsAt(0), rate / 1000., trips, s.trips);
}
static void lostRoad(Story &s) {
    desk::StoryDesk ui;
    ui.reset();
    key(ui, s, "7");
    key(ui, s, "2");
    const int money = s.town.funds, food = s.town.food;
    click(ui, s, "F");
    CHECK(s.town.food == food - 40 && s.town.funds == money - 20);
    CHECK(s.war.shipments.size() == 1);
    click(ui, s, "Esc");
    CHECK(s.order(Depot));
    s.step(20 * Hz);
    const int event = s.war.lastEncounter, control = s.war.regions[0].control, nativeSupport = s.support,
              regionalSupport = s.war.regions[0].support;
    CHECK(s.defend());
    s.step(45 * Hz);
    CHECK(s.defense == Defense::Lost && s.blocked);
    CHECK(s.war.lastEncounter == event + 1 && s.war.regions[0].control == std::max(0, control - 24));
    CHECK(s.war.regions[0].support == std::clamp(regionalSupport + s.support - nativeSupport - 8, 0, 100));
    std::printf("native loss support%d->%d regional support%d->%d control%d->%d\n", nativeSupport,
                s.support, regionalSupport, s.war.regions[0].support, control, s.war.regions[0].control);
    reopen(s, "lost-active-war");
    key(ui, s, "7");
    click(ui, s, "Enter");
    CHECK(s.war.shipments.size() == 1 && s.war.shipments[0].cargo.food == 40);
    click(ui, s, "Esc");
    key(ui, s, "X");
    CHECK(!s.blocked);
    CHECK(s.order(Camp));
    s.step(60 * Hz);
    CHECK(s.order(Crossing) && s.defend());
    s.step(45 * Hz);
    CHECK(s.defense == Defense::Won);
    CHECK(s.war.lastEncounter == event + 2);
    reopen(s, "crossing-recovered");
    key(ui, s, "7");
    click(ui, s, "Enter");
    CHECK(s.war.shipments.empty());
    std::printf("loss and recovery encounters%d->%d homeControl%d->%d shipment delivered once\n", event,
                s.war.lastEncounter, control, s.war.regions[0].control);
    click(ui, s, "Esc");
}
static void ending(Story s, bool win, bool occupied) {
    desk::StoryDesk ui;
    ui.reset();
    key(ui, s, "7");
    const auto village = s.Village::save();
    const int start = s.war.month;
    while (s.war.outcome == war::Outcome::Ongoing) {
        if (win) {
            if (s.war.month < start + 4)
                click(ui, s, "B");
            else
                key(ui, s, "U");
        } else {
            for (int i = 1; i <= 7; ++i) {
                const std::string token = std::to_string(i);
                key(ui, s, token.c_str());
                key(ui, s, "H");
            }
        }
        if ((s.war.month - start) % 2)
            key(ui, s, "Enter");
        else
            click(ui, s, "Enter");
        CHECK(s.Village::save() == village);
        reopen(s, "war-ending");
        ui.reset();
        key(ui, s, "7");
    }
    CHECK(s.war.outcome == (win ? war::Outcome::Independence : war::Outcome::CrownVictory));
    std::printf("initial %s branch %s outcome%d at %d/%d month%d control%d\n",
                occupied ? "occupation" : "withdrawal", win ? "invest then relief" : "sustain",
                int(s.war.outcome), s.war.calendarMonth(), s.war.year(), s.war.month,
                s.war.regions[0].control);
    click(ui, s, "Esc");
    CHECK(!ui.holdsClock());
    const int ticks = s.ticks;
    s.step(Hz);
    CHECK(s.ticks == ticks + Hz);
    reopen(s, "after-ending");
}
int main() {
    for (bool occupied : {false, true}) {
        auto s = recovered(occupied);
        laborAndRoad(s);
        lostRoad(s);
        ending(s, true, occupied);
        ending(s, false, occupied);
    }
    std::printf("PASS IndependentWarReplay %d checks %d disk reopens\n", checks, saves);
}
