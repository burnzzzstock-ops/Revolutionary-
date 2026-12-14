#pragma once
#include "Domain/Homestead.h"
#include "Interface/StoryDesk.h"
#include "Characters/CastFrame.h"

namespace rev::desk {
inline bool survey(Story& s,StoryDesk& ui) {
    if(!ui.key(s,"Enter"))return false;
    const auto before=s.save();
    if(!ui.key(s,"4") || !ui.takeHouseView() || !ui.holdsClock())return false;
    ui.aimHouse(s.buildings.front().pos);
    if(!ui.key(s,"Enter") || !ui.placingHouse() || s.save()!=before ||
        !ui.key(s,"Esc") || ui.holdsClock() || s.save()!=before)return false;
    return ui.key(s,"4") && ui.takeHouseView() && ui.placingHouse() &&
        s.houseProblem(ui.houseAim()).empty();
}
inline bool startHome(Story& s,StoryDesk& ui) {
    const auto before=s.town;
    const int hands=s.workers();
    return ui.key(s,"Enter") && ui.takeHouseView() && !ui.holdsClock() &&
        s.site.active() && s.site.elapsed==0 && s.workers()+2==hands &&
        s.town.timber+home::Timber==before.timber && s.town.funds+home::Funds==before.funds;
}
inline bool crewAtWork(const Story& s) {
    if(!s.site.active() || s.site.crew[0]==s.site.crew[1])return false;
    std::vector<cast::Figure> frame;
    cast::project(s,frame,s.occupied());
    for(int j=0;j<2;++j) {
        const auto here=home::crewPosition(s.site,j);
        int present=0;
        for(const auto& a:frame)if(a.key==cast::CivilBase+s.site.crew[j]) {
            if(a.lot!=-1 || a.at.x!=here.x || a.at.y!=here.y)return false;
            ++present;
        }
        if(present!=1)return false;
    }
    return true;
}
inline bool homeSnapshot(Story& s,StoryDesk& ui) {
    if(!survey(s,ui) || !startHome(s,ui))return false;
    s.step(23*Hz+7);
    return s.site.elapsed==23*Hz+7 && home::cargo(s.site)==home::Timber && crewAtWork(s);
}
inline bool finishHome(Story& s) {
    const auto at=s.site.pos;
    const auto lots=s.buildings.size();
    const int available=s.workers();
    if(!crewAtWork(s))return false;
    s.step(home::Delivery-s.site.elapsed);
    if(s.site.stage()!=1 || !crewAtWork(s) || home::cargo(s.site)!=0)return false;
    s.step(home::FrameAt-s.site.elapsed);
    if(s.site.stage()!=2 || !crewAtWork(s))return false;
    s.step(home::Duration-1-s.site.elapsed);
    if(!s.site.active() || s.buildings.size()!=lots || s.workers()!=available)return false;
    s.step();
    return !s.site.active() && s.workers()==available+home::NewResidents+2 &&
        s.buildings.size()==lots+1 && s.buildings.back().kind==Kind::House &&
        s.buildings.back().pos.x==at.x && s.buildings.back().pos.y==at.y;
}
}
