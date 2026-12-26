// The stores belong to the field party until the depot accepts the entire
// roll call. Each delivered chest is spent once, either intact or unpacked.
counter::State counterattack{};
aftercare::State sickroom{};
int cacheWindow=0,chests=0,capturedChests=0,openedChests=0,clinicTicks=0;
bool clinicBuilt=false;
static constexpr int ClinicTime=6*Hz;
int depotChests() const {return capturedChests-openedChests-int(clinicBuilt || clinicTicks);}
bool cacheInField() const {return cacheWindow || counterattack.active();}
bool cacheVisible() const {return cacheInField() || depotChests()>0;}
int cacheGrade() const {return cacheInField()?2:std::min(2,depotChests());}
Point cachePosition() const {return cacheInField()?ranging::station(rangingPatrol):Point{4.5,4.5};}
Point clinicSite() const {return {-2.,7.};}
double fieldSpeed() const {return spoils::speed(loot)*(1.-.09*chests);}
int chestBearer(int index) const {
    if(index<0 || index>=chests || !party.active)return 0;
    for(auto it=party.ids.rbegin();it!=party.ids.rend();++it)
        if(const auto* m=find(*it);m && m->id!=officer && skirmish::fit(*m) && !index--)return *it;
    return 0;
}
void leaveClearing() {
    cacheWindow=0;
    counter::withdraw(counterattack,*this);
}
void dropCache() {counterattack={};cacheWindow=chests=0;}
bool nearStores() const {
    const auto clearing=ranging::station(rangingPatrol);
    return party.active && mayLead(officer) && inventory::nearby(scoutPosition(),clearing,10.) && scoutsHere(clearing,13.)>=3;
}
bool takeChest(bool defend) {
    if(!cacheWindow || !nearStores())return false;
    if(defend) {
        if(!counter::start(counterattack,*this,party,rangingPatrol))return false;
        message="Two flanks! Stay by the stores and wait for close range.";
    } else {
        chests=1;
        message="One chest secured. F to take the road home.";
    }
    cacheWindow=leg=jam=0;
    return true;
}
void settleStores() {
    if(!counterattack.won() || chests)return;
    chests=2;
    message="We held! Both chests secured. F for home.";
}
bool standVolley() {
    if(!counter::volley(counterattack,*this,party))return false;
    settleStores();
    return true;
}
bool standShot(Point aim,double pitch=0.) {
    if(!counter::fire(counterattack,*this,party,aim,pitch))return false;
    settleStores();
    return true;
}
void tickFieldStores(bool onRelief) {
    if(clinicTicks && !--clinicTicks) {
        clinicBuilt=true;
        message="The field hospital is ready. F8 to visit.";
    }
    aftercare::step(sickroom,*this,rangingPatrol,courier,clinicBuilt);
    if(cacheWindow && (!--cacheWindow || !nearStores())) {
        cacheWindow=0;
        message="The British recovered their stores. Bring the scouts home.";
    }
    if(counterattack.active()) {
        counter::step(counterattack,*this,party,rangingPatrol);
        settleStores();
    } else if(onRelief && !leg && !cacheWindow && !chests && nearStores() &&
              counterattack.fight.outcome==skirmish::Outcome::Idle &&
              rangingPatrol.fight.outcome==skirmish::Outcome::Held) {
        cacheWindow=20*Hz;
        message="Two chests of British stores. More redcoats on the way!";
    }
}
bool depositChests() {
    if(!chests || scoutsHere(Depot,9.)<chests+1 || !inventory::nearby(Depot,scoutPosition(),3.)) {
        message="Wait for the scouts carrying the chests at the depot.";
        return false;
    }
    for(int n=0;n<chests;++n)
        if(auto* m=company::serving(*this,chestBearer(n)))company::recordEvent(*m,"I carried a British chest home from Sawyer's fight.");
    capturedChests+=chests;
    message=std::to_string(chests)+(chests==1?" chest delivered.":" chests delivered.")+" F8 to build a hospital or unpack.";
    return true;
}
// Once the rest timer expires there can be no new wounded return to
// trigger another visit. Let the player get the force back on its feet.
// Positive values identify the next patient, negatives request provisions.
int depotNeed() const {
    if(party.active || rangingPatrol.phase!=ranging::Phase::Rest || rangingPatrol.rest ||
       defense==Defense::Lost)return 0;
    const auto* patrolCaptain=find(sawyer::Daniel);
    if(!patrolCaptain || !patrolCaptain->health || patrolCaptain->force!=sawyer::Daniel)return 0;
    int living=0,ready=0;
    const Member* wounded=nullptr;
    for(const auto& m:people)if(m.force==sawyer::Daniel && m.health>0) {
        ++living;
        if(m.health>=generals::MinHealth)++ready;
        else if(!wounded || m.health>wounded->health)wounded=&m;
    }
    for(const auto& f:forces)if(f.leader==sawyer::Daniel && f.strategy.leader==sawyer::Daniel) {
        if(patrolCaptain->health<generals::MinHealth)return patrolCaptain->id;
        if(wounded && (ready*2<living || ready<2))return wounded->id;
        if(f.stores.food<living)return -living;
    }
    return 0;
}
bool needsAid() const {return depotNeed()!=0;}
bool depotAid() {
    const int need=depotNeed();
    if(!need)return false;
    if(need<0) {
        if(town.food< -need){message="The village needs "+std::to_string(-need)+" food for this delivery.";return false;}
        auto* f=sawyer::detail::command(*this);
        if(!f)return false;
        town.food+=need;
        f->stores.food-=need;
        message="The quartermaster delivered "+std::to_string(-need)+" food to Sawyer's men.";
        return true;
    }
    if(town.food<2 || town.funds<4){message="Restoring a volunteer to duty costs 2 food and 4 funds.";return false;}
    const auto* patient=find(need);
    if(!patient || !company::setHealth(*this,need,std::min(generals::MinHealth,patient->health+(clinicBuilt?22:12))))return false;
    town.food-=2;town.funds-=4;
    message=patient->name+"    /    "+std::to_string(patient->health)+" health after depot care.";
    return true;
}
bool homeReady() const {
    return !party.active && (capturedChests || sickroom.phase!=aftercare::Phase::Idle || needsAid());
}
bool spendChest(bool build) {
    if(!homeReady() || depotChests()<=0){message="Bring an intact chest back from the clearing.";return false;}
    if(build) {
        if(clinicBuilt || clinicTicks){message="Construction already commissioned.";return false;}
        if(town.timber<12){message="The hospital needs 12 timber from the village.";return false;}
        town.timber-=12;
        clinicTicks=ClinicTime;
        message="The carpenters are raising a field hospital.";
    } else {
        if(town.food>999999984 || town.timber>999999988 || town.ammunition>999999952 || town.funds>999999988) {
            message="Make room in the village stores first.";return false;
        }
        town.food+=16;town.timber+=12;town.ammunition+=48;town.funds+=12;
        ++openedChests;
        message="Unpacked 16 food, 12 timber, 48 cartridges and 12 funds.";
    }
    return true;
}
