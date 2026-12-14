// Included inside Story after FarmJournal.
bool ordersBusy() const { return harvestcontract::busy(contracts) || (contracts.active() && farm.cart); }
std::string ordersProblem(harvestcontract::Priority p, int leaderId = 0) const {
    using namespace harvestcontract;
    if (int(p) < 0 || int(p) > 3)
        return "Choose a standing priority.";
    if (p == Priority::Off)
        return {};
    if (occupied())
        return "Recover Alder Brook before issuing freight orders.";
    if (defense == Defense::Approaching)
        return "Finish the crossing encounter before changing freight orders.";
    if (farm.stage != 2 || !millBook.active())
        return "Finish the Mill Hollow farm and open its trade account first.";
    if (p == Priority::Independent) {
        const int id = leaderId ? leaderId : contracts.leader;
        const auto *person = find(id);
        if (!person || !person->force || person->health <= 0)
            return "Choose a living independent commander.";
        const auto *f = forceOf(*this, person->force);
        if (!f || f->strategy.leader != id)
            return "Choose the current independent commander.";
        if (person->loyalty < generals::Trust)
            return "That commander needs 60 loyalty before accepting a standing offer.";
    }
    return {};
}
bool setOrders(harvestcontract::Priority p, int leaderId = 0) {
    const auto why = ordersProblem(p, leaderId);
    if (!why.empty()) {
        message = why;
        return false;
    }
    if (p == harvestcontract::Priority::Off && !contracts.active())
        return true;
    Story next = *this;
    if (!next.contracts.active() && !harvestcontract::start(next.contracts, next))
        return false;
    const bool released = p != harvestcontract::Priority::Off && next.farm.crew == 3;
    if (released && !regionalfarm::assign(next.farm, 2))
        return false;
    if (p == harvestcontract::Priority::Independent &&
        !harvestcontract::bind(next.contracts, next, leaderId ? leaderId : next.contracts.leader))
        return false;
    next.contracts.priority = p;
    if (!harvestcontract::valid(next.contracts, next))
        return false;
    next.message = p == harvestcontract::Priority::Off
                       ? "Standing orders off. Thomas will finish his current journey."
                   : released ? "Thomas left the third farm seat to carry freight. Eight food stays at "
                                "Mill Hollow before surplus leaves."
                              : "Standing orders recorded. Thomas will carry available grain "
                                "automatically, keeping eight food at Mill Hollow.";
    *this = std::move(next);
    return true;
}
bool assignFarm(int count) {
    if (occupied() || defense == Defense::Approaching)
        return false;
    if (count > 2 && (harvestcontract::reserved(contracts) || ordersBusy())) {
        message = "Thomas is reserved for standing freight. Turn orders off and let him finish first.";
        return false;
    }
    return regionalfarm::assign(farm, count);
}
bool haulFarm() {
    if (harvestcontract::reserved(contracts) || ordersBusy()) {
        message = "Thomas is operating standing freight. Turn orders off and let him return first.";
        return false;
    }
    return regionalfarm::haulHarvest(farm, *this, occupied());
}
int collectFarm(int amount = 12) {
    if (harvestcontract::reserved(contracts) || ordersBusy()) {
        message = "The available grain is committed to standing freight. Turn orders off to collect it "
                  "personally.";
        return 0;
    }
    return regionalfarm::collect(farm, *this, amount, occupied());
}
std::string ordersStatus() const {
    using namespace harvestcontract;
    if (!contracts.active())
        return "Standing orders are off. Manual harvest transport remains available.";
    if (unsafe(*this))
        return "The road is unsafe. Existing grain and paid freight are held.";
    if (contracts.fieldApproach)
        return "Thomas is taking the empty cart to the field.";
    if (farm.cart)
        return "Thomas is bringing harvested grain into the Mill depot.";
    for (const auto &r : contracts.receipts)
        if (harvestcontract::pending(r) || r.remaining) {
            if (r.status == Status::Returning)
                return "The offer was refused. Thomas is returning its surviving grain.";
            if (r.status == Status::Delivered)
                return "Delivery recorded once. Thomas is returning with the empty cart.";
            if (!r.remaining)
                return "The load is waiting for its named receiver.";
            return "Thomas is carrying " + std::to_string(payload(r)) +
                   " food. Journey provisions and fare are already paid.";
        }
    if (contracts.priority == Priority::Off)
        return "Standing orders off. Thomas is available.";
    if (contracts.refused)
        return "The general's offer is suspended after refusal. Surplus can still go home.";
    if (town.funds < Fare)
        return "Freight waits for two funds in the home treasury.";
    if (!farm.bin && !farm.depot)
        return "Standing orders await the next real harvest.";
    return "Eight food is reserved for Mill households. Available surplus follows the standing priority.";
}
static constexpr const char *OrdersTag = "ALDER6 HARVEST-CONTRACTS-1\n";
static disk::Status splitOrders(const std::string &body, std::string &ledger, std::string &inner) {
    using disk::Status;
    const size_t start = std::char_traits<char>::length(OrdersTag);
    if (body.compare(0, start, OrdersTag))
        return Status::Unsupported;
    const auto eol = body.find('\n', start);
    if (eol == std::string::npos || eol - start > 6)
        return Status::Invalid;
    size_t count = 0;
    std::istringstream in(body.substr(start, eol - start));
    if (!(in >> count) || !count || count > 24000 || count >= body.size() - eol - 1 ||
        body.substr(start, eol - start) != std::to_string(count))
        return Status::Invalid;
    ledger = body.substr(eol + 1, count);
    if (ledger.compare(0, 17, "HARVEST-CONTRACT "))
        return Status::Invalid;
    if (ledger.compare(0, 19, "HARVEST-CONTRACT 2 "))
        return Status::Unsupported;
    const auto nested = disk::unpack(body.substr(eol + 1 + count));
    if (nested.status != Status::Valid)
        return nested.status;
    if (nested.generation != 1)
        return Status::Unsupported;
    if (nested.body.compare(0, 7, "ALDER5 "))
        return !nested.body.compare(0, 7, "ALDER6 ") ? Status::Invalid : Status::Unsupported;
    inner = nested.body;
    return Status::Valid;
}
bool validOrders() const {
    return harvestcontract::valid(contracts, *this) && (!contracts.active() || contracts.lastTick == ticks);
}
std::string saveOrders() const {
    if (!validOrders())
        return {};
    const auto native = saveFarm();
    if (!contracts.active() || native.empty())
        return native;
    const auto book = harvestcontract::encode(contracts);
    if (book.empty() || book.size() > 24000)
        return {};
    return disk::pack(1, OrdersTag + std::to_string(book.size()) + "\n" + book + native);
}
bool loadOrders(const std::string &data) {
    const auto record = disk::unpack(data);
    if (record.status != disk::Status::Valid || record.generation != 1)
        return false;
    if (record.body.compare(0, 7, "ALDER6 "))
        return loadFarm(data);
    Story next;
    std::string book, inner;
    if (splitOrders(record.body, book, inner) != disk::Status::Valid ||
        !next.loadFarm(disk::pack(1, inner)) || !harvestcontract::decode(book, next.contracts, next) ||
        !next.contracts.active() || next.saveOrders() != data)
        return false;
    next.message = "Standing freight and every carried load restored.";
    *this = std::move(next);
    return true;
}
