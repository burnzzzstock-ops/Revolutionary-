#include "Domain/Homestead.h"
#include "Domain/Story.h"
#include "Domain/VillageCodec.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <set>

using namespace rev;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}} while(false)
static constexpr Point Home{-11,-12};

static std::map<int,int> jobs(const Village& v) {
    std::map<int,int> result;
    for(int i=0;i<int(v.buildings.size());++i)for(int seat=0;seat<v.handsAt(i);++seat)
        CHECK(result.emplace(v.workerAt(i,seat),i).second);
    return result;
}
static void census(const Village& v) {
    const auto work=jobs(v);
    CHECK(v.validShift() && v.validHomestead());
    CHECK(int(work.size())+v.idleWorkers()==v.workers());
    std::set<int> ids(v.laborOrder.begin(),v.laborOrder.end());
    CHECK(ids.size()==136 && *ids.begin()==1 && *ids.rbegin()==136);
    if(v.site.active())for(int id:v.site.crew) {
        CHECK(!work.count(id));
        CHECK(std::find(v.laborOrder.begin(),v.laborOrder.begin()+v.workers(),id)==v.laborOrder.begin()+v.workers());
    }
}
static void roundtrip(const Village& v) {
    census(v);
    const auto saved=v.save();Village copy;copy.orderedMarch=false;
    CHECK(!saved.empty() && copy.load(saved) && copy.save()==saved);
    disk::VillageCodec codec;Village decoded;decoded.orderedMarch=false;
    CHECK(codec.decode(codec.encode(v),decoded)==disk::Status::Valid && decoded.save()==saved);
    CHECK(home::cartPosition(v.site).x==home::cartPosition(copy.site).x);
    CHECK(home::crewPosition(v.site,1).y==home::crewPosition(copy.site,1).y);
}
static void roundtrip(const Story& s) {
    roundtrip(static_cast<const Village&>(s));
    const auto saved=s.save();Story copy;copy.orderedMarch=false;
    CHECK(copy.load(saved) && copy.save()==saved);
    disk::StoryCodec codec;Story decoded;decoded.orderedMarch=false;
    CHECK(codec.decode(codec.encode(s),decoded)==disk::Status::Valid && decoded.save()==saved);
}
static void rejected(Village& v,std::string body,const std::string& from,const std::string& to) {
    const auto at=body.find(from);CHECK(at!=std::string::npos);
    body.replace(at,from.size(),to);
    const auto before=v.save();CHECK(!v.load(disk::pack(1,body)) && v.save()==before);
}
static Story opening() {
    Story s;s.orderedMarch=false;CHECK(s.build(Kind::Farm) && s.choose(0,0) && s.recruit(true));
    CHECK(s.choose(1,0) && s.choose(2,0));s.step(haul::Leg);
    CHECK(s.choose(3,1));return s;
}
static void fixture(const char* directory,const char* name,const std::string& saved) {
    if(!directory)return;
    std::ofstream out(std::string(directory)+"/"+name,std::ios::binary);
    CHECK(bool(out));out<<saved;CHECK(bool(out));
}

int main(int argc,char** argv) {
    const char* output=argc>1?argv[1]:nullptr;
    {
        Village v;v.orderedMarch=false;const auto original=v.save();roundtrip(v);
        CHECK(disk::unpack(original).body.find("RV-VILLAGE 3 ")==0);
        CHECK(v.houseProblem(Home).empty());
        CHECK(home::entrance(Home).x==-11 && home::entrance(Home).y==-8.2);
        int north=0,south=0;
        for(int x=-43;x<=28;++x)for(int y=-35;y<=35;++y)
            if(v.houseProblem({double(x),double(y)}).empty())(y<0?south:north)++;
        std::printf("Valid integer house centers north=%d south=%d\n",north,south);
        CHECK(south>0 && north>0 && v.houseProblem({28,15}).empty());
        for(Point bad:{Point{0,-6},Point{38,0},Point{-23,-12},Point{-35,-12},Point{-11,-20},
                       Point{10,11},Point{-44,-12},Point{-11,36},
                       Point{std::numeric_limits<double>::infinity(),12}}) {
            CHECK(!v.houseProblem(bad).empty());CHECK(!v.startHouse(bad) && v.save()==original);
        }
        const auto before=jobs(v);const int workers=v.workers(),idle=v.idleWorkers();
        const int first=v.nextVolunteer();
        CHECK(v.startHouse(Home));CHECK(v.site.crew[0]==first && v.site.crew[0]!=v.site.crew[1]);
        CHECK(v.town.timber==150 && v.town.funds==245 && v.workers()==workers-2 && v.idleWorkers()==idle-2);
        CHECK(jobs(v)==before && v.buildings.size()==6 && home::cargo(v.site)==30 && !home::material(v.site));
        roundtrip(v);fixture(output,"active-village6.sav",v.save());
        const auto started=v.save();CHECK(!v.startHouse({-10,-12}) && v.save()==started);
        v.paused=true;const auto frozen=v.save();v.step(home::Duration*2);CHECK(v.save()==frozen);v.paused=false;
        v.step(home::Delivery-1);CHECK(v.site.stage()==0 && home::cargo(v.site)==30);roundtrip(v);
        v.step();CHECK(v.site.stage()==1 && !home::cargo(v.site) && home::material(v.site)==30);roundtrip(v);
        fixture(output,"foundation-village6.sav",v.save());
        v.step(home::FrameAt-home::Delivery);CHECK(v.site.stage()==2);roundtrip(v);
        Village twin;twin.orderedMarch=false;CHECK(twin.load(v.save()));v.step(home::Duration-home::FrameAt-1);twin.step(home::Duration-home::FrameAt-1);
        CHECK(v.save()==twin.save() && v.site.active() && v.buildings.size()==6 && v.workers()==workers-2);
        v.step();twin.step();CHECK(v.save()==twin.save());
        CHECK(!v.site.active() && v.buildings.size()==7 && v.workers()==workers+4 && jobs(v)==before);
        CHECK(v.buildings.back().kind==Kind::House && v.buildings.back().pos.x==Home.x && v.buildings.back().pos.y==Home.y);
        CHECK(home::cargo(v.site)==0 && home::material(v.site)==0);roundtrip(v);
        fixture(output,"completed-village7.sav",v.save());
        if(output) {
            auto walking=v;
            const auto ids=walking.household(6);CHECK(ids.size()==4 && walking.assignResident(ids.front(),0));
            walking.step(27);roundtrip(walking);
            fixture(output,"commute-village7.sav",walking.save());
            CHECK(walking.enlistResident(ids.front()));roundtrip(walking);
            fixture(output,"enlisted-village7.sav",walking.save());
        }
        const auto count=v.buildings.size();v.step(2*home::Duration);CHECK(v.buildings.size()==count);
        const auto built=v.save();CHECK(!v.startHouse(Home) && v.save()==built);
        CHECK(v.build(Kind::Farm));roundtrip(v);
    }
    // Reservation survives actual staffing, enlistment, an absent Jonas and his return.
    for(bool shiftFirst:{false,true}) {
        auto s=opening();if(shiftFirst)CHECK(s.planShift(true));
        CHECK(s.startHouse(Home));const int a=s.site.crew[0],b=s.site.crew[1];
        if(!shiftFirst)CHECK(s.planShift(true));
        CHECK(s.relief());roundtrip(s);
        CHECK(s.setStaffing(0,1));CHECK(s.setStaffing(2,3));
        CHECK(s.recruit(true) && s.recruit(false));
        CHECK(s.site.crew[0]==a && s.site.crew[1]==b);roundtrip(s);
        const auto peopleBefore=jobs(s);CHECK(s.order(Crossing) && s.defend());s.step(45*Hz);
        CHECK(s.defense==Defense::Won && s.shift.duty==Duty::Returned);roundtrip(s);
        for(const auto& p:peopleBefore)if(p.first!=s.shift.cover)CHECK(jobs(s).at(p.first)==p.second);
        CHECK(s.site.crew[0]==a && s.site.crew[1]==b);
        s.step(home::Duration);CHECK(!s.site.active());roundtrip(s);
        for(const auto& p:s.people)if(p.local && p.id>24)
            CHECK(p.name!=s.civilianName(a) && p.name!=s.civilianName(b));
    }
    // Ordinary defense freezes work, including the resolution tick.
    {
        auto s=opening();CHECK(s.startHouse(Home));s.step(7*Hz);
        const auto site=s.site;CHECK(s.order(Crossing) && s.defend());
        s.step(45*Hz);CHECK(s.defense==Defense::Won && s.site.elapsed==site.elapsed);
        roundtrip(s);s.step();CHECK(s.site.elapsed==site.elapsed+1);
        fixture(output,"active-alder1-v6.sav",s.save());
    }
    // Occupation, recapture and both story envelopes preserve the exact crew/cargo.
    {
        auto s=opening();s.enableRecovery();CHECK(s.startHouse(Home));s.step(3*Hz);
        CHECK(s.defend() && s.retreat(true) && s.occupied());
        const auto site=s.site;const int timber=s.town.timber;
        s.step(home::Duration);CHECK(s.site.elapsed==site.elapsed && s.town.timber==timber);
        CHECK(!s.startHouse({-10,-12}));roundtrip(s);fixture(output,"occupied-alder2-v6.sav",s.save());
        for(int event=0;event<4;++event)CHECK(s.chooseRecovery(event,0));
        CHECK(s.startReturn() && s.order(Crossing));
        for(int tick=0;tick<70*Hz && !s.recovery.recovered;++tick)s.step();
        CHECK(s.recovery.recovered && !s.occupied());roundtrip(s);
        const int before=s.site.elapsed;s.step();CHECK(s.site.elapsed==before+1);
    }
    {
        Village poor;poor.orderedMarch=false;poor.town.timber=29;const auto saved=poor.save();
        CHECK(!poor.startHouse(Home) && poor.save()==saved);
        poor.town.timber=30;poor.town.funds=14;const auto funds=poor.save();
        CHECK(!poor.startHouse(Home) && poor.save()==funds);
        Village full;full.orderedMarch=false;full.town={10000,10000,10000,300,10000};
        while(full.buildings.size()<16)CHECK(full.build(Kind::House));
        const auto capacity=full.save();CHECK(!full.startHouse(Home) && full.save()==capacity);
        Village reserved;reserved.orderedMarch=false;reserved.town={10000,10000,10000,300,10000};CHECK(reserved.startHouse(Home));
        while(reserved.buildings.size()<15)CHECK(reserved.build(Kind::Workshop));
        CHECK(!reserved.build(Kind::House));reserved.step(home::Duration);CHECK(reserved.buildings.size()==16);roundtrip(reserved);
    }
    // Two available people means two actual idle names, not two employed seats.
    {
        Village v;v.orderedMarch=false;v.town={10000,10000,10000,300,10000};
        while(v.idleWorkers()>1)CHECK(v.recruit(true));
        CHECK(v.idleWorkers()==1);const auto one=v.save();
        CHECK(!v.startHouse(Home) && v.save()==one);
        CHECK(v.setStaffing(0,2) && v.idleWorkers()==2 && v.startHouse(Home));
        CHECK(v.idleWorkers()==0);const int a=v.site.crew[0],b=v.site.crew[1];
        const auto none=v.save();CHECK(!v.setStaffing(0,3) && v.save()==none);
        CHECK(v.recruit(true));
        CHECK(v.people.back().name!=v.civilianName(a) && v.people.back().name!=v.civilianName(b));
        roundtrip(v);
    }
    // Jonas may be a builder only after the player releases his real work seat.
    {
        auto s=opening();CHECK(s.setStaffing(0,2) && s.nextVolunteer()==Story::Jonas);
        CHECK(s.startHouse(Home) && s.site.crew[0]==Story::Jonas);
        CHECK(!s.canPlanShift() && !s.planShift(true) && s.jonasLot()==-1);roundtrip(s);
        s.step(home::Duration);CHECK(!s.site.active() && s.nextVolunteer()==Story::Jonas);
        CHECK(s.setStaffing(0,3) && s.jonasLot()==0 && s.canPlanShift());roundtrip(s);
    }
    // Both banks of the road retain real placement choices. Only one can be
    // under construction, but three completed custom homes can coexist.
    {
        Village v;v.orderedMarch=false;
        for(Point center:{Home,Point{28,15},Point{28,-14}}) {
            CHECK(v.houseProblem(center).empty() && v.startHouse(center));
            v.step(home::Duration);CHECK(!v.site.active());roundtrip(v);
        }
        CHECK(v.buildings.size()==9 && v.workers()==84);
        std::puts("Three completed custom homes coexist at (-11,-12), (28,15), (28,-14).");
    }
    {
        Village v;v.orderedMarch=false;CHECK(v.startHouse(Home));v.step(19);
        const auto body=disk::unpack(v.save()).body;
        const auto begin=body.find("HOME "),end=body.find('\n',begin);
        const auto line=body.substr(begin,end-begin);
        rejected(v,body,line,"HOME -11 -12 19 1 1");
        rejected(v,body,line,"HOME -11 -12 1200 15 16");
        rejected(v,body,line,"HOME -11 -12 -1 15 16");
        rejected(v,body,line,"HOME 38 0 19 15 16");
        const auto pose=body.find("SITEPOSE "),poseEnd=body.find('\n',pose);
        rejected(v,body,body.substr(pose,poseEnd-pose),"SITEPOSE 0 0 0 0 0 0");
    }
    // In-motion crew spacing and deterministic poses stay finite across corners.
    {
        Village v;v.orderedMarch=false;CHECK(v.startHouse(Home));
        auto previous=home::crewPosition(v.site,0);
        for(int tick=0;tick<home::Duration;++tick) {
            const auto forward=home::cartForward(v.site);
            const auto a=home::crewPosition(v.site,0),b=home::crewPosition(v.site,1);
            CHECK(std::abs(std::hypot(forward.x,forward.y)-1.)<1e-9);
            CHECK(std::isfinite(a.x) && std::hypot(a.x-b.x,a.y-b.y)>1.8);
            CHECK(std::hypot(a.x-previous.x,a.y-previous.y)<.25);
            previous=a;v.step();
        }
    }
    std::printf("PASS %d homestead checks, real named crew, delivery, construction, staffing, enlistment, interruption and canonical saves.\n",checks);
}
