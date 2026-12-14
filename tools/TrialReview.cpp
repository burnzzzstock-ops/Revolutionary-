#include "Private/Tests/OrdersSmoke.h"
#include "Private/Tests/WinterSmoke.h"
#include "Private/Tests/WarSmoke.h"
#include "Private/Tests/MillSmoke.h"
#include <filesystem>
#include <fstream>
#include <cstdio>
namespace fs = std::filesystem;
using namespace rev;
struct Trial {
    fs::path root;
    disk::Record read(int i) const {
        std::ifstream f(root /
                            (i ? "Revolutionary_Workforce_v1_B.sav" : "Revolutionary_Workforce_v1_A.sav"),
                        std::ios::binary);
        if (!f)
            return {};
        return disk::unpack(std::string(std::istreambuf_iterator<char>(f), {}));
    }
};
// Carry the actual second-visit saves into September. Use the same dispatcher as the player.
static bool throughHarvest(disk::StoryJournal<Trial> &letters, const char *choice, Story *result = nullptr) {
    Story s;
    desk::StoryDesk ui;
    ui.reset();
    auto key = [&](const char *token) { return ui.key(s, token); };
    if (letters.restore(s) != disk::Result::Loaded || !key("0") || !key("P") || !key(choice))
        return false;
    const bool withdraw = choice[0] == 'X';
    const int expectedLoyalty = choice[0] == '1' ? 81 : 89;
    const int expectedSupport = withdraw ? 84 : 88;
    if (!withdraw && !key("Enter"))
        return false;
    if (choice[0] == 'G' && s.promise.pledge != ridgepromise::Pledge::General)
        return false;
    const auto ledger = ridgepromise::encode(s.promise);
    const int commander = s.roadLeader();
    auto reload = [&]() {
        const auto bytes = s.save();
        Story next;
        if (bytes.empty() || !next.load(bytes) || next.save() != bytes || !next.find(1) ||
            next.find(1)->loyalty != expectedLoyalty || next.roadLeader() != commander ||
            ridgepromise::encode(next.promise) != ledger || next.support != expectedSupport)
            return false;
        s = std::move(next);
        return true;
    };
    // Receiving a shipment and refilling the pack use separate presses.
    if (!key("Esc") || !desk::visit::goHome(s, ui) || !key("Enter") ||
        (s.pack.food < 40 && !key("Enter")) || !key("Esc") || !key("7") || !s.warActive() ||
        !key("Esc") || !reload())
        return false;
    if (!key("8") || !key("Enter") || !key("9") || !key("Q") || ui.farmSite != 1 ||
        !desk::startFarm(s, ui) || !reload() || !desk::plantFarm(s, ui) || !reload() ||
        !desk::toAugust(s, ui) || !key("Space") || s.farm.bin != 36 || !key("O") || !reload() ||
        !desk::orderHome(s, ui) || !desk::watchThomas(s, ui))
        return false;
    for (int tick = 0; tick < 600 * Hz && !desk::homeGrain(s); ++tick) {
        if (tick % (30 * Hz) == 0 && !reload())
            return false;
        s.step();
    }
    if (s.war.month != 4 || s.farm.produced != 36 || desk::homeGrain(s) != 10 ||
        s.millBook.donatedFood != 9 || !reload())
        return false;
    if (result)
        *result = std::move(s);
    return true;
}

// Build a disposable pair in the replay output only. Never save over the trial input.
struct NewTrial : Trial {
    bool write(int slot, const std::string &bytes) {
        const auto path = root / (slot ? "Revolutionary_Workforce_v1_B.sav" : "Revolutionary_Workforce_v1_A.sav");
        if (fs::exists(path))
            return false;
        std::ofstream out(path, std::ios::binary);
        out.write(bytes.data(), std::streamsize(bytes.size()));
        out.close();
        return bool(out);
    }
};

static bool fifthWagon(disk::StoryJournal<Trial> &letters, const fs::path &folder) {
    if (!fs::create_directory(folder))
        return false;
    NewTrial files{{folder}};
    disk::StoryJournal<NewTrial> journal(files);
    Story s;
    desk::StoryDesk ui;
    ui.reset();
    auto key = [&](const char *token) { return ui.key(s, token); };
    if (!throughHarvest(letters, "1", &s) || !key("7"))
        return false;
    const auto promise = ridgepromise::encode(s.promise);
    for (const char *k : {"1", "R", "2", "R", "3", "R", "4", "R", "1"})
        if (!key(k))
            return false;
    for (int n = 0; n < 4; ++n)
        if (!key("F") || !key("Space") || !key("Enter"))
            return false;
    if (s.war.month != 20 || s.war.lastShipment != 4 || journal.save(s) != disk::Result::Saved)
        return false;
    for (int m = 20; m < 91; ++m)
        if (!key("Enter") || s.war.month != m + 1)
            return false;
    if (journal.save(s) != disk::Result::Saved)
        return false;

    enum class Decision { Now, NextMonth, Keep };
    for (bool early : {false, true}) {
        for (auto choice : {Decision::Now, Decision::NextMonth, Decision::Keep}) {
            for (int wait : {0, 10, 60}) {
                ui.reset();
                if (journal.restore(s, early) != (early ? disk::Result::Previous : disk::Result::Loaded) ||
                    s.war.month != (early ? 20 : 91))
                    return false;
                s.step(wait * Hz);
                if (!key("7") || !key("1"))
                    return false;
                if (early)
                    for (int m = 20; m < 91; ++m)
                        if (!key("Enter") || s.war.month != m + 1)
                            return false;
                if (choice == Decision::NextMonth && !key("Enter"))
                    return false;
                if (choice != Decision::Keep && (!key("F") || s.war.lastShipment != 5))
                    return false;
                const auto result = choice == Decision::Now ? war::Outcome::Independence : war::Outcome::CrownVictory;
                const int control = choice == Decision::Now ? 64 : choice == Decision::NextMonth ? 58 : 49;
                if (!key("Space") || !key("Space") || s.war.month != 96 || s.war.outcome != result ||
                    s.war.regions[0].control != control || ridgepromise::encode(s.promise) != promise)
                    return false;
                Story finalState;
                const auto ending = s.save();
                if (ending.empty() || !finalState.load(ending) || finalState.save() != ending)
                    return false;
            }
        }
    }
    std::puts("PASS Fifth Wagon. Both starts, three timing choices, three delays and 18 ending reloads.");
    return true;
}

// One farmhand can only grow twelve. Stop the cart after the first local trip,
// let the remaining five wait in the depot, then use the next crop to make good.
static bool nextHarvest() {
    Story s;
    desk::StoryDesk ui;
    auto key = [&](const char *token) { return ui.key(s, token); };
    auto reopen = [&]() {
        const auto bytes = s.save();
        Story other;
        if (bytes.empty() || !other.load(bytes) || other.save() != bytes)
            return false;
        s = std::move(other);
        return true;
    };
    if (!desk::wintertest::harvest(s, ui, 1) || !key("1") || !key("Esc") ||
        !key("2") || !key("F") || !ui.takeFreightView())
        return false;
    for (int n = 0; n < 300 * Hz; ++n) {
        s.step();
        if (n % Hz == 0 && !s.farm.bin && !s.farm.cart && !s.ordersBusy())
            break;
    }
    if (s.farm.produced != 12 || s.farm.depot != 5 || s.winterShare.missed >= 0 || !reopen() ||
        !key("9") || !key("O") || !key("R") || !key("9"))
        return false;
    for (int m = 5; m <= 12; ++m)
        if (!key("Space") || s.war.month != m || !reopen() || !s.find(1) ||
            s.find(1)->loyalty != (m < 6 ? 81 : 75))
            return false;
    const auto seed = s.pack.food;
    if (!key("3") || !key("Enter") || s.pack.food != seed - 2 || s.farm.sownYear != 1776 || !reopen())
        return false;
    for (int m = 13; m <= 16; ++m)
        if (!key("Space") || s.war.month != m || !reopen())
            return false;
    if (s.farm.bin != 36 || s.farm.produced != 48 || !key("O") || !key("P") || !key("1") ||
        !key("F") || !ui.takeFreightView())
        return false;
    for (int n = 0; n < 400 * Hz && !s.winterShare.finish; ++n)
        s.step();
    return s.winterShare.missedMonth == 6 && s.winterShare.finish == 3 && s.find(1) &&
           s.find(1)->loyalty == 78 && s.winterShare.gain == 3 && reopen();
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 9)
        return 1;
    Trial demo{fs::path(argv[1])};
    disk::StoryJournal<Trial> journal(demo);
    Story old, current, reference;
    desk::StoryDesk a, b, c;
    a.reset();
    b.reset();
    if (journal.restore(old, true) != disk::Result::Previous ||
        journal.restore(current) != disk::Result::Loaded || !desk::openWar(reference, c) ||
        !desk::warFork(reference, c) || old.save() != reference.save() || !desk::lastWagon(reference, c) ||
        current.save() != reference.save())
        return 2;
    if (!a.key(old, "7") || !b.key(current, "7") || !desk::closeWar(old, a, false) ||
        !desk::closeWar(current, b, true))
        return 3;
    std::printf("PASS trial. Shift+F9 control %d, F9 control %d. Two real saves read-only.\n",
                old.war.regions[0].control, current.war.regions[0].control);
    if (argc >= 3) {
        Trial mill{fs::path(argv[2])};
        disk::StoryJournal<Trial> road(mill);
        Story home, arrival;
        desk::StoryDesk account, late;
        if (!desk::readMill(road, home, account) || home.millBook.returns != 1 || home.millBook.carrying())
            return 4;
        // Give the player time to read the village before reopening the road book.
        if (road.restore(arrival, true) != disk::Result::Previous)
            return 5;
        late.reset();
        arrival.step(15 * Hz);
        if (!late.key(arrival, "8") || !desk::loadMill(arrival, late) ||
            !desk::returnRoad(arrival, late) || arrival.millBook.returns != 1)
            return 6;
        std::printf("PASS Mill Road trial. Both slots return one load. Delayed exchange reached x=%.2f.\n",
                    arrival.band.x);
    }
    if (argc >= 4) {
        Trial harvest{fs::path(argv[3])};
        disk::StoryJournal<Trial> crop(harvest);
        Story home, may;
        desk::StoryDesk book, farm;
        if (!desk::readHarvest(crop, home, book) || home.farm.collected != 12 ||
            crop.restore(may, true) != disk::Result::Previous)
            return 7;
        farm.reset();
        may.step(15 * Hz);
        if (!farm.key(may,"9") || !farm.key(may,"1"))
            return 8;
        for (int turn = 0; turn < 4; ++turn)
            if (!farm.key(may,"Space"))
                return 9;
        if (may.farm.bin != 12 || home.farm.produced != 36 || home.farm.bin != 24)
            return 10;
        std::printf("PASS Harvest trial. Delayed single-hand yield %d, full crew %d, collected %d.\n",
                    may.farm.bin,home.farm.produced,home.farm.collected);
    }
    if (argc >= 5) {
        Trial orders{fs::path(argv[4])};
        disk::StoryJournal<Trial> shipments(orders);
        Story delivery, later;
        desk::StoryDesk book, follow;
        if (!desk::readOrders(shipments, delivery, book) || desk::homeGrain(delivery) != 4 ||
            delivery.millBook.donatedFood != 5 || shipments.restore(later) != disk::Result::Loaded)
            return 11;
        later.step(10 * Hz);
        follow.reset();
        if (!follow.key(later, "9") || !follow.key(later, "O") || !desk::watchThomas(later, follow) ||
            !desk::returningHome(later) || delivery.save() != later.save())
            return 12;
        std::printf("PASS Orders trial. Mill received %d, home %d. Following ten seconds later works.\n",
                    later.millBook.donatedFood, desk::homeGrain(later));
    }
    if (argc >= 6) {
        Trial ridge{fs::path(argv[5])};
        disk::StoryJournal<Trial> hill(ridge);
        Story replay, arrival, crew;
        desk::StoryDesk ui, account, follow;
        if (!desk::north::readRidge(hill, replay, ui) ||
            hill.restore(arrival, true) != disk::Result::Previous ||
            hill.restore(crew) != disk::Result::Loaded)
            return 13;
        account.reset();
        follow.reset();
        // Allow ten seconds for the player to read the field before opening the book.
        crew.step(10 * Hz);
        arrival.step(10 * Hz);
        if (!account.key(arrival,"0") || !account.key(arrival,"1") || arrival.ridgeBook.choice!=1 ||
            !account.key(arrival,"R") || !account.key(arrival,"R") || !account.takeRidgeView() ||
            !follow.key(crew,"0") || !follow.key(crew,"R") || !follow.takeRidgeView() ||
            !desk::north::mend(crew) || !desk::north::returnLoad(crew,follow) ||
            crew.save()!=replay.save())
            return 14;
        std::printf("PASS Ridge trial. Both saves, alternate agreement, crew, trade and receipt after ten seconds.\n");
    }
    if (argc >= 7) {
        Trial visit{fs::path(argv[6])};
        disk::StoryJournal<Trial> letters(visit);
        Story home, late;
        desk::StoryDesk ui, wait;
        if (!desk::visit::readPromise(letters, home, ui) ||
            letters.restore(late) != disk::Result::Loaded)
            return 15;
        late.step(10 * Hz);
        wait.reset();
        if (!wait.key(late,"0") || !wait.key(late,"P") || !desk::visit::deliver(late,wait))
            return 16;
        // Let meals and pack use advance in the actual trial, then reload each possible response.
        for (int seconds : {0, 10, 30, 60, 120, 240, 480}) {
            Story base;
            if (letters.restore(base) != disk::Result::Loaded)
                return 17;
            base.step(seconds * Hz);
            for (const char* key : {"1", "2", "G", "X"}) {
                Story branch = base;
                desk::StoryDesk panel;
                panel.reset();
                if (!panel.key(branch,"0") || !panel.key(branch,"P") || !panel.key(branch,key))
                    return 18;
                if (branch.promise.general && !branch.promise.companion)
                    panel.key(branch,"2");
                if (branch.promise.pledge != ridgepromise::Pledge::None)
                    panel.key(branch,"Enter");
                const auto result = branch.promise.outcome;
                const auto bytes = branch.save();
                Story loaded;
                if (bytes.empty() || !loaded.load(bytes) || loaded.save() != bytes)
                    return 19;
                if (key[0] == 'X') {
                    if (result != ridgepromise::Outcome::Declined || branch.support != base.support)
                        return 20;
                } else if (seconds == 480) {
                    if (base.pack.food || branch.promise.attempts != 1 || branch.promise.companion ||
                        branch.support != base.support || branch.town.funds != base.town.funds)
                        return 21;
                } else if (result != ridgepromise::Outcome::Delivered || branch.ridgeBook.trades != 1 ||
                           branch.promise.supportAward != 4) {
                    return 22;
                }
            }
        }
        for (const char *choice : {"1", "2", "G", "X"})
            if (!throughHarvest(letters, choice))
                return 23;
        std::puts("PASS September. All four responses survived the farm, four council months and grain deliveries.");
        if (argc >= 8 && !fifthWagon(letters, fs::path(argv[7])))
            return 24;
        if (argc == 9) {
            Trial winter{fs::path(argv[8])};
            disk::StoryJournal<Trial> food(winter);
            Story lateCart;
            desk::StoryDesk winterBook;
            if (!desk::wintertest::readWinter(food, lateCart, winterBook))
                return 25;
            for (int wait : {0, 10, 60}) {
                Story september, missed;
                desk::StoryDesk earlyMenu, lateMenu;
                earlyMenu.reset();
                lateMenu.reset();
                if (food.restore(september, true) != disk::Result::Previous ||
                    food.restore(missed) != disk::Result::Loaded)
                    return 26;
                september.step(wait * Hz);
                missed.step(wait * Hz);
                if (!desk::wintertest::agenda(september, earlyMenu) ||
                    !desk::wintertest::runCart(september, earlyMenu, true) ||
                    !desk::wintertest::redeem(missed, lateMenu))
                    return 27;
            }
            if (!nextHarvest())
                return 28;
            std::puts("PASS November shortfall, reseeding and September 1776 recovery with monthly reloads.");
            std::puts("PASS Winter. Both saves at three delays, timely and late receipts.");
        }
        std::printf("PASS Second Visit. Both saves and delayed pledge delivered. Loyalty %d, support %d.\n",
                    late.find(1)->loyalty,late.support);
    }
}
