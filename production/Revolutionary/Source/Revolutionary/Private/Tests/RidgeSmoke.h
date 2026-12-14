#pragma once
#include "StorySmoke.h"
#include "Interface/RidgePage.h"

namespace rev::desk::north {
inline bool start(Story& s,StoryDesk& ui){
    return ui.key(s,"Enter") && ui.key(s,"0") && ui.page()==StoryDesk::Page::Ridge &&
        ui.key(s,"Enter") && s.ridgeBook.active() && ui.key(s,"E") && ui.takeCompanyView() &&
        !ui.holdsClock() && s.delay>0 && s.pending.y>100.;
}
inline bool climb(Story& s){
    for(int k=0;k<150*Hz && s.band.y<29.;++k)s.step();
    return s.ridgeTick>0 && s.band.y>=29. && !s.ridgeClosed;
}
inline bool meet(Story& s,StoryDesk& ui){
    for(int k=0;k<150*Hz && !s.ridgeBook.visited;++k)s.step();
    return s.ridgeArrived() && s.ridgeClosed && !s.ridgeBook.choice &&
        ui.key(s,"0") && ui.page()==StoryDesk::Page::Ridge && ui.holdsClock();
}
inline bool watch(Story& s,StoryDesk& ui){
    return ui.key(s,"2") && s.ridgeBook.choice==2 && ui.key(s,"R") &&
           ui.takeRidgeView() && !ui.holdsClock();
}
inline bool mend(Story& s){
    if(s.ridgeBook.repair<0 || s.ridgeBook.repair>orchardeconomy::OpenAt)return false;
    s.step(orchardeconomy::OpenAt-s.ridgeBook.repair);
    return !s.ridgeClosed && orchardeconomy::busy(s.ridgeBook);
}
inline bool returnLoad(Story& s,StoryDesk& ui){
    if(!ui.key(s,"0") || !ui.key(s,"T") || s.ridgeBook.trades!=1 ||
       !ui.key(s,"H") || !ui.takeCompanyView() || !s.delay)return false;
    for(int k=0;k<180*Hz && !milltrade::assembled(s,milltrade::HomeSquare);++k)s.step();
    const auto town=s.town;
    if(!ui.key(s,"0") || !ui.key(s,"Enter") || !s.ridgeBook.unloaded ||
       s.town.timber!=town.timber+6 || s.town.funds!=town.funds+6 || s.ridgeBook.returnedTimber!=4 ||
       s.ridgeBook.returnedFunds!=2 || s.unloadRidge())return false;
    return !s.save().empty();
}
template<class Journal>
bool writeRidge(Journal& j,Story& s,StoryDesk& ui){
    if(!start(s,ui) || !climb(s) || !meet(s,ui) || j.save(s)!=disk::Result::Saved || !watch(s,ui))return false;
    s.step(orchardeconomy::Journey+6*Hz);
    return s.ridgeClosed && j.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readRidge(Journal& j,Story& s,StoryDesk& ui){
    Story other;
    StoryDesk replay;
    ui.reset();replay.reset();
    if(j.restore(other,true)!=disk::Result::Previous || j.restore(s)!=disk::Result::Loaded ||
       !other.ridgeArrived() || other.ridgeBook.choice || !replay.key(other,"0") || !watch(other,replay))return false;
    other.step(orchardeconomy::Journey+6*Hz);
    return !s.save().empty() && s.save()==other.save() && mend(s) && mend(other) &&
        returnLoad(s,ui) && returnLoad(other,replay) && s.save()==other.save();
}
}
