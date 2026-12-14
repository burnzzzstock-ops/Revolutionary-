// Included inside rev in Village.cpp. Care uses the existing resident paths and
// reserves two existing register entries immediately before Jonas's away slot.
bool Village::careBusy(int id) const {
    return care.reserved() && (id==care.worker || id==care.relative);
}
std::string Village::careRequestProblem(int id) const {
    if(care.phase!=care::Phase::None)return "This household request is already recorded.";
    const auto* person=resident(id);
    if(!person || person->member || !residentWorking(id))return "Choose a household member who has arrived at work.";
    if(defense==Defense::Approaching)return "Wait until the crossing defense ends.";
    for(int other:household(person->home)) {
        const auto* relative=resident(other);
        if(other!=id && !relative->member && relative->age>=18 && workerLot(other)<0 &&
           relative->journeyElapsed==relative->journeyDuration &&
           std::find(laborOrder.begin(),laborOrder.begin()+workers(),other)!=laborOrder.begin()+workers())return {};
    }
    return "A relative must be at home and free from other duties.";
}
int Village::careRequestCandidate() const {
    for(const auto& r:residents)if(careRequestProblem(r.id).empty())return r.id;
    return 0;
}
bool Village::requestCare(int id) {
    if(!id)id=careRequestCandidate();
    if(!careRequestProblem(id).empty())return false;
    care.phase=care::Phase::Requested;care.worker=id;care.started=ticks;
    care.lot=care.returnLot=workerLot(id);care.target=staffingTarget(care.lot);
    for(int other:household(resident(id)->home)) {
        const auto* r=resident(other);
        if(other!=id && !r->member && workerLot(other)<0 && r->journeyElapsed==r->journeyDuration &&
           std::find(laborOrder.begin(),laborOrder.begin()+workers(),other)!=laborOrder.begin()+workers()) {
            care.relative=other;break;
        }
    }
    message=civilianName(id)+" asks to care for "+civilianName(care.relative)+" at home.";
    return true;
}
int Village::careCoverCandidate() const {
    for(const auto& r:residents)if(r.id!=care.worker && r.id!=care.relative && !r.member && r.age>=18 &&
        workerLot(r.id)<0 && r.journeyElapsed==r.journeyDuration &&
        std::find(laborOrder.begin(),laborOrder.begin()+workers(),r.id)!=laborOrder.begin()+workers())return r.id;
    return 0;
}
std::string Village::careProblem(care::Choice choice) const {
    if(care.phase!=care::Phase::Requested)return "This request has already been decided.";
    if(choice!=care::Choice::Home && choice!=care::Choice::Cover && choice!=care::Choice::Refuse)return "Choose one of the three replies.";
    if(choice==care::Choice::Refuse)return {};
    if(defense==Defense::Approaching)return "Wait until the crossing defense ends.";
    const auto* person=resident(care.worker);const auto* relative=resident(care.relative);
    if(!person || person->member || !residentWorking(care.worker))return "The requested worker is no longer at work.";
    if(!relative || relative->member || workerLot(care.relative)>=0 || relative->journeyElapsed<relative->journeyDuration ||
        std::find(laborOrder.begin(),laborOrder.begin()+workers(),care.relative)==laborOrder.begin()+workers())
        return "The relative is no longer available at home.";
    if(town.food<care::Food)return "Home care needs 2 food from the village.";
    if(choice==care::Choice::Cover && !careCoverCandidate())return "No registered adult is free to cover the shift.";
    if(choice==care::Choice::Cover && town.funds<care::Funds)return "Paid cover needs 8 village funds.";
    return {};
}
void Village::careMemory(int id,const std::string& event) {
    for(auto& r:residents)if(r.id==id) {
        r.history.push_back(event);if(r.history.size()>32)r.history.erase(r.history.begin()+1);
        if(r.member)company::recordEvent(people[r.member-1],event);
    }
}
bool Village::releaseResidentWork(int id) {
    const int lot=workerLot(id);if(lot<0)return false;
    const int start=jobsBefore(*this,lot),assigned=workers()-idleWorkers();
    auto first=laborOrder.begin();auto found=std::find(first+start,first+start+handsAt(lot),id);
    if(found==first+start+handsAt(lot))return false;
    std::rotate(found,found+1,first+assigned);buildings[lot].target=staffingTarget(lot)-1;
    return true;
}
bool Village::chooseCare(care::Choice choice) {
    if(!careProblem(choice).empty())return false;
    Village next=*this;auto& state=next.care;
    state.choice=int(choice);state.decided=ticks;
    if(choice==care::Choice::Refuse) {
        state.phase=care::Phase::Refused;state.resolved=ticks;
        next.support=std::max(0,next.support-3);
        next.careMemory(state.worker,"The village refused my request to go home. The family remembered.");
        next.careMemory(state.relative,"Our request for family help was refused.");
        next.message="The shift continues. The household loses confidence in the village.";
        *this=std::move(next);return true;
    }
    state.lot=state.returnLot=next.workerLot(state.worker);state.target=next.staffingTarget(state.lot);
    state.cover=choice==care::Choice::Cover?next.careCoverCandidate():0;
    if(!economy::spend(next.town,{care::Food,0,state.cover?care::Funds:0,0,0}) || !next.releaseResidentWork(state.worker))return false;
    const int end=int(next.laborOrder.size())-(company::unavailableLocals(next)-24)-int(next.shift.away());
    for(int id:{state.worker,state.relative}) {
        auto first=next.laborOrder.begin();const auto found=std::find(first,first+end,id);
        if(found==first+end)return false;
        std::rotate(found,found+1,first+end);
    }
    state.phase=care::Phase::WalkingHome;state.remaining=care::HomeTicks;
    if(!next.refreshJourneys())return false;
    if(state.cover && !next.assignResident(state.cover,state.lot))return false;
    next.careMemory(state.worker,"Granted time to care for "+next.civilianName(state.relative)+". Two food supplied.");
    next.careMemory(state.relative,next.civilianName(state.worker)+" is coming home to help me.");
    if(state.cover)next.careMemory(state.cover,"Accepted a paid shift for "+next.civilianName(state.worker)+".");
    next.message=next.civilianName(state.worker)+" leaves work for home.";
    if(!next.validCare())return false;
    *this=std::move(next);return true;
}
bool Village::returnCare(bool evacuated) {
    if(!care.reserved())return false;
    Village next=*this;auto& state=next.care;
    const int end=int(next.laborOrder.size())-(company::unavailableLocals(next)-24)-int(next.shift.away());
    const int assigned=next.workers()-next.idleWorkers();
    if(end<2 || next.laborOrder[end-2]!=state.worker || next.laborOrder[end-1]!=state.relative)return false;
    auto first=next.laborOrder.begin();std::rotate(first+assigned,first+end-2,first+end);
    state.phase=evacuated?care::Phase::Evacuated:care::Phase::Returning;state.remaining=0;
    if(evacuated)state.resolved=ticks;
    if(!evacuated && state.cover && next.workerLot(state.cover)==state.lot)
        if(!next.releaseResidentWork(state.cover))return false;
    const bool room=state.returnLot>=0 && state.returnLot<int(next.buildings.size()) &&
        next.handsAt(state.returnLot)<economy::plan(next.buildings[state.returnLot].kind).jobs;
    const bool unchanged=state.returnLot!=state.lot || next.staffingTarget(state.lot)>=state.target-1;
    if(!evacuated && room && unchanged && next.workerLot(state.worker)!=state.returnLot)
        if(!next.assignResident(state.worker,state.returnLot))return false;
    if(!next.refreshJourneys())return false;
    next.careMemory(state.relative,evacuated?"The village evacuation ended home care.":"My relative completed the time at home. I am available again.");
    next.careMemory(state.worker,evacuated?"Home care ended when the village evacuated.":
        next.workerLot(state.worker)>=0?"Home care finished. Walking back to a village shift.":"Home care finished. My former place is unavailable; I return to the reserve.");
    *this=std::move(next);return true;
}
void Village::advanceCare() {
    if(care.phase==care::Phase::WalkingHome) {
        const auto* r=resident(care.worker);
        if(r && r->journeyElapsed==r->journeyDuration)care.phase=care::Phase::AtHome;
    } else if(care.phase==care::Phase::AtHome) {
        if(care.remaining>1)--care.remaining;
        else returnCare(false);
    } else if(care.phase==care::Phase::Returning) {
        const auto* r=resident(care.worker);
        if(r && (r->member || r->journeyElapsed==r->journeyDuration)) {
            care.phase=care::Phase::Complete;care.resolved=ticks;
            support=std::min(100,support+3);
            careMemory(care.worker,"The call home is settled. The village kept its promise.");
            message=civilianName(care.worker)+" has returned. Household confidence improves.";
        }
    }
}
void Village::evacuateCare() {
    if(!care.active())return;
    if(care.reserved()){returnCare(true);return;}
    care.phase=care::Phase::Evacuated;care.remaining=0;care.resolved=ticks;
    careMemory(care.worker,"The household request closed during the village evacuation.");
}
std::string Village::careStatus() const {
    switch(care.phase) {
    case care::Phase::None:return "No household request opened.";
    case care::Phase::Requested:return "A relative needs help at home.";
    case care::Phase::WalkingHome:return "Walking home. The care shift starts on arrival.";
    case care::Phase::AtHome:return "Caring at home. "+std::to_string((care.remaining+Hz-1)/Hz)+" seconds remain.";
    case care::Phase::Returning:return "Home care finished. Returning to the village shift.";
    case care::Phase::Complete:return "Returned. The village kept its promise.";
    case care::Phase::Refused:return "Request refused. The household remembers.";
    case care::Phase::Evacuated:return "Closed during evacuation. No further care is owed.";
    }
    return {};
}
bool Village::validCare() const {
    const auto& c=care;
    if(c.phase==care::Phase::None)return !c.worker && !c.relative && !c.cover && c.lot==-1 && c.returnLot==-1 &&
        !c.target && !c.started && !c.decided && !c.remaining && !c.resolved && !c.choice;
    if(c.phase<care::Phase::Requested || c.phase>care::Phase::Evacuated || !resident(c.worker) || !resident(c.relative) ||
        c.worker==c.relative || resident(c.worker)->home!=resident(c.relative)->home ||
        (c.cover && (!resident(c.cover) || c.cover==c.worker || c.cover==c.relative)) ||
        c.lot<0 || c.lot>=int(buildings.size()) || c.returnLot<0 || c.returnLot>=int(buildings.size()) ||
        economy::plan(buildings[c.returnLot].kind).jobs<=0 || c.target<1 || c.target>economy::plan(buildings[c.lot].kind).jobs ||
        c.started<0 || c.started>ticks || c.decided<0 || c.decided>ticks || c.resolved<0 || c.resolved>ticks ||
        c.remaining<0 || c.remaining>care::HomeTicks || c.choice<0 || c.choice>3)return false;
    if(c.phase==care::Phase::Requested)return !c.decided && !c.resolved && !c.remaining && !c.choice && !c.cover;
    if(c.phase==care::Phase::Evacuated && !c.choice)return !c.decided && !c.remaining && !c.cover && c.resolved>=c.started;
    if(!c.choice || c.decided<c.started || (c.choice==2)!=(c.cover>0))return false;
    if(c.phase==care::Phase::Refused)return c.choice==3 && !c.remaining && c.resolved==c.decided;
    if(c.choice==3)return false;
    if(c.reserved()) {
        const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-int(shift.away());
        if(end<2 || end-2<workers() || laborOrder[end-2]!=c.worker || laborOrder[end-1]!=c.relative ||
            resident(c.worker)->member || resident(c.relative)->member || !c.remaining || c.resolved)return false;
        const auto* worker=resident(c.worker);const auto* relative=resident(c.relative);
        if(worker->journeyLot!=-1 || relative->journeyLot!=-1 || worker->journey.empty() || relative->journey.empty() ||
            relative->journeyElapsed!=relative->journeyDuration || worker->journeyElapsed>ticks-c.decided)return false;
        if(c.phase==care::Phase::WalkingHome && c.remaining!=care::HomeTicks)return false;
        if(c.phase==care::Phase::WalkingHome && worker->journeyElapsed>=worker->journeyDuration)return false;
        if(c.phase==care::Phase::AtHome && resident(c.worker)->journeyElapsed!=resident(c.worker)->journeyDuration)return false;
        if(c.phase==care::Phase::AtHome && care::HomeTicks-c.remaining>ticks-c.decided-worker->journeyDuration)return false;
        return true;
    }
    if(c.remaining)return false;
    if((c.phase==care::Phase::Returning || c.phase==care::Phase::Complete) && ticks-c.decided<care::HomeTicks)return false;
    if(c.phase==care::Phase::Complete && c.resolved-c.decided<care::HomeTicks)return false;
    return c.phase==care::Phase::Returning?!c.resolved:c.resolved>=c.decided;
}
