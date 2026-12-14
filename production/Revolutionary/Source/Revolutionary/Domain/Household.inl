// Persistent civilian profiles. Included inside namespace rev in Village.cpp.
const Resident* Village::resident(int id) const {
    for(const auto& r:residents)if(r.id==id)return &r;
    return nullptr;
}
std::vector<int> Village::household(int lot) const {
    std::vector<int> ids;
    for(const auto& r:residents)if(r.home==lot)ids.push_back(r.id);
    return ids;
}
int Village::workerLot(int id) const {
    for(int lot=0;lot<int(buildings.size());++lot)
        for(int seat=0;seat<handsAt(lot);++seat)if(workerAt(lot,seat)==id)return lot;
    return -1;
}
std::vector<int> Village::workPresence(int arrivalTicks) const {
    std::vector<int> counts;
    for(int lot=0;lot<int(buildings.size());++lot) {
        int present=0;
        for(int seat=0;seat<handsAt(lot);++seat) {
            const auto* r=resident(workerAt(lot,seat));
            if(!r || (!r->member && r->journeyLot==lot &&
                r->journeyElapsed+std::clamp(arrivalTicks,0,1)>=r->journeyDuration))++present;
        }
        counts.push_back(present);
    }
    return counts;
}
int Village::presentAt(int index) const {
    return index<0 || index>=int(buildings.size())?0:workPresence()[index];
}
int Village::enRouteAt(int index) const {return handsAt(index)-presentAt(index);}
economy::Report Village::workReport(bool occupied,economy::CartHelp help,int arrivalTicks) const {
    // Returning care hands can replace a paid cover just before this second's
    // production. Only that transition needs a full copy; ordinary arrival
    // forecasting still uses the lightweight one-tick presence calculation.
    if(arrivalTicks>0 && !occupied && defense!=Defense::Approaching &&
       care.phase==care::Phase::AtHome && care.remaining==1) {
        Village next=*this;++next.ticks;
        next.advanceResidents();next.advanceCare();
        return next.workReport(false,help,0);
    }
    Stock nextTown=town,nextPack=pack;auto fractions=carry;
    help.dependents=int(shift.away())+2*int(site.active())+2*int(care.reserved());
    const auto presence=workPresence(occupied || defense==Defense::Approaching?0:arrivalTicks);
    economy::Report report;
    economy::second(nextTown,nextPack,fractions,{workers(),0},count(),buildings,occupied,report,help,&presence);
    // The live occupied village freezes its stores. The escaped company eats
    // from its camp separately, at the same per-person rate.
    if(occupied) {report.civilianFood=0;report.food=0;report.townHungry=false;}
    return report;
}
int Village::productiveAt(int index) const {
    const auto report=workReport();
    return index<0 || index>=int(report.lots.size())?0:report.lots[index].productive;
}
bool Village::residentWorking(int id,bool occupied,economy::CartHelp help) const {
    const auto* r=resident(id);
    const int lot=workerLot(id);
    if(!r || r->member || lot<0 || r->journeyLot!=lot || r->journeyElapsed<r->journeyDuration)return false;
    const auto report=workReport(occupied,help);
    int rank=0;
    for(int seat=0;seat<handsAt(lot);++seat) {
        const int worker=workerAt(lot,seat);const auto* other=resident(worker);
        if(other && (other->member || other->journeyLot!=lot || other->journeyElapsed<other->journeyDuration))continue;
        if(worker==id)return rank<report.lots[lot].productive;
        ++rank;
    }
    return false;
}
Point Village::residentPosition(int id) const {
    const auto* r=resident(id);
    if(!r)return {};
    if(r->member) {const auto* p=find(r->member);return p?p->pos:Point{};}
    if(site.active())for(int seat=0;seat<2;++seat)if(site.crew[seat]==id)return home::crewPosition(site,seat);
    if(r->journey.empty())return cast::houseIdle(*this,r->home,0);
    if(!r->journeyDuration || r->journeyElapsed>=r->journeyDuration)return r->journey.back();
    double length=0;
    for(size_t i=1;i<r->journey.size();++i)length+=distance(r->journey[i-1],r->journey[i]);
    double remaining=length*r->journeyElapsed/r->journeyDuration;
    for(size_t i=1;i<r->journey.size();++i) {
        const Point a=r->journey[i-1],b=r->journey[i];const double leg=distance(a,b);
        if(remaining<=leg && leg>0) {
            const double f=remaining/leg;
            return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};
        }
        remaining-=leg;
    }
    return r->journey.back();
}
bool Village::refreshJourneys() {
    // A yard foundation is already solid ground claimed for construction.
    // New shift/care journeys must route around it before the finished lot exists.
    std::optional<Village> construction;
    if(site.active() && site.kind==Kind::Lumber) {
        construction=*this;construction->buildings.push_back({Kind::Lumber,site.pos,0});
    }
    const Village& streets=construction?*construction:*this;
    for(auto& r:residents) {
        if(r.member)continue;
        if(site.active() && (site.crew[0]==r.id || site.crew[1]==r.id))continue;
        const int lot=workerLot(r.id);
        int seat=0;
        if(lot>=0)while(seat<handsAt(lot) && workerAt(lot,seat)!=r.id)++seat;
        else {const auto family=household(r.home);seat=int(std::find(family.begin(),family.end(),r.id)-family.begin());}
        const Point target=lot>=0?cast::houseWorkAnchor(*this,lot,seat,r.id):cast::houseIdle(*this,r.home,seat);
        if(r.journeyLot==lot && !r.journey.empty() && distance(r.journey.back(),target)<1e-8)continue;
        const Point from=residentPosition(r.id);
        auto route=cast::houseRoute(streets,from,target);
        if(route.empty() || route.size()>12)return false;
        double length=0;for(size_t i=1;i<route.size();++i)length+=distance(route[i-1],route[i]);
        const int duration=int(std::ceil(length*Hz/1.2));
        if(duration>20000)return false;
        for(Point p:route)if(p.x<-48 || p.x>86 || std::abs(p.y)>40)return false;
        if(r.journeyLot!=lot) {
            r.history.push_back(lot<0?"Returned to household reserve.":"Assigned to village work plot "+std::to_string(lot+1)+".");
            if(r.history.size()>32)r.history.erase(r.history.begin()+1);
        }
        r.journey=std::move(route);r.journeyLot=lot;r.journeyElapsed=0;r.journeyDuration=duration;
    }
    return true;
}
void Village::advanceResidents() {
    for(auto& r:residents)if(!r.member && r.journeyElapsed<r.journeyDuration &&
        !(site.active() && (site.crew[0]==r.id || site.crew[1]==r.id)))++r.journeyElapsed;
}
void Village::migrateHouseholds() {
    static const char* Relations[]={"householder","brother-in-law","cousin","adult nephew"};
    static const char* Traits[]={"patient","resourceful","steadfast","curious","generous","careful","resolute","practical"};
    static const char* Trades[]={"carter","weaver","gardener","joiner"};
    int extra=0;
    for(int lot=6;lot<int(buildings.size());++lot) {
        const auto& b=buildings[lot];if(b.kind!=Kind::House)continue;
        const int first=73+4*extra++;
        if(b.pos.x==home::Lots[lot].x && b.pos.y==home::Lots[lot].y)continue;
        if(!household(lot).empty())continue;
        const auto firstName=civilianName(first);
        const auto space=firstName.find(' ');
        const std::string family=firstName.substr(space==std::string::npos?0:space+1)+" household";
        for(int seat=0;seat<4;++seat) {
            Resident r;r.id=first+seat;r.home=lot;r.age=(seat==0?43:seat==1?39:seat==2?27:21)+(lot%3);
            r.name=civilianName(r.id);r.family=family;r.relation=Relations[seat];r.trait=Traits[(r.id+lot)%8];r.trade=Trades[seat];
            r.history.push_back("Entered the "+family+" register at Alder Brook.");
            int ordinal=0;
            for(const auto& person:people)if(person.local && person.id>24) {
                if(laborOrder[135-ordinal]==r.id) {
                    r.member=person.id;r.name=person.name;r.trade=person.trade;r.trait=person.trait;
                    r.history.push_back("Already serving with the company when this household record was opened.");
                }
                ++ordinal;
            }
            r.journey={r.member?find(r.member)->pos:cast::houseIdle(*this,lot,seat)};
            residents.push_back(std::move(r));
        }
    }
    refreshJourneys();
}
std::string Village::assignmentProblem(int id,int lot) const {
    const auto* r=resident(id);
    if(!r)return "Choose a member of this household.";
    if(r->member)return "This resident is already serving with the company.";
    if(defense==Defense::Approaching)return "Wait until the crossing defense ends.";
    if(careBusy(id)) {
        if(id==care.relative)return "This relative is resting during home care.";
        if(lot<0 || lot>=int(buildings.size()) || economy::plan(buildings[lot].kind).jobs<=0)return "Choose a productive return workplace.";
        return lot==care.returnLot?"This return workplace is already recorded.":std::string{};
    }
    if(std::find(laborOrder.begin(),laborOrder.begin()+workers(),id)==laborOrder.begin()+workers())return "This resident is reserved for another duty.";
    if(lot<0 || lot>=int(buildings.size()) || economy::plan(buildings[lot].kind).jobs<=0)return "Choose a farm, timber yard or workshop.";
    if(workerLot(id)==lot)return "This resident already works at that site.";
    return {};
}
bool Village::assignResident(int id,int lot) {
    if(!assignmentProblem(id,lot).empty())return false;
    if(careBusy(id)) {
        care.returnLot=lot;careMemory(id,"A new workplace was recorded for my return from home care.");
        message=civilianName(id)+" will report to the new workplace after home care.";return true;
    }
    Village next=*this;
    std::vector<std::vector<int>> seats(buildings.size());
    for(int i=0;i<int(buildings.size());++i)for(int n=0;n<handsAt(i);++n)seats[i].push_back(workerAt(i,n));
    std::vector<int> idle(laborOrder.begin()+workers()-idleWorkers(),laborOrder.begin()+workers());
    const int source=workerLot(id),capacity=economy::plan(buildings[lot].kind).jobs;
    auto target=[](Building& b,int n){b.target=n==economy::plan(b.kind).jobs?-1:n;};
    if(int(seats[lot].size())==capacity) {
        const int displaced=seats[lot].back();seats[lot].back()=id;
        if(source>=0)*std::find(seats[source].begin(),seats[source].end(),id)=displaced;
        else {idle.erase(std::find(idle.begin(),idle.end(),id));idle.insert(idle.begin(),displaced);}
    } else {
        if(source>=0) {seats[source].erase(std::find(seats[source].begin(),seats[source].end(),id));target(next.buildings[source],staffingTarget(source)-1);}
        else idle.erase(std::find(idle.begin(),idle.end(),id));
        seats[lot].push_back(id);
        target(next.buildings[lot],std::max(staffingTarget(lot),int(seats[lot].size())));
    }
    int at=0;for(const auto& crew:seats)for(int worker:crew)next.laborOrder[at++]=worker;
    for(int worker:idle)next.laborOrder[at++]=worker;
    if(at!=workers())return false;
    for(int i=0;i<int(seats.size());++i)for(int n=0;n<int(seats[i].size());++n)
        if(next.workerAt(i,n)!=seats[i][n])return false;
    if(!next.refreshJourneys())return false;
    next.message=next.civilianName(id)+" has a new place in the village shift.";
    *this=std::move(next);return true;
}
std::string Village::enlistProblem(int id) const {
    const auto* r=resident(id);
    if(!r || r->age<18)return "Choose an adult household member.";
    if(r->member)return "This resident has already volunteered.";
    if(away())return "Recall the company and its officers from Mill Road before enlisting.";
    if(careBusy(id))return "This resident is reserved for home care.";
    if(defense==Defense::Approaching)return "Wait until the crossing defense ends.";
    if(std::find(laborOrder.begin(),laborOrder.begin()+workers(),id)==laborOrder.begin()+workers())return "This resident is reserved for another duty.";
    if(count()>=BandCap || people.size()>=5000)return "The company has no open place.";
    if(!economy::affordable(town,economy::recruitPrice<Stock>(true)))return "A volunteer needs 2 food, 2 funds, 1 equipment and 6 supplies.";
    if(pack.food>inventory::PackLimit.food-2 || pack.ammunition>inventory::PackLimit.ammunition-6)return "The company's carried stores are full.";
    return {};
}
bool Village::enlistResident(int id) {
    if(!enlistProblem(id).empty())return false;
    Village next=*this;
    if(!next.recruitPerson(true,id))return false;
    *this=std::move(next);return true;
}
bool Village::validResidents() const {
    std::set<int> ids;
    const int available=workers();
    if(residents.size()>40 || buildings.size()<6 || buildings.size()>16 || available<0 || available>136)return false;
    if(!residents.empty()) {
        size_t record=0;int extra=0;
        for(size_t lot=6;lot<buildings.size();++lot) {
            const auto& b=buildings[lot];if(b.kind!=Kind::House)continue;
            const int first=73+4*extra++;
            if(b.pos.x==home::Lots[lot].x && b.pos.y==home::Lots[lot].y)continue;
            for(int seat=0;seat<4;++seat) {
                if(record>=residents.size() || residents[record].home!=int(lot) || residents[record].id!=first+seat)return false;
                ++record;
            }
        }
        if(record!=residents.size())return false;
    }
    // A saved route can predate a later plot. Check it against permanent
    // geometry without forcing a different path through the present-day town.
    if(residents.empty())return true;
    const auto fixed=cast::housepath::obstacles(*this,6);
    for(const auto& r:residents) {
        if(r.id<1 || r.id>136 || !ids.insert(r.id).second || r.home<6 || r.home>=int(buildings.size()) ||
           buildings[r.home].kind!=Kind::House || r.age<18 || r.age>90 || r.member<0 ||
           r.journeyLot<-1 || r.journeyLot>=int(buildings.size()) || r.journeyElapsed<0 ||
           r.journeyElapsed>r.journeyDuration || r.journeyDuration<0 || r.journeyDuration>20000 ||
           r.journey.empty() || r.journey.size()>12 || r.history.empty() || r.history.size()>32)return false;
        for(const auto* text:{&r.name,&r.family,&r.relation,&r.trait,&r.trade})if(text->empty() || text->size()>256)return false;
        double length=0;
        for(size_t i=0;i<r.journey.size();++i) {
            const auto p=r.journey[i];
            if(!std::isfinite(p.x) || !std::isfinite(p.y) || p.x<-48 || p.x>86 || std::abs(p.y)>40)return false;
            if(!r.member && std::any_of(fixed.begin(),fixed.end(),[&](const auto& box){
                return cast::housepath::inside(p,box);
            }))return false;
            if(i) {
                if(!cast::housepath::clear(r.journey[i-1],p,fixed))return false;
                length+=distance(r.journey[i-1],p);
            }
        }
        if(r.journeyDuration!=int(std::ceil(length*Hz/1.2)))return false;
        if(r.member) {
            if(r.journeyLot!=-1 || r.journeyElapsed || r.journeyDuration || r.journey.size()!=1)return false;
            const auto* p=find(r.member);if(!p || !p->local || p->name!=r.name)return false;
            int ordinal=0,civilian=0;
            for(const auto& m:people)if(m.local && m.id>24) {if(m.id==r.member)civilian=laborOrder[135-ordinal];++ordinal;}
            if(civilian!=r.id)return false;
        } else {
            const bool crew=site.active() && (site.crew[0]==r.id || site.crew[1]==r.id);
            if(!crew && !careBusy(r.id) && std::find(laborOrder.begin(),laborOrder.begin()+workers(),r.id)==laborOrder.begin()+workers())return false;
            if(!crew) {
                const int lot=workerLot(r.id);if(r.journeyLot!=lot)return false;
                int seat=0;
                if(lot>=0)while(seat<handsAt(lot) && workerAt(lot,seat)!=r.id)++seat;
                else {const auto family=household(r.home);seat=int(std::find(family.begin(),family.end(),r.id)-family.begin());}
                const auto target=lot>=0?cast::houseWorkAnchor(*this,lot,seat,r.id):cast::houseIdle(*this,r.home,seat);
                if(distance(target,r.journey.back())>1e-8)return false;
            }
        }
        int earlier=0;for(int lot=6;lot<r.home;++lot)if(buildings[lot].kind==Kind::House)++earlier;
        const int first=73+4*earlier;
        if(r.id<first || r.id>=first+4)return false;
    }
    if(!residents.empty())for(size_t lot=6;lot<buildings.size();++lot) {
        const auto& b=buildings[lot];
        if(b.kind==Kind::House && (b.pos.x!=home::Lots[lot].x || b.pos.y!=home::Lots[lot].y) && household(int(lot)).size()!=4)return false;
    }
    return true;
}
