#pragma once
#include "RidgeSmoke.h"
namespace rev::desk::visit {
// Use the same appointments, defense, commission and wagon as an ordinary chapter.
inline bool goHome(Story& s,StoryDesk& ui){
    if(!ui.key(s,"H") || !ui.takeCompanyView() || ui.holdsClock())return false;
    for(int k=0;k<180*Hz && !milltrade::assembled(s,milltrade::HomeSquare);++k)s.step();
    return milltrade::assembled(s,milltrade::HomeSquare) && ui.key(s,"0") &&
        ui.page()==StoryDesk::Page::Ridge;
}
inline bool approach(Story& s,StoryDesk& ui,int choice=2){
    if(!runStorySmoke(s,ui) || !ui.key(s,"0") || !goHome(s,ui) ||
       !ui.key(s,"Enter") || !s.ridgeBook.active() || !ui.key(s,"Enter") || s.pack.food<10 ||
       !ui.key(s,"E") || !ui.takeCompanyView() || !north::climb(s) || !north::meet(s,ui) ||
       !ui.key(s,std::to_string(choice)) || s.ridgeBook.choice!=choice)return false;
    if(choice!=2 && !ui.key(s,"R"))return false;
    if(!ui.key(s,"R") || !ui.takeRidgeView() || !north::mend(s) || !ui.key(s,"0"))return false;
    // The first visit pays for road work. The next one supplies the families.
    if(!goHome(s,ui) || !ui.key(s,"Enter") || !s.ridgeBook.unloaded ||
       !ui.key(s,"Enter") || s.pack.food<4 || !ui.key(s,"E") || !ui.takeCompanyView() ||
       !north::climb(s))return false;
    return s.ridgeBook.repair==orchardeconomy::Duration && s.leader!=0 && !s.officer;
}
inline bool arrive(Story& s,StoryDesk& ui){
    for(int k=0;k<150*Hz && !s.ridgeArrived();++k)s.step();
    return s.ridgeArrived() && !s.ridgeClosed && s.ridgeBook.unloaded &&
        ui.key(s,"0") && ui.page()==StoryDesk::Page::Ridge && ui.holdsClock();
}
}
