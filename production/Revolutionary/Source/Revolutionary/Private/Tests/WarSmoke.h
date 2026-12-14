#pragma once
#include "StorySmoke.h"

namespace rev::desk {
// Same key dispatcher as the on-screen book. Two futures from one decision.
inline bool openWar(Story& s,StoryDesk& ui) {
    return runStorySmoke(s,ui) && ui.key(s,"7") && ui.page()==StoryDesk::Page::War &&
           ui.holdsClock() && s.validWar() && s.warActive() && !s.war.month &&
           s.town.food==276 && s.town.funds==143 && s.war.companies.size()==1 &&
           s.war.companies[0].commander==2 && s.war.personalIds.size()==18;
}
inline bool warFork(Story& s,StoryDesk& ui) {
    for(const char* key:{"1","R","2","R","3","R","4","R","1"})
        if(!ui.key(s,key))return false;
    for(int i=0;i<5;++i)
        if(!ui.key(s,"F") || !ui.key(s,"Space") || !ui.key(s,"Enter"))return false;
    return s.war.month==20 && s.war.shipments.empty() && s.war.lastShipment==5 &&
           s.town.food==76 && s.town.funds==43 && s.validWar();
}
inline bool lastWagon(Story& s,StoryDesk& ui) {
    return ui.key(s,"F") && s.war.month==20 && s.war.lastShipment==6 &&
           s.war.shipments.size()==1 && s.war.shipments[0].cargo.food==40 &&
           s.town.food==36 && s.town.funds==23 && s.validWar();
}
inline bool closeWar(Story& s,StoryDesk& ui,bool independent) {
    const int tick=s.ticks;
    for(int period=0;period<25;++period)if(!ui.key(s,"Space"))return false;
    return ui.key(s,"Enter") && s.ticks==tick && s.war.month==96 && s.validWar() &&
           s.war.outcome==(independent?war::Outcome::Independence:war::Outcome::CrownVictory) &&
           s.war.regions[0].control==(independent?64:49) && ui.holdsClock();
}
template<class Journal>
bool writeWar(Journal& journal,Story& s,StoryDesk& ui) {
    return openWar(s,ui) && warFork(s,ui) && journal.save(s)==disk::Result::Saved &&
           lastWagon(s,ui) && journal.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readWar(Journal& journal,Story& s,StoryDesk& ui) {
    Story earlier,reference;
    StoryDesk prior,control;
    if(!openWar(reference,control) || !warFork(reference,control) ||
       journal.restore(earlier,true)!=disk::Result::Previous || reference.save()!=earlier.save() ||
       !lastWagon(reference,control) || journal.restore(s)!=disk::Result::Loaded ||
       s.save()!=reference.save())return false;
    prior.reset();
    ui.reset();
    return prior.key(earlier,"7") && closeWar(earlier,prior,false) &&
           ui.key(s,"7") && closeWar(s,ui,true) && closeWar(reference,control,true) &&
           reference.save()==s.save() && earlier.war.month==s.war.month;
}
} // namespace rev::desk
