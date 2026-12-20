#include "Interface/StoryJournal.h"
#include <cassert>
#include <iostream>
using namespace rev;

namespace {
int checkpoints=0;
void restore(Story& s) {
    const auto bytes=s.save();
    const auto body=disk::StoryCodec{}.encode(s);
    Story direct,journal;
    if(bytes.empty() || !direct.load(bytes) || disk::StoryCodec{}.decode(body,journal)!=disk::Status::Valid) {
        std::cerr<<"Birch Road restore failed at tick "<<s.ticks<<", checkpoint "<<checkpoints<<"\n";
        std::abort();
    }
    assert(direct.save()==bytes && journal.save()==bytes);
    s=std::move(journal);
    ++checkpoints;
}
void reject(Story& s,const std::string& tag) {
    const auto before=s.save();
    auto body=disk::StoryCodec{}.encode(s);
    auto pos=body.find(tag);
    assert(pos!=std::string::npos);
    body[pos]='?';
    assert(disk::StoryCodec{}.decode(body,s)!=disk::Status::Valid && s.save()==before);
    assert(!s.load(disk::pack(1,body)) && s.save()==before);
}
void route(Story& s) {
    for(int i=0;i<800 && s.leg;++i) {
        s.step();
        if(i%101==35)restore(s);
    }
    assert(!s.leg);
    s.step(45);
    restore(s);
}
void waitForWagon(Story& s) {
    s.followTrail(false);
    route(s);
    assert(s.op.active() && ambush::cover(s.scoutPosition()));
    assert(scouting::conceal(s.party,s));
    for(int i=0;i<900 && s.op.active() && s.op.wagon.x< -6.;++i)s.step();
    assert(s.op.active() && !s.op.revealed && s.party.hidden);
    restore(s);
}
void captureWagon(Story& s) {
    int rounds=s.pack.ammunition;
    for(int n=0;n<750 && s.op.active();++n) {
        auto& fight=s.op.fight;
        if(!fight.volleyReload)ambush::volley(s.op,s,s.party);
        if(auto* e=skirmish::foremost(fight,s.scoutPosition(),40.);e && fight.loaded)
            ambush::fire(s.op,s,s.party,e->pos);
        if(!fight.loaded && !fight.reload)ambush::reload(s.op,s,s.party);
        s.step();
        if(n%40==1)restore(s);
    }
    assert(s.op.captured() && rounds-s.pack.ammunition==s.op.fight.volleyShots+s.op.fight.shots);
    assert(!s.takePlunder(5));
    if(s.party.hidden)assert(scouting::conceal(s.party,s));
    s.leg=9;s.rally=s.op.wagon;
    route(s);
    assert(inventory::nearby(s.scoutPosition(),s.op.wagon));
}
void returnToDepot(Story& s) {
    s.followTrail(true);
    route(s);
    assert(inventory::nearby(s.scoutPosition(),Depot));
    const auto expected=spoils::load(s.loot),before=s.town;
    assert(s.endRaid() && !s.party.active);
    assert(s.town.timber==before.timber+expected.timber && s.town.funds==before.funds+expected.funds &&
           s.town.food==before.food+expected.food && s.town.ammunition==before.ammunition+expected.ammunition);
    restore(s);
    const auto receipt=s.save();
    assert(!s.endRaid() && !s.takePlunder(1) && !spoils::deliver(s.loot,s,Depot) && receipt==s.save());
}
void retreat(Story s) {
    // The first incapacitation hands control to the other officer. A second
    // forces everyone home. Both victims must remain the original members.
    assert(s.officer==1 && s.party.hidden);
    company::setHealth(s,1,40);company::setHealth(s,2,40);
    assert(scouting::conceal(s.party,s));
    for(int n=0;n<180 && s.officer==1;++n)s.step();
    assert(s.officer==2 && !s.mayLead(1));
    restore(s);
    for(int n=0;n<300 && s.officer==2;++n)s.step();
    assert(!s.officer && s.noLeaders() && s.op.phase==ambush::Phase::Defeated);
    restore(s);
    s.step(120);
    assert(s.party.active && !s.party.leader && !s.party.hidden);
    restore(s);
    for(int i=0;i<800 && s.party.active;++i)s.step();
    assert(!s.party.active && s.op.phase==ambush::Phase::Idle && !spoils::loaded(s.loot));
    assert(inventory::nearby(s.find(1)->pos,Depot,9.) && inventory::nearby(s.find(2)->pos,Depot,9.));
    restore(s);
}
}
int main() {
    Story s;
    s.enableRecovery();
    assert(s.switchWatch());
    const auto prior=s.save();
    scouting::State roster;
    assert(scouting::prepare(roster,s));
    assert(scouting::toggle(roster,s,11) && !s.leaveBrook(roster));
    assert(scouting::toggle(roster,s,3));
    const int food=s.pack.food;
    assert(s.leaveBrook(roster) && !s.switchWatch() && !s.leaveBrook(roster));
    assert(s.pack.food==food-4 && s.party.ids==roster.ids && s.sorties==1);
    restore(s);
    for(const auto* tag:{"BIRCH-1","P1 ","AMBUSH1 ","CARGO1 "})reject(s,tag);
    s.paused=true;
    const auto paused=s.save();
    s.step(50);
    assert(paused==s.save());
    s.paused=false;
    waitForWagon(s);
    retreat(s);
    captureWagon(s);
    Story packs=s;
    for(int choice:{1,1,1,4,4,3})assert(packs.takePlunder(choice));
    assert(!packs.takePlunder(2) && !packs.endRaid());
    restore(packs);returnToDepot(packs);
    assert(packs.loot.delivered && !packs.loot.wagon);
    assert(s.takePlunder(1) && s.takePlunder(5) && !s.takePlunder(2));
    assert(spoils::hauling(s.loot) && !s.endRaid());
    restore(s);returnToDepot(s);
    const auto stock=s.town;
    assert(spoils::construct(s.loot,s) && !spoils::construct(s.loot,s));
    assert(stock.timber==s.town.timber+18 && stock.funds==s.town.funds+10);
    restore(s);
    const int provisions=s.pack.food;
    assert(s.leaveBrook(roster) && s.sorties==2 && s.pack.food==provisions-1);
    assert(s.loot.lodge && !spoils::loaded(s.loot) && !s.loot.delivered);
    waitForWagon(s);
    s.step(ambush::MaxTicks);
    assert(s.op.phase==ambush::Phase::Escaped && !s.takePlunder(5));
    restore(s);returnToDepot(s);
    assert(s.loot.lodge && !s.loot.delivered && s.switchWatch());
    restore(s);
    assert(s.load(prior) && s.save()==prior && !s.raided);
    std::cout<<"Birch Road passed two loads, lodge, repeat, escape, handoff and "<<checkpoints<<" paired restores.\n";
}
