#include "Domain/Story.h"
#include "Domain/Yard.h"
#include "Domain/VillageCodec.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
using namespace rev;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static void roundtrip(const Village& v) {
    CHECK(v.validHomestead() && v.validResidents() && v.validShift() && v.validCare());
    int employed=0;for(int i=0;i<int(v.buildings.size());++i)employed+=v.handsAt(i);
    CHECK(employed+v.idleWorkers()==v.workers());
    CHECK(std::set<int>(v.laborOrder.begin(),v.laborOrder.end()).size()==136);
    Village copy;copy.orderedMarch=false;const auto bytes=v.save();CHECK(copy.load(bytes) && copy.save()==bytes);
    disk::VillageCodec codec;CHECK(codec.decode(codec.encode(v),copy)==disk::Status::Valid);
    CHECK(copy.save()==bytes);
}
static void roundtrip(const Story& s) {
    roundtrip(static_cast<const Village&>(s));Story copy;copy.orderedMarch=false;CHECK(copy.load(s.save()) && copy.save()==s.save());
}
static void reject(Village& v,const char* from,const char* to) {
    auto body=disk::unpack(v.save()).body;const auto at=body.find(from);CHECK(at!=std::string::npos);
    body.replace(at,std::string(from).size(),to);const auto old=v.save();
    CHECK(!v.load(disk::pack(1,body)) && v.save()==old);
}
static void emit(const char* dir,const char* name,const std::string& value) {
    if(!dir)return;std::ofstream out(std::string(dir)+"/"+name,std::ios::binary);CHECK(bool(out));out<<value;CHECK(bool(out));
}
int main(int argc,char** argv) {
    const char* output=argc>1?argv[1]:nullptr;
    Village legacy;legacy.orderedMarch=false;const auto legacyBytes=legacy.save();roundtrip(legacy);
    CHECK(disk::unpack(legacyBytes).body.find("RV-VILLAGE 3 ")==0);
    int west=0,east=0;
    for(Point p:{Point{-11,-12},Point{27,-14}}) {
        Village v;v.orderedMarch=false;CHECK(v.yardProblem(p).empty());
        const int workers=v.workers();const auto stores=v.town;const auto residents=v.residents.size();
        CHECK(v.startYard(p));CHECK(v.site.kind==Kind::Lumber && v.workers()==workers-2);
        CHECK(v.town.timber==stores.timber-25 && v.town.funds==stores.funds-15);
        CHECK(v.site.path.size()>=4 && v.site.path[0].x==0 && v.site.path[1].y==0);
        CHECK(v.site.path[1].x==(p.x<0?-6:6));
        CHECK(v.site.delivery==int(std::ceil(yard::pathLength(v.site.path)*Hz/yard::Speed)));
        (p.x<0?west:east)=v.site.delivery;
        CHECK(home::cargo(v.site)==25 && home::material(v.site)==0);
        CHECK(disk::unpack(v.save()).body.find("RV-VILLAGE 9 ")==0);roundtrip(v);
        const auto once=v.save();CHECK(!v.startYard(p) && v.save()==once);CHECK(!v.startHouse({-11,-12}) && v.save()==once);
        CHECK(v.workerLot(v.site.crew[0])<0 && v.workerLot(v.site.crew[1])<0);
        reject(v,"SITEWORK 1 ","SITEWORK 0 ");reject(v,"RESIDENTS 0","RESIDENTS 4");
        {
            const auto good=v.save();Village bad=v;bad.site.delivery+=1;
            CHECK(!v.load(bad.save()) && v.save()==good);
            bad=v;bad.site.path[1]={0,-6};CHECK(!v.load(bad.save()) && v.save()==good);
            bad=v;bad.site.crew[1]=bad.site.crew[0];CHECK(!v.load(bad.save()) && v.save()==good);
            bad=v;bad.site.elapsed=home::duration(bad.site);CHECK(!v.load(bad.save()) && v.save()==good);
        }
        v.paused=true;const auto paused=v.save();v.step(100);CHECK(v.save()==paused);v.paused=false;
        const int delivery=v.site.delivery;
        Point prior=home::cartPosition(v.site);
        for(int tick=0;tick<delivery;++tick) {
            v.step();const auto at=home::cartPosition(v.site);
            CHECK(std::hypot(at.x-prior.x,at.y-prior.y)<=yard::Speed/Hz+.0000001);prior=at;
            for(int seat=0;seat<2;++seat)CHECK(terrain::MorrowCrossing::permits(home::crewPosition(v.site,seat).x,home::crewPosition(v.site,seat).y));
            if(tick%97==0)roundtrip(v);
        }
        CHECK(v.site.stage()==1 && home::cargo(v.site)==0 && home::material(v.site)==25);
        emit(output,p.x<0?"yard-west-arrival.sav":"yard-east-arrival.sav",v.save());
        v.step(3*Hz);for(int seat=0;seat<2;++seat) {
            const auto at=home::crewPosition(v.site,seat);
            CHECK(std::abs(std::abs(at.x-p.x)-4.3)<1e-8 && std::abs(std::abs(at.y-p.y)-2.8)<1e-8);
        }
        v.step(12*Hz);CHECK(v.site.stage()==2);roundtrip(v);
        const int progress=v.site.elapsed;v.defense=Defense::Approaching;v.raid=0;v.pressure=0;
        v.step(2*Hz);CHECK(v.site.elapsed==progress);roundtrip(v);
        v.defense=Defense::Quiet;v.raid=0;v.pressure=0;
        v.step(home::duration(v.site)-v.site.elapsed);
        CHECK(!v.site.active() && v.buildings.size()==7 && v.buildings.back().kind==Kind::Lumber);
        CHECK(v.buildings.back().pos.x==p.x && v.buildings.back().pos.y==p.y);
        CHECK(v.buildings.back().target==0 && v.handsAt(6)==0 && v.productiveAt(6)==0);
        CHECK(v.residents.size()==residents && v.workers()==workers);roundtrip(v);
        emit(output,p.x<0?"yard-west-completed.sav":"yard-east-completed.sav",v.save());
        CHECK(v.build(Kind::Farm));roundtrip(v);
    }
    CHECK(east>west);
    for(Point p:{Point{0,0},Point{0,-6},Point{18,5},Point{-35,-12},Point{-20,19.5},Point{38,0}}) {
        Village v;v.orderedMarch=false;const auto before=v.save();CHECK(!v.startYard(p) && v.save()==before);
    }
    {
        Village v;v.orderedMarch=false;v.town.timber=24;const auto before=v.save();CHECK(!v.startYard({27,-14}) && v.save()==before);
        v.town.timber=25;v.town.funds=14;const auto poor=v.save();CHECK(!v.startYard({27,-14}) && v.save()==poor);
    }
    {
        Story s;s.orderedMarch=false;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);CHECK(s.residents.size()==4);
        const int base=s.workers();CHECK(s.startYard({27,-14}));
        CHECK(s.workers()==base-2);emit(output,"yard-story-delivery.sav",s.save());roundtrip(s);
        CHECK(s.assignResident(73,1));s.step(s.resident(73)->journeyDuration);CHECK(s.requestCare(73));
        CHECK(s.chooseCare(care::Choice::Cover));CHECK(s.workers()==base-4);roundtrip(s);
        for(int tick=0;(s.site.active() || s.care.active()) && tick<12000;++tick) {s.step();if(tick%137==0)roundtrip(s);}
        CHECK(!s.site.active() && s.care.phase==care::Phase::Complete && s.workers()==base);
        CHECK(s.residents.size()==4 && s.buildings.size()==8 && s.buildings[7].target==0);roundtrip(s);
        CHECK(s.assignResident(73,7));CHECK(s.handsAt(7)==1 && s.enRouteAt(7)==1 && s.productiveAt(7)==0);
        const int travel=s.resident(73)->journeyDuration;s.step(travel-1);CHECK(s.productiveAt(7)==0);roundtrip(s);
        s.step();CHECK(s.residentWorking(73) && s.productiveAt(7)==1);
        CHECK(s.workReport().lots[7].timber>0);
        emit(output,"yard-story-working.sav",s.save());roundtrip(s);
        CHECK(s.enlistResident(73) && s.handsAt(7)==0 && s.staffingTarget(7)==0);roundtrip(s);
        CHECK(s.build(Kind::Farm));roundtrip(s);
    }
    {
        Village v;v.orderedMarch=false;CHECK(v.startYard({27,-14}));const auto progress=v.site.elapsed;
        v.stepRecovery(200,true);CHECK(v.site.elapsed==progress);roundtrip(v);
        v.stepRecovery(10,false);CHECK(v.site.elapsed==progress+10);
    }
    {
        Story s;s.orderedMarch=false;CHECK(s.startHouse({-11,-12}));s.step(home::Duration);
        CHECK(s.assignResident(73,0) && s.workerAt(0,s.handsAt(0)-1)==73);
        CHECK(s.setStaffing(0,s.handsAt(0)-1));
        CHECK(s.nextVolunteer()==73 && s.startYard({27,-14}) && s.site.crew[0]==73);
        CHECK(!s.enlistResident(73) && !s.assignResident(73,1));roundtrip(s);
        s.step(home::duration(s.site));CHECK(!s.site.active() && s.workerLot(73)<0);roundtrip(s);
        CHECK(s.resident(73)->journeyDuration>0);s.step(s.resident(73)->journeyDuration);roundtrip(s);
        CHECK(s.assignResident(73,7));s.step(s.resident(73)->journeyDuration);CHECK(s.residentWorking(73));roundtrip(s);
    }
    {
        Village v;v.orderedMarch=false;CHECK(v.reserveHand(0,Duty::Shelter));const int hands=v.workers();
        CHECK(v.startYard({27,-14}) && v.workers()==hands-2);roundtrip(v);
        CHECK(v.coverHand());roundtrip(v);v.step(home::duration(v.site));roundtrip(v);
        CHECK(v.workers()==hands && v.releaseHand());roundtrip(v);
    }
    for(int i=2;i<argc;++i) {
        std::ifstream in(argv[i],std::ios::binary);CHECK(bool(in));const std::string bytes((std::istreambuf_iterator<char>(in)),{});
        const auto record=disk::unpack(bytes);CHECK(record.status==disk::Status::Valid);
        const auto canonical=disk::pack(1,record.body);Village v;v.orderedMarch=false;Story s;s.orderedMarch=false;
        if(record.body.find("ALDER")==0) {CHECK(s.load(canonical));roundtrip(s);}
        else {CHECK(v.load(canonical));roundtrip(v);}
    }
    std::printf("YardTests: %d checks passed; west delivery %d ticks, east %d ticks\n",checks,west,east);
}
