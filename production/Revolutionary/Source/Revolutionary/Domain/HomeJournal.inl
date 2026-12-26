// ALDER13 wraps a complete, independently validated RIDER-1 chapter. Older
// saves keep their exact bytes up to the first cache or household visit.
bool hasHomeRecord() const {
    return cacheWindow || chests || capturedChests || counterattack.fight.outcome!=skirmish::Outcome::Idle ||
        sickroom.phase!=aftercare::Phase::Idle;
}
std::string storesRecord() const {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<"STORES1 "<<cacheWindow<<' '<<chests<<' '<<capturedChests<<' '<<openedChests<<' '<<clinicBuilt<<' '<<clinicTicks;
    return out.str();
}
std::string save() const {
    auto core=savePatrol();
    if(!hasHomeRecord() || core.empty())return core;
    std::string body="ALDER13 BROOK-1\n";
    for(const auto& part:{storesRecord(),counter::save(counterattack),aftercare::save(sickroom)})
        body+=std::to_string(part.size())+"\n"+part;
    return disk::pack(1,body+core);
}
static disk::Status splitHome(const std::string& body,std::array<std::string,3>& layers,std::string& inner) {
    using disk::Status;
    const std::string tag="ALDER13 BROOK-1\n";
    if(body.compare(0,tag.size(),tag))return Status::Unsupported;
    size_t pos=tag.size();
    for(auto& part:layers) {
        const auto end=body.find('\n',pos);
        if(end==std::string::npos || end-pos>5)return Status::Invalid;
        const auto length=body.substr(pos,end-pos);
        size_t n=0;
        std::istringstream in(length);
        if(!(in>>n) || !n || n>16384 || std::to_string(n)!=length || n>=body.size()-end-1)return Status::Invalid;
        part=body.substr(end+1,n);
        pos=end+1+n;
    }
    auto base=disk::unpack(body.substr(pos));
    if(base.status!=Status::Valid)return base.status;
    if(base.generation!=1)return Status::Invalid;
    if(base.body.compare(0,8,"ALDER12 "))return Status::Unsupported;
    inner=std::move(base.body);
    return Status::Valid;
}
bool restoreHome(const std::array<std::string,3>& layers) {
    std::istringstream in(layers[0]);
    in.imbue(std::locale::classic());
    std::string tag;
    if(!(in>>tag>>cacheWindow>>chests>>capturedChests>>openedChests>>clinicBuilt>>clinicTicks) ||
       tag!="STORES1" || !hasRangers() || !counter::load(counterattack,*this,party,layers[1]) ||
       !aftercare::load(sickroom,*this,rangingPatrol,courier,layers[2]))return false;
    const bool fought=counterattack.fight.outcome!=skirmish::Outcome::Idle;
    if(!hasHomeRecord() || cacheWindow<0 || cacheWindow>20*Hz || chests<0 || chests>2 ||
       capturedChests<0 || capturedChests>20000000 || openedChests<0 || openedChests>capturedChests ||
       clinicTicks<0 || clinicTicks>ClinicTime || (clinicBuilt && clinicTicks) || depotChests()<0 ||
       capturedChests+chests>2LL*sorties || capturedChests+chests>2LL*rangingPatrol.sortie ||
       ((cacheWindow || chests || fought) && (!party.active || !reliefTrip || op.phase!=ambush::Phase::Idle)) ||
       ((cacheWindow || counterattack.active()) && rangingPatrol.fight.outcome!=skirmish::Outcome::Held) ||
       (fought && (counterattack.fight.round>rangingPatrol.sortie ||
        (counterattack.active() && counterattack.fight.round!=rangingPatrol.sortie))) ||
       (cacheWindow && (fought || chests)) || (chests==1 && fought) ||
       ((chests==2)!=counterattack.won()))return false;
    message=cacheWindow?"British stores. Take one chest or hold the clearing for both.":
        counterattack.active()?"Hold the clearing! C faces the closest redcoat.":
        chests?"Bring the chests back to the depot. F to follow the road.":"Alder Brook restored. F8 opens the field hospital.";
    return true;
}
bool load(const std::string& data) {
    const auto record=disk::unpack(data);
    if(record.status!=disk::Status::Valid || record.generation!=1)return false;
    if(record.body.compare(0,8,"ALDER13 "))return loadPatrol(data);
    Story next;
    std::array<std::string,3> layers;
    std::string inner;
    if(splitHome(record.body,layers,inner)!=disk::Status::Valid ||
       !next.loadPatrol(disk::pack(1,inner)) || !next.restoreHome(layers) || next.save()!=data)return false;
    *this=std::move(next);
    return true;
}
