#pragma once
#include "Interface/StoryDesk.h"
#include "Characters/CastFrame.h"
#include "Domain/Haul.h"

namespace rev::desk {
// Start after Enter. Use the live desk for every management decision.
inline bool openShifts(Story &s, StoryDesk &ui) {
    const auto key=[&](const char* token){return ui.key(s,token);};
    if (ui.holdsClock() || !key("1") || !key("J") || !ui.holdsClock() ||
        !key("Right") || !key("Right") || !key("Minus") || s.nextVolunteer()!=10 ||
        !key("Left") || !key("Left") || !key("Minus") || s.nextVolunteer()!=3 ||
        !key("Right") || !key("Right") || !key("Equals")) return false;
    std::vector<cast::Figure> figures;
    cast::project(s,figures);
    return ui.selectedLot()==2 && s.handsAt(0)==2 && s.handsAt(2)==4 && s.nextVolunteer()==10 &&
           s.workerAt(2,3)==3 && std::count_if(figures.begin(),figures.end(),[](const auto& p){
               return p.key==cast::CivilBase+3 && p.lot==2;
           })==1;
}
inline bool beginDelivery(Story &s, StoryDesk &ui) {
    const auto key=[&](const char* token){return ui.key(s,token);};
    if(ui.holdsClock() && !key("J")) return false;
    if (!key("N") || !key("1") || !key("R") || s.people.back().name!=s.civilianName(10) ||
        !key("N") || !key("1") || !key("N") || !key("1")) return false;
    s.step(Hz*10);
    return s.page==3 && s.wagon>0 && s.wagon<haul::Leg && s.cargo.food>0 && !ui.holdsClock();
}
inline bool completeDelivery(Story &s, StoryDesk &ui) {
    const auto key=[&](const char* token){return ui.key(s,token);};
    if(s.wagon>haul::Leg) return false;
    s.step(haul::Leg-s.wagon);
    if(!s.waitingCart() || !key("N") || !key("1")) return false;
    s.step(12*Hz);
    if(!key("C") || !key("B")) return false;
    s.step(9*Hz);
    return key("Tab") && s.officer==1 && s.defense==Defense::Approaching;
}
inline bool shiftSnapshot(Story &s, StoryDesk &ui) {
    return ui.atTitle() && ui.key(s,"Enter") && openShifts(s,ui) &&
           beginDelivery(s,ui) && ui.key(s,"C") && s.delay>0;
}
}
