// Included in namespace rev after the shared labor helpers in Village.cpp.
int Site::stage() const {
    return elapsed<home::delivery(*this)?0:elapsed<home::frameAt(*this)?1:2;
}
std::string Village::houseProblem(Point center) const {
    if(site.active())return "Finish the current homestead before starting another.";
    if(defense==Defense::Approaching)return "Wait until the crossing defense has ended.";
    if(buildings.size()>=16)return "The village has no household register space left.";
    int civilianCount=64;
    for(const auto& b:buildings)if(b.kind==Kind::House)civilianCount+=4;
    if(civilianCount+home::NewResidents>int(laborOrder.size()))
        return "The household register is full.";
    const auto geometry=home::plotProblem(*this,center);
    if(!geometry.empty())return geometry;
    if(idleWorkers()<2)return "Release two idle workers in the Work Book.";
    if(town.timber<home::Timber || town.funds<home::Funds)
        return "The homestead needs 30 timber and 15 funds.";
    return {};
}
bool Village::startHouse(Point center) {
    const auto problem=houseProblem(center);
    if(!problem.empty())return false;
    const int begin=workers()-idleWorkers();
    const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-int(shift.away())-2*int(care.reserved());
    if(begin<0 || begin+2>workers() || end>int(laborOrder.size()) || end-2<workers()-2)return false;
    Site next{center,0,{laborOrder[begin],laborOrder[begin+1]}};
    if(!economy::spend(town,{0,home::Timber,home::Funds,0,0}))return false;
    auto first=laborOrder.begin();
    std::rotate(first+begin,first+begin+2,first+end);
    site=next;
    message=civilianName(site.crew[0])+" and "+civilianName(site.crew[1])+" are bringing timber to the new house.";
    return true;
}
std::string Village::yardProblem(Point center) const {
    if(site.active())return "Finish the current construction before starting another.";
    if(defense==Defense::Approaching)return "Wait until the crossing defense has ended.";
    if(buildings.size()>=16)return "The village has no open work plot.";
    const auto problem=yard::plotProblem(*this,center);
    if(!problem.empty())return problem;
    if(idleWorkers()<2)return "Release two idle workers in the Work Book.";
    if(town.timber<yard::Timber || town.funds<yard::Funds)return "The timber yard needs 25 timber and 15 funds.";
    return {};
}
bool Village::startYard(Point center) {
    const auto problem=yardProblem(center);
    if(!problem.empty())return false;
    const int begin=workers()-idleWorkers();
    const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-int(shift.away())-2*int(care.reserved());
    if(begin<0 || begin+2>workers() || end>int(laborOrder.size()) || end-2<workers()-2)return false;
    Site next{center,0,{laborOrder[begin],laborOrder[begin+1]}};
    next.kind=Kind::Lumber;next.path=yard::deliveryPath(*this,center);next.delivery=yard::deliveryTicks(next.path);
    if(!economy::spend(town,{0,yard::Timber,yard::Funds,0,0}))return false;
    auto first=laborOrder.begin();std::rotate(first+begin,first+begin+2,first+end);
    site=std::move(next);
    message=civilianName(site.crew[0])+" and "+civilianName(site.crew[1])+" are bringing timber to the new yard.";
    return true;
}
bool Village::validHomestead() const {
    for(size_t i=0;i<buildings.size();++i) {
        const auto& b=buildings[i];
        if(i>=std::size(home::Lots))return false;
        if(b.pos.x==home::Lots[i].x && b.pos.y==home::Lots[i].y)continue;
        if(i<6)return false;
        if(b.kind==Kind::House) {if(!home::plotProblem(*this,b.pos,int(i)).empty())return false;}
        else if(b.kind==Kind::Lumber) {if(!yard::plotProblem(*this,b.pos,int(i)).empty())return false;}
        else return false;
    }
    if(!site.active())return site.pos.x==0 && site.pos.y==0 && !site.elapsed && !site.crew[1] &&
        site.kind==Kind::House && !site.delivery && site.path.empty();
    if(site.kind!=Kind::House && site.kind!=Kind::Lumber)return false;
    if(site.kind==Kind::House && (site.delivery || !site.path.empty()))return false;
    if(site.kind==Kind::Lumber && (site.path.size()<2 || site.path.size()>12 || site.delivery<1 || site.delivery>180*Hz ||
       site.delivery!=yard::deliveryTicks(site.path) || !yard::samePath(site.path,yard::deliveryPath(*this,site.pos))))return false;
    if(site.elapsed<0 || site.elapsed>=home::duration(site) || site.elapsed>ticks ||
       site.crew[0]<1 || site.crew[0]>int(laborOrder.size()) ||
       site.crew[1]<1 || site.crew[1]>int(laborOrder.size()) || site.crew[0]==site.crew[1] ||
       buildings.size()>=16 || !(site.kind==Kind::Lumber?yard::plotProblem(*this,site.pos):home::plotProblem(*this,site.pos)).empty())return false;
    const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-int(shift.away())-2*int(care.reserved());
    return end>=2 && end<=int(laborOrder.size()) && end-2>=workers() &&
           laborOrder[end-2]==site.crew[0] && laborOrder[end-1]==site.crew[1];
}
void Village::advanceHouse() {
    if(!site.active())return;
    ++site.elapsed;
    if(site.elapsed==home::delivery(site))
        message=site.kind==Kind::Lumber?"Twenty-five timber reached the yard. The crew is laying its foundation.":"Thirty timber reached the homestead. The crew is laying its foundation.";
    else if(site.elapsed==home::frameAt(site))
        message="The same two hands are raising the frame.";
    else if(site.elapsed==home::duration(site)) {
        const Point center=site.pos;
        const Kind kind=site.kind;
        const int returning[2]={site.crew[0],site.crew[1]};
        const Point returnFrom[2]={home::crewPosition(site,0),home::crewPosition(site,1)};
        const int begin=workers()-idleWorkers();
        const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-int(shift.away())-2*int(care.reserved());
        auto first=laborOrder.begin();
        std::rotate(first+begin,first+end-2,first+end);
        site={};
        buildings.push_back({kind,center,kind==Kind::Lumber?0:-1});
        for(auto& r:residents)for(int seat=0;seat<2;++seat)if(r.id==returning[seat]) {
            r.journey={returnFrom[seat]};r.journeyLot=-2;r.journeyElapsed=r.journeyDuration=0;
        }
        if(kind==Kind::House)migrateHouseholds();else refreshJourneys();
        message=kind==Kind::Lumber?"The timber yard is ready. Assign workers in the Work Book; both builders return to reserve.":"The homestead is ready. Four new residents arrive and the builders return to the village.";
    }
}
