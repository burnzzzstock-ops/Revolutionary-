// Included inside Story after OrdersJournal.
bool ridgeArrived() const { return orchardeconomy::arrived(*this); }
std::string ridgeProblem(int option) const {
    if (occupied())
        return "Recover Alder Brook before exchanging supplies.";
    if (defense == Defense::Approaching)
        return "Finish the crossing encounter first.";
    if (!ridgeBook.active())
        return "Load four boards and twelve funds at Alder Brook first.";
    if (!ridgeBook.visited || !ridgeArrived())
        return "Assemble the company at Orchard Ridge and meet Hannah Vale.";
    if (ridgeBook.choice)
        return "The arrival agreement is already recorded.";
    if (option < 1 || option > 3)
        return "Choose households, road repair or surplus.";
    const int food = option == 1 ? 6 : option == 2 ? 4 : 2;
    if (option == 2 && (ridgeBook.repair >= 0 || ridgeBook.timber < 2))
        return "The road work has already started or needs two local boards.";
    if (pack.food < food)
        return "The company pack lacks food for this agreement.";
    if (ridgeBook.food > 24 - food)
        return "The Orchard food store is full.";
    if (option == 3 && (ridgeBook.timber < 8 || ridgeBook.funds < 6))
        return "Wait for the Orchard store to earn its return load.";
    return {};
}
bool prepareRidge() {
    if (ridgeBook.active() || occupied() || defense == Defense::Approaching ||
        !milltrade::assembled(*this, milltrade::HomeSquare) || town.timber < 4 || town.funds < 12) {
        message = "At Alder Brook, load four boards and twelve funds for Orchard Ridge.";
        return false;
    }
    town.timber -= 4;
    town.funds -= 12;
    ridgeBook.started = ridgeBook.lastTick = ticks;
    ridgeBook.importTimber = 4;
    ridgeBook.importFunds = 12;
    syncWar();
    message = "Orchard supplies loaded. Provision the company pack before leaving.";
    return true;
}
bool visitRidge() {
    if (!ridgeBook.active() || ridgeBook.visited || pack.food < 2 || occupied() ||
        defense == Defense::Approaching || !ridgeArrived())
        return false;
    if (!ridgeClosed && !setRidgeClosed(true))
        return false;
    ridgeBook.visited = true;
    message = "Hannah Vale reports a washout behind the company. Decide how to help the two households.";
    return true;
}
bool chooseRidge(int option) {
    const auto why = ridgeProblem(option);
    if (!why.empty()) {
        message = why;
        return false;
    }
    auto &s = ridgeBook;
    const int food = option == 1 ? 6 : option == 2 ? 4 : 2, fee = option == 1 ? 4 : option == 2 ? 8 : 12;
    s.choice = option;
    pack.food -= food;
    s.packFood += food;
    s.food += food;
    s.importFunds -= fee;
    s.spentFunds += fee;
    if (option == 1)
        support = std::min(100, support + 2);
    if (option == 2) {
        s.importTimber -= 2;
        s.spentTimber += 2;
        s.repair = 0;
        s.timber -= 2;
    }
    if (option == 3) {
        s.timber -= 8;
        s.funds -= 6;
        s.exportTimber += 8;
        s.exportFunds += 6;
    }
    syncWar();
    message = option == 2 ? "Amos and Esther left their work to mend the road."
                          : "Agreement recorded. Ask Amos and Esther to repair the return road.";
    return true;
}
bool repairRidge() {
    if (!ridgeArrived() || !ridgeBook.choice || ridgeBook.timber < 2 || ridgeBook.repair != -1 ||
        occupied() || defense == Defense::Approaching)
        return false;
    ridgeBook.repair = 0;
    ridgeBook.timber -= 2;
    message = "The Reeds are walking to the washout. Timber production waits for their return.";
    return true;
}
bool tradeRidge() {
    auto &s = ridgeBook;
    if (!s.choice || !ridgeArrived() || occupied() || defense == Defense::Approaching || pack.food < 4 ||
        s.food > 20 || s.timber < 4 + (s.repair < 0 ? 2 : 0) || s.funds < 2 || s.trades >= 1000000 ||
        (s.lastTrade >= 0 && s.elapsed - s.lastTrade < orchardeconomy::Interval)) {
        message = "Exchange needs four pack food, room in Orchard stores, four local boards and two funds. "
                  "Allow two minutes between loads.";
        return false;
    }
    pack.food -= 4;
    s.packFood += 4;
    s.food += 4;
    s.timber -= 4;
    s.funds -= 2;
    s.exportTimber += 4;
    s.exportFunds += 2;
    ++s.trades;
    s.lastTrade = s.elapsed;
    message = "Four food delivered. Four boards and two funds are carried home by the company.";
    return true;
}
bool unloadRidge() {
    auto &s = ridgeBook;
    if (!s.choice || occupied() || !milltrade::assembled(*this, milltrade::HomeSquare) ||
        (s.unloaded && !s.exportTimber && !s.exportFunds))
        return false;
    const int boards = s.exportTimber + (s.unloaded ? 0 : s.importTimber),
              money = s.exportFunds + (s.unloaded ? 0 : s.importFunds);
    if (town.timber > 1000000000 - boards || town.funds > 1000000000 - money)
        return false;
    town.timber += boards;
    town.funds += money;
    s.returnedTimber += s.exportTimber;
    s.returnedFunds += s.exportFunds;
    s.exportTimber = s.exportFunds = 0;
    s.unloaded = true;
    syncWar();
    message = "Orchard cargo received once into Alder Brook stores.";
    return true;
}
std::string ridgeStatus() const {
    const auto &s = ridgeBook;
    if (!s.active())
        return "Load the Orchard manifest at Alder Brook, then follow the northern road.";
    if (!s.visited)
        return "The manifest is aboard. Bring the company to Orchard Ridge.";
    if (!s.choice)
        return "Hannah awaits the arrival agreement. The washout blocks the return road.";
    if (s.repair < 0)
        return "Ask the Reeds to repair the road. Their timber work will stop while they are away.";
    if (s.repair < orchardeconomy::Journey)
        return "Amos and Esther are walking to the washout.";
    if (s.repair < orchardeconomy::OpenAt)
        return "The Reeds are repairing the road.";
    if (s.repair < orchardeconomy::Duration)
        return "The road is open. The Reeds are walking back to work.";
    if (s.food == 0)
        return "Orchard households lack food. Bring company provisions for exchange.";
    return "The road is open. Orchard produces while fed and accepts another load every two minutes.";
}
void tickRidge() {
    auto &s = ridgeBook;
    if (!s.active())
        return;
    s.lastTick = ticks;
    if (!s.visited && ridgeArrived())
        visitRidge();
    if (!s.visited || occupied() || defense == Defense::Approaching)
        return;
    ++s.elapsed;
    const bool away = orchardeconomy::busy(s);
    if (away) {
        ++s.repair;
        if (s.repair == orchardeconomy::OpenAt) {
            setRidgeClosed(false);
            message = "The Orchard return road is open. Amos and Esther are coming home.";
        }
    }
    if (s.elapsed % (60 * Hz) == 0) {
        if (s.food) {
            --s.food;
            ++s.eaten;
        } else
            ++s.hungry;
    }
    if (s.food && s.elapsed % (20 * Hz) == 0 && !away && s.timber < 24) {
        ++s.timber;
        ++s.madeTimber;
    }
    if (s.food && s.elapsed % (30 * Hz) == 0 && s.funds < 24) {
        ++s.funds;
        ++s.madeFunds;
    }
}
static constexpr const char *OrchardTag = "ALDER7 ORCHARD-1\n";
static disk::Status splitRidge(const std::string &body, std::string &ledger, std::string &inner) {
    using disk::Status;
    const size_t start = std::char_traits<char>::length(OrchardTag);
    if (body.compare(0, start, OrchardTag))
        return Status::Unsupported;
    const auto end = body.find('\n', start);
    if (end == std::string::npos || end - start > 5)
        return Status::Invalid;
    size_t count = 0;
    std::istringstream in(body.substr(start, end - start));
    if (!(in >> count) || !count || count > 2048 || count >= body.size() - end - 1 ||
        body.substr(start, end - start) != std::to_string(count))
        return Status::Invalid;
    ledger = body.substr(end + 1, count);
    if (ledger.compare(0, 8, "ORCHARD "))
        return Status::Invalid;
    if (ledger.compare(0, 10, "ORCHARD 1 "))
        return Status::Unsupported;
    const auto nested = disk::unpack(body.substr(end + 1 + count));
    if (nested.status != Status::Valid)
        return nested.status;
    if (nested.generation != 1)
        return Status::Invalid;
    if (nested.body.compare(0, 5, "ALDER") || nested.body.size() < 7)
        return Status::Invalid;
    if (nested.body[5] == '7')
        return Status::Invalid;
    if (nested.body[5] < '1' || nested.body[5] > '6' || nested.body[6] != ' ')
        return Status::Unsupported;
    inner = nested.body;
    return Status::Valid;
}
std::string saveRidge() const {
    if (!orchardeconomy::valid(ridgeBook, *this))
        return {};
    const auto native = saveOrders();
    if (native.empty() || !ridgeBook.active())
        return native;
    const auto book = orchardeconomy::encode(ridgeBook);
    return disk::pack(1, OrchardTag + std::to_string(book.size()) + "\n" + book + native);
}
bool loadRidge(const std::string &data) {
    const auto record = disk::unpack(data);
    if (record.status != disk::Status::Valid || record.generation != 1)
        return false;
    if (record.body.compare(0, 7, "ALDER7 ")) {
        Story next;
        if (!next.loadOrders(data))
            return false;
        *this = std::move(next);
        return true;
    }
    Story next;
    std::string book, inner;
    if (splitRidge(record.body, book, inner) != disk::Status::Valid ||
        !next.loadOrders(disk::pack(1, inner)) || !orchardeconomy::decode(book, next.ridgeBook, next) ||
        !next.ridgeBook.active() || next.saveRidge() != data)
        return false;
    next.message = "Orchard households, road works and carried cargo restored.";
    *this = std::move(next);
    return true;
}
