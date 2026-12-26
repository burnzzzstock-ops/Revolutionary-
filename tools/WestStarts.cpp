// Run only in a newly created test directory. Produce eight disposable shortcut
// profiles using ordinary gameplay, then replay the issued slots from disk.
#include "Interface/StoryJournal.h"
#include "Interface/StoryDesk.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#ifdef NDEBUG
#error This trial must be built with assertions enabled.
#endif
using namespace rev;
namespace fs=std::filesystem;
namespace {
void checkpoint(Story& s,const char* folder,int n) {
    const fs::path base=fs::path(folder)/"Saved"/"SaveGames";
    fs::create_directories(base);
    auto path=base/(n==1?"Revolutionary_Workforce_v1_A.sav":"Revolutionary_Workforce_v1_B.sav");
    assert(!fs::exists(path));
    disk::StoryCodec codec;
    auto body=codec.encode(s);
    assert(!body.empty() && body.find(s.hasHomeRecord()?"ALDER13 BROOK-1":s.hasRangers()?"ALDER12 RIDER-1":s.hasRoadRecord()?"ALDER11 BIRCH-2":"ALDER11 BIRCH-1")==0);
    auto record=disk::pack(n,body);
    {
        std::ofstream out(path,std::ios::binary);
        out.write(record.data(),record.size());
        assert(out.good());
    }
    std::ifstream in(path,std::ios::binary);
    const auto saved=disk::unpack(std::string(std::istreambuf_iterator<char>(in),{}));
    Story restored;
    assert(saved.status==disk::Status::Valid && int(saved.generation)==n);
    assert(codec.decode(saved.body,restored)==disk::Status::Valid && restored.save()==s.save());
    s=std::move(restored);
}
void travel(Story& s) {
    for(int k=0;s.leg && k<1300;++k)s.step();
    assert(!s.leg);s.step(2*Hz);
}
void visitHousehold(Story s,bool build,aftercare::Choice decision) {
    const auto id=s.sickroom.patient;
    assert(s.homeReady() && s.depotChests()==2 && s.find(id)->health==83);
    if(build)assert(s.spendChest(true));
    assert(s.spendChest(false));
    assert(aftercare::answer(s.sickroom,s,decision));
    assert(!aftercare::answer(s.sickroom,s,decision));
    s.paused=false;
    s.step(aftercare::RecoveryTime);
    const bool meal=decision==aftercare::Choice::Provide;
    assert(s.clinicBuilt==build && s.depotChests()==int(!build));
    assert(s.sickroom.phase==aftercare::Phase::Resolved && s.find(id)->health==(meal && !build?91:100));
    assert(s.support==(meal?76:73) && s.find(id)->loyalty==(meal?64:68));
    // Leave the village running through the next two routes. Sawyer can
    // win without asking, then needs help on the road to West Hollow.
    if(!meal && build) {
        Story restored;
        assert(restored.load(s.save()));
        for(int n=0;n<300*Hz && restored.courier.phase!=relief::Phase::Waiting;++n)restored.step();
        assert(restored.clinicBuilt && restored.rangingPatrol.route==2 &&
               restored.courier.phase==relief::Phase::Waiting && restored.answerRider(relief::Choice::Send));
        assert(s.load(restored.save()) && s.save()==restored.save());
    }
}
void playClearing(Story& s) {
    checkpoint(s,"StandTrial",1);
    for(int n=0;n<30*Hz && !s.cacheWindow;++n)s.step();
    assert(s.cacheWindow);
    s.paused=true;
    checkpoint(s,"StandTrial",2);
    assert(s.takeChest(true));
    s.paused=false;
    for(int n=0;n<counter::Last && s.counterattack.active();++n) {
        s.step();
        if(n>=5*Hz && s.counterattack.active() && !s.counterattack.fight.volleyReload)
            assert(s.standVolley());
    }
    assert(s.chests==2 && !s.homeReady());
    s.followTrail(true);
    travel(s);
    checkpoint(s,"CareTrial",1);
    assert(s.endRaid() && s.control(0));
    for(int n=0;n<36*Hz && s.sickroom.phase!=aftercare::Phase::Request;++n)s.step();
    assert(s.sickroom.phase==aftercare::Phase::Request);
    s.paused=true;
    checkpoint(s,"CareTrial",2);
    visitHousehold(s,false,aftercare::Choice::Provide);
    visitHousehold(s,true,aftercare::Choice::Provide);
    visitHousehold(s,true,aftercare::Choice::Treat);
}
}
int main() {
    Story s;
    desk::StoryDesk desk;
    assert(desk.key(s,"H") && desk.birchRequested);
    scouting::State roll;
    assert(scouting::prepare(roll,s) && s.leaveBrook(roll,true));
    checkpoint(s,"HollowTrial",1);
    s.followTrail(false);
    travel(s);
    assert(scouting::conceal(s.party,s));
    while(s.op.active() && march::distance(s.scoutPosition(),s.op.wagon)>15.)s.step();
    assert(ambush::drilled(s.op,s,s.party));
    s.paused=true;
    checkpoint(s,"HollowTrial",2);
    assert(s.paused);
    s.paused=false;
    for(int n=0;n<4 && s.op.active();++n) {
        if(n)s.step(s.op.fight.volleyReload+Hz);
        assert(ambush::volley(s.op,s,s.party));
    }
    assert(s.op.captured());
    s.party.hidden=false;s.rally=s.op.wagon;s.leg=9;
    travel(s);
    checkpoint(s,"SawyerTrial",1);
    {
        Story chase=s;
        chase.step(chase.op.fight.volleyReload);
        checkpoint(chase,"HuntTrial",1);
        assert(chase.takePlunder(5));
        chase.step(28);
        assert(chase.pursuit.active() && !chase.fieldFight().volleyReload && chase.roadTarget());
        chase.paused=true;
        checkpoint(chase,"HuntTrial",2);
        chase.paused=false;
        assert(hunt::volley(chase.pursuit,chase,chase.party));
        chase.followTrail(true);
        travel(chase);
        chase.step(5*Hz);
        assert(!chase.pursuit.active() && chase.endRaid() && chase.loot.delivered);
    }
    assert(s.takePlunder(5));
    s.followTrail(true);
    travel(s);s.step(5*Hz);
    assert(s.endRaid() && s.control(0));
    checkpoint(s,"SawyerTrial",2);
    assert(homefront::speaker(s,s.sorties)==8);
    assert(homefront::answer(s,s.sorties,1) && s.sawyerReady());
    assert(s.signSawyer() && !s.signSawyer());
    checkpoint(s,"ForkTrial",1);
    {
        auto patrol=s;
        assert(patrol.switchWatch() && !patrol.onWatch);
        patrol.step(2*Hz);
        assert(patrol.hasRangers() && !patrol.party.active);
        checkpoint(patrol,"PatrolTrial",1);
        patrol.step(12*Hz);
        patrol.paused=true;
        checkpoint(patrol,"PatrolTrial",2);
        patrol.paused=false;
        for(int n=0;n<45*Hz && patrol.courier.phase!=relief::Phase::Riding;++n)patrol.step();
        assert(patrol.courier.phase==relief::Phase::Riding);
        patrol.step(relief::eta(patrol.courier)/2);
        checkpoint(patrol,"RiderTrial",1);
        patrol.step(relief::eta(patrol.courier));
        assert(patrol.courier.phase==relief::Phase::Waiting);
        patrol.paused=true;
        checkpoint(patrol,"RiderTrial",2);
        auto personal=patrol;
        assert(personal.answerRider(relief::Choice::Lead));
        personal.paused=false;
        personal.step(14*Hz);
        assert(personal.courier.result==relief::Result::Led && personal.supportVolley());
        playClearing(personal);
        assert(patrol.answerRider(relief::Choice::Send));
        patrol.paused=false;
        patrol.step(50*Hz);
        assert(patrol.courier.result==relief::Result::Relieved &&
            patrol.rangingPatrol.fight.outcome==skirmish::Outcome::Held);
    }
    scouting::State second;
    assert(scouting::prepare(second,s) && s.leaveBrook(second,true) && s.aiding());
    s.followTrail(false);
    s.step(sawyer::First+1);
    assert(s.aiding() && s.detachment.flash && s.roadTarget() && s.detachment.kills==2);
    s.paused=true;
    checkpoint(s,"ForkTrial",2);
    s.paused=false;
    assert(s.supportVolley() && s.detachment.helped==2);
    s.step(7*Hz);
    assert(s.detachment.fight.outcome==skirmish::Outcome::Held && s.detachment.helped==2);
    std::cout<<"PASS West Hollow and Sawyer trials. Sixteen disk restores including the patrol and the mounted messenger. Escaped pursuit and helped at the fork.\n";
}
