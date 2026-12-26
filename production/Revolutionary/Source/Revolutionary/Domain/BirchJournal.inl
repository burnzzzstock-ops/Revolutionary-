// The expedition borrows people from the live roster. No detached copy of a
// soldier, a musket or a village stockpile can issue a second result.
scouting::State party{};
ambush::State op{};
spoils::State loot{};
bool raided=false, westTrail=false;
Point lookout() const {return westTrail?Point{-13.6,-30.1}:Point{3.7,-30.1};}
int sorties=0, homecoming=0, leg=0, jam=0;
Point rally{}, tow{};
double towYaw=0.;
#include "RoadContact.inl"
bool scoutReady() const {
    return onWatch && !party.active && !patrol.active() && !paused && !occupied();
}
// The commander signs a real commission. The volunteers, cartridges and
// supplies transfer through the same channel as a village appointment.
bool sawyerReady() const {
    if(!scoutReady() || officer || !loot.delivered || homefront::speaker(*this,sorties))return false;
    const auto* m=find(8);
    if(!m || !scouting::ready(m) || m->role!=Role::Companion ||
       !homefront::detail::remembers(*m,homefront::detail::roll(sorties)))return false;
    bool asked=false;
    for(const auto& note:m->history)
        if(note=="Volunteered to lead a road guard for the ferry families." ||
           note=="Offered to raise an independent company at the depot.")asked=true;
    if(!asked)return false;
    const auto plan=company::preview(*this,8);
    if(!plan.ready())return false;
    for(int id:plan.ids) {
        const auto* p=find(id);
        if(!scouting::ready(p) || p->role!=Role::Companion)return false;
    }
    return true;
}
bool signSawyer() {
    if(!sawyerReady() || !commission(8))return false;
    message="Sawyer takes six volunteers north. F7 follows his company on patrol.";
    return true;
}
int scoutCost() const {return loot.lodge?1:4;}
int scoutsHere(Point at,double meters) const {
    int n=0;
    for(int id:party.ids)if(const auto* m=find(id))
        if(skirmish::fit(*m) && inventory::nearby(m->pos,at,meters))++n;
    return n;
}
Point scoutPosition() const {
    if(const auto* m=find(officer))return m->pos;
    for(int id:party.ids)if(const auto* m=find(id))return m->pos;
    return band;
}
bool leaveBrook(const scouting::State& muster,bool west=false) {
    if(!scoutReady())return false;
    const int price=scoutCost();
    if(pack.food<price){message="The company needs "+std::to_string(price)+" food in the pack.";return false;}
    auto chosen=muster;
    if(!scouting::depart(chosen,*this))return false;
    party=std::move(chosen);
    pack.food-=price;
    op={};spoils::reset(loot);
    raided=true; ++sorties;westTrail=west;
    pursuit={};
    if(!hasRangers() && !sawyer::visible(detachment))sawyer::start(detachment,*this,west);
    tow={};towYaw=0.;leg=jam=0;rally={};
    message=west?"West Hollow. Take the narrow track and watch for the split birch.":
        "Birch Bend. The long sight line gives us time to pick our shot.";
    return true;
}
bool mayLead(int id) const {
    const auto* p=find(id);
    return p && skirmish::fit(*p) && company::fieldOffice(p->role) && scouting::contains(party,id);
}
bool noLeaders() const {
    if(party.active && !party.leader)return true;
    for(int id:party.ids)if(mayLead(id))return false;
    return true;
}
void followTrail(bool returning) {
    if(!party.active || !officer || paused)return;
    if(returning)leaveClearing();
    const Point p=scoutPosition();
    leg=returning?(p.y< -21?5:p.y< -13?6:7):(p.y< -20?4:p.y< -13?3:p.y< -3?2:1);
    if(returning && p.y> -2)leg=8;
    // Clear both piles of logs before wheeling the team south.
    if(returning && spoils::hauling(loot) && p.y< -32.)leg=10;
    jam=0;
    party.hidden=false;
    message=returning?"Follow the track to the quartermaster.":westTrail?
        "West Hollow. Take the left fork and hide when you reach cover.":"Head north and take cover at the felled birch.";
}
bool scoutWalk(Point delta) {
    if(!party.active || paused || !mayLead(officer))return false;
    auto& p=people[officer-1].pos;
    const auto origin=p;
    if(!walk(delta))return false;
    if(p.x< -47 || p.x>32 || p.y< -39.4 || p.y>20) {p=origin;return false;}
    return std::hypot(p.x-origin.x,p.y-origin.y)>.00001;
}
void walkRaidRoute() {
    if(!leg || !officer || noLeaders())return;
    // The officer approaches from the main road. The mounted courier
    // starts in the yard on the other side of the store wagon.
    const auto lane=ranging::path(rangingPatrol);
    const Point stops[]={{},{6.,-.5},{6.,-16.5},{1.,-20.5},lookout(),
                         {1.,-20.5},{6.65,-16.5},{6.65,-.5},{1.65,-.5},rally,{.35,-34.8},{.35,-27.},{lane[1].x,0.},lane[2],lane[3]};
    const Point target=stops[leg];
    const Point from=scoutPosition();
    const double dx=target.x-from.x,dy=target.y-from.y,dist=std::hypot(dx,dy);
    if(dist<.38) {
        if(leg==12 || leg==13)++leg;
        else if(leg==14){leg=0;message="Sawyer is just ahead. C to face the enemy. V to fire.";}
        else if(leg==10)leg=11;
        else if(leg==11)leg=5;
        else if(leg==4 || leg>=8) {
            message=leg==4?"The road is below us. H hides the party. Look west for horses.":
                leg==8?"Wait for the others, then E at the depot.":"Scouts reached the mark.";
            leg=0;
        } else ++leg;
        jam=0;
        return;
    }
    const double speed=std::min(dist,3.8*fieldSpeed()/Hz);
    scoutWalk({dx*speed/dist,dy*speed/dist});
    const auto p=scoutPosition();
    if(std::hypot(target.x-p.x,target.y-p.y)>dist-.004)++jam;
    else jam=0;
    if(jam>Hz) {message="Path blocked. Move with WASD and press F to rejoin the trail.";leg=jam=0;}
}
template<class Snapshot> void advanceRaid(const Snapshot& previous) {
    scouting::step(party,*this,previous,fieldSpeed(),spoils::hauling(loot));
    const auto p=scoutPosition();
    if(!reliefTrip && op.phase==ambush::Phase::Idle && p.y<=(westTrail?-24.:-20.) && !noLeaders())
        ambush::start(op,*this,party);
    if(op.active())ambush::step(op,*this,party);
    else if(op.captured() && !spoils::loaded(loot)) {
        // The firing line keeps loading during the walk to the cart.
        auto& muskets=op.fight;
        if(muskets.reload && !--muskets.reload)muskets.loaded=true;
        skirmish::tickDown(muskets.volleyReload);
        skirmish::tickDown(muskets.flash);skirmish::tickDown(muskets.volleyFlash);
        skirmish::tickDown(muskets.hitFlash);skirmish::tickDown(muskets.hurtFlash);
    }
    if(spoils::hauling(loot)) {
        const auto pos=scoutPosition();
        const double dx=pos.x-tow.x,dy=pos.y-tow.y,dist=std::hypot(dx,dy);
        if(dist>3.6) {
            const double stride=std::min(dist-3.6,3.9/Hz);
            tow.x+=stride*dx/dist;tow.y+=stride*dy/dist;
            // Keep the last heading on a slack lead so the team cannot pivot through a scout.
            towYaw=std::atan2(dy,dx)*57.29577951308-27.;
            if(towYaw< -180.)towYaw+=360.;
        }
        scouting::escort(party,*this,tow,towYaw);
    }
    if(pursuit.active())hunt::step(pursuit,*this,party,loot);
    if(noLeaders()) {
        leg=jam=0;
        if(scouting::disband(party,*this)) {
            dropCache();op={};pursuit={};spoils::reset(loot);homecoming=ticks;reliefTrip=false;
            message="The injured are home. The British kept the cargo.";
        }
    }
}
bool takePlunder(int choice) {
    if(!party.active || !op.captured() || !officer || paused)return false;
    const auto here=scoutPosition();
    const bool first=!spoils::loaded(loot);
    const bool ok=spoils::take(loot,*this,here,op.wagon,true,scoutsHere(op.wagon,10.),choice);
    if(ok && spoils::hauling(loot)){tow=op.wagon;towYaw=0.;}
    if(ok && first)hunt::start(pursuit,*this,party,op,loot,++plundered);
    return ok;
}
bool endRaid() {
    if(!party.active || paused || !officer)return false;
    const Point p=scoutPosition();
    if(!inventory::nearby(p,Depot,3.)) {message="Meet the quartermaster within three metres of the depot.";return false;}
    // Resolve delivery and roll call together. A lagging scout cannot cause a
    // half-committed payout, even if the player tries again after reloading.
    Story next=*this;
    const int hands=scoutsHere(Depot,9.);
    const bool full=spoils::loaded(loot);
    if(spoils::hauling(loot) && !inventory::nearby(tow,Depot,6.)) {
        message="Bring the captured wagon all the way up to the store.";return false;
    }
    if(counterattack.active()){message="Withdraw with F or hold the line first.";return false;}
    if(chests && !next.depositChests()){message=next.message;return false;}
    if(full && !spoils::deliver(next.loot,next,p,hands)) {message=next.message;return false;}
    const std::string receiptText=next.message;
    if(!scouting::disband(next.party,next)){message=next.message;return false;}
    if(full)homefront::nominate(next,sorties,party.ids);
    next.message=chests?receiptText:reliefTrip?"Scouts accounted for. Sawyer's company has the road.":full?receiptText:"The party returns empty-handed. The village keeps its wounded.";
    next.dropCache();next.reliefTrip=false;
    next.pursuit={};next.homecoming=ticks;next.leg=next.jam=0;next.op={};
    next.rally=next.tow={};next.towYaw=0.;
    *this=std::move(next);
    return true;
}
std::string raidData() const {
    std::ostringstream data;
    data.imbue(std::locale::classic());data.precision(17);
    data<<sorties<<' '<<homecoming<<' '<<(leg>11?0:leg)<<' '<<jam<<' '<<rally.x<<' '<<rally.y<<' '<<tow.x<<' '<<tow.y<<' '<<towYaw;
    // The original east run retains the exact 0.25 byte representation.
    if(westTrail)data<<" W";
    data<<roadData();
    return data.str();
}
static disk::Status splitRaid(const std::string& body,std::array<std::string,4>& layers,std::string& core) {
    using disk::Status;
    const std::string tag="ALDER11 BIRCH-1\n";
    if(body.compare(0,tag.size(),tag) && body.compare(0,tag.size(),"ALDER11 BIRCH-2\n"))
        return Status::Unsupported;
    size_t pos=tag.size();
    for(auto& layer:layers) {
        const auto end=body.find('\n',pos);
        if(end==std::string::npos || end-pos>5)return Status::Invalid;
        const auto length=body.substr(pos,end-pos);
        std::istringstream in(length);
        size_t n=0;
        if(!(in>>n) || n>32768 || std::to_string(n)!=length || n>=body.size()-end-1)return Status::Invalid;
        layer=body.substr(end+1,n);pos=end+1+n;
    }
    const auto old=disk::unpack(body.substr(pos));
    if(old.status!=Status::Valid)return old.status;
    if(old.generation!=1)return Status::Invalid;
    if(old.body.compare(0,8,"ALDER10 "))return Status::Unsupported;
    core=old.body;
    return Status::Valid;
}
bool restoreRaid(const std::array<std::string,4>& layers) {
    const auto route=layers[0].substr(0,layers[0].find('\n'));
    westTrail=route.size()>=2 && route.compare(route.size()-2,2," W")==0;
    std::istringstream in(layers[0]);in.imbue(std::locale::classic());
    if(!(in>>sorties>>homecoming>>leg>>jam>>rally.x>>rally.y>>tow.x>>tow.y>>towYaw) ||
       sorties<1 || sorties>10000000 || homecoming<0 || homecoming>ticks ||
       leg<0 || leg>11 || jam<0 || jam>Hz || std::abs(rally.x)>48 || std::abs(rally.y)>40 ||
       std::abs(tow.x)>50 || std::abs(tow.y)>42 || std::abs(towYaw)>181)return false;
    if(!scouting::decode(party,*this,layers[1]) || !ambush::load(op,*this,party,layers[2]) ||
       !spoils::decode(loot,layers[3]))return false;
    if(!restoreContact(layers[0]) || raidData()!=layers[0])return false;
    if((leg==10 || leg==11) && !spoils::hauling(loot))return false;
    raided=true;
    if(!party.active)return !leg && !op.active() && op.phase==ambush::Phase::Idle && !spoils::loaded(loot);
    return onWatch && !patrol.active() && !loot.delivered && spoils::used(loot)<=scoutsHere(Depot,100.) &&
        (!officer || mayLead(officer)) && (!spoils::loaded(loot) || op.captured());
}
std::string saveBirch() const {
    const auto base=saveWatch();
    if(!raided || base.empty())return base;
    std::string body=hasRoadRecord()?"ALDER11 BIRCH-2\n":"ALDER11 BIRCH-1\n";
    for(const auto& part:{raidData(),scouting::encode(party),ambush::save(op),spoils::encode(loot)})
        body+=std::to_string(part.size())+"\n"+part;
    return disk::pack(1,body+base);
}
bool loadBirch(const std::string& data) {
    const auto record=disk::unpack(data);
    if(record.status!=disk::Status::Valid || record.generation!=1)return false;
    if(record.body.compare(0,8,"ALDER11 "))return loadWatch(data);
    std::array<std::string,4> layers;
    std::string core;
    Story next;
    if(splitRaid(record.body,layers,core)!=disk::Status::Valid || !next.loadWatch(disk::pack(1,core)) ||
       !next.restoreRaid(layers) || next.saveBirch()!=data)return false;
    next.message="Birch Road restored.";
    *this=std::move(next);
    return true;
}
