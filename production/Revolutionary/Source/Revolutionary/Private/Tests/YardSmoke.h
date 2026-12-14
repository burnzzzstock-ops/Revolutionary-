#pragma once
#include "CallSmoke.h"
#include "Domain/Yard.h"

namespace rev::desk {
// Both routes begin at the title. A house first gives us named people for
// the payroll, while a yard first tests the empty population extension.
inline bool openYard(Story& s,StoryDesk& ui,bool family=false) {
    if(family?!moveIn(s,ui):!ui.key(s,"Enter"))return false;
    if(!ui.key(s,"2") || !ui.placingYard() || !ui.takeHouseView())return false;
    const auto at=ui.houseAim();
    return ui.holdsClock() && at.x==27 && at.y==-14 && ui.placementValid(s);
}
inline bool yardBenches(const Story& s) {
    if(!s.site.active() || s.site.kind!=Kind::Lumber || !crewAtWork(s))return false;
    const bool ready=s.site.elapsed>=s.site.delivery+3*Hz && s.defense!=Defense::Approaching;
    std::vector<cast::Figure> frame;
    cast::project(s,frame,s.occupied(),s.householdWork());
    int onSite=0;
    for(const auto& a:frame)if(a.key==cast::CivilBase+s.site.crew[0] || a.key==cast::CivilBase+s.site.crew[1]) {
        if(a.onStation!=ready || a.task.equipped()!=ready || a.lot!=-1)return false;
        if(ready && (a.task.job!=Kind::Lumber || a.initialYaw!=(a.at.x<s.site.pos.x?0.:180.)))return false;
        ++onSite;
    }
    return onSite==2;
}
inline bool dispatchYard(Story& s,StoryDesk& ui) {
    const auto before=s.town;
    const int hands=s.workers();
    const auto at=ui.houseAim();
    if(!ui.placementValid(s) || !ui.key(s,"Enter") || !ui.takeHouseView() || ui.holdsClock())return false;
    const auto& site=s.site;
    return site.kind==Kind::Lumber && site.active() && !site.elapsed &&
        site.pos.x==at.x && site.pos.y==at.y && site.delivery==yard::deliveryTicks(site.path) &&
        s.workers()+2==hands && before.timber==s.town.timber+yard::Timber &&
        before.funds==s.town.funds+yard::Funds && yardBenches(s);
}
// Complete a journey and verify identical effects from a mid-trip save.
inline bool raiseYard(Story& s) {
    if(!s.site.active() || s.site.kind!=Kind::Lumber || !crewAtWork(s))return false;
    const int hands=s.workers(),lot=int(s.buildings.size());
    const auto at=s.site.pos;
    Story loaded;
    auto prior=s.save();
    if(prior.empty() || !loaded.load(prior) || loaded.save()!=prior)return false;
    const auto remaining=home::duration(s.site)-s.site.elapsed;
    if(remaining<1)return false;
    s.step(remaining-1);
    if(!yardBenches(s) || s.site.stage()!=2 || home::material(s.site)!=yard::Timber)return false;
    s.step();
    loaded.step(remaining);
    return !s.site.active() && s.workers()==hands+2 && int(s.buildings.size())==lot+1 &&
        s.buildings.back().kind==Kind::Lumber && s.buildings.back().pos.x==at.x &&
        s.buildings.back().pos.y==at.y && !s.handsAt(lot) && !s.save().empty() && loaded.save()==s.save();
}
inline bool employSawyer(Story& s,StoryDesk& ui) {
    if(!openYard(s,ui,true) || !dispatchYard(s,ui))return false;
    s.step(home::delivery(s.site)/2);
    if(!raiseYard(s) || !ui.key(s,"L"))return false;
    const int id=neighbor(s);
    // The new work plot is one position before the first farm in the register.
    if(!id || !ui.key(s,"Left") || !ui.key(s,"Enter") || s.workerLot(id)!=7 ||
       s.productiveAt(7) || s.enRouteAt(7)!=1 || !ui.key(s,"F") || ui.takeFollowResident()!=id)return false;
    const auto* person=s.resident(id);
    const int duration=person->journeyDuration-person->journeyElapsed;
    if(duration<=1 || ui.holdsClock())return false;
    s.step(duration-1);
    if(s.residentWorking(id) || s.productiveAt(7))return false;
    s.step();
    return s.residentWorking(id) && s.productiveAt(7)==1 && s.handsAt(7)==1;
}
inline bool reliefSawyer(Story& s,StoryDesk& ui) {
    const int food=s.town.food,funds=s.town.funds;
    if(!ui.key(s,"U") || s.care.worker!=neighbor(s) || s.care.lot!=7 || !ui.key(s,"2") ||
       s.town.food+care::Food!=food || s.town.funds+care::Funds!=funds ||
       !ui.key(s,"G") || ui.takeFollowResident()!=s.care.cover || ui.holdsClock() ||
       s.productiveAt(7) || !s.care.cover)return false;
    for(int n=0;n<180*Hz && (s.care.phase==care::Phase::WalkingHome || !s.residentWorking(s.care.cover));++n)s.step();
    return s.residentWorking(s.care.cover) && s.workerLot(s.care.cover)==7 &&
        s.productiveAt(7)==1 && s.care.phase==care::Phase::AtHome;
}
inline bool finishSawyer(Story& s) {
    return reachCare(s,care::Phase::Complete) && s.workerLot(s.care.worker)==7 &&
        s.workerLot(s.care.cover)==-1 && s.residentWorking(s.care.worker) &&
        s.handsAt(7)==1 && s.productiveAt(7)==1;
}
template<class Journal>
bool writeYard(Journal& journal,Story& s,StoryDesk& ui) {
    if(!openYard(s,ui,true) || !dispatchYard(s,ui))return false;
    s.step(home::delivery(s.site)/2);
    if(!crewAtWork(s) || journal.save(s)!=disk::Result::Saved)return false;
    s.step(home::frameAt(s.site)+2*Hz-s.site.elapsed);
    return yardBenches(s) && s.site.stage()==2 && journal.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readYard(Journal& journal,Story& s) {
    Story previous,expected;
    if(journal.restore(previous,true)!=disk::Result::Previous)return false;
    expected.orderedMarch=previous.orderedMarch;
    StoryDesk ui;
    if(!openYard(expected,ui,true) || !dispatchYard(expected,ui))return false;
    expected.step(home::delivery(expected.site)/2);
    if(previous.save()!=expected.save())return false;
    expected.step(home::frameAt(expected.site)+2*Hz-expected.site.elapsed);
    return journal.restore(s)==disk::Result::Loaded && s.save()==expected.save() &&
        raiseYard(s) && raiseYard(previous) && s.save()==previous.save();
}
} // namespace rev::desk
