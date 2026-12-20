#include "Village.h"
#include "Homestead.h"
#include "Yard.h"
#include "CrossingDefense.h"
#include "MorrowCrossing.h"
#include "Company.h"
#include "CompanyMarch.h"
#include "OrchardRoad.h"
#include "Haul.h"
#include "GeneralSave.h"
#include "Record.h"
#include "../Characters/HousePaths.h"
#include <set>
#include <cmath>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>

namespace rev {
namespace {
constexpr int MaxPeople=5000;
constexpr auto& Lots=home::Lots;
constexpr Kind Seed[]={Kind::Farm,Kind::Farm,Kind::Lumber,Kind::Workshop,Kind::House,Kind::House};
bool pay(Stock& store, Stock price) { return economy::spend(store,price); }
double distance(Point a,Point b) { return std::hypot(a.x-b.x,a.y-b.y); }
using Span=terrain::MorrowCrossing;
static_assert(Crossing.x==(Span::West+Span::East)/2 && Crossing.y==0);
bool passable(Point p) { return ridge::legal(p); }
bool clearStep(Point p,Point q) { return Span::segment(p.x,p.y,q.x,q.y); }
Point slot(Point center, int index) {
    Point goal{std::clamp(center.x-1.45*(index/6),-48.,mill::End),
               std::clamp(center.y+((index%6)-2.5)*1.24,-40.,40.)};
    // Split each rank of six into two staggered rows of three at the deck.
    if(goal.x>Span::Left && goal.x<Span::Right) {
        goal.x+=(index%6<3?.45:-.45);
        goal.y=(index%3-1)*.95;
    }
    return goal;
}
}
Village::Village() {
    for(int i=0;i<int(laborOrder.size());++i) laborOrder[i]=i+1;
    for(int i=0;i<6;++i) buildings.push_back({Seed[i],Lots[i]});
    company::startCompany(*this);
    for(int i=0;i<24;++i) people[i].pos=slot(band,i);
    message="Hold the bridge. Right-click the crossing, then B to begin.";
}
int Village::workers() const {
    int labor=88;
    for(const auto& b:buildings) if(b.kind==Kind::House) labor+=4;
    return labor-company::unavailableLocals(*this)-int(shift.away())-2*int(site.active())-2*int(care.reserved());
}
int Village::staffingTarget(int index) const {
    if(index<0 || index>=int(buildings.size())) return 0;
    const auto& lot=buildings[index];
    const int cap=economy::plan(lot.kind).jobs;
    return lot.target<0 ? cap : std::min(cap,lot.target);
}
namespace {
int jobsBefore(const Village& v,int index) {
    int count=0;
    for(int i=0;i<index;++i) count+=v.staffingTarget(i);
    return count;
}
}
int Village::handsAt(int index) const {
    if(index<0 || index>=int(buildings.size())) return 0;
    return std::clamp(workers()-jobsBefore(*this,index),0,staffingTarget(index));
}
int Village::idleWorkers() const {
    return std::max(0,workers()-jobsBefore(*this,int(buildings.size())));
}
int Village::workerAt(int index,int seat) const {
    if(seat<0 || seat>=handsAt(index)) return 0;
    return laborOrder[jobsBefore(*this,index)+seat];
}
int Village::nextVolunteer() const {
    const int available=workers();
    if(available<=0 || available>int(laborOrder.size())) return 0;
    return laborOrder[available-std::max(1,idleWorkers())];
}
std::string Village::civilianName(int id) const {
    if(const auto* r=resident(id))return r->name;
    // Permanent household register. Names never depend on the job, rank or current company size.
    static constexpr const char* Given[]={"Ezra","Amos","Jonas","Isaiah","Enoch","Caleb","Reuben",
        "Solomon","Elijah","Asa","Nathan","Abel","Joseph","Jesse","Gideon","Daniel","John"};
    static constexpr const char* Family[]={"Pike","Holt","Wheeler","Munroe","Winthrop","Avery","Fiske","Whiting"};
    if(id<1 || id>int(laborOrder.size())) return {};
    const int n=id-1;
    return std::string(Given[n%17])+" "+Family[(n/17+(n%17)*3)%8];
}
bool Village::setStaffing(int index,int target) {
    if(index<0 || index>=int(buildings.size())) return false;
    auto& lot=buildings[index];
    const int limit=economy::plan(lot.kind).jobs;
    const int old=staffingTarget(index);
    if(!limit || target<0 || target>limit || target==old) return false;
    const int available=workers();
    if(available<0 || available>int(laborOrder.size())) return false;
    const Village previousState=*this;
    const int before=jobsBefore(*this,index);
    const int assigned=available-idleWorkers();
    const int local=handsAt(index);
    // Keep every other worker at their current site. The last hands released are
    // first in line at the next opening. A shortage fills in plot order.
    auto first=laborOrder.begin();
    if(target<local) {
        std::rotate(first+before+target,first+before+local,first+assigned);
    } else if(target>old) {
        if(available-assigned<target-old || local<old) return false;
        std::rotate(first+before+old,first+assigned,first+assigned+target-old);
    }
    lot.target=target==limit?-1:target;
    if(!refreshJourneys()) {*this=previousState;return false;}
    message="Work book updated. "+std::to_string(idleWorkers())+" workers available.";
    return true;
}
int Village::count() const { return company::activeCount(*this); }
const Member* Village::find(int id) const {
    return id>0 && id<=int(people.size()) && people[id-1].id==id?&people[id-1]:nullptr;
}
int Village::officerId(Role role) const {
    return company::office(*this,role);
}
bool Village::setRidgeClosed(bool closed) {
    // A book choice may change access while time is held. A returning
    // officer needs the path already promised to them until they rejoin.
    if(!orderedMarch || ridgeClosed==closed || (closed && ridgeReturning))return false;
    if(closed&&mill::inside(ridge::Cut,band.x,band.y,.38))return false;
    if(closed)for(const auto& m:people)
        if(mill::inside(ridge::Cut,m.pos.x,m.pos.y,.38))return false;
    ridgeClosed=closed;return true;
}
bool Village::control(int id) {
    if(!ridge::handBack(*this,id))return false;
    if(company::control(*this,id)) return true;
    message="Choose a serving lieutenant or sergeant."; return false;
}
bool Village::away() const {
    if(band.x>mill::Join || destination.x>mill::Join || (delay && pending.x>mill::Join))return true;
    for(const auto& p:people)if(company::personal(p) && p.pos.x>mill::Join)return true;
    return false;
}
bool Village::walk(Point delta) {
    if(paused || !officer || !(distance({},delta)<=1.25)) return false;
    auto& p=people[officer-1].pos;
    Point next{p.x+delta.x,p.y+delta.y};
    if(!ridge::mainRoad(p)||!ridge::mainRoad(next)){
        if(defense==Defense::Approaching || !ridge::clear(p,next,ridgeClosed) ||
           !march::officerStep(*this,p,next))return false;
        orderedMarch=true;p=next;return true;
    }
    if(orderedMarch)next=march::slideOfficer(*this,p,next);
    if(!clearStep(p,next) || !mill::clearRoadside(p,next))return false;
    if(next.x>mill::Join && defense==Defense::Approaching) {
        message="Finish the defense before taking Mill Road.";return false;
    }
    if(next.x>mill::Join)orderedMarch=true;
    for(const auto& b:buildings)
        if(std::abs(next.x-b.pos.x)<4.1 && std::abs(next.y-b.pos.y)<4.1) return false;
    if(std::abs(next.x)<4 && std::abs(next.y+6)<3.5) return false;
    p=next; return true;
}
bool Village::order(Point target) {
    if(const int stop=ridge::stop(target))target=ridge::center(stop);
    if(!ridge::validDestination(target)||count()==0) { message="Choose dry ground or the bridge."; return false; }
    for(const auto& b:mill::Roadside)if(mill::inside(b,target.x,target.y,.23)) {
        message="Choose open ground beside the store.";return false;
    }
    // The first file stands 45 cm ahead of its marker.
    if(target.x>mill::Join-.45 && defense==Defense::Approaching) {
        message="Finish the defense before taking Mill Road.";return false;
    }
    if(target.x>mill::Join)orderedMarch=true;
    pending=target; delay=3+int(distance(Depot,band)*Hz/18);
    message="Courier dispatched to the company."; return true;
}
bool Village::build(Kind kind) {
    if(int(kind)<0 || int(kind)>3 || buildings.size()+int(site.active())>=16) { message="No open plot."; return false; }
    Village probe=*this;
    probe.buildings.push_back({kind,Lots[buildings.size()]});
    if(!probe.validHomestead()) {message="This plot must stay clear for the homestead and its delivery.";return false;}
    const Village previousState=*this;
    if(!economy::construct(town,kind)) { message="More timber and funds needed."; return false; }
    buildings.push_back({kind,Lots[buildings.size()]});
    if(!refreshJourneys()) {*this=previousState;return false;}
    message="New plot opened. Workers reassigned."; return true;
}
bool Village::recruit(bool local) { return recruitPerson(local); }
bool Village::recruitPerson(bool local,int namedCivilian) {
    if(count()>=BandCap || people.size()>=MaxPeople) { message="Roster full."; return false; }
    if(local && !workers()) { message="No local workers available."; return false; }
    if(away()) {
        message="Bring the company back to Alder Brook to recruit.";return false;
    }
    if(pack.food>inventory::PackLimit.food-2 || pack.ammunition>inventory::PackLimit.ammunition-6) {
        message="Carried stores full."; return false;
    }
    const int available=workers();
    int post=available-std::max(1,idleWorkers());
    if(local && namedCivilian) {
        const auto found=std::find(laborOrder.begin(),laborOrder.begin()+available,namedCivilian);
        if(found==laborOrder.begin()+available)return false;
        post=int(found-laborOrder.begin());
    }
    const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24);
    if(local && (post<0 || end>int(laborOrder.size()) || post>=end)) return false;
    const int residentWorkplace=local?workerLot(laborOrder[post]):-1;
    const Village previousState=*this;
    if(!company::recruit(*this,local,available)) { message="Need provisions, funds and equipment."; return false; }
    if(orderedMarch && !march::placeRecruit(*this)){*this=previousState;message="Make room near the company before recruiting.";return false;}
    if(local) {
        auto& person=people.back();
        const int civilian=laborOrder[post];
        person.name=civilianName(civilian);
        for(auto& r:residents)if(r.id==civilian) {
            const int workplace=residentWorkplace;
            if(workplace>=0) {
                const int target=staffingTarget(workplace)-1;
                buildings[workplace].target=target;
            }
            r.member=person.id;
            r.journeyLot=-1;r.journeyElapsed=r.journeyDuration=0;r.journey={person.pos};
            r.history.push_back("Volunteered for the company at tick "+std::to_string(ticks)+".");
            if(r.history.size()>32)r.history.erase(r.history.begin()+1);
            person.trade=r.trade;person.trait=r.trait;person.relation=r.family+" / "+r.relation;
            for(const auto& event:r.history)company::recordEvent(person,event);
        }
        company::recordEvent(person,"Left the Alder Brook work register at tick "+std::to_string(ticks)+".");
        // Keep departed residents out of the active prefix even after building houses.
        std::rotate(laborOrder.begin()+post,laborOrder.begin()+post+1,laborOrder.begin()+end);
    }
    if(!orderedMarch) {
        const int preferred=count()-1;
        // A casualty can leave a gap before the formation settles. Use a clear seat
        // immediately rather than materializing on top of a returning companion.
        people.back().pos=slot(band,preferred);
        for(int k=0;k<BandCap;++k) {
            const Point candidate=slot(band,(preferred+k)%BandCap);
            if(passable(candidate) && std::none_of(people.begin(),people.end()-1,[&](const Member& m){
                return company::personal(m) && distance(m.pos,candidate)<.75;
            })) {people.back().pos=candidate;break;}
        }
    }
    if(!refreshJourneys()) {*this=previousState;return false;}
    message=people.back().name+(local?" left civilian work.":" joined from outside."); return true;
}
bool Village::appoint(int id,Role role) {
    if(!company::appoint(*this,id,role)) {message="Choose a companion between defenses."; return false;}
    message=find(id)->name+" now serves as an officer."; return true;
}
bool Village::commission(int id) {
    if(away()) {message="Recall the company and its officers before commissioning.";return false;}
    if(!company::commission(*this,id)) {
        message=defense==Defense::Approaching?"Finish the defense first.":"Need 60 loyalty, six volunteers, 57 funds, 28 food, 42 supply.";
        return false;
    }
    auto& f=forces.back();
    generals::bindCommission(*this,f,f.strategy);
    message=find(id)->name+" leads seven independently."; return true;
}
bool Village::fund(int leader,bool enable) {
    for(auto& f:forces) if(f.leader==leader) {
        f.funded=enable; message=enable?"Recruitment support restored.":"Recruitment support suspended."; return true;
    }
    return false;
}
bool Village::council(Policy policy) {
    if(cooldown>0) { message="Council meets again after the cooldown."; return false; }
    const bool harvest=policy==Policy::Harvest, levy=policy==Policy::Levy;
    if((!harvest && !levy && policy!=Policy::Relief) ||
       !pay(town,harvest?Stock{0,0,30}:levy?Stock{20,0,10}:Stock{40,0,20})) {
        message="Insufficient stores for this policy."; return false;
    }
    if(levy) town.funds+=60;
    support=std::clamp(support+(harvest?5:levy?-6:9),0,100);
    for(auto& p:people) {
        if(!p.health) continue;
        const bool generous=p.trait=="generous" || p.trait=="compassionate";
        const bool farmer=p.trade=="farmer", ambitious=p.trait=="ambitious";
        const int impact=harvest?((farmer || p.trade=="miller"?5:1)-(ambitious?3:0)+(p.trait=="cautious"?2:0)):
            levy?((ambitious || p.trait=="disciplined"?4:-2)-(generous||farmer?3:0)):
            ((generous?6:2)-(p.trait=="pragmatic"?4:0));
        p.loyalty=std::clamp(p.loyalty+impact,0,100);
    }
    cooldown=30*Hz; message=harvest?"Harvest protected.":levy?"Levy collected. Support fell.":"Relief distributed."; return true;
}

}
namespace rev {
namespace {
void approach(Point& pos,Point goal,double amount) {
    if(pos.x>mill::Join || goal.x>mill::Join)goal=terrain::roadWaypoint(pos,goal);
    else if(!clearStep(pos,goal)) {
        // Line up on this bank, then reach the opposite lip before turning.
        const bool enter=std::abs(pos.y)>Span::Limit;
        const double bank=enter?pos.x:goal.x;
        goal={bank<=Span::Left?Span::Left:Span::Right,0};
    }
    const double d=distance(pos,goal);
    if(d<=amount) pos=goal;
    else {pos.x+=(goal.x-pos.x)*amount/d; pos.y+=(goal.y-pos.y)*amount/d;}
}
// Steer around the possessed officer instead of moving through the camera.
// Use only this tick's positions, so save/reload needs no hidden avoidance state.
void follow(Point& pos,Point goal,const Member* controlled) {
    constexpr double stride=4.0/Hz, radius=.85;
    Point next=pos;
    approach(next,goal,stride);
    if(!controlled || distance(next,controlled->pos)>=radius) { pos=next; return; }
    const Point center=controlled->pos;
    const double d=distance(pos,center);
    const double nx=d>1e-8?(pos.x-center.x)/d:1.;
    const double ny=d>1e-8?(pos.y-center.y)/d:0.;
    // A controlled member can walk into a rank. Separate at normal marching speed.
    if(d<radius-1e-7) {
        const double push=std::min(stride,radius-d);
        next={pos.x+nx*push,pos.y+ny*push};
        if(clearStep(pos,next)) { pos=next; return; }
    }
    if(distance(goal,center)<radius) return;
    const double side=nx*(goal.y-center.y)-ny*(goal.x-center.x)>=0?1.:-1.;
    for(double turn:{side,-side}) {
        Point tangent{pos.x-turn*ny*stride,pos.y+turn*nx*stride};
        if(clearStep(pos,tangent)) { pos=tangent; return; }
    }
}
bool validStock(Stock s) {
    for(int value:{s.food,s.timber,s.funds,s.arms,s.ammunition})
        if(value<0 || value>1000000000) return false;
    return true;
}
}
// Preserve the position of every other working civilian. Moving the reserved
// name with the enlistment boundary keeps housing and hiring from duplicating it.
bool Village::reserveHand(int lot,Duty reason) {
    if((reason==Duty::Shelter && shift.duty!=Duty::Normal) ||
       (reason==Duty::Hurt && shift.duty!=Duty::Late) ||
       (reason!=Duty::Shelter && reason!=Duty::Hurt)) return false;
    if(lot<0 || lot>=int(buildings.size()))return false;
    const int seats=staffingTarget(lot),countHere=handsAt(lot);
    const int end=int(laborOrder.size())-(company::unavailableLocals(*this)-24);
    if(end<workers() || end>int(laborOrder.size()) || countHere<1)return false;
    const int start=jobsBefore(*this,lot);
    auto a=laborOrder.begin();
    auto id=std::find(a+start,a+start+countHere,3);
    if(id==a+start+countHere)return false;
    const Village previousState=*this;
    std::rotate(id,id+1,a+end);
    buildings[lot].target=seats-1;
    shift={reason,lot,seats,0,reason==Duty::Hurt?45*Hz:0};
    if(!refreshJourneys()) {*this=previousState;return false;}
    return true;
}
bool Village::coverHand() {
    const int lot=shift.lot;
    if(!shift.away() || shift.cover || idleWorkers()<1 ||
        staffingTarget(lot)!=shift.seats-1 || shift.seats<=0)return false;
    if(!setStaffing(lot,shift.seats))return false;
    shift.cover=workerAt(lot,shift.seats-1);
    return true;
}
bool Village::releaseHand() {
    if(!shift.away() || shift.lot<0 || shift.lot>=int(buildings.size()))return false;
    auto first=laborOrder.begin();
    const int last=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-1;
    const int slotBefore=workers()-idleWorkers();
    if(last<workers() || last>=int(laborOrder.size()) || laborOrder[last]!=3)return false;
    const Village previousState=*this;
    const int lot=shift.lot;
    int pos=-1;
    // Replace an explicitly designated relief hand only if still at this site.
    if(shift.cover)for(int n=0;n<handsAt(lot);++n)
        if(workerAt(lot,n)==shift.cover)pos=jobsBefore(*this,lot)+n;
    if(pos>=0)std::swap(laborOrder[pos],laborOrder[last]);
    std::rotate(first+slotBefore,first+last,first+last+1);
    shift.duty=shift.duty==Duty::Shelter?Duty::Returned:Duty::Healed;
    shift.rest=0;
    // On a shortage, the returning hand fills the next work opening in
    // ordinary plot order. Never evict a person assigned manually.
    if(pos<0 && staffingTarget(lot)==shift.seats-1) {
        if(idleWorkers()>0)setStaffing(lot,shift.seats);
        else {
            const int start=jobsBefore(*this,lot);
            const int place=start+std::min(shift.seats-1,handsAt(lot));
            if(place<=slotBefore)std::rotate(first+place,first+slotBefore,first+slotBefore+1);
            buildings[lot].target=shift.seats==economy::plan(buildings[lot].kind).jobs?-1:shift.seats;
        }
    }
    if(!refreshJourneys()) {*this=previousState;return false;}
    return true;
}
bool Village::validShift() const {
    if(heldAt<0 || heldAt>ticks || (heldAt && (defense!=Defense::Won || heldAt<45*Hz)))return false;
    const auto& h=shift;
    if(h.duty==Duty::Normal)return h.lot==-1 && !h.seats && !h.cover && !h.rest;
    if(h.lot<0 || h.lot>=int(buildings.size()) || h.seats<1 ||
        h.seats>economy::plan(buildings[h.lot].kind).jobs ||
        h.cover<0 || h.cover>int(laborOrder.size()) || h.cover==3)return false;
    if(h.duty==Duty::Hurt) {
        if(h.rest<1 || h.rest>45*Hz || defense==Defense::Quiet)return false;
    } else if(h.rest!=0)return false;
    if(h.duty==Duty::Late || h.duty==Duty::Finished) {
        if(h.cover || (buildings[h.lot].kind!=Kind::Lumber && buildings[h.lot].kind!=Kind::Farm))return false;
    }
    if(h.away()) {
        const int stop=int(laborOrder.size())-(company::unavailableLocals(*this)-24)-1;
        if(stop<0 || stop>=int(laborOrder.size()) || stop<workers() || laborOrder[stop]!=3)return false;
    }
    return true;
}
#include "Household.inl"
#include "Care.inl"
#include "Homestead.inl"
bool Village::defend() {
    if(away() || (orderedMarch && (destination.x>mill::Join-.45 || (delay && pending.x>mill::Join-.45)))) {
        message="Recall the company and its officers from Mill Road before defending.";return false;
    }
    if(defense==Defense::Approaching) {message="Defense already underway."; return false;}
    defense=Defense::Approaching; raid=pressure=heldAt=0;
    message="British column approaching. Hold the bridge for 60 points."; return true;
}
int Village::alliedReady() const {
    int ready=0;
    for(const auto& f:forces)if(f.strategy.metres==generals::RoadLength &&
        f.strategy.mission==generals::Mission::GuardRoute) {
        for(const auto& p:people)if(p.force==f.leader && p.health>=generals::MinHealth)++ready;
    }
    return ready;
}
double Village::enemyX() const { return crossing::front(*this); }
Point Village::wagonPosition() const {return haul::position(wagon);}
void Village::step(int n,economy::CartHelp help,int farmSite) {
    advanceTicks(n,false,false,help,farmSite);
}
void Village::stepRecovery(int n,bool occupied,economy::CartHelp help,int farmSite) {
    advanceTicks(n,occupied,true,help,farmSite);
}
void Village::advanceTicks(int n,bool occupied,bool recovering,economy::CartHelp help,int farmSite,const std::vector<int>* awayIds) {
    if(paused || n<=0) return;
    haul::Manifest manifest{trips,static_cast<haul::Priority>(priority)};
    auto route=haul::bind(*this,manifest);
    for(int i=0;i<n && ticks<2000000000;++i) {
        ++ticks;
        if(cooldown) --cooldown;
        if(delay && !--delay) destination=pending;
        const bool onRidge=ridge::process(*this);
        if(!onRidge)approach(band,ridge::stop(destination)?ridge::Fork:destination,3.5/Hz);
        int personal=0;
        const Member* controlled=find(officer);
        if(orderedMarch && !onRidge)march::step(*this,farmSite);
        for(auto& m:people) if(company::personal(m)) {
            const int index=personal++;
            Point goal=slot(band,index);
            if(!orderedMarch && m.id!=officer) follow(m.pos,goal,controlled);
        }
        if(!occupied && defense!=Defense::Approaching) {advanceResidents();advanceCare();}
        if(ticks%Hz==0 && !occupied) {
            economy::Report report;
            help.dependents=int(shift.away())+2*int(site.active())+2*int(care.reserved());
            const auto presence=workPresence();
            economy::second(town,pack,carry,{workers(),0},personal,buildings,false,report,help,&presence);
            if(report.townHungry) message="Stores empty. Build a farm or retain more food.";
        }
        if(!occupied && defense!=Defense::Approaching)advanceHouse();
        const auto event=occupied?haul::Event::Obstructed:route.step(personal);
        trips=manifest.serial;
        if(!recovering) inventory::pickup(*this,route);
        if(!occupied) inventory::issueNearby(*this);
        if(event==haul::Event::Delivered && defense==Defense::Approaching && distance(band,Crossing)<9)
            pressure=std::min(100,pressure+5);
        for(auto& f:forces) {
            auto& s=f.strategy;
            if(ticks-s.lastTick==Hz) {
                Member candidate;
                if(s.hireClock>=59) {
                    candidate=company::makeMember(int(people.size())+1,false,Depot);
                    candidate.history.clear();
                }
                const auto result=generals::advance(*this,f,s,{},candidate.id?&candidate:nullptr);
                if(result.successor) message=find(result.successor)->name+" leads the independent command.";
            }
        }
        if(defense==Defense::Approaching) {
            ++raid;
            if(raid%Hz!=0)continue;
            const int guarding=alliedReady();
            const auto state=crossing::inspect(*this,guarding);
            const bool supplied=crossing::needsSupplies(state) && inventory::spend(*this,{1,3});
            const auto outcome=crossing::second(*this,supplied,guarding);
            pressure=outcome.pressure;
            if(outcome.finished) {
                const bool won=outcome.won;
                if(won)heldAt=ticks;
                defense=won?Defense::Won:Defense::Lost;
                support=std::clamp(support+(won?3:-8),0,100);
                if(!won) blocked=true;
                int wounded=outcome.wounds;
                for(auto it=people.rbegin(); it!=people.rend() && wounded>0; ++it) if(company::personal(*it)) {
                    company::setHealth(*this,it->id,std::max(1,it->health-(won?10:25)));
                    --wounded;
                }
                message=won?"Crossing held. The company regroups.":"Crossing lost. X restores the road. B to rally again.";
            }
        } else if(!occupied && ticks%(15*Hz)==0 && town.food>10) {
            for(auto& m:people) if(company::personal(m) && m.health<100) {
                // The home kitchen cannot treat people still behind the British line.
                if(awayIds && std::find(awayIds->begin(),awayIds->end(),m.id)!=awayIds->end())continue;
                --town.food; company::setHealth(*this,m.id,std::min(100,m.health+5)); break;
            }
        }
    }
}
}

namespace rev {
namespace {
bool validLabor(const Village& v) {
    std::array<bool,136> seen{};
    for(int id:v.laborOrder) {
        if(id<1 || id>int(seen.size()) || seen[id-1]) return false;
        seen[id-1]=true;
    }
    for(const auto& b:v.buildings) {
        const int capacity=economy::plan(b.kind).jobs;
        if(capacity<0 || b.target < -1 || (b.target>=0 && b.target>=capacity)) return false;
    }
    return true;
}
bool managedLabor(const Village& v) {
    for(const auto& b:v.buildings) if(b.target!=-1) return true;
    for(size_t i=0;i<v.laborOrder.size();++i) if(v.laborOrder[i]!=int(i)+1) return true;
    return false;
}
bool validState(Village& v) {
    if(v.ticks<0 || v.ticks>=2000000000 || v.delay<0 || v.delay>mill::Courier || (!v.orderedMarch && mill::extended(v)) ||
        v.cooldown<0 || v.cooldown>30*Hz || v.support<0 || v.support>100 ||
        v.priority<0 || v.priority>2 || v.trips<0 || v.trips>v.ticks ||
        v.raid<0 || v.raid>45*Hz || v.pressure<0 || v.pressure>100 ||
        !passable(v.pending) || !passable(v.destination) || !passable(v.band) ||
        !v.carry.valid() || !validStock(v.army) || !validStock(v.town) ||
        !validStock(v.cargo) || v.workers()<0 || !company::validRoster(v) || !validLabor(v) ||
        !v.validShift() || !v.validHomestead() || !v.validResidents() || !v.validCare()) return false;
    if(v.defense==Defense::Quiet && (v.raid || v.pressure)) return false;
    if(v.defense==Defense::Approaching && v.raid>=45*Hz) return false;
    if(v.defense==Defense::Lost && (v.raid!=45*Hz || v.pressure>=60)) return false;
    if(v.defense==Defense::Won && (v.raid!=45*Hz || v.pressure<60)) return false;
    haul::Manifest manifest{v.trips,static_cast<haul::Priority>(v.priority)};
    if(!haul::bind(v,manifest).consistent()) return false;
    for(size_t i=0;i<v.buildings.size();++i) {
        const auto& b=v.buildings[i];
        if(i<6 && (b.pos.x!=Lots[i].x || b.pos.y!=Lots[i].y || b.kind!=Seed[i])) return false;
    }
    int next=1, localOrdinal=0;
    for(const auto& p:v.people) {
        if(p.id!=next++ || p.health<0 || !passable(p.pos) || (p.force && company::fieldOffice(p.role)) ||
           (p.id<=24 && !p.local)) return false;
        const auto expected=company::makeMember(p.id,p.local,p.pos);
        bool knownName=p.name==(p.id==1?"Nathaniel Mercer":p.id==2?"Isaac Ward":expected.name);
        if(p.local && p.id>24) {
            if(localOrdinal>=int(v.laborOrder.size())) return false;
            knownName=knownName || p.name==v.civilianName(v.laborOrder[v.laborOrder.size()-1-localOrdinal]);
            ++localOrdinal;
        }
        if(!knownName) return false;
    }
    for(const auto& f:v.forces) {
        const auto& s=f.strategy;
        if(!validStock(f.stores) || f.founded<0 || f.founded>v.ticks || f.stores.funds ||
           f.stores.arms || f.stores.timber || !generals::consistent(v,f,s)) return false;
        int total=0, living=0;
        for(const auto& p:v.people) if(p.force==f.leader) {
            ++total;
            if(p.health>0) ++living;
        }
        if(total<7 || living>generals::SliceRoster) return false;
    }
    return true;
}
bool safeText(const std::string& value) {
    if(value.empty() || value.size()>256) return false;
    for(unsigned char c:value) if(c<32 || c>126) return false;
    return true;
}
}
std::string Village::save() const { return saveLayout(false); }
std::string Village::saveLayout(bool legacy) const {
    std::ostringstream o; o.imbue(std::locale::classic()); o<<std::setprecision(17);
    const bool formation=!legacy && orderedMarch;
    const bool distant=mill::extended(*this);
    const bool upland=ridge::usesRidge(*this);
    if(upland&&(!formation||!ridge::valid(*this)))return {};
    if(!formation && distant)return {};
    bool worksites=!legacy && (formation || (site.active() && site.kind==Kind::Lumber));
    if(!legacy)for(size_t i=6;i<buildings.size() && i<std::size(Lots);++i)
        worksites=worksites || (buildings[i].kind==Kind::Lumber &&
            (buildings[i].pos.x!=Lots[i].x || buildings[i].pos.y!=Lots[i].y));
    const bool households=!legacy && (worksites || !residents.empty());
    bool homes=!legacy && (site.active() || households);
    if(!legacy)for(size_t i=0;i<buildings.size() && i<std::size(Lots);++i)
        homes=homes || buildings[i].pos.x!=Lots[i].x || buildings[i].pos.y!=Lots[i].y;
    const bool expanded=!legacy && (homes || heldAt || shift.duty!=Duty::Normal);
    const bool managed=!legacy && (expanded || managedLabor(*this));
    const bool caring=!legacy && (worksites || care.phase!=care::Phase::None);
    o<<"RV-VILLAGE "<<(legacy?1:formation?(upland?12:distant?11:10):worksites?9:caring?8:households?7:homes?6:expanded?5:managed?4:3)<<" massachusetts founder "<<std::quoted("Elias Mercer")<<'\n';
    if(formation)o<<"FORMATION 1\n";
    if(upland){
        o<<"RIDGE 1 "<<ridgeTick<<' '<<ridgeClosed<<' '<<ridgeReturning<<' '<<ridgePath.size();
        for(auto knot:ridgePath)o<<' '<<knot.x<<' '<<knot.y;
        o<<'\n';
    }
    auto stock=[&](const Stock& s) {o<<s.food<<' '<<s.timber<<' '<<s.funds<<' '<<s.arms<<' '<<s.ammunition<<'\n';};
    o<<ticks<<' '<<paused<<' '<<slow<<' '<<officer<<' '<<support<<' '<<cooldown<<' '
     <<int(defense)<<' '<<raid<<' '<<pressure<<'\n';
    if(expanded)o<<"WATCH "<<heldAt<<' '<<int(shift.duty)<<' '<<shift.lot<<' '<<shift.seats<<' '
                 <<shift.cover<<' '<<shift.rest<<'\n';
    if(homes) {
        o<<"HOME "<<site.pos.x<<' '<<site.pos.y<<' '<<site.elapsed<<' '<<site.crew[0]<<' '<<site.crew[1]<<'\n';
        if(worksites) {
            o<<"SITEWORK "<<int(site.kind)<<' '<<site.delivery<<' '<<site.path.size()<<'\n';
            for(Point p:site.path)o<<p.x<<' '<<p.y<<'\n';
        }
        o<<"SITEPOSE";
        const bool retained=hasSiteEncoding && encodedSite.pos.x==site.pos.x && encodedSite.pos.y==site.pos.y &&
            encodedSite.elapsed==site.elapsed && encodedSite.crew[0]==site.crew[0] && encodedSite.crew[1]==site.crew[1] &&
            encodedSite.kind==site.kind && encodedSite.delivery==site.delivery && yard::samePath(encodedSite.path,site.path);
        for(Point p:retained?encodedPoses:home::savedPoses(site))
            o<<' '<<p.x<<' '<<p.y;
        o<<'\n';
    }
    if(caring)o<<"CARE "<<int(care.phase)<<' '<<care.worker<<' '<<care.relative<<' '<<care.cover<<' '
        <<care.lot<<' '<<care.returnLot<<' '<<care.target<<' '<<care.started<<' '<<care.decided<<' '
        <<care.remaining<<' '<<care.resolved<<' '<<care.choice<<'\n';
    for(Point p:{band,destination,pending}) o<<p.x<<' '<<p.y<<' ';
    o<<delay<<'\n'<<wagon<<' '<<blocked<<' '<<trips<<' '<<priority<<'\n';
    stock(town); stock(army); stock(cargo);
    if(!legacy) stock(pack);
    o<<carry.food<<' '<<carry.timber<<' '<<carry.funds<<' '<<carry.arms<<' '<<carry.ammunition<<' '<<carry.armyFood<<'\n';
    o<<buildings.size()<<'\n';
    for(const auto& b:buildings) {
        o<<int(b.kind)<<' '<<b.pos.x<<' '<<b.pos.y;
        if(managed) o<<' '<<b.target;
        o<<'\n';
    }
    if(managed) {
        o<<"LABOR "<<laborOrder.size();
        for(int id:laborOrder) o<<' '<<id;
        o<<'\n';
    }
    if(households) {
        o<<"RESIDENTS "<<residents.size()<<'\n';
        for(const auto& r:residents) {
            o<<r.id<<' '<<r.home<<' '<<r.age<<' '<<r.member<<' '<<r.journeyLot<<' '
             <<r.journeyElapsed<<' '<<r.journeyDuration<<' '<<r.journey.size()<<' '<<r.history.size()<<' '
             <<std::quoted(r.name)<<' '<<std::quoted(r.family)<<' '<<std::quoted(r.relation)<<' '
             <<std::quoted(r.trait)<<' '<<std::quoted(r.trade)<<'\n';
            for(Point p:r.journey)o<<p.x<<' '<<p.y<<'\n';
            for(const auto& event:r.history)o<<std::quoted(event)<<'\n';
        }
    }
    o<<people.size()<<'\n';
    for(const auto& p:people) {
        o<<p.id<<' '<<p.local<<' '<<p.health<<' '<<p.loyalty<<' '<<p.force<<' '<<int(p.role)<<' ';
        if(!legacy) o<<p.issuedAmmo<<' ';
        o<<p.pos.x<<' '<<p.pos.y<<' '<<std::quoted(p.name)<<' '<<std::quoted(p.trade)<<' '
         <<std::quoted(p.trait)<<' '<<std::quoted(p.relation)<<' '<<p.history.size()<<'\n';
        for(const auto& h:p.history) o<<std::quoted(h)<<'\n';
    }
    o<<forces.size()<<'\n';
    for(const auto& f:forces) {
        const auto& s=f.strategy;
        o<<f.leader<<' '<<f.founded<<' '<<f.funded<<' '<<std::quoted(f.objective)<<'\n';
        stock(f.stores);
        o<<s.force<<' '<<s.leader<<' '<<s.lastTick<<' '<<s.metres<<' '<<s.returning<<' '<<s.foodDebt<<' '
         <<s.hireClock<<' '<<int(s.mission)<<' '<<int(s.need)<<' '<<s.lastSerial<<' '<<int(s.petition)<<' '
         <<int(s.answer)<<' '<<s.commitment<<'\n';
    }
    return disk::pack(1,o.str());
}
bool Village::load(const std::string& data,bool migrate) {
    const auto record=disk::unpack(data);
    if(record.status!=disk::Status::Valid || record.generation!=1) return false;
    std::istringstream in(record.body); in.imbue(std::locale::classic());
    std::string header; std::getline(in,header);
    const bool legacy=header=="RV-VILLAGE 1 massachusetts founder \"Elias Mercer\"";
    const bool upland=header=="RV-VILLAGE 12 massachusetts founder \"Elias Mercer\"";
    const bool formation=upland || header=="RV-VILLAGE 11 massachusetts founder \"Elias Mercer\"" ||
        header=="RV-VILLAGE 10 massachusetts founder \"Elias Mercer\"";
    const bool worksites=formation || header=="RV-VILLAGE 9 massachusetts founder \"Elias Mercer\"";
    const bool caring=worksites || header=="RV-VILLAGE 8 massachusetts founder \"Elias Mercer\"";
    const bool households=caring || header=="RV-VILLAGE 7 massachusetts founder \"Elias Mercer\"";
    const bool homes=households || header=="RV-VILLAGE 6 massachusetts founder \"Elias Mercer\"";
    const bool expanded=homes || header=="RV-VILLAGE 5 massachusetts founder \"Elias Mercer\"";
    const bool managed=expanded || header=="RV-VILLAGE 4 massachusetts founder \"Elias Mercer\"";
    if(!legacy && !managed && header!="RV-VILLAGE 3 massachusetts founder \"Elias Mercer\"") return false;
    Village v; v.people.clear(); v.buildings.clear();
    v.orderedMarch=formation;
    if(formation) {
        std::string label;int mode=0;
        if(!(in>>label>>mode) || label!="FORMATION" || mode!=1)return false;
    }
    if(upland){
        std::string tag;int revision=0,points=0;
        if(!(in>>tag>>revision>>v.ridgeTick>>v.ridgeClosed>>v.ridgeReturning>>points)||
            tag!="RIDGE"||revision!=1||points<0||points>96)return false;
        for(int i=0;i<points;++i) {
            Point knot;
            if(!(in>>knot.x>>knot.y) || !ridge::whole(knot))return false;
            v.ridgePath.push_back(knot);
        }
    }
    v.pack={}; // Old records have only stored goods. Never invent issued balances.
    auto stock=[&](Stock& s){in>>s.food>>s.timber>>s.funds>>s.arms>>s.ammunition;};
    int d=0;
    if(!(in>>v.ticks>>v.paused>>v.slow>>v.officer>>v.support>>v.cooldown>>d>>v.raid>>v.pressure) || d<0 || d>3) return false;
    v.defense=static_cast<Defense>(d);
    if(expanded) {
        std::string label;
        int duty;
        if(!(in>>label>>v.heldAt>>duty>>v.shift.lot>>v.shift.seats>>v.shift.cover>>v.shift.rest) ||
            label!="WATCH" || duty<0 || duty>int(Duty::Finished))return false;
        v.shift.duty=static_cast<Duty>(duty);
    }
    if(homes) {
        std::string label;
        if(!(in>>label>>v.site.pos.x>>v.site.pos.y>>v.site.elapsed>>v.site.crew[0]>>v.site.crew[1]) || label!="HOME")return false;
        if(worksites) {
            int kind=0,count=0;
            if(!(in>>label>>kind>>v.site.delivery>>count) || label!="SITEWORK" || (kind!=1 && kind!=3) ||
               count<0 || count>12 || v.site.delivery<0 || v.site.delivery>180*Hz)return false;
            v.site.kind=static_cast<Kind>(kind);
            for(int i=0;i<count;++i) {
                Point p;if(!(in>>p.x>>p.y) || !std::isfinite(p.x) || !std::isfinite(p.y) ||
                    p.x< -48 || p.x>86 || p.y< -40 || p.y>40)return false;
                v.site.path.push_back(p);
            }
            if(v.site.kind==Kind::Lumber && (!v.site.active() || count<2 || v.site.delivery<1))return false;
            if(v.site.kind==Kind::House && (count || v.site.delivery))return false;
        }
        std::array<Point,3> pose{};
        if(!(in>>label) || label!="SITEPOSE")return false;
        for(auto& p:pose)if(!(in>>p.x>>p.y) || !std::isfinite(p.x) || !std::isfinite(p.y))return false;
        bool matches=false;
        for(bool reciprocal:{false,true}) {
            const auto expected=home::savedPoses(v.site,reciprocal);
            bool equal=true;
            for(size_t i=0;i<pose.size();++i)equal=equal && pose[i].x==expected[i].x && pose[i].y==expected[i].y;
            matches=matches || equal;
        }
        if(!matches)return false;
        v.hasSiteEncoding=true;v.encodedSite=v.site;v.encodedPoses=pose;
        // Canonical re-encoding still checks numeric spelling and all other bytes.
    }
    if(caring) {
        std::string label;int phase=0;auto& c=v.care;
        if(!(in>>label>>phase>>c.worker>>c.relative>>c.cover>>c.lot>>c.returnLot>>c.target>>c.started>>c.decided
            >>c.remaining>>c.resolved>>c.choice) || label!="CARE" || phase<(worksites?0:1) || phase>7)return false;
        c.phase=static_cast<care::Phase>(phase);
    }
    in>>v.band.x>>v.band.y>>v.destination.x>>v.destination.y>>v.pending.x>>v.pending.y>>v.delay;
    in>>v.wagon>>v.blocked>>v.trips>>v.priority;
    stock(v.town); stock(v.army); stock(v.cargo);
    if(!legacy) stock(v.pack);
    in>>v.carry.food>>v.carry.timber>>v.carry.funds>>v.carry.arms>>v.carry.ammunition>>v.carry.armyFood;
    int n=0;
    if(!(in>>n) || n<6 || n>16) return false;
    for(int i=0;i<n;++i) {
        Point pos; int k=0,target=-1;
        if(!(in>>k>>pos.x>>pos.y) || k<0 || k>3) return false;
        if(managed && !(in>>target)) return false;
        v.buildings.push_back({static_cast<Kind>(k),pos,target});
    }
    if(managed) {
        std::string tag; int count=0;
        if(!(in>>tag>>count) || tag!="LABOR" || count!=int(v.laborOrder.size())) return false;
        for(auto& id:v.laborOrder) if(!(in>>id)) return false;
    }
    if(!validLabor(v)) return false;
    if(households) {
        std::string label;int count=0;
        if(!(in>>label>>count) || label!="RESIDENTS" || count<(worksites?0:4) || count>40 || count%4)return false;
        for(int i=0;i<count;++i) {
            Resident r;int points=0,events=0;
            if(!(in>>r.id>>r.home>>r.age>>r.member>>r.journeyLot>>r.journeyElapsed>>r.journeyDuration>>points>>events
                 >>std::quoted(r.name)>>std::quoted(r.family)>>std::quoted(r.relation)>>std::quoted(r.trait)>>std::quoted(r.trade)) ||
                points<1 || points>12 || events<1 || events>32)return false;
            for(const auto* text:{&r.name,&r.family,&r.relation,&r.trait,&r.trade})if(!safeText(*text))return false;
            for(int j=0;j<points;++j) {Point p;if(!(in>>p.x>>p.y))return false;r.journey.push_back(p);}
            for(int j=0;j<events;++j) {std::string event;if(!(in>>std::quoted(event)) || !safeText(event))return false;r.history.push_back(event);}
            v.residents.push_back(std::move(r));
        }
    }
    if(!(in>>n) || n<24 || n>MaxPeople) return false;
    for(int i=0;i<n;++i) {
        Member p; int role=0,events=0;
        if(!(in>>p.id>>p.local>>p.health>>p.loyalty>>p.force>>role)) return false;
        if(!legacy && !(in>>p.issuedAmmo)) return false;
        if(!(in>>p.pos.x>>p.pos.y
            >>std::quoted(p.name)>>std::quoted(p.trade)>>std::quoted(p.trait)>>std::quoted(p.relation)>>events)
            || role<0 || role>3 || events<1 || events>4096 || !safeText(p.name) || !safeText(p.trade) ||
            !safeText(p.trait) || !safeText(p.relation)) return false;
        p.role=static_cast<Role>(role);
        for(int j=0;j<events;++j) {
            std::string entry;
            if(!(in>>std::quoted(entry)) || !safeText(entry)) return false;
            p.history.push_back(std::move(entry));
        }
        v.people.push_back(std::move(p));
    }
    if(!(in>>n) || n<0 || n>MaxPeople/7) return false;
    for(int i=0;i<n;++i) {
        Force f; auto& s=f.strategy;
        int mission=0,need=0,petition=0,answer=0;
        in>>f.leader>>f.founded>>f.funded>>std::quoted(f.objective);
        stock(f.stores);
        if(!(in>>s.force>>s.leader>>s.lastTick>>s.metres>>s.returning>>s.foodDebt>>s.hireClock>>mission>>need
              >>s.lastSerial>>petition>>answer>>s.commitment) || mission<0 || mission>4 || need<0 || need>4 ||
              petition<0 || petition>int(generals::Petition::PatrolRoad) ||
              answer<0 || answer>int(generals::Reply::NoSurvivors) || !safeText(f.objective)) return false;
        s.mission=static_cast<generals::Mission>(mission); s.need=static_cast<generals::Need>(need);
        s.petition=static_cast<generals::Petition>(petition);
        s.answer=static_cast<generals::Reply>(answer);
        v.forces.push_back(std::move(f));
    }
    if(v.saveLayout(legacy)!=data) return false;
    if(legacy) {
        // The first blockout used a 9-metre-wide deck and narrower river.
        // Check the old bounds before relocating anyone on the retired geometry.
        auto rebase=[](Point& p) {
            if(!(p.x>=-48 && p.x<=86 && p.y>=-40 && p.y<=40))return false;
            if(std::abs(p.x-Crossing.x)<3.5 && std::abs(p.y)>4.5)return false;
            if(!passable(p)) {
                if(std::abs(p.y)<=4.5) p.y*=Span::Limit/4.5;
                else p.x=p.x<Crossing.x?Span::Left:Span::Right;
            }
            return passable(p);
        };
        if(!rebase(v.band)||!rebase(v.destination)||!rebase(v.pending))return false;
        for(auto& m:v.people) if(!rebase(m.pos))return false;
    }
    if(!validState(v)||!ridge::valid(v)) return false;
    if(migrate && !households)v.migrateHouseholds();
    if(!v.validResidents())return false;
    v.message="Village restored."; *this=std::move(v); return true;
}
}
