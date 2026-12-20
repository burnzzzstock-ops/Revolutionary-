// Long Watch uses the chapter's actual inventory, company and village.
// Outside the watch, older chapters continue writing their original formats.
bool watchStarted=false, onWatch=false;
frontier::State works{};
skirmish::State patrol{};
trail::State scouts{};
trail::Phase watchPhase() const {
    if(patrol.active())return trail::Phase::Fight;
    if(patrol.outcome==skirmish::Outcome::Held)return trail::Phase::Won;
    if(patrol.outcome==skirmish::Outcome::Breached)return trail::Phase::Lost;
    return trail::Phase::Before;
}
bool watchOfficer(Role rank) {
    const int id=company::office(*this,rank);
    if(!id || find(id)->health<40 || !control(id))return false;
    return true;
}
bool switchWatch() {
    if(party.active || patrol.active() || defense==Defense::Approaching || occupied() || recovery.active() ||
       (!onWatch && (away() || band.x>75.))) {
        message="Finish the current action and bring the company back to Alder Brook.";
        return false;
    }
    if(onWatch) {
        control(0);
        onWatch=false;
        message="F6 returns to the Long Watch.";
        return true;
    }
    watchStarted=onWatch=true;
    if(!officer && !watchOfficer(Role::Lieutenant)) watchOfficer(Role::Sergeant);
    message="Find the muster post by the road. Press E for a guide, or G when ready for battle.";
    return true;
}
static disk::Status unpackWatch(const std::string& body,std::array<std::string,4>& layers,std::string& core) {
    using disk::Status;
    const std::string tag="ALDER10 WATCH-1\n";
    if(body.compare(0,tag.size(),tag))return Status::Unsupported;
    size_t pos=tag.size();
    for(auto& layer:layers) {
        const auto end=body.find('\n',pos);
        if(end==std::string::npos || end-pos>5)return Status::Invalid;
        const auto length=body.substr(pos,end-pos);
        std::istringstream in(length);
        size_t n=0;
        if(!(in>>n) || n>32768 || std::to_string(n)!=length || n>=body.size()-end-1)return Status::Invalid;
        layer=body.substr(end+1,n);
        pos=end+1+n;
    }
    const auto old=disk::unpack(body.substr(pos));
    if(old.status!=Status::Valid)return old.status;
    if(old.generation!=1 || old.body.size()<7 || old.body.compare(0,5,"ALDER"))return Status::Invalid;
    if(old.body[5]<'1'||old.body[5]>'9'||old.body[6]!=' ')return Status::Unsupported;
    core=old.body;
    return Status::Valid;
}
bool readWatch(const std::array<std::string,4>& layers) {
    if(layers[0]!="0" && layers[0]!="1")return false;
    watchStarted=true;
    onWatch=layers[0]=="1";
    return frontier::decode(layers[1],works) && frontier::valid(works,*this) &&
        trail::decode(scouts,*this,layers[2]) && skirmish::load(patrol,*this,layers[3]) &&
        (!patrol.active() || onWatch) && (!onWatch || (defense!=Defense::Approaching && !occupied()));
}
std::string saveWatch() const {
    const auto base=saveWinter();
    if(!watchStarted || base.empty())return base;
    std::string body="ALDER10 WATCH-1\n";
    for(const auto& part:{std::to_string(int(onWatch)),frontier::encode(works),trail::encode(scouts),skirmish::save(patrol)})
        body+=std::to_string(part.size())+"\n"+part;
    return disk::pack(1,body+base);
}
bool loadWatch(const std::string& data) {
    const auto record=disk::unpack(data);
    if(record.status!=disk::Status::Valid || record.generation!=1)return false;
    if(record.body.compare(0,8,"ALDER10 "))return loadWinter(data);
    std::array<std::string,4> layers;
    std::string core;
    Story next;
    if(unpackWatch(record.body,layers,core)!=disk::Status::Valid || !next.loadWinter(disk::pack(1,core)) ||
       !next.readWatch(layers) || next.saveWatch()!=data)return false;
    next.message="Long Watch restored.";
    *this=std::move(next);
    return true;
}
