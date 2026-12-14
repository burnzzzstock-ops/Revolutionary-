#pragma once
#include "ResidentsSmoke.h"

namespace rev::desk {
// One continuous chapter. Only skip the uneventful remainder of the walk,
// using the same simulation ticks and the same saved path as a player.
inline bool visitTrade(Story& s,StoryDesk& ui,int view) {
    if(!view) {
        if(!firstShift(s,ui) || !ui.key(s,"J") || ui.page()!=StoryDesk::Page::Jobs)return false;
        const int id=neighbor(s);
        return s.enRouteAt(0)==1 && !s.residentWorking(id) && ui.holdsClock();
    }
    const int id=neighbor(s);
    if(view==1) {
        if(!ui.key(s,"Esc"))return false;
    } else {
        if(!ui.key(s,"L"))return false;
        for(int j=0;j<view;++j)if(!ui.key(s,"Right"))return false;
        if(!ui.key(s,"Enter") || !ui.key(s,"F") || ui.takeFollowResident()!=id)return false;
    }
    const int lot=view==1?0:view;
    const auto* r=s.resident(id);
    if(!r || ui.holdsClock() || s.workerLot(id)!=lot || s.enRouteAt(lot)!=1)return false;
    // Reconstruct the person from a saved commute before crossing the boundary.
    Story continued;
    const auto checkpoint=s.save();
    if(!continued.load(checkpoint) || checkpoint!=continued.save())return false;
    const int left=r->journeyDuration-r->journeyElapsed;
    if(left<1)return false;
    s.step(left-1);
    if(s.residentWorking(id))return false;
    s.step();
    continued.step(left);
    return s.residentWorking(id) && !s.enRouteAt(lot) &&
        s.presentAt(lot)==s.handsAt(lot) && s.save()==continued.save();
}
}
