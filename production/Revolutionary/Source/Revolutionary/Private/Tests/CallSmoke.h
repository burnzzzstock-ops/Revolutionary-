#pragma once
#include "TradesSmoke.h"

namespace rev::desk {
// Ask through the same keys a player uses. Every second of walking below
// advances the live chapter, including deliveries, food and people at work.
inline bool callAtFarm(Story& s, StoryDesk& ui) {
    if(!visitTrade(s,ui,0) || !visitTrade(s,ui,1))return false;
    return ui.key(s,"U") && ui.page()==StoryDesk::Page::Call && ui.holdsClock() &&
        s.care.phase==care::Phase::Requested && s.care.worker==neighbor(s) &&
        s.care.relative && s.careCoverCandidate() && s.presentAt(0)==3;
}
inline bool grantCover(Story& s, StoryDesk& ui) {
    const int spare=s.careCoverCandidate();
    const int food=s.town.food, funds=s.town.funds;
    return spare && ui.key(s,"2") && s.care.phase==care::Phase::WalkingHome &&
        s.care.cover==spare && s.town.food+care::Food==food && s.town.funds+care::Funds==funds &&
        ui.key(s,"F") && ui.takeFollowResident()==s.care.worker && !ui.holdsClock() &&
        s.handsAt(0)==3 && s.presentAt(0)==2 && !s.residentWorking(spare);
}
inline bool reachCare(Story& s, care::Phase next) {
    for(int n=0;n<180*Hz && s.care.phase!=next;++n)s.step();
    return s.care.phase==next;
}
inline bool callOut(Story& s,StoryDesk& ui) {
    if(!callAtFarm(s,ui) || !grantCover(s,ui))return false;
    s.step(3*Hz+11);
    return s.care.phase==care::Phase::WalkingHome && !s.residentWorking(s.care.worker);
}
inline bool callBack(Story& s) {
    if(!reachCare(s,care::Phase::AtHome))return false;
    // The two people depart from different doorstep and aisle positions.
    // One may still be walking when the other arrives.
    s.step(care::HomeTicks/2);
    if(s.care.phase!=care::Phase::AtHome || !s.residentWorking(s.care.cover) ||
       !reachCare(s,care::Phase::Returning))return false;
    s.step(4*Hz+3);
    return s.workerLot(s.care.worker)==0 && s.workerLot(s.care.cover)<0 &&
        !s.residentWorking(s.care.worker) && s.care.phase==care::Phase::Returning;
}
template<class Journal>
bool writeCall(Journal& journal,Story& s,StoryDesk& ui) {
    return callOut(s,ui) && journal.save(s)==disk::Result::Saved &&
        callBack(s) && journal.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readCall(Journal& journal,Story& s) {
    Story expected,older;
    if(journal.restore(older,true)!=disk::Result::Previous)return false;
    expected.orderedMarch=older.orderedMarch;
    StoryDesk ui;
    if(!callOut(expected,ui) ||
       older.save()!=expected.save() || !callBack(expected) ||
       journal.restore(s)!=disk::Result::Loaded || s.save()!=expected.save() ||
       !callBack(older) || older.save()!=s.save())return false;
    const int confidence=s.support;
    if(!reachCare(s,care::Phase::Complete) || !reachCare(older,care::Phase::Complete))return false;
    return s.save()==older.save() && s.support==std::min(confidence+3,100) &&
        s.residentWorking(s.care.worker) && s.presentAt(0)==3 && s.workerLot(s.care.cover)<0;
}
}
