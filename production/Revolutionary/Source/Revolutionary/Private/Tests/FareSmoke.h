#pragma once
#include "ShiftSmoke.h"

namespace rev::desk {
// Same commands as the player's book. These probes work on disposable chapters only.
inline bool fareFrame(Story& s,StoryDesk& ui,bool feed,int view) {
    const auto key=[&](const char* token){ return ui.key(s,token); };
    if(view==0 && !feed)return ui.atTitle();
    if(ui.atTitle()) {
        if(!key("Enter"))return false;
        if(feed) {
            if(!openShifts(s,ui) || !key("Esc") || s.jonasLot()!=2)return false;
        } else if(!key("1"))return false;
        if(!key("N") || !key("1") || !key("T") || !key("N") || !key("1") ||
           !key("N") || s.page!=2 || ui.page()!=StoryDesk::Page::Petition)return false;
        if(!feed)return view==1;
        if(!key("2"))return false;
        s.step(haul::Leg);
        return s.waitingCart() && key("K") && key("I") && ui.selectedId()==8;
    }
    if(view==1 && feed)return key("K") && key("J") && ui.selectedWorker(s)==3 && s.fareBonus(2)==40;
    if(view==2) {
        if(!feed) {
            if(!key("1"))return false;
            s.step(haul::Leg);
        }
        return s.waitingCart() && key("K") && ui.page()==StoryDesk::Page::Household &&
            s.fareBonus(s.jonasLot())==(feed?40:50);
    }
    if(view!=3 || !key("N") || !key("2") || !key("C") || !key("B"))return false;
    s.step(45*Hz);
    if(s.defense!=Defense::Won || !key("N") || !key("1") || !key("K") || !key("N") ||
       ui.selectedId()!=8 || !key("1") || s.leader!=8 || !key("Y") || s.reply!=(feed?3:2))return false;
    Story loaded;
    const auto body=s.save();
    if(body.empty() || !loaded.load(body) || loaded.save()!=body || loaded.answer!=s.answer ||
        loaded.letter() || loaded.save()!=body)return false;
    // Allow an accepted watch to reach the bridge. The other party chooses its own course.
    if(!key("Esc"))return false;
    s.step(20*Hz);
    const auto& plan=s.forces.front().strategy;
    return key("N") && plan.petition==generals::Petition::ProtectRoute &&
        (feed?(plan.commitment==0 && plan.answer==generals::Reply::LowTrust):
              (plan.commitment==5 && plan.metres==generals::RoadLength &&
               plan.mission==generals::Mission::GuardRoute));
}
inline bool haulFrame(Story& s,StoryDesk& ui,int view) {
    if(view==0) {
        if(!ui.key(s,"Enter") || !openShifts(s,ui) || !beginDelivery(s,ui))return false;
        s.step(3*Hz);
    } else if(view==1)s.step(haul::Leg-s.wagon);
    else if(view==2) {
        if(!s.waitingCart() || !ui.key(s,"N") || !ui.key(s,"2"))return false;
        s.step(30);
    } else if(view==3)s.step(2*haul::Leg-26-s.wagon);
    else return false;
    return s.wagon==(view==0?260:view==1?440:view==2?470:854) &&
        !ui.holdsClock() && (s.cargo.food>0)==(view==0);
}
}
