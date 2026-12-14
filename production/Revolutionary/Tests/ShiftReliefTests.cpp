#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

using namespace rev;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(1);}} while(false)

static std::map<int,int> jobs(const Village& v) {
    std::map<int,int> result;
    for(int lot=0;lot<int(v.buildings.size());++lot)for(int seat=0;seat<v.handsAt(lot);++seat)
        CHECK(result.emplace(v.workerAt(lot,seat),lot).second);
    return result;
}
static void census(const Village& v) {
    std::set<int> all(v.laborOrder.begin(),v.laborOrder.end());
    CHECK(all.size()==136 && *all.begin()==1 && *all.rbegin()==136);
    CHECK(v.workers()>=0 && v.workers()<=136);
    const auto employed=jobs(v);
    CHECK(int(employed.size())+v.idleWorkers()==v.workers());
    std::set<int> available(v.laborOrder.begin(),v.laborOrder.begin()+v.workers());
    CHECK(int(available.size())==v.workers());
    for(const auto& entry:employed)CHECK(available.count(entry.first)==1);
    int ordinal=0;
    for(const auto& member:v.people)if(member.local && member.id>24) {
        const int civilian=v.laborOrder[135-ordinal++];
        CHECK(!available.count(civilian));
        CHECK(member.name==v.civilianName(civilian));
        if(v.shift.away())CHECK(civilian!=3);
    }
    if(v.shift.away()) {
        CHECK(!available.count(3));
        CHECK(v.laborOrder[135-ordinal]==3);
    }
    CHECK(v.validShift());
}
static void preserved(const std::map<int,int>& before,const Village& after,int except=3,int except2=0) {
    const auto now=jobs(after);
    for(const auto& entry:before)if(entry.first!=except && entry.first!=except2)
        CHECK(now.count(entry.first) && now.at(entry.first)==entry.second);
}
static void roundtrip(const Village& v) {
    census(v);const auto data=v.save();Village next;
    CHECK(!data.empty() && next.load(data) && next.save()==data);
    CHECK(next.laborOrder==v.laborOrder);census(next);
}
static void roundtrip(const Story& s) {
    census(s);const auto data=s.save();Story next;
    CHECK(!data.empty() && next.load(data) && next.save()==data);
    CHECK(next.laborOrder==s.laborOrder && next.shift.cover==s.shift.cover && next.shift.rest==s.shift.rest);
    disk::StoryCodec codec;Story journal;
    const auto result=codec.decode(codec.encode(s),journal);
    if(result!=disk::Status::Valid || journal.save()!=data)
        std::fprintf(stderr,"Journal diagnostic: page=%d duty=%d defense=%d encoded=%zu status=%d\n",s.page,int(s.shift.duty),int(s.defense),codec.encode(s).size(),int(result));
    CHECK(result==disk::Status::Valid && journal.save()==data);
    census(next);
}
static Story opening() {
    Story s;CHECK(s.build(Kind::Farm));CHECK(s.choose(0,0));CHECK(s.recruit(false));
    CHECK(s.choose(1,0) && s.choose(2,0));s.step(haul::Leg);CHECK(s.choose(3,1));
    CHECK(s.page==4 && s.canPlanShift() && s.jonasLot()==0);roundtrip(s);return s;
}
static void win(Story& s) {
    CHECK(s.order(Crossing));CHECK(s.defend());s.step(45*Hz);
    CHECK(s.defense==Defense::Won);roundtrip(s);
}
static void reject(Village& live,const Village& bad) {
    const auto before=live.save();CHECK(!live.load(bad.save()) && live.save()==before);
}
static void rejectWatch(Village& live,const std::string& line) {
    const auto before=live.save();auto body=disk::unpack(before).body;
    const auto start=body.find("WATCH "),end=body.find('\n',start);
    CHECK(start!=std::string::npos && end!=std::string::npos);
    body.replace(start,end-start,line);
    CHECK(!live.load(disk::pack(1,body)) && live.save()==before);
}

int main() {
    for(bool cover:{false,true})for(bool local:{false,true}) {
        Village v;const auto assigned=jobs(v);const int workers=v.workers();
        CHECK(v.reserveHand(0,Duty::Shelter));CHECK(v.workers()==workers-1 && v.staffingTarget(0)==2);
        preserved(assigned,v);roundtrip(v);
        const auto once=v.save();CHECK(!v.reserveHand(0,Duty::Shelter) && v.save()==once);
        CHECK(!v.reserveHand(0,Duty::Hurt) && v.save()==once);
        if(cover) {
            CHECK(v.coverHand() && v.shift.cover!=3 && v.shift.cover>0);
            const auto covered=v.save();CHECK(!v.coverHand() && v.save()==covered);roundtrip(v);
        }
        const int replacement=v.shift.cover;
        const auto beforeBuild=jobs(v);
        CHECK(v.build(Kind::House));CHECK(v.workers()==workers+3);preserved(beforeBuild,v,0);roundtrip(v);
        for(int i=0;i<3;++i) {
            const auto employment=jobs(v);const int count=v.workers(),volunteer=v.nextVolunteer();
            CHECK(v.recruit(local));CHECK(v.workers()==count-int(local));
            CHECK(!local || v.people.back().name==v.civilianName(volunteer));
            preserved(employment,v,0);roundtrip(v);
        }
        const auto beforeReturn=jobs(v);const int available=v.workers();
        CHECK(v.releaseHand() && v.shift.duty==Duty::Returned && v.workers()==available+1);
        CHECK(jobs(v).at(3)==0);preserved(beforeReturn,v,3,replacement);
        if(replacement)CHECK(!jobs(v).count(replacement));
        roundtrip(v);const auto returned=v.save();CHECK(!v.releaseHand() && v.save()==returned);
    }
    // A manually filled opening is not the explicit relief appointment.
    {
        Village v;CHECK(v.reserveHand(0,Duty::Shelter));CHECK(v.setStaffing(0,3));
        const int manual=v.workerAt(0,2);CHECK(manual!=3 && !v.shift.cover);
        const auto before=jobs(v);CHECK(!v.coverHand());CHECK(v.releaseHand());
        CHECK(v.workerAt(0,2)==manual && !jobs(v).count(3));preserved(before,v,0);roundtrip(v);
    }
    // Close the original site, move the relief worker elsewhere, and preserve it.
    {
        Village v;CHECK(v.reserveHand(0,Duty::Shelter) && v.coverHand());const int cover=v.shift.cover;
        CHECK(v.setStaffing(2,3));CHECK(v.setStaffing(0,2));CHECK(v.nextVolunteer()==cover);
        CHECK(v.setStaffing(2,4));CHECK(jobs(v).at(cover)==2);
        CHECK(v.setStaffing(0,0));const auto before=jobs(v);CHECK(v.releaseHand());
        CHECK(v.staffingTarget(0)==0 && jobs(v).at(cover)==2 && !jobs(v).count(3));
        preserved(before,v,0);roundtrip(v);
    }
    // Fill all plots and mobilize until jobs exceed the available population.
    {
        Village v;v.town={10000,10000,10000,200,10000};
        while(v.buildings.size()<16)CHECK(v.build(Kind::Workshop));
        while(v.idleWorkers())CHECK(v.recruit(true));
        CHECK(v.recruit(true) && v.recruit(true));CHECK(v.idleWorkers()==0);
        const int workers=v.workers();CHECK(v.reserveHand(0,Duty::Shelter));roundtrip(v);
        const auto before=v.save();CHECK(!v.coverHand() && v.save()==before);
        CHECK(v.releaseHand() && v.workers()==workers && v.staffingTarget(0)==3);
        CHECK(jobs(v).at(3)==0);roundtrip(v);
    }
    // A reserved hand cannot be mobilized even after repeated housing/recruiting.
    {
        Village v;v.town={10000,10000,10000,300,10000};CHECK(v.reserveHand(0,Duty::Shelter));
        while(v.buildings.size()<16){CHECK(v.build(Kind::House));census(v);}
        while(v.count()<BandCap){CHECK(v.recruit(true));census(v);}
        CHECK(v.workers()>0 && v.shift.away());roundtrip(v);CHECK(v.releaseHand());roundtrip(v);
    }
    // Story gating, one-time loyalty, protected return, and no duplicate coverage.
    {
        Story early;const auto bytes=early.save();CHECK(!early.planShift(true) && early.save()==bytes);
        auto s=opening();const int loyalty=s.people[Story::Sawyer-1].loyalty,available=s.workers();
        CHECK(s.planShift(true) && s.people[Story::Sawyer-1].loyalty==loyalty+6 && s.workers()==available-1);
        CHECK(s.relief());roundtrip(s);const auto once=s.save();
        CHECK(!s.relief() && !s.planShift(false) && !s.planShift(true) && s.save()==once);
        win(s);CHECK(s.shift.duty==Duty::Returned && s.jonasLot()==0 && s.workers()==available);
        CHECK(!s.tend());roundtrip(s);
    }
    // Keeping the worker supplied succeeds without injury when defense succeeds.
    {
        auto s=opening();CHECK(s.planShift(false));const int workers=s.workers();win(s);
        CHECK(s.shift.duty==Duty::Finished && s.workers()==workers && s.jonasLot()==0);
        CHECK(!s.relief() && !s.tend());roundtrip(s);
    }
    // The deadline prevents changing the promise after the visible warning.
    {
        auto s=opening();CHECK(s.defend());s.step(12*Hz);
        const auto saved=s.save();CHECK(!s.planShift(true) && !s.planShift(false) && s.save()==saved);
    }
    // Hurt during a failed defense, then test paid treatment and timed recovery.
    for(bool paid:{false,true}) {
        auto s=opening();CHECK(s.planShift(false) && s.defend());s.step(25*Hz);
        CHECK(s.shift.duty==Duty::Hurt && s.shift.rest==45*Hz && s.jonasLot()==-1);
        CHECK(s.relief());roundtrip(s);s.step(20*Hz);CHECK(s.defense==Defense::Lost);roundtrip(s);
        Story twin;CHECK(twin.load(s.save()));s.step(7*Hz);twin.step(7*Hz);
        CHECK(s.save()==twin.save() && s.shift.rest==45*Hz);
        CHECK(s.order(Crossing) && s.defend());s.step(Hz);roundtrip(s);
        s.step(44*Hz);CHECK(s.defense==Defense::Won && s.shift.duty==Duty::Hurt);roundtrip(s);
        if(paid) {
            const int food=s.town.food;s.town.food=3;const auto poor=s.save();
            CHECK(!s.tend() && s.save()==poor);s.town.food=food;
            CHECK(s.tend() && s.town.food==food-4 && s.shift.duty==Duty::Healed);
            const auto once=s.save();CHECK(!s.tend() && s.save()==once);
        } else {
            s.paused=true;const auto paused=s.save();s.step(3*45*Hz);CHECK(s.save()==paused);s.paused=false;
            CHECK(twin.load(s.save()));s.step(45*Hz-1);twin.step(45*Hz-1);
            CHECK(s.save()==twin.save() && s.shift.rest==1 && s.shift.away());
            s.step();CHECK(s.shift.duty==Duty::Healed && !s.shift.away());
        }
        CHECK(s.jonasLot()==0);roundtrip(s);
    }
    // Occupation and explicit retreat preserve the same reserved civilian.
    for(bool loss:{false,true})for(bool shelter:{false,true}) {
        auto s=opening();s.enableRecovery();CHECK(s.planShift(shelter) && s.defend());
        if(loss)s.step(45*Hz);else CHECK(s.retreat(true));
        CHECK(s.occupied() && s.shift.away() && s.jonasLot()==-1);
        CHECK(s.shift.duty==(shelter?Duty::Shelter:Duty::Hurt));roundtrip(s);
        const auto stopped=s.save();CHECK(!s.relief() && !s.tend() && !s.recruit(true) && !s.build(Kind::House) && !s.setStaffing(0,3));
        CHECK(s.save()==stopped);Story twin;CHECK(twin.load(stopped));const int rest=s.shift.rest;
        s.step(9*Hz);twin.step(9*Hz);CHECK(s.save()==twin.save() && s.shift.rest==rest);roundtrip(s);
        for(int event=0;event<4;++event){CHECK(s.chooseRecovery(event,0));roundtrip(s);}
        CHECK(s.startReturn());s.people[0].pos=Crossing;CHECK(s.control(1));s.step(12*Hz);
        CHECK(!s.occupied());roundtrip(s);
        CHECK(s.chooseRecovery(4,0) && s.chooseRecovery(5,0));roundtrip(s);
        CHECK(s.shift.duty==(shelter?Duty::Returned:Duty::Hurt));
        if(!shelter){CHECK(s.tend());CHECK(s.shift.duty==Duty::Healed);roundtrip(s);}
        CHECK(s.jonasLot()==0);
    }
    // Corrupt fields are rejected with a correct envelope checksum, atomically.
    {
        Village v;CHECK(v.reserveHand(0,Duty::Shelter));roundtrip(v);
        for(const char* line:{"WATCH 0 7 0 3 0 0","WATCH 0 1 -1 3 0 0","WATCH 0 1 0 0 0 0",
             "WATCH 0 1 0 4 0 0","WATCH 0 1 0 3 3 0","WATCH 0 1 0 3 137 0","WATCH 0 1 0 3 0 1",
             "WATCH 0 3 0 3 0 900","WATCH 0 0 0 3 0 0","WATCH -1 1 0 3 0 0"})rejectWatch(v,line);
        auto bad=v;bad.laborOrder[0]=bad.laborOrder[1];reject(v,bad);
        bad=v;std::swap(bad.laborOrder[0],bad.laborOrder[135]);reject(v,bad);
        bad=v;bad.shift.lot=4;reject(v,bad);
    }
    std::printf("PASS | %d shift-relief checks: complete register, housing, recruitment, manual staffing, shortages, duplicate calls, paid/timed return, occupied and injured replay, invalid saves.\n",checks);
}
