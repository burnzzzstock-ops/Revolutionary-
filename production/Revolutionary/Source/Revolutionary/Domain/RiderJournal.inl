// Sawyer's clock runs even while the player is at the village desk. An old
// fork encounter finishes before the same people can assemble for patrol.
void advanceRangers() {
    if(!hasRangers() && (forces.empty() || (party.active && !detachment.ids.empty())))return;
    const auto old=courier.phase;
    const bool engaged=rangingPatrol.fight.active();
    ranging::step(rangingPatrol,*this);
    const bool close=party.active && mayLead(officer) &&
        inventory::nearby(scoutPosition(),ranging::centre(rangingPatrol),9.) &&
        scoutsHere(ranging::centre(rangingPatrol),13.)>=3;
    relief::step(courier,rangingPatrol,*this,close);
    if(!hasRangers())return;
    if(old!=courier.phase && courier.phase==relief::Phase::Waiting)
        message="A rider at the depot! F7 to hear Sawyer's request.";
    if(engaged && !rangingPatrol.fight.active()) {
        if(leg>=12)leg=jam=0;
        if(!party.active || op.phase==ambush::Phase::Idle)
            message="Daniel Sawyer    "+rangerWord();
    }
}
std::string rangerWord() const {
    using R=relief::Result;
    if(rangingPatrol.fight.active()) {
        if(rangingPatrol.helped)return "That's it! Keep them off our flank.";
        if(rangingPatrol.relieved)return "You came through for us. Now we can hold this ground.";
        if(const auto* hit=find(rangingPatrol.hurt))return hit->name+" is hit. We need help on the road!";
        return "Fire from the trees. Give us a hand on the flank!";
    }
    if(courier.result==R::Declined)return "You kept your people home. I had to answer to mine.";
    if(courier.result==R::Unanswered)return "I kept looking down the track. Nobody came.";
    if(courier.result==R::Late)return "The fighting was over by the time help came.";
    if(courier.result==R::Relieved || courier.result==R::Led)
        return "I'll remember who came down that road when we called.";
    if(rangingPatrol.helped)return "I saw your smoke from the flank. We owe you one.";
    if(rangingPatrol.fight.outcome==skirmish::Outcome::Breached)
        return "Gather the wounded. We'll try another road tomorrow.";
    return "We'll walk the next stretch ourselves. Keep a watch at the depot.";
}
bool answerRider(relief::Choice choice) {
    if(courier.phase!=relief::Phase::Waiting)return false;
    if(choice!=relief::Choice::Lead)return relief::answer(courier,*this,party,choice);
    // Muster, departure, payment and the promise are one operation. Returning
    // to the village to fetch an officer never teleports an existing party.
    Story next=*this;
    next.paused=false;
    if(!next.party.active) {
        scouting::State team;
        if((!next.onWatch && !next.switchWatch()) || !next.scoutReady() ||
           !scouting::prepare(team,next) || !next.leaveBrook(team,next.rangingPatrol.route==2)) {
            message="Need both officers, four fit companions and food near the depot. Finish other actions first.";
            return false;
        }
    }
    if(!next.mayLead(next.officer) || next.op.phase!=ambush::Phase::Idle) {
        message="Finish your wagon action first or send the reserves.";
        return false;
    }
    if(!relief::answer(next.courier,next,next.party,choice))return false;
    next.paused=paused;
    next.reliefTrip=true;
    const Point from=next.scoutPosition();
    next.leg=from.y< -15.?14:from.y< -3.?13:12;
    next.jam=0;next.party.hidden=false;
    next.message="Follow the rider. C faces the British. V fires a volley. F takes us home.";
    *this=std::move(next);
    return true;
}

// Length-frame both records. Only older chapter types are valid inside this
// envelope. Never permit a chain of recursively nested patrols.
static disk::Status splitRiders(const std::string& body,std::string& line,std::string& rider,std::string& core) {
    using disk::Status;
    const std::string tag="ALDER12 RIDER-1\n";
    if(body.compare(0,tag.size(),tag))return Status::Unsupported;
    size_t pos=tag.size();
    for(auto* part:{&line,&rider}) {
        const auto end=body.find('\n',pos);
        if(end==std::string::npos || end-pos>5)return Status::Invalid;
        const auto length=body.substr(pos,end-pos);
        std::istringstream in(length);
        size_t n=0;
        if(!(in>>n) || !n || n>16384 || std::to_string(n)!=length || n>=body.size()-end-1)return Status::Invalid;
        *part=body.substr(end+1,n);
        pos=end+1+n;
    }
    auto base=disk::unpack(body.substr(pos));
    if(base.status!=Status::Valid)return base.status;
    if(base.generation!=1 || base.body.size()<8 || base.body.compare(0,5,"ALDER"))return Status::Invalid;
    if(!(base.body[5]>='1' && base.body[5]<='9' && base.body[6]==' ') &&
       base.body.compare(5,3,"10 ") && base.body.compare(5,3,"11 "))return Status::Unsupported;
    core=std::move(base.body);
    return Status::Valid;
}
bool restoreRiders(const std::string& line,const std::string& rider) {
    if(sawyer::visible(detachment) || line.size()<4 || (line[1]!='0' && line[1]!='1') || line[2]!='\n' ||
       !ranging::load(rangingPatrol,*this,line.substr(3)) || !hasRangers() ||
       !relief::load(courier,*this,rangingPatrol,rider))return false;
    reliefTrip=line[1]=='1';
    if(reliefTrip && (!party.active || op.phase!=ambush::Phase::Idle))return false;
    if(line[0]!='0') {
        if(!reliefTrip || line[0]<'1' || line[0]>'3' || leg || !party.active || !rangingPatrol.fight.active() ||
            op.phase!=ambush::Phase::Idle)return false;
        leg=11+line[0]-'0';
    }
    message="Sawyer's patrol restored. F7 follows the road.";
    return true;
}
std::string savePatrol() const {
    const auto base=saveBirch();
    if(!hasRangers() || base.empty())return base;
    std::string body="ALDER12 RIDER-1\n";
    const auto route=std::to_string(leg>11?leg-11:0)+(reliefTrip?"1\n":"0\n")+ranging::save(rangingPatrol);
    for(const auto& layer:{route,relief::save(courier)})body+=std::to_string(layer.size())+"\n"+layer;
    return disk::pack(1,body+base);
}
bool loadPatrol(const std::string& data) {
    const auto record=disk::unpack(data);
    if(record.status!=disk::Status::Valid || record.generation!=1)return false;
    if(record.body.compare(0,8,"ALDER12 "))return loadBirch(data);
    Story next;
    std::string line,rider,inner;
    if(splitRiders(record.body,line,rider,inner)!=disk::Status::Valid ||
       !next.loadBirch(disk::pack(1,inner)) || !next.restoreRiders(line,rider) || next.savePatrol()!=data)return false;
    *this=std::move(next);
    return true;
}
