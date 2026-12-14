#include "Domain/Story.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
static int checks=0;
#define CHECK(x) do {++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
struct Memory {
    std::string slot[2];bool fail=false;
    disk::Record read(int i) const {return slot[i].empty()?disk::Record{}:disk::unpack(slot[i]);}
    bool write(int i,const std::string& data){slot[i]=fail?data.substr(0,15):data;return true;}
};
static std::string withState(const Story& s,const recovery::State& state) {
    const auto bytes=recovery::encode(state);
    return disk::pack(1,std::string("ALDER2 ")+recovery::ContentHash+"\n"+std::to_string(bytes.size())+"\n"+bytes+s.saveLegacy());
}
static void reject(Story& s,const recovery::State& state) {
    const auto before=s.save();CHECK(!s.load(withState(s,state))&&s.save()==before);
}
static bool same(const Stock& a,const Stock& b) {
    return a.food==b.food && a.timber==b.timber && a.funds==b.funds && a.arms==b.arms && a.ammunition==b.ammunition;
}
static long long supplies(const Story& s,bool food) {
    long long n=0;for(auto a:{s.town,s.army,s.pack,s.cargo,s.recovery.camp})n+=food?a.food:a.ammunition;
    for(const auto& f:s.forces)n+=food?f.stores.food:f.stores.ammunition;return n;
}
static void roundtrip(Story& s) {
    CHECK(disk::validVillage(s));CHECK(recovery::valid(s));
    const auto saved=s.save();CHECK(!saved.empty());Story loaded;
    CHECK(loaded.load(saved));CHECK(loaded.save()==saved);
    disk::StoryCodec codec;Story journal;
    CHECK(codec.decode(codec.encode(s),journal)==disk::Status::Valid);CHECK(journal.save()==saved);
    s=std::move(loaded);
}
static Story opening(bool ally=false) {
    Story s;CHECK(s.build(Kind::Farm));CHECK(s.choose(0,0));CHECK(s.recruit(false));
    CHECK(s.choose(1,0));CHECK(s.choose(2,0));s.step(haul::Leg+1);CHECK(s.choose(3,0));s.step(s.hold);
    s.step(haul::Leg+56);CHECK(s.wagon>0 && s.wagon<haul::Leg && s.cargo.food>0);
    s.enableRecovery();if(ally)CHECK(s.commission(2));CHECK(s.defend());return s;
}
static void occupy(Story& s,bool occupation) {
    const auto food=supplies(s,true),ammo=supplies(s,false);const auto town=s.town,army=s.army,cargo=s.cargo;
    CHECK(s.retreat(occupation));CHECK(!s.retreat(occupation));
    CHECK(supplies(s,true)==food && supplies(s,false)==ammo);
    CHECK(same(s.town,town)&&same(s.army,army)&&same(s.cargo,cargo));
    CHECK(s.occupied()==occupation && s.recovery.event==0 && s.blocked);roundtrip(s);
}
static void recapture(Story& s) {
    CHECK(s.recovery.phase==recovery::Phase::Retake);CHECK(s.startReturn());CHECK(!s.startReturn());
    s.people[0].pos=Crossing;CHECK(s.control(1));s.step(5*Hz);CHECK(s.recovery.returnTicks==5*Hz);roundtrip(s);
    s.paused=true;const auto frozen=s.save();s.step(200);CHECK(s.save()==frozen);s.paused=false;
    s.step(7*Hz-1);CHECK(!s.recovery.recovered && s.recovery.returnTicks==12*Hz-1);
    const auto ammo=supplies(s,false);const auto town=s.town,army=s.army,cargo=s.cargo;const int wagon=s.wagon;
    s.step();CHECK(s.recovery.recovered && !s.occupied() && s.recovery.event==4 && s.blocked);
    CHECK(supplies(s,false)==ammo && same(s.town,town)&&same(s.army,army)&&same(s.cargo,cargo)&&s.wagon==wagon);
    CHECK(!s.startReturn()&&!s.fallBack()&&s.recovery.camp.ammunition==0&&s.recovery.allocations.empty());roundtrip(s);
}
int main() {
    for(bool occupied:{false,true})for(int mask=0;mask<(occupied?64:16);++mask) {
        Story s=opening();occupy(s,occupied);
        const auto town=s.town,army=s.army,cargo=s.cargo;
        int bit=0;
        while(s.recovery.event>=0 && s.recovery.event<4) {
            const int e=s.recovery.event,c=(mask>>bit++)&1;
            const auto cost=recovery::events[e].options[c].cost;
            auto food=supplies(s,true),ammo=supplies(s,false);
            CHECK(s.chooseRecovery(e,c));CHECK(!s.chooseRecovery(e,c));
            CHECK(supplies(s,true)==food-cost.food&&supplies(s,false)==ammo-cost.ammunition);
            CHECK(same(s.town,town)&&same(s.army,army)&&same(s.cargo,cargo));roundtrip(s);
        }
        recapture(s);
        for(int e=4;e<6;++e) {
            const int c=(mask>>bit++)&1;const auto before=s.town,cost=recovery::events[e].options[c].cost;
            CHECK(s.chooseRecovery(e,c));CHECK(!s.chooseRecovery(e,c));
            CHECK(s.town.food==before.food-cost.food && s.town.timber==before.timber-cost.timber && s.town.funds==before.funds-cost.funds);
            roundtrip(s);
        }
        CHECK(s.page==5 && s.recovery.phase==recovery::Phase::Complete);
        const int wagon=s.wagon;
        if(s.recovery.repairHold) {
            s.step(7*Hz);CHECK(s.blocked && s.wagon==wagon && s.recovery.repairHold==9*Hz);roundtrip(s);
            s.step(9*Hz-1);CHECK(s.blocked&&s.wagon==wagon);s.step();CHECK(!s.blocked&&s.wagon==wagon);
        } else CHECK(!s.blocked);
        s.step();CHECK(s.wagon!=wagon);CHECK(s.choose(5,1));roundtrip(s);
    }
    {
        Story s=opening(true);auto ally=s.forces[0].strategy.lastTick;
        occupy(s,true);const auto before=s.save();const auto town=s.town,army=s.army,cargo=s.cargo;const auto fractions=s.carry;
        CHECK(!s.build(Kind::Farm)&&!s.recruit(false)&&!s.commission(1)&&!s.council(Policy::Relief)&&!s.order(Crossing));
        s.toggleRoute();CHECK(s.blocked&&s.save()==before);s.step(4*Hz);
        CHECK(same(s.town,town)&&same(s.army,army)&&same(s.cargo,cargo));
        CHECK(s.carry.food==fractions.food&&s.carry.funds==fractions.funds&&s.carry.armyFood==0);
        CHECK(s.forces[0].strategy.lastTick==ally+4*Hz && s.recovery.occupiedTicks==4*Hz);roundtrip(s);
    }
    {
        Story s=opening();s.pack={};for(auto& p:s.people)p.issuedAmmo=0;occupy(s,true);
        CHECK(s.chooseRecovery(0,2)&&s.chooseRecovery(1,2));CHECK(!s.chooseRecovery(2,2));
        const auto town=s.town,army=s.army,cargo=s.cargo;
        for(int e=2;e<=3;++e) {
            CHECK(s.canCampShift()&&s.startCampShift());CHECK(!s.startCampShift());
            CHECK(s.busy(1)&&!s.control(1));CHECK(!s.chooseRecovery(e,0));
            const int health=s.find(1)->health;s.step(45*Hz);CHECK(s.recovery.shiftRemaining==45*Hz);roundtrip(s);
            s.paused=true;const auto save=s.save();s.step(90*Hz);CHECK(s.save()==save);s.paused=false;
            s.step(45*Hz-1);CHECK(s.recovery.shiftRemaining==1);s.step();
            CHECK(!s.busy(1)&&s.recovery.choices[e]==3&&s.find(1)->health==health);
            CHECK(same(s.town,town)&&same(s.army,army)&&same(s.cargo,cargo)&&!s.recovery.camp.food&&!s.recovery.camp.ammunition);roundtrip(s);
        }
        CHECK(!s.startCampShift());recapture(s);
    }
    {
        Story s=opening();s.step(45*Hz);CHECK(s.occupied()&&s.recovery.active()&&s.defense==Defense::Lost);roundtrip(s);
        auto bad=s;bad.recovery.camp.ammunition=0;CHECK(bad.save().empty());
        bad=s;bad.recovery.choices[1]=0;bad.recovery.settled[1]=s.ticks;CHECK(bad.save().empty());
        bad=s;bad.recovery.recovered=true;CHECK(bad.save().empty());
        bad=s;bad.pack.food=1;CHECK(bad.save().empty());
        const auto saved=s.save();auto corrupt=saved;corrupt.back()^=1;CHECK(!s.load(corrupt)&&s.save()==saved);
        auto envelope=disk::unpack(saved);envelope.body[10]='f';CHECK(!s.load(disk::pack(1,envelope.body))&&s.save()==saved);
        CHECK(!s.load(disk::pack(1,"ALDER3 future"))&&s.save()==saved);
        CHECK(disk::StoryCodec{}.decode("ALDER3 future",bad)==disk::Status::Unsupported);
        auto state=s.recovery;state.camp.ammunition=0;reject(s,state);
        state=s.recovery;state.occupiedTicks=1;reject(s,state);
        state=s.recovery;state.members.push_back(state.members.front());reject(s,state);
        state=s.recovery;state.allocations.front().amount=13;reject(s,state);
        state=s.recovery;state.allocations.front().id=5001;reject(s,state);
        state=s.recovery;state.camp.timber=1;reject(s,state);
        state=s.recovery;state.choices[1]=0;state.settled[1]=s.ticks;reject(s,state);
        state=s.recovery;state.recovered=true;state.recoveredAt=s.ticks;reject(s,state);
        state=s.recovery;state.returning=true;reject(s,state);
        state=s.recovery;state.shiftRemaining=1;reject(s,state);
        Memory memory;disk::StoryJournal<Memory> journal(memory);
        CHECK(journal.save(s)==disk::Result::Saved);const auto first=s.save();
        CHECK(s.chooseRecovery(0,0));CHECK(journal.save(s)==disk::Result::Saved);const auto second=s.save();
        CHECK(journal.restore(s,true)==disk::Result::Previous&&s.save()==first);
        CHECK(journal.restore(s)==disk::Result::Loaded&&s.save()==second);
        memory.fail=true;CHECK(journal.save(s)==disk::Result::IoError);memory.fail=false;
        CHECK(journal.restore(s)==disk::Result::Recovered&&s.save()==second);
        memory.slot[0]=disk::pack(3,"ALDER2 unknown-content\n");
        CHECK(journal.save(s)==disk::Result::Unsupported&&journal.restore(s)==disk::Result::Unsupported&&s.save()==second);
    }
    {
        Story s=opening();CHECK(company::setHealth(s,1,0));occupy(s,true);
        CHECK(s.chooseRecovery(0,1));CHECK(s.recovery.allocations[0].id==1&&s.recovery.allocations[0].amount==12);roundtrip(s);
        s.people[9].pos={75,30};const int loyalty=s.people[9].loyalty;
        CHECK(s.recoverySpeaker()==nullptr);CHECK(s.chooseRecovery(1,0)&&s.people[9].loyalty==loyalty);
    }
    {
        Story legacy;const auto bytes=legacy.save();CHECK(disk::unpack(bytes).body.rfind("ALDER1 ",0)==0);
        legacy.enableRecovery();CHECK(legacy.load(bytes)&&!legacy.recovery.enabled&&legacy.save()==bytes);
        Story s=opening();occupy(s,false);CHECK(s.chooseRecovery(0,0)&&s.chooseRecovery(1,0));
        CHECK(s.startReturn());s.people[0].pos=Crossing;CHECK(s.control(1));s.step(80);CHECK(s.recovery.returnTicks==80);
        CHECK(s.fallBack()&&!s.recovery.returnTicks&&!s.recovery.returning);roundtrip(s);
        CHECK(s.startReturn());s.people[0].pos=Crossing;CHECK(s.control(1));s.step(40);
        for(auto& p:s.people)if(company::personal(p))p.pos=recovery::Refuge;
        s.band=s.destination=s.pending=recovery::Refuge;s.delay=0;s.step();CHECK(!s.recovery.returnTicks);roundtrip(s);
    }
    {
        Story s=opening();s.pack={1,0,0,0,0};
        for(auto& p:s.people){p.issuedAmmo=0;if(p.id!=1)CHECK(company::setHealth(s,p.id,0));}
        occupy(s,true);CHECK(s.chooseRecovery(0,2)&&s.chooseRecovery(1,2)&&s.startCampShift());
        CHECK(s.recovery.shiftWorkers[0][0]==1&&s.recovery.shiftWorkers[0][1]==0&&s.recovery.shiftFood[0]==1);
        s.step(30*Hz);roundtrip(s);
        auto malformed=s.recovery;malformed.shiftRemaining=1;reject(s,malformed);
        malformed=s.recovery;malformed.shiftWorkers[0][0]=5001;reject(s,malformed);
        malformed=s.recovery;malformed.shiftStarted[0]=0;reject(s,malformed);
        s.step(60*Hz);CHECK(s.recovery.choices[2]==3&&s.recoveryReceipt().find("Three")==std::string::npos);
        CHECK(s.startCampShift());s.step(90*Hz);CHECK(s.count()==1&&!s.recovery.camp.food);roundtrip(s);
        recapture(s);CHECK(s.chooseRecovery(4,0)&&s.chooseRecovery(5,1));
        malformed=s.recovery;malformed.repairHold=0;reject(s,malformed);
        s.step(8*Hz);malformed=s.recovery;malformed.repairHold=16*Hz;reject(s,malformed);roundtrip(s);
    }
    std::printf("PASS | %d recovery checks; 80 paid paths, camp work, carried conservation, occupied clocks, exact recapture/repair, atomic saves and legacy compatibility.\n",checks);
}
