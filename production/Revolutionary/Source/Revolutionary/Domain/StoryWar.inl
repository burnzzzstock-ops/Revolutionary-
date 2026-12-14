// Included within Story. The host declares warFraction immediately before this file.
war::Campaign war{};
int warLastSupport = 0;
Defense warLastDefense = Defense::Quiet;

bool warActive() const { return war.lastEncounter > 0; }
bool canBeginWar() const {
    return !warActive() && page == 6 && !occupied() &&
           (defense == Defense::Won || defense == Defense::Lost);
}
std::string warProblem() const {
    if (!warActive())
        return "Finish the six petitions and open the wider war.";
    if (war.outcome != war::Outcome::Ongoing)
        return "The war has ended. The result is recorded.";
    if (occupied())
        return "Recover Alder Brook before settling the next regional month.";
    if (defense == Defense::Approaching)
        return "Finish the live crossing encounter first.";
    return {};
}
// References only. The actual native roster and service history remain authoritative.
bool warRoster(std::vector<int> &personal, std::vector<war::Company> &independent) const {
    for (const auto &p : people)
        if (company::personal(p))
            personal.push_back(p.id);
    for (const auto &force : forces) {
        int living = 0, health = 0;
        for (const auto &p : people)
            if (p.force == force.strategy.force && p.health > 0) {
                ++living;
                health += p.health;
            }
        if (!living)
            continue;
        const auto *commander = find(force.strategy.leader);
        if (!commander || commander->force != force.strategy.force)
            return false;
        war::Company record{commander->id, 0, living, commander->loyalty, 70, -1, force.strategy.lastSerial,
                            true};
        for (const auto &old : war.companies) {
            const auto *previous = find(old.commander);
            if (previous && previous->force == force.strategy.force) {
                record = old;
                break;
            }
        }
        const bool changed = record.commander != commander->id;
        record.commander = commander->id;
        record.people = living;
        record.loyalty = commander->loyalty;
        record.requestSerial = std::max(record.requestSerial, force.strategy.lastSerial);
        record.readiness = commander->health > 0 ? std::min(record.readiness, health / living) : 0;
        if (changed)
            record.request = -1;
        independent.push_back(record);
    }
    return true;
}
bool validWar() const {
    if (!warActive()) {
        if (war.home || war.month || war.seconds || war.goodMonths || war.badMonths || war.lastShipment ||
            war.outcome != war::Outcome::Ongoing || !war.legacyBoundary.empty() ||
            !war.personalIds.empty() || !war.companies.empty() || !war.shipments.empty() ||
            warLastSupport || warLastDefense != Defense::Quiet || warFraction)
            return false;
        const war::Campaign seed;
        for (int i = 0; i < war::RegionCount; ++i) {
            const auto &a = war.regions[i];
            const auto &b = seed.regions[i];
            if (a.stores.food != b.stores.food || a.stores.timber != b.stores.timber ||
                a.stores.funds != b.stores.funds || a.support != b.support || a.control != b.control ||
                a.farms != b.farms || a.yards != b.yards || a.houses != b.houses || a.policy != b.policy ||
                a.occupied != b.occupied)
                return false;
        }
        return true;
    }
    if (page != 6 || war.home != 0 || !war.legacyBoundary.empty() || !war.valid() ||
        war.lastEncounter > ticks + 1 || war.regions[0].policy == war::Policy::Investment ||
        warLastSupport != support || warLastDefense != defense || warFraction < 0 || warFraction >= Hz ||
        (war.outcome != war::Outcome::Ongoing && warFraction != 0))
        return false;
    std::vector<int> personal;
    std::vector<war::Company> independent;
    if (!warRoster(personal, independent) || personal != war.personalIds ||
        independent.size() != war.companies.size())
        return false;
    for (size_t i = 0; i < independent.size(); ++i) {
        const auto &a = independent[i];
        const auto &b = war.companies[i];
        if (a.commander != b.commander || a.people != b.people || a.loyalty != b.loyalty ||
            a.requestSerial != b.requestSerial || a.readiness != b.readiness || a.request != b.request)
            return false;
    }
    return true;
}
void syncWar() {
    if (!warActive())
        return;
    std::vector<int> personal;
    std::vector<war::Company> independent;
    if (!warRoster(personal, independent))
        return;
    war.personalIds = std::move(personal);
    war.companies = std::move(independent);
    if (war.outcome == war::Outcome::Ongoing) {
        war.regions[0].support = std::clamp(war.regions[0].support + support - warLastSupport, 0, 100);
        if (defense != warLastDefense && (defense == Defense::Won || defense == Defense::Lost))
            war.encounter(war.lastEncounter + 1, 0, defense == Defense::Won);
    }
    warLastSupport = support;
    warLastDefense = defense;
    if (war.outcome != war::Outcome::Ongoing)
        warFraction = 0;
}
bool beginWar() {
    if (!canBeginWar()) {
        message = "Finish the chapter and settle the crossing before opening the wider war.";
        return false;
    }
    war::Campaign next;
    std::vector<int> personal;
    std::vector<war::Company> independent;
    if (!warRoster(personal, independent))
        return false;
    next.personalIds = std::move(personal);
    next.companies = std::move(independent);
    next.regions[0].stores = {};
    next.regions[0].support = support;
    if (!next.encounter(1, 0, defense == Defense::Won) || !next.valid())
        return false;
    war = std::move(next);
    warLastSupport = support;
    warLastDefense = defense;
    warFraction = 0;
    message = "The War Council opens. Village stores and independent people now support seven regions.";
    return true;
}
bool warPolicy(int region, war::Policy policy) {
    syncWar();
    const auto problem = warProblem();
    if (!problem.empty()) {
        message = problem;
        return false;
    }
    if (!war.setPolicy(region, policy)) {
        message = region == 0 && policy == war::Policy::Investment
                      ? "Build Alder Brook's farms and yards in the village. Regional investment applies "
                        "elsewhere."
                      : "Choose a valid regional policy.";
        return false;
    }
    message = std::string(war::RegionNames[region]) + " will follow the new civilian policy.";
    return true;
}
bool warSend(int region, war::Stock amount) {
    syncWar();
    const auto problem = warProblem();
    if (!problem.empty()) {
        message = problem;
        return false;
    }
    war::Campaign next = war;
    war::Stock actual{town.food, town.timber, town.funds};
    if (!next.send(actual, region, amount, next.lastShipment + 1)) {
        message = "The consignment needs available food, timber and funds in the village store.";
        return false;
    }
    town.food = actual.food;
    town.timber = actual.timber;
    town.funds = actual.funds;
    war = std::move(next);
    message = blocked ? "Goods reserved. The closed road holds the consignment at Alder Brook."
                      : "Goods reserved for the regional consignment. They arrive after the journey.";
    return true;
}
bool warPetition(int commander, int region) {
    syncWar();
    const auto problem = warProblem();
    if (!problem.empty()) {
        message = problem;
        return false;
    }
    const auto *person = find(commander);
    if (!person || !person->force || person->health <= 0) {
        message = "Choose a living independent commander.";
        return false;
    }
    for (const auto &force : war.companies)
        if (force.commander == commander) {
            const bool accepted = war.petition(commander, region, force.requestSerial + 1);
            message =
                accepted
                    ? person->name +
                          " will consider supporting that region. The company remains independent."
                    : person->name + " must put their own people first. Trust or readiness is too low.";
            return accepted;
        }
    message = "That person does not lead an independent company.";
    return false;
}
// Stage calendar and crop together. No native work, meals or cart travel
// are repeated by a council jump or by the journal decoder.
bool advanceRegional(int seconds) {
    if(!farm.active() || war.seconds+seconds<war::MonthSeconds)
        return war.advance(seconds,false,blocked);
    auto next=war;
    auto crop=farm;
    if(farm.month!=war.month || !next.advance(seconds,false,blocked) ||
       !regionalfarm::season(crop,millBook,next.month))return false;
    farm=std::move(crop);
    war=std::move(next);
    winter::settle(*this);
    return true;
}
void warFeedback() {
    // Regional provisions can raise readiness above the health of the
    // actual people in service. Reconcile before exposing the new month.
    syncWar();
    if (war.outcome == war::Outcome::Independence)
        message = "Independence. Your village and its allies sustained the Revolution.";
    else if (war.outcome == war::Outcome::CrownVictory)
        message = "The Crown prevails. The council records the cost to your people.";
    else
        message = "Regional month settled. " + std::to_string(war.report.delivered) +
                  " consignments arrived. " + std::to_string(war.report.shortage) +
                  " food was missing. The village clock resumes when the book closes.";
    if (war.outcome != war::Outcome::Ongoing)
        warFraction = 0;
}
bool warMonth() {
    syncWar();
    const auto problem = warProblem();
    if (!problem.empty()) {
        message = problem;
        return false;
    }
    if (!advanceRegional(int(war::MonthSeconds - war.seconds)))
        return false;
    warFraction = 0;
    warFeedback();
    return true;
}
// False at an unsafe month boundary is atomic; the host retains its clock fraction.
bool warAdvanceSeconds(int seconds) {
    if (seconds < 0 || seconds > war::MonthSeconds)
        return false;
    if (!warActive() || war.outcome != war::Outcome::Ongoing || paused)
        return true;
    if (war.seconds + seconds >= war::MonthSeconds && (occupied() || defense == Defense::Approaching))
        return false;
    const int before = war.month;
    if (war.seconds + seconds >= war::MonthSeconds)
        syncWar();
    if (!advanceRegional(seconds))
        return false;
    if (war.month != before)
        warFeedback();
    return true;
}
