#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>

using namespace rev;
namespace {
int restores=0;
void checkpoint(Story& s) {
    const auto saved=s.save(),body=disk::StoryCodec{}.encode(s);
    Story direct,journal;
    if(!direct.load(saved) || disk::StoryCodec{}.decode(body,journal)!=disk::Status::Valid) {
        std::cerr<<"Invalid homecoming checkpoint at "<<s.ticks<<" stores "<<s.storesRecord()
                 <<" counter "<<s.counterattack.fight.elapsed<<" leg "<<s.leg<<" body "<<body.size()
                 <<" valid fight "<<counter::valid(s.counterattack,s,s.party)<<'\n';
        assert(false);
    }
    assert(direct.save()==saved && journal.save()==saved);
    s=std::move(journal);
    ++restores;
}
void reject(Story& s,const std::string& body,disk::Status expected=disk::Status::Invalid) {
    const auto before=s.save();
    assert(!s.load(disk::pack(1,body)) && s.save()==before);
    assert(disk::StoryCodec{}.decode(body,s)==expected && s.save()==before);
}
Story clearing() {
    Story s;
    assert(s.commission(8));
    for(int i=0;i<60*Hz && s.courier.phase!=relief::Phase::Waiting;++i)s.step();
    assert(s.answerRider(relief::Choice::Lead));
    checkpoint(s);
    s.step(12*Hz);
    assert(s.courier.result==relief::Result::Led && s.roadTarget() && s.supportVolley());
    checkpoint(s);
    for(int i=0;i<ranging::Last && s.rangingPatrol.fight.active();++i)s.step();
    assert(s.rangingPatrol.fight.outcome==skirmish::Outcome::Held);
    assert(s.cacheWindow==20*Hz && !s.chests && s.nearStores());
    checkpoint(s);
    const auto body=disk::StoryCodec{}.encode(s);
    assert(body.find("ALDER13 BROOK-1\n")==0);
    auto bad=body;
    bad[bad.find("BROOK-1")+6]='2';
    reject(s,bad,disk::Status::Unsupported);
    bad=body;
    bad[bad.find("COUNTER1")]='?';
    reject(s,bad);
    bad=body;
    const auto at=bad.find("STORES1 400");
    assert(at!=std::string::npos);
    bad[at+8]='9';
    reject(s,bad);
    return s;
}
void returnHome(Story& s,int carried) {
    assert(s.party.active && s.reliefTrip && s.chests==carried && !s.depotChests());
    assert(!s.endRaid() && !s.spendChest(false));
    if(carried) {
        assert(s.chestBearer(0) && s.chestBearer(0)!=s.officer);
        assert(s.fieldSpeed()<1.);
        if(carried==2)assert(s.chestBearer(1) && s.chestBearer(1)!=s.chestBearer(0));
    }
    s.followTrail(true);
    assert(!s.counterattack.active() && !s.cacheWindow);
    checkpoint(s);
    for(int i=0;i<24*Hz && (s.leg || s.scoutsHere(Depot,9.)<int(s.party.ids.size()));++i) {
        s.step();
        if(i%61==0)checkpoint(s);
    }
    assert(s.endRaid() && !s.party.active && !s.reliefTrip);
    assert(!s.chests && !s.cacheInField() && s.capturedChests==carried && s.depotChests()==carried);
    assert(!s.endRaid() && !s.takeChest(false));
    checkpoint(s);
}
void unpack(Story& s) {
    const auto before=s.town;
    const int remaining=s.depotChests();
    assert(s.spendChest(false) && s.depotChests()==remaining-1);
    assert(s.town.food==before.food+16 && s.town.ammunition==before.ammunition+48);
    assert(s.town.timber==before.timber+12 && s.town.funds==before.funds+12);
    checkpoint(s);
}
void immediate(Story s) {
    assert(s.takeChest(false));
    assert(!s.takeChest(true) && !s.takeChest(false) && !s.cacheWindow);
    checkpoint(s);
    returnHome(s,1);
    unpack(s);
    assert(!s.spendChest(true) && !s.spendChest(false));
    checkpoint(s);
    auto bad=disk::StoryCodec{}.encode(s);
    const auto at=bad.find("STORES1 0 0 1 1 0 0");
    assert(at!=std::string::npos);
    bad[at+14]='2';
    reject(s,bad);
}
void retreat(Story s) {
    auto expired=s;
    expired.step(expired.cacheWindow-1);
    assert(expired.cacheWindow==1);
    checkpoint(expired);
    expired.step();
    assert(!expired.cacheInField() && !expired.takeChest(true));
    returnHome(expired,0);
    assert(s.takeChest(true) && !s.takeChest(false));
    s.step(2*Hz);
    auto lost=s;
    lost.step(counter::remaining(lost.counterattack));
    assert(!lost.chests && lost.counterattack.fight.outcome==skirmish::Outcome::Breached);
    assert(lost.counterattack.fight.wounded && !lost.takeChest(true));
    checkpoint(lost);
    returnHome(lost,0);
    returnHome(s,0);
}
void victory(Story s) {
    assert(s.takeChest(true) && s.counterattack.active());
    checkpoint(s);
    auto bad=disk::StoryCodec{}.encode(s);
    const auto at=bad.find("STORES1 0 0 0 0 0 0");
    assert(at!=std::string::npos);
    bad[at+10]='2'; // Correct outer checksum but the line is still fighting.
    reject(s,bad);
    s.paused=true;
    const auto paused=s.save();
    s.step(4*Hz);
    assert(paused==s.save());
    s.paused=false;
    for(int i=0;i<counter::Last && s.counterattack.active();++i) {
        const auto& fight=s.counterattack.fight;
        assert(&s.fieldFight()==&fight && s.roadTarget());
        if(!fight.volleyReload && i>=5*Hz)assert(s.standVolley());
        if(s.counterattack.active() && fight.loaded) {
            assert(s.standShot(s.roadTarget()->pos));
            assert(!s.standShot(s.counterattack.centre));
        }
        if(s.counterattack.active() && !fight.loaded && !fight.reload)
            assert(counter::reload(s.counterattack,s,s.party));
        if(i%31==0 || i==counter::Salvo)checkpoint(s);
        s.step();
    }
    assert(s.counterattack.won() && s.chests==2 && !s.depotChests());
    assert(s.counterattack.alliedHits==1 && !s.standVolley() && !s.takeChest(true));
    checkpoint(s);
    returnHome(s,2);
    const int wood=s.town.timber;
    auto shortage=s;
    shortage.town.timber=11;
    assert(!shortage.spendChest(true) && !shortage.clinicTicks && shortage.depotChests()==2);
    auto full=s;
    full.town.food=1000000000;
    assert(!full.spendChest(false) && !full.openedChests && full.depotChests()==2);
    assert(s.spendChest(true) && !s.spendChest(true));
    assert(s.clinicTicks==Story::ClinicTime && !s.clinicBuilt && s.town.timber==wood-12 && s.depotChests()==1);
    checkpoint(s);
    s.step(Story::ClinicTime-1);
    assert(s.clinicTicks==1 && !s.clinicBuilt);
    checkpoint(s);
    s.step();
    assert(s.clinicBuilt && !s.clinicTicks && !s.spendChest(true));
    unpack(s);
    assert(s.depotChests()==0 && !s.spendChest(false) && !s.spendChest(true));
    for(int i=0;i<10*Hz && s.sickroom.phase==aftercare::Phase::Idle;++i)s.step();
    assert(s.sickroom.phase==aftercare::Phase::Request);
    const int patient=s.sickroom.patient;
    const int hp=s.find(patient)->health;
    assert(aftercare::answer(s.sickroom,s,aftercare::Choice::Conserve));
    checkpoint(s);
    s.step(aftercare::RecoveryTime);
    assert(s.sickroom.phase==aftercare::Phase::Resolved && s.find(patient)->health==std::min(hp+10,100));
    checkpoint(s);
    s.step(65*Hz);
    assert(s.clinicBuilt && s.openedChests==1 && s.rangingPatrol.sortie>=2);
    checkpoint(s);
}
void stranded(Story s) {
    assert(s.takeChest(false));
    returnHome(s,1);
    unpack(s);
    assert(s.control(0));
    for(int i=0;i<60*Hz && s.rangingPatrol.rest!=2*Hz;++i)s.step();
    assert(s.rangingPatrol.rest==2*Hz);
    // Reproduce the shortage seen after six patrols without reinforcements.
    // The company needs one more fit volunteer to set out.
    std::vector<int> volunteers;
    for(const auto& m:s.people)
        if(m.force==sawyer::Daniel && m.id!=sawyer::Daniel && m.health)volunteers.push_back(m.id);
    const int casualties=int(volunteers.size()+1)/2+1;
    assert(casualties<=int(volunteers.size()));
    for(int i=0;i<casualties;++i)
        assert(company::setHealth(s,volunteers[i],generals::MinHealth-1));
    assert(!s.needsAid() && !s.depotAid());
    s.step(2*Hz);
    assert(s.rangingPatrol.phase==ranging::Phase::Rest && !s.rangingPatrol.rest && s.needsAid());
    checkpoint(s);
    const auto before=s.town;
    assert(s.depotAid() && !s.needsAid() && !s.depotAid());
    assert(s.town.food==before.food-2 && s.town.funds==before.funds-4);
    int treated=0;
    for(int i=0;i<casualties;++i)treated+=s.find(volunteers[i])->health==generals::MinHealth;
    assert(treated==1);
    checkpoint(s);
    const int previous=s.rangingPatrol.sortie;
    s.step(2*Hz);
    assert(s.rangingPatrol.sortie==previous+1 && s.rangingPatrol.phase==ranging::Phase::March);
    checkpoint(s);
}
} // namespace
int main() {
    auto s=clearing();
    immediate(s);
    retreat(s);
    victory(s);
    stranded(s);
    std::cout<<"PASS field stores, losses, both deliveries, clinic and malformed saves across "<<restores<<" restores.\n";
}
