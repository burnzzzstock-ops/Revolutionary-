#pragma once
#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"
#include "Interface/FieldWatch.h"

namespace rev::desk {
// Disposable chapters. No injected people, resources or progression flags.
inline bool shiftScene(Story& s,StoryDesk& ui,bool injured,int view,bool mouse=false) {
    auto key=[&](const char* token){
        if(!mouse)return ui.key(s,token);
        const auto frame=ui.paint(s);
        for(const auto& b:frame.buttons)if(b.key==token)
            return ui.click(s,b.box.x+b.box.w*.5f,b.box.y+b.box.h*.5f);
        return false;
    };
    auto restore=[&](){
        disk::StoryCodec codec;
        Story saved;
        if(codec.decode(codec.encode(s),saved)!=disk::Status::Valid || saved.save()!=s.save())return false;
        s=std::move(saved);
        return true;
    };
    if(view==0) {
        if(!ui.atTitle() || !key("Enter") || !key("1") || !key("N") || !key("1") ||
           !key("R") || !key("N") || !key("1") || !key("N") || !key("1"))return false;
        s.step(haul::Leg);
        if(!s.waitingCart() || !key("N") || !key("1"))return false;
        s.step(s.hold);
        if(!key("K") || !s.canPlanShift() || !ui.holdsClock())return false;
        if(!injured)return true;
        if(!key("U") || !key("K") || !key("B") || !key("O") || !ui.takeCrossingView())return false;
        s.step(10*Hz);
        return s.shift.duty==Duty::Late && s.fareBonus(0)==170 && key("K");
    }
    if(!injured) {
        if(view==1)return key("H") && s.shift.duty==Duty::Shelter && s.jonasLot()<0 &&
            s.canCover() && restore();
        if(view==2) {
            if(!key("Y") || s.shift.cover<1 || !restore() || !key("J"))return false;
            return ui.selectedLot()==0 && ui.selectedWorker(s)==s.shift.cover;
        }
        if(view==3) {
            if(!key("Esc") || !key("C") || !key("B") || !key("O") || !ui.takeCrossingView())return false;
            s.step(15*Hz);
            if(!restore() || !key("Tab") || s.officer!=1 || !key("Tab"))return false;
            s.step(30*Hz);
            return s.defense==Defense::Won && s.heldAt==s.ticks && s.shift.duty==Duty::Returned &&
                s.jonasLot()==0 && s.workerAt(0,2)==3 && restore() && key("K");
        }
    } else {
        if(view==1) {
            if(!key("K"))return false;
            s.step(15*Hz);
            return s.shift.duty==Duty::Hurt && s.shift.rest==45*Hz && restore() && key("K");
        }
        if(view==2) {
            if(!key("Y") || !key("K") || !key("N") || !key("U") || !s.occupied())return false;
            return s.shift.cover>0 && restore() && ui.page()==StoryDesk::Page::Ledger;
        }
        if(view==3) {
            for(int event=0;event<4;++event) {
                if(!ui.holdsClock() && !key("N"))return false;
                if(s.recovery.event!=event || !key("1") || ui.holdsClock())return false;
            }
            if(!key("B") || !s.recovery.returning || !key("C"))return false;
            for(int t=0;t<70*Hz && !s.recovery.recovered;++t)s.step();
            return s.recovery.recovered && !s.occupied() && s.canTend() && restore() && key("K");
        }
        if(view==4) {
            const int food=s.town.food;
            return key("H") && food==s.town.food+4 && s.shift.duty==Duty::Healed &&
                s.jonasLot()==0 && !s.tend() && restore();
        }
    }
    return false;
}

inline bool startLiveWatch(Story& s,StoryDesk& ui) {
    if(!shiftScene(s,ui,false,0) || !ui.key(s,"U") || !ui.key(s,"K") ||
        !ui.key(s,"C") || !ui.key(s,"B") || !ui.key(s,"O") || !ui.takeCrossingView())return false;
    return !ui.holdsClock() && s.defense==Defense::Approaching && s.shift.duty==Duty::Late;
}
} // namespace rev::desk
