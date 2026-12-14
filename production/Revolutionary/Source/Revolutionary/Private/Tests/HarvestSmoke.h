#pragma once
#include "MillSmoke.h"
#include "WarSmoke.h"

namespace rev::desk {
// Run the playable chapter. The trial is a journal of real input, including
// village costs, named commissions and the walk out from the crossing.
inline bool surveyFarm(Story& s,StoryDesk& ui) {
    if(!openWar(s,ui) || !ui.key(s,"Esc") || !ui.key(s,"8") || !ui.key(s,"H") ||
       !ui.takeCompanyView() || ui.holdsClock())return false;
    for(int step=0;step<900 && s.band.x>12.01;++step)s.step();
    s.step(6*Hz);
    return ui.key(s,"8") && ui.key(s,"Enter") && s.millBook.active() && s.pack.food==40 &&
        ui.key(s,"9") && ui.page()==StoryDesk::Page::Farm && ui.key(s,"Q") &&
        ui.farmSite==1 && ui.holdsClock() && !s.farm.active();
}
inline bool startFarm(Story& s,StoryDesk& ui) {
    const auto town=s.town;
    return ui.key(s,"Enter") && s.farm.site==216 && !s.farm.stage &&
        s.town.timber==town.timber-35 && s.town.funds==town.funds-20 &&
        ui.key(s,"8") && ui.key(s,"E") && ui.takeCompanyView() && !ui.holdsClock() &&
        reachMill(s,ui) && loadMill(s,ui) && ui.key(s,"9") && ui.key(s,"Enter") &&
        s.farm.stage==1 && s.farm.crew==2 && ui.key(s,"F") && !ui.holdsClock();
}
inline bool plantFarm(Story& s,StoryDesk& ui) {
    if(s.farm.stage!=1)return false;
    s.step(regionalfarm::duration(s.farm)-s.farm.elapsed);
    const int before=s.pack.food;
    return s.farm.stage==2 && !s.farm.crew && ui.key(s,"9") && ui.key(s,"3") &&
        ui.key(s,"Enter") && s.pack.food==before-2 && s.farm.seeds==2 &&
        s.farm.crew==3 && s.farm.sownYear==1775 && s.war.month==0 && s.validFarm();
}
inline bool toAugust(Story& s,StoryDesk& ui) {
    const int tick=s.ticks;
    for(int month=1;month<=3;++month)
        if(!ui.key(s,"Space") || s.war.month!=month || s.farm.month!=month || s.ticks!=tick)return false;
    return s.farm.growth==6 && s.farm.produced==0 && s.validFarm();
}
inline bool dispatchHarvest(Story& s,StoryDesk& ui) {
    if(!ui.key(s,"Space") || s.farm.bin!=36 || s.farm.month!=4 || !ui.key(s,"T") ||
       !ui.key(s,"F") || ui.holdsClock())return false;
    s.step(3*Hz);
    return s.farm.cart>0 && s.farm.transit==12 && s.farm.bin==24 && !s.farm.depot && s.validFarm();
}
inline bool bringGrainHome(Story& s,StoryDesk& ui) {
    if(s.farm.cart<=0 || ui.holdsClock())return false;
    s.step(s.farm.cart);
    const int before=s.pack.food;
    if(!ui.key(s,"9") || !ui.key(s,"C") || !ui.key(s,"C") || s.farm.depot ||
       s.farm.collected!=12 || s.pack.food!=before+12 || !ui.key(s,"R") || s.farm.crew ||
       !ui.key(s,"8") || !returnRoad(s,ui) || !ui.key(s,"9"))return false;
    const int stored=s.town.food,carried=s.pack.food;
    return carried>=12 && ui.key(s,"B") && s.town.food==stored+12 &&
        s.pack.food==carried-12 && s.validFarm() && !s.save().empty();
}
template<class Journal>
bool writeHarvest(Journal& j,Story& s,StoryDesk& ui) {
    return surveyFarm(s,ui) && startFarm(s,ui) && plantFarm(s,ui) &&
        j.save(s)==disk::Result::Saved && toAugust(s,ui) && dispatchHarvest(s,ui) &&
        j.save(s)==disk::Result::Saved;
}
template<class Journal>
bool readHarvest(Journal& j,Story& s,StoryDesk& ui) {
    Story spring;
    StoryDesk prior;
    prior.reset();ui.reset();
    return j.restore(spring,true)==disk::Result::Previous && spring.farm.month==0 &&
        j.restore(s)==disk::Result::Loaded && prior.key(spring,"9") && toAugust(spring,prior) &&
        dispatchHarvest(spring,prior) && spring.save()==s.save() &&
        bringGrainHome(s,ui) && bringGrainHome(spring,prior) && spring.save()==s.save();
}
} // namespace rev::desk
