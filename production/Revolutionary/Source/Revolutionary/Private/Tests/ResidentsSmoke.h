#pragma once
#include "HomesteadSmoke.h"
#include "Interface/StoryJournal.h"

namespace rev::desk {
inline int neighbor(const Story& s) {
    const auto ids=s.household(6);
    return ids.size()==4?ids.front():0;
}
inline bool moveIn(Story& s,StoryDesk& ui) {
    return homeSnapshot(s,ui) && finishHome(s) && neighbor(s)>0 &&
        s.resident(neighbor(s)) && s.workerLot(neighbor(s))<0;
}
inline bool sendToWork(Story& s,StoryDesk& ui) {
    const int id=neighbor(s);
    return id && ui.page()==StoryDesk::Page::Residents && ui.key(s,"Enter") &&
        s.workerLot(id)==0 && ui.key(s,"F") && ui.takeFollowResident()==id &&
        ui.takeFollowResident()==-1 && !ui.holdsClock();
}
inline bool joinRoll(Story& s,StoryDesk& ui) {
    const int id=neighbor(s), hands=s.workers(), seats=s.handsAt(0), company=s.count();
    const auto before=s.save();
    if(!id || !ui.key(s,"L") || !ui.key(s,"R") || s.save()!=before || !ui.key(s,"Enter"))return false;
    const auto* r=s.resident(id);
    const auto* m=r && r->member?s.find(r->member):nullptr;
    return m && m->name==s.civilianName(id) && m->local && !m->history.empty() &&
        s.workers()==hands-1 && s.count()==company+1 && s.handsAt(0)==seats-1 && s.workerLot(id)<0;
}
// Save both sides of a decision in the normal rotating journal. A different
// process can reconstruct the same starting point and check both generations.
inline bool firstShift(Story& s,StoryDesk& ui) {
    if(!moveIn(s,ui) || !ui.key(s,"L") || !sendToWork(s,ui))return false;
    s.step(3*Hz+7);
    return s.workerLot(neighbor(s))==0;
}
template<class Journal>
bool writeResidents(Journal& journal,Story& s,StoryDesk& ui) {
    return firstShift(s,ui) && journal.save(s)==disk::Result::Saved &&
        joinRoll(s,ui) && journal.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readResidents(Journal& journal,Story& s) {
    Story expected,previous;
    if(journal.restore(previous,true)!=disk::Result::Previous)return false;
    expected.orderedMarch=previous.orderedMarch;
    StoryDesk ui;
    if(!firstShift(expected,ui) ||
        previous.save()!=expected.save() || !joinRoll(expected,ui) ||
        journal.restore(s)!=disk::Result::Loaded || s.save()!=expected.save())return false;
    Story replay;
    if(!replay.load(previous.save()))return false;
    previous.step(47*Hz);
    replay.step(47*Hz);
    return previous.save()==replay.save() && previous.workerLot(neighbor(s))==0 &&
        previous.handsAt(0)==s.handsAt(0)+1 && previous.count()+1==s.count();
}
}
