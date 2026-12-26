// Between the depot and the wagon, the same scouts can support a second
// company. Its leader still chooses his own targets, spends his own stores
// and resolves his fight even if the player goes straight home.
hunt::State pursuit{};
sawyer::State detachment{};
int plundered=0;
ranging::State rangingPatrol{};
relief::State courier{};
// This purpose belongs to one outing. A victory recorded on the courier
// remains in memory after disbanding, but must never steer the next party.
bool reliefTrip=false;
bool hasRangers() const {return rangingPatrol.sortie>0;}
bool leadingRelief() const {
    return party.active && courier.phase==relief::Phase::Guiding && courier.result==relief::Result::None;
}
bool onRangerLine() const {
    return party.active && op.phase==ambush::Phase::Idle && rangingPatrol.fight.active() &&
        (leadingRelief() || inventory::nearby(scoutPosition(),ranging::centre(rangingPatrol),25.));
}
skirmish::State& friendlyFight() {
    return onRangerLine()?rangingPatrol.fight:detachment.fight;
}
int& friendlyHits() {return onRangerLine()?rangingPatrol.helped:detachment.helped;}
bool aiding() const {
    return onRangerLine() || (party.active && op.phase==ambush::Phase::Idle && detachment.fight.active());
}
const skirmish::State& fieldFight() const {
    if(counterattack.active())return counterattack.fight;
    if(!party.active)return patrol;
    if(pursuit.active())return pursuit.fight;
    if(onRangerLine())return rangingPatrol.fight;
    if(aiding())return detachment.fight;
    return op.fight;
}
const skirmish::Enemy* roadTarget() const {
    if(!counterattack.active() && !aiding() && !pursuit.active())return nullptr;
    const skirmish::Enemy* closest=nullptr;
    const auto here=scoutPosition();
    for(const auto& e:fieldFight().enemies)
        if(e.alive() && (!closest || march::distance(e.pos,here)<march::distance(closest->pos,here)))closest=&e;
    return closest;
}
std::string sawyerWord() const {
    if(hasRangers())return rangerWord();
    const auto& line=detachment;
    if(line.fight.active()) {
        if(line.hurt && find(line.hurt))return find(line.hurt)->name+" is hit! Cover the road while we move him.";
        if(line.helped)return "I saw your smoke. Keep them off our flank!";
        return line.west?"Watch the hollow! Their flankers came down the west bank.":
            "We found a patrol in the birches. Take their flank if you can!";
    }
    if(line.fight.outcome==skirmish::Outcome::Breached)
        return "We had to fall back. I'll count heads at the creek.";
    if(line.fight.outcome==skirmish::Outcome::Held)
        return line.helped?"You stood with us. I'll remember that when the village calls.":
            "We cleared the road ourselves. Keep your powder for the wagon.";
    return "Look for us on the north trail. My men are going ahead.";
}
void advanceSawyer() {
    const bool fighting=detachment.fight.active();
    sawyer::step(detachment,*this);
    if(fighting && !detachment.fight.active() && (!party.active || op.phase==ambush::Phase::Idle))
        message="Daniel Sawyer    "+sawyerWord();
}
bool supportShot(Point target,double pitch=0.) {
    if(!aiding() || !mayLead(officer))return false;
    auto& fight=friendlyFight();
    const int before=fight.hits;
    if(!skirmish::fire(fight,*this,target,pitch,false))return false;
    friendlyHits()+=fight.hits-before;
    return true;
}
bool supportVolley() {
    if(!aiding() || paused || !mayLead(officer) || !inventory::valid(*this))return false;
    auto& f=friendlyFight();
    if(f.volleyReload)return skirmish::refuse(*this,"Hold a moment. The scouts are reloading.");
    int shots=0,hits=0;
    for(int id:party.ids) {
        auto* scout=company::serving(*this,id);
        if(!scouting::ready(scout) || company::fieldOffice(scout->role) || !scout->issuedAmmo)continue;
        skirmish::Enemy* target=nullptr;
        double closest=24.;
        for(auto& e:f.enemies)if(e.alive() && inventory::nearby(scout->pos,e.pos,closest)) {
            target=&e;closest=march::distance(scout->pos,e.pos);
        }
        if(!target)continue;
        --scout->issuedAmmo;--pack.ammunition;
        if(++shots%2==0) {
            skirmish::stop(*target,skirmish::Status::Down);
            ++hits;
        }
    }
    if(!shots)return skirmish::refuse(*this,"Bring armed scouts within 24 metres of the patrol.");
    f.volleyShots+=shots;
    f.volleyReload=skirmish::VolleyReload;
    f.volleyFlash=7;
    friendlyHits()+=hits;
    message=std::to_string(shots)+" scouts fired in support. "+std::to_string(hits)+" redcoats down.";
    return true;
}
bool hasRoadRecord() const {
    return plundered || detachment.fight.outcome!=skirmish::Outcome::Idle;
}
std::string roadData() const {
    if(!hasRoadRecord())return {};
    return "\n"+std::to_string(plundered)+"\n"+hunt::save(pursuit)+"\n"+sawyer::save(detachment);
}
bool restoreContact(const std::string& raw) {
    const auto pos=raw.find('\n');
    if(pos==std::string::npos)return true; // Legacy checkpoint, including wagons in transit.
    const auto end=raw.find('\n',pos+1);
    if(end==std::string::npos)return false;
    const auto split=raw.find('\n',end+1);
    if(split==std::string::npos)return false;
    std::istringstream count(raw.substr(pos+1,end-pos-1));
    if(!(count>>plundered) || plundered<0 || plundered>sorties ||
       !hunt::load(pursuit,*this,party,raw.substr(end+1,split-end-1)) ||
       !sawyer::load(detachment,*this,raw.substr(split+1)))return false;
    const bool chase=pursuit.fight.outcome!=skirmish::Outcome::Idle;
    return hasRoadRecord() && chase==spoils::loaded(loot) &&
        (!chase || (plundered && pursuit.fight.round==plundered && party.active && op.captured() &&
         (!pursuit.heavy || spoils::hauling(loot))));
}
