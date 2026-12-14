#pragma once
#include "FieldDesk.h"
#include "FieldStatus.h"
#include "Domain/Story.h"
#include "Domain/CrossingDefense.h"
#include <algorithm>

namespace rev::desk::watch {
inline std::string remaining(int ticks) { return seconds(std::max(0,ticks)); }
inline std::string destination(Point p) {
    const auto at=[&](Point q){const double x=p.x-q.x,y=p.y-q.y;return x*x+y*y<.01;};
    return at(Crossing)?"crossing":at(Camp)?"camp":at(Depot)?"depot":"ordered ground";
}
inline std::string order(const Village& s) {
    if(s.delay>0)return "Order / Courier arrives in "+remaining(s.delay)+" / "+destination(s.pending);
    const double x=s.band.x-s.destination.x,y=s.band.y-s.destination.y;
    return std::string("Order / ")+(x*x+y*y>.01?"Moving to ":"Holding at ")+destination(s.destination);
}
struct Status {
    bool visible=false;
    int remainingTicks=0;
    std::string title,objective,stores,orderLine,clock;
};
inline Status read(const Story& s) {
    Status out;
    out.visible=s.defense==Defense::Approaching||s.recovery.returning;
    if(!out.visible)return out;
    if(s.recovery.returning) {
        out.remainingTicks=std::max(0,recovery::ReturnTicks-s.recovery.returnTicks);
        out.title="Retake crossing / "+remaining(out.remainingTicks)+" hold remaining";
        bool present=false;
        for(const auto& p:s.people)if(company::personal(p)&&recovery::near(p.pos,Crossing,7))present=true;
        out.objective=present?"Keep a survivor at the crossing. Leaving resets the 12s hold.":
            "Move a survivor to the crossing to begin a continuous 12s hold.";
    } else {
        out.remainingTicks=std::max(0,45*Hz-s.raid);
        out.title="Defense / "+remaining(out.remainingTicks)+" remaining";
        out.objective="Reach 60 progress before time expires / "+number(s.pressure)+" of 60";
        if(s.pressure>=60)out.objective="Progress secured / "+number(s.pressure)+" of 60. Await the defense result.";
    }
    const auto& pack=s.occupied()?s.recovery.camp:s.pack;
    out.stores="Carried / "+number(pack.food)+" food, "+number(pack.ammunition)+" supplies";
    out.stores+=s.occupied()?"    Camp reserve / inaccessible":
        "    Camp reserve / "+number(s.army.food)+" food, "+number(s.army.ammunition)+" supplies";
    out.orderLine=order(s);
    out.clock=s.paused?"PAUSED / Objective time is stopped":s.slow?
        "SLOW / Remaining time is simulation time at quarter speed":
        "LIVE / Remaining time is simulation time";
    return out;
}
inline void paint(Frame& frame,const Story& s) {
    const auto status=read(s);
    if(!status.visible)return;
    if(s.defense==Defense::Approaching && !s.recovery.returning) {
        const int allies=s.alliedReady();
        const auto live=crossing::inspect(s,allies);
        const Bounds footer{24,726,1199,152};
        frame.panels.push_back(footer);
        frame.items.push_back({footer,0x142c2c,{},0,false});
        frame.items.push_back({{24,726,1199,2},0xf3c379,{},0,false});
        frame.items.push_back({{518,744,1,96},0x45675c,{},0,false});
        frame.items.push_back({{46,740,458,29},0xf3c379,status.title,22,true});
        frame.items.push_back({{46,775,458,22},0xfff8e9,status.objective,16,true});
        frame.items.push_back({{46,803,452,6},0x0e2020,{},0,false});
        if(s.pressure>0)frame.items.push_back({{46,803,452.f*std::min(s.pressure,60)/60.f,6},0xf3c379,{},0,false});
        const auto ranks="Fit "+number(live.fit)+"    /    Morale "+number(live.morale)+
            (live.led?"    /    Officer present":"    /    No officer")+
            (allies?"    /    Allies "+number(allies):"");
        frame.items.push_back({{46,818,458,23},0xb7d0c7,ranks,16,true});
        frame.items.push_back({{540,741,654,26},0xf3c379,live.phaseName,19,true});
        frame.items.push_back({{540,774,654,23},0xfff8e9,status.stores,16,false});
        frame.items.push_back({{540,799,486,22},0xfff8e9,status.orderLine,16,true});
        frame.items.push_back({{540,823,486,21},0xb7d0c7,status.clock,15,false});
        return;
    }
    const Bounds panel{548,586,675,162};
    frame.panels.push_back(panel);
    frame.items.push_back({panel,0x142c2c,{},0,false});
    frame.items.push_back({{548,586,3,162},0xf3c379,{},0,false});
    const auto line=[&](float y,const std::string& text,int px,unsigned color,bool bold=false){
        frame.items.push_back({{568,y,635,float(px+7)},color,text,px,bold});
    };
    line(599,status.title,22,0xf3c379,true);
    line(634,status.objective,16,0xfff8e9);
    line(662,status.stores,14,0xb7d0c7);
    line(688,status.orderLine,16,0xfff8e9,true);
    line(719,status.clock,13,0xb7d0c7);
}
} // namespace rev::desk::watch
