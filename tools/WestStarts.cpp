// Run only in a newly created test directory. Produce two disposable shortcut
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
    assert(!body.empty() && body.find("ALDER11 BIRCH-1")==0);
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
    assert(s.takePlunder(5));
    s.followTrail(true);
    travel(s);s.step(5*Hz);
    assert(s.endRaid() && s.control(0));
    checkpoint(s,"SawyerTrial",2);
    assert(homefront::speaker(s,s.sorties)==8);
    assert(homefront::answer(s,s.sorties,1) && s.sawyerReady());
    assert(s.signSawyer() && !s.signSawyer());
    std::cout<<"PASS West Hollow and Sawyer trials. Four disk restores. Six scouts, delayed volleys and a signed commission.\n";
}
