#include "Domain/Story.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace rev;
namespace c = harvestcontract;
namespace f = regionalfarm;
static int checks = 0, replays = 0;
#define CHECK(x)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(x)) {                                                                                        \
            std::fprintf(stderr, "OrdersJournal line%d %s\n", __LINE__, #x);                               \
            std::exit(1);                                                                                  \
        }                                                                                                  \
    } while (false)
static void step(Story &g, int n = 1) {
    for (int i = 0; i < n; ++i) {
        g.step();
        CHECK(g.validOrders() && g.validFarm() && g.validWar());
    }
}
static void travel(Story &s, Point p) {
    CHECK(s.order(p));
    for (int i = 0; i < 3000 && !milltrade::assembled(s, p); ++i)
        step(s);
    CHECK(milltrade::assembled(s, p));
}
static void replay(Story &s) {
    auto data = s.save();
    CHECK(!data.empty());
    Story t;
    CHECK(t.load(data) && t.save() == data);
    s = std::move(t);
    ++replays;
}
static Story harvest() {
    Story s;
    CHECK(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(true) && s.choose(1, 0) && s.choose(2, 0));
    step(s, haul::Leg);
    CHECK(s.choose(3, 0));
    step(s, s.hold);
    CHECK(s.order(Crossing) && s.defend());
    step(s, 45 * Hz);
    CHECK(s.defense == Defense::Won && s.choose(4, 0) && s.choose(5, 0, 2) && s.letter() && s.beginWar());
    CHECK(s.fund(2, false));
    travel(s, milltrade::HomeSquare);
    CHECK(milltrade::home(s.millBook, s));
    s.syncWar();
    CHECK(f::purchase(s.farm, s, 216, s.war.month));
    s.syncWar();
    travel(s, mill::Square);
    CHECK(f::deliver(s.farm, s));
    while (s.farm.stage != 2)
        step(s);
    CHECK(milltrade::exchange(s.millBook, s));
    CHECK(s.assignFarm(3) && f::sow(s.farm, s));
    s.syncWar();
    s.paused = true;
    for (int i = 0; i < 4; ++i)
        CHECK(s.warMonth());
    s.paused = false;
    CHECK(s.farm.bin == 36);
    return s;
}
static void emit(const std::string &folder, const char *name, const std::string &bytes) {
    if (folder.empty())
        return;
    std::ofstream out(folder + "/" + name, std::ios::binary);
    out.write(bytes.data(), std::streamsize(bytes.size()));
    CHECK(bool(out));
}
static std::string envelope(const std::string &book, const std::string &inner) {
    return disk::pack(1, std::string(Story::OrdersTag) + std::to_string(book.size()) + "\n" + book + inner);
}
static std::string mutate(const std::string &bytes, const std::string &from, const std::string &to) {
    auto r = disk::unpack(bytes);
    CHECK(r.status == disk::Status::Valid);
    const auto child = r.body.find("RVSL"), at = r.body.find(from);
    if (at != std::string::npos && (child == std::string::npos || at < child))
        r.body.replace(at, from.size(), to);
    else {
        CHECK(child != std::string::npos);
        r.body = r.body.substr(0, child) + mutate(r.body.substr(child), from, to);
    }
    return disk::pack(r.generation, r.body);
}
int main(int argc, char **argv) {
    const std::string folder = argc > 1 ? argv[1] : "";
    auto g = harvest();
    const auto legacy = g.save();
    CHECK(disk::unpack(legacy).body.find("ALDER5 ") == 0);
    Story old;
    CHECK(old.load(legacy) && old.save() == legacy && !old.contracts.active());
    emit(folder, "legacy-alder5.sav", legacy);
    CHECK(g.setOrders(c::Priority::Home));
    step(g);
    CHECK(g.contracts.fieldApproach > 0);
    emit(folder, "orders-field-approach.sav", g.save());
    replay(g);
    while (g.contracts.receipts.empty())
        step(g);
    emit(folder, "orders-loaded.sav", g.save());
    const auto outbound = g.save();
    replay(g);
    while (g.contracts.receipts[0].status != c::Status::Delivered)
        step(g);
    CHECK(g.millBook.donatedFood > 0);
    emit(folder, "orders-relief-return.sav", g.save());
    emit(folder, "mill2-alder4.sav", g.saveRoad());
    Story millOnly;
    CHECK(millOnly.load(g.saveRoad()) && millOnly.save() == g.saveRoad());
    const auto protectedState = g.save();
    const auto inner = g.saveFarm(), book = c::encode(g.contracts);
    emit(folder, "orders-relief.sav", protectedState);
    auto reject = [&](const std::string &data) { CHECK(!g.load(data) && g.save() == protectedState); };
    auto broken = protectedState;
    broken.back() ^= 1;
    reject(broken);
    reject(disk::pack(1, "ALDER6 HARVEST-CONTRACTS-2\n1\nx"));
    reject(envelope("HARVEST-CONTRACT 3 " + book.substr(19), inner));
    reject(envelope(book, mutate(inner, "MILL 2 ", "MILL 3 ")));
    reject(envelope(book, mutate(inner, "FARM 1 ", "FARM 2 ")));
    reject(envelope(book, mutate(inner, "REV-WAR 1 ", "REV-WAR 2 ")));
    reject(envelope(book, mutate(inner, "RV-VILLAGE 11 ", "RV-VILLAGE 13 ")));
    reject(envelope(book, protectedState));
    reject(envelope(book + " ", inner));
    reject(envelope(std::string(24001, 'x'), inner));
    auto record = disk::unpack(protectedState);
    record.body.insert(std::char_traits<char>::length(Story::OrdersTag), "0");
    reject(disk::pack(1, record.body));
    auto bad = g.contracts;
    ++bad.receipts[0].gross;
    reject(envelope(c::encode(bad), inner));
    bad = g.contracts;
    bad.fieldApproach = 1;
    reject(envelope(c::encode(bad), inner));
    bad = g.contracts;
    bad.receipts.push_back(bad.receipts.front());
    reject(envelope(c::encode(bad), inner));
    bad = g.contracts;
    bad.baselineDonated = 1;
    reject(envelope(c::encode(bad), inner));
    auto impossible = g;
    impossible.contracts.receipts.clear();
    impossible.contracts.baseline = impossible.farm.collected;
    impossible.contracts.baselineDonated = impossible.millBook.donatedFood;
    impossible.contracts.fieldApproach = 1;
    impossible.farm.bin = 0;
    CHECK(!impossible.validOrders());
    auto badMill = g;
    --badMill.millBook.donatedFood;
    CHECK(!badMill.validOrders());
    CHECK(g.load(outbound));
    CHECK(g.contracts.receipts[0].status == c::Status::Outbound);
    CHECK(g.load(legacy) && !g.contracts.active() && g.millBook.donatedFood == 0);
    CHECK(g.load(protectedState));
    auto replayed = g;
    step(g, 700);
    step(replayed, 700);
    CHECK(g.save() == replayed.save());
    replay(g);
    CHECK(g.setOrders(c::Priority::Off));
    while (g.ordersBusy())
        step(g);
    emit(folder, "orders-off.sav", g.save());
    CHECK(g.assignFarm(3));
    auto general = harvest();
    CHECK(general.setOrders(c::Priority::Independent, 2));
    for (int i = 0; i < 18000; ++i) {
        step(general);
        if (c::toGeneral(general.contracts, 1775, 2) > 0)
            break;
    }
    CHECK(c::toGeneral(general.contracts, 1775, 2) > 0);
    emit(folder, "orders-general.sav", general.save());
    replay(general);
    std::printf("PASS OrdersJournal %d checks %d replays, canonical ALDER5/MILL2/ALDER6 fixtures\n", checks,
                replays);
}
