#pragma once
#include "StorySmoke.h"

namespace rev::desk {
inline bool beginRoad(Story& s,StoryDesk& ui) {
    return ui.key(s,"Enter") && ui.key(s,"8") && ui.page()==StoryDesk::Page::Mill &&
        ui.key(s,"E") && ui.takeCompanyView() && !ui.holdsClock() && s.delay && s.pending.x==mill::Square.x;
}
inline bool reachRoad(Story& s,double x) {
    for(int step=0;step<2200 && s.band.x<x;++step)s.step();
    return s.band.x>=x;
}
inline bool crossSeam(Story& s,StoryDesk& ui) {
    if(!reachRoad(s,84.) || !ui.key(s,"Tab") || !s.officer || s.find(s.officer)->pos.x>=mill::Join)return false;
    for(int step=0;step<40;++step) {
        if(!s.walk({3.5/Hz,0}))return false;
        s.step();
    }
    return s.find(s.officer)->pos.x>mill::Join && ui.key(s,"Tab") && !s.officer;
}
inline bool reachMill(Story& s,StoryDesk& ui) {
    if(!reachRoad(s,231.99))return false;
    s.step(5*Hz);
    return milltrade::assembled(s,mill::Square) && ui.key(s,"8") && ui.holdsClock();
}
inline bool loadMill(Story& s, StoryDesk& ui) {
    const int food=s.pack.food;
    if(!ui.key(s,"Enter") || s.pack.food!=food-4 || !s.millBook.carrying())return false;
    const auto loaded=s.save();
    return !loaded.empty() && ui.key(s,"Enter") && loaded==s.save();
}
inline bool returnRoad(Story& s,StoryDesk& ui) {
    if(!ui.key(s,"H") || !ui.takeCompanyView() || s.delay<=108 || ui.holdsClock())return false;
    const int waiting=s.delay;
    s.step(waiting/2);
    const auto pending=s.save();
    if(pending.empty() || !s.load(pending) || pending!=s.save() || !s.millBook.carrying())return false;
    for(int step=0;step<2200 && s.band.x>12.01;++step)s.step();
    s.step(6*Hz);
    const auto town=s.town;
    if(!ui.key(s,"8") || !ui.key(s,"Enter") || s.millBook.carrying() ||
        s.town.timber!=town.timber+12 || s.town.funds!=town.funds+8 || s.millBook.returns!=s.millBook.trades)return false;
    const auto paid=s.save();
    return !paid.empty() && s.load(paid) && paid==s.save();
}
template<class Journal>
bool writeMill(Journal& j,Story& s,StoryDesk& ui) {
    return beginRoad(s,ui) && crossSeam(s,ui) && reachMill(s,ui) &&
        j.save(s)==disk::Result::Saved && loadMill(s,ui) && j.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readMill(Journal& j,Story& s,StoryDesk& ui) {
    Story before;
    StoryDesk other;
    ui.reset();other.reset();
    return j.restore(before,true)==disk::Result::Previous && j.restore(s)==disk::Result::Loaded &&
        other.key(before,"8") && loadMill(before,other) && before.save()==s.save() &&
        ui.key(s,"8") && returnRoad(s,ui) && returnRoad(before,other) && s.save()==before.save();
}
}
