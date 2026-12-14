// CPU-only gameplay regression. Link Village.cpp, FieldDesk.cpp and StoryDesk.cpp.
#include "Private/Tests/OrdersSmoke.h"
#include "Interface/GrainPage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
namespace freight = harvestcontract;
static int checks = 0, reopens = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "OrdersSeasons line%d %s\n", __LINE__, #x);                               \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void key(Story &s, desk::StoryDesk &ui, const char *token) { CHECK(ui.key(s, token)); }
static void hit(Story &s, desk::StoryDesk &ui, const std::string &token) {
    auto f = ui.paint(s);
    for (const auto &b : f.buttons)
        if (b.key == token) {
            CHECK(ui.click(s, b.box.x + b.box.w / 2, b.box.y + b.box.h / 2));
            return;
        }
    CHECK(false);
}
static void step(Story &s, desk::StoryDesk &ui, int count = 1) {
    CHECK(!ui.holdsClock());
    for (int i = 0; i < count; ++i) {
        s.step();
        CHECK(s.validOrders() && s.validFarm() && s.validWar());
    }
}
static void replay(Story &s, desk::StoryDesk &ui, const char *name) {
    const auto data = s.save();
    CHECK(!data.empty());
    {
        std::ofstream out(name, std::ios::binary);
        out.write(data.data(), std::streamsize(data.size()));
        CHECK(bool(out));
    }
    std::ifstream in(name, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), {});
    Story next;
    CHECK(next.load(bytes) && next.save() == data);
    s = std::move(next);
    ui.reset();
    ++reopens;
}
static int gift(const Story &s, int year) { return freight::toGeneral(s.contracts, year, 2); }
static void open(Story &s, desk::StoryDesk &ui) {
    CHECK(ui.page() == desk::StoryDesk::Page::Village);
    hit(s, ui, "9");
    hit(s, ui, "O");
    CHECK(ui.holdsClock());
}
static void off(Story &s, desk::StoryDesk &ui) {
    open(s, ui);
    hit(s, ui, "R");
    hit(s, ui, "F");
    while (s.ordersBusy())
        step(s, ui);
    CHECK(s.contracts.priority == freight::Priority::Off);
}
int main() {
    Story s;
    desk::StoryDesk ui;
    CHECK(desk::openOrders(s, ui));
    CHECK(s.farm.bin == 36 && s.farm.seeds == 2);
    hit(s, ui, "3");
    CHECK(s.contracts.priority == freight::Priority::Independent && s.contracts.leader == 2 &&
          s.farm.crew == 2);
    hit(s, ui, "9");
    hit(s, ui, "3");
    CHECK(s.farm.crew == 2);
    hit(s, ui, "O");
    hit(s, ui, "F");
    CHECK(ui.takeFreightView());
    CHECK(desk::reachShipment(s, freight::Target::Independent, 110));
    const auto first = s.contracts.receipts.back();
    const auto firstNative = s.save();
    CHECK(first.year == 1775 && first.leader == 2);
    replay(s, ui, "first-year-loaded.sav");
    // Calendar jumps close crop months while the actual loaded cart remains in place.
    {
        auto edge = s;
        desk::StoryDesk view;
        view.reset();
        hit(edge, view, "9");
        const int clock = edge.ticks, remaining = edge.contracts.receipts.back().remaining;
        while (edge.war.month < 12)
            key(edge, view, "Space");
        CHECK(edge.war.month == 12 && edge.farm.harvestYear == 1775 && edge.ticks == clock &&
              edge.contracts.receipts.back().remaining == remaining);
        replay(edge, view, "winter-loaded.sav");
        step(edge, view, remaining + 60 * Hz);
        CHECK(gift(edge, 1775) == freight::payload(first) && gift(edge, 1776) == 0);
        std::printf(
            "Loaded 1775 pledge kept its crop year through paused Council to May1776, credited%d once\n",
            gift(edge, 1775));
    }
    // Changing standing priorities never reroutes a paid load already entrusted to Ward.
    open(s, ui);
    hit(s, ui, "2");
    CHECK(s.contracts.priority == freight::Priority::Home);
    CHECK(s.contracts.receipts.back().leader == 2 &&
          s.contracts.receipts.back().target == freight::Target::Independent);
    hit(s, ui, "F");
    while (s.contracts.receipts[size_t(first.serial - 1)].status != freight::Status::Delivered)
        step(s, ui);
    CHECK(gift(s, 1775) == freight::payload(first));
    const int firstGift = gift(s, 1775);
    replay(s, ui, "first-year-paid.sav");
    for (int i = 0; i < 18000; ++i)
        step(s, ui);
    CHECK(s.farm.bin == 0 && s.farm.depot == 0 && !s.ordersBusy());
    CHECK(desk::homeGrain(s) > 0 && gift(s, 1775) == firstGift);
    const int homeOne = desk::homeGrain(s);
    off(s, ui);
    const auto finish1775 = s.save();
    // The second year requires an actual return, paid provisions and a fed Mill before sowing.
    hit(s, ui, "8");
    CHECK(desk::returnRoad(s, ui));
    hit(s, ui, "Enter");
    CHECK(s.pack.food > 2);
    hit(s, ui, "E");
    CHECK(desk::reachMill(s, ui));
    CHECK(desk::loadMill(s, ui));
    hit(s, ui, "9");
    while (s.war.month < 12)
        key(s, ui, "Space");
    CHECK(s.war.calendarMonth() == 5);
    hit(s, ui, "3");
    CHECK(s.farm.crew == 3);
    const int seed = s.pack.food;
    hit(s, ui, "Enter");
    CHECK(s.pack.food == seed - 2 && s.farm.seeds == 4 && s.farm.sownYear == 1776);
    const auto spring = s.save();
    replay(s, ui, "second-spring.sav");
    hit(s, ui, "9");
    for (int i = 0; i < 4; ++i)
        key(s, ui, "Space");
    CHECK(s.farm.yields[1] == 36 && s.farm.produced == 72);
    const auto autumn = s.save();
    Story repeat;
    CHECK(repeat.load(spring));
    desk::StoryDesk again;
    again.reset();
    hit(repeat, again, "9");
    for (int i = 0; i < 4; ++i)
        key(repeat, again, "Space");
    CHECK(repeat.save() == autumn);
    hit(s, ui, "O");
    hit(s, ui, "3");
    CHECK(s.farm.crew == 2 && s.contracts.leader == 2);
    hit(s, ui, "F");
    for (int i = 0; i < 18000; ++i)
        step(s, ui);
    if (gift(s, 1776) != 11) {
        std::fprintf(stderr, "gift1776 %d refused%d stores%d loyalty%d field%d depot%d orders=%s\n",
                     gift(s, 1776), int(s.contracts.refused), s.forces[0].stores.food, s.find(2)->loyalty,
                     s.farm.bin, s.farm.depot, s.ordersStatus().c_str());
        for (auto r : s.contracts.receipts)
            std::fprintf(stderr, "receipt%d year%d target%d status%d net%d wait%d\n", r.serial, r.year,
                         int(r.target), int(r.status), freight::payload(r), r.wait);
    }
    CHECK(gift(s, 1776) == 11 && gift(s, 1775) == firstGift);
    CHECK(s.find(2)->name == "Isaac Ward");
    replay(s, ui, "second-autumn.sav");
    const int credited = gift(s, 1776);
    step(s, ui, 1000);
    CHECK(gift(s, 1776) == credited);
    CHECK(s.millBook.donatedFood > 0 && s.farm.collected <= 72);
    int grain1776 = 0, rations1776 = 0, house1776 = 0;
    for (const auto &r : s.contracts.receipts)
        if (r.year == 1776) {
            grain1776 += r.gross;
            rations1776 += r.ration;
            if (r.target == freight::Target::Households && r.status == freight::Status::Delivered)
                house1776 += freight::payload(r);
        }
    CHECK(grain1776 == 36 && rations1776 == 9 && house1776 == 16);
    Story previous;
    CHECK(previous.load(firstNative));
    CHECK(previous.farm.produced == 36 && previous.farm.yields[1] == 0 && gift(previous, 1776) == 0);
    CHECK(previous.contracts.receipts.back().status == freight::Status::Outbound);
    CHECK(previous.load(finish1775) && previous.farm.seeds == 2 && gift(previous, 1776) == 0);
    std::printf("Two actual UI growing seasons produced 72 grain. 1775 Ward %d/home %d, 1776 Ward %d, Mill "
                "receipts %d. Named identities and quotas survived restore.\n",
                firstGift, homeOne, gift(s, 1776), s.millBook.donatedFood);
    std::printf("PASS OrdersSeasons %d checks %d native disk reopens\n", checks, reopens);
}
