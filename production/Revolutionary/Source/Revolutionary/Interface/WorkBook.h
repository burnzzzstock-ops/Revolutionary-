#pragma once
#include "FieldDesk.h"
#include "FieldStatus.h"
#include "Domain/Story.h"
#include "HomesteadPage.h"
#include <algorithm>

namespace rev::desk::jobs {
inline bool careVisible(const Story& s) {
    return s.care.phase!=care::Phase::None || s.careRequestCandidate()!=0;
}
inline bool careAt(const Story& s,int lot) {
    if(s.care.phase==care::Phase::None) {
        const int id=s.careRequestCandidate();
        return id && s.workerLot(id)==lot;
    }
    return s.care.lot==lot || s.care.returnLot==lot;
}
inline std::string kindName(Kind kind) {
    switch (kind) {
    case Kind::Farm: return "Farm";
    case Kind::Lumber: return "Timber yard";
    case Kind::Workshop: return "Workshop";
    case Kind::House: return "House";
    }
    return "Work site";
}
inline std::string amount(long long milli) {
    const bool negative = milli < 0;
    if (negative) milli = -milli;
    std::string value = std::to_string(milli / 1000);
    if (milli % 1000) {
        std::string fraction = std::to_string(1000 + milli % 1000).substr(1);
        while (fraction.back() == '0') fraction.pop_back();
        value += "." + fraction;
    }
    return (negative ? "-" : "") + value;
}
inline std::string signedAmount(long long milli) {
    return (milli > 0 ? "+" : "") + amount(milli);
}
struct Output {
    int hands = 0, paid = 0, present = 0, enRoute = 0, productive = 0;
    long long food = 0, timber = 0, funds = 0, equipment = 0, supplies = 0;
    bool shortTimber = false, shortFunds = false;
};
struct Forecast {
    std::vector<Output> lots;
    long long food = 0, timber = 0, funds = 0;
    long long civilianFood = 0, taxes = 0;
};
// The domain owns production, input payment order, arrival timing and household
// demand. The page only adapts that report into its existing display vocabulary.
inline Forecast reported(const Story& s,const economy::Report& report) {
    Forecast out;
    for (size_t i=0;i<report.lots.size();++i) {
        const auto& source=report.lots[i];
        Output lot;
        lot.hands=source.assigned;lot.present=source.present;
        lot.enRoute=source.enRoute;lot.productive=source.productive;
        lot.paid=s.buildings[i].kind==Kind::Workshop?source.productive:0;
        lot.food=source.food;lot.timber=source.timber;lot.funds=source.funds;
        lot.equipment=source.arms;lot.supplies=source.ammunition;
        lot.shortTimber=source.shortTimber;lot.shortFunds=source.shortFunds;
        out.lots.push_back(lot);
    }
    out.food=report.food;out.timber=report.timber;out.funds=report.funds;
    out.civilianFood=report.civilianFood;out.taxes=report.taxes;
    return out;
}
inline Forecast currentForecast(const Story& s) {return reported(s,s.workReport());}
inline Forecast forecast(const Story& s) {
    return reported(s,s.nextWorkReport());
}

inline std::string refusal(const Story& s, int index, bool fill) {
    if (s.occupied()) return "Village occupied. Work sites are closed.";
    if (index < 0 || index >= int(s.buildings.size())) return "Choose a work site.";
    const int capacity = economy::plan(s.buildings[index].kind).jobs;
    if (!capacity) return "Houses provide room for people and need no work crew.";
    if (fill && s.handsAt(index) >= capacity) return "Every place in this shift is filled.";
    if (fill && s.idleWorkers() <= 0) return "No available civilian. Release a worker at another site.";
    if (!fill && s.handsAt(index) <= 0) return "No assigned worker to release.";
    return {};
}
// Art is supplied by StoryDesk so this page uses the same typography, buttons
// and pointer hit boxes as the chapter, with no separate renderer or input path.
template<class Art>
void paint(Art& a, const Story& s, int requested, int focusedSeat) {
    constexpr unsigned bookPine=0x142c2c, bookPaper=0xf3e6cc, bookGold=0xf3c379, bookWhite=0xfff8e9,
        bookLeaf=0x28534b, bookMuted=0xb7d0c7, bookInk=0x1c3533, bookRule=0xc5b391, bookRust=0x8a3821;
    const int count = int(s.buildings.size());
    const int index = count ? std::clamp(requested,0,count-1) : 0;
    a.panel({100,54,1400,792},bookPine);
    a.block({100,54,1400,3},bookGold);
    a.block({498,133,1002,713},bookPaper);
    a.block({498,133,4,713},bookRule);
    a.line(138,78,350,"The Work Book",27,bookWhite,true);
    const bool site=s.site.active() && !s.officer && !s.occupied();
    a.line(540,85,site?312:580,"ALDER BROOK    /    CLOCK HELD",17,bookGold,true);
    if(site)a.button({858,72,288,44},s.site.kind==Kind::Lumber?"2":"4","Find site    /    "+
                     (s.defense==Defense::Approaching?std::string("On hold"):homestead::remaining(s)+" left"));
    a.button({1160,72,168,44},"J","Show site");
    a.button({1340,72,134,44},"Esc","Back");
    a.line(138,153,330,"VILLAGE WORK SITES",16,bookGold,true);
    a.line(138,179,338,number(s.workers()-s.idleWorkers())+" assigned    /    "+
        number(s.idleWorkers())+" available",16,bookMuted);
    for (int i=0; i<count; ++i) {
        const Bounds r{126,208.f+i*34.f,344,30};
        a.f.buttons.push_back({r,{},Act::JobLot,i,{}});
        a.block(r,i==index?bookLeaf:r.has(a.mx,a.my)?0x244542:bookPine);
        if (i==index) a.block({126,r.y,3,30},bookGold);
        a.line(138,r.y+4,242,number(i+1)+"   "+kindName(s.buildings[i].kind),17,bookWhite,i==index);
        a.line(384,r.y+5,76,number(s.handsAt(i))+" / "+number(economy::plan(s.buildings[i].kind).jobs),15,bookMuted);
    }
    // Keep every work site accessible in larger settlements.
    if (count<=10 && !s.occupied()) {
        a.block({132,565,332,187},bookGold);
        a.picture({134,567,328,183},s.buildings[index].kind==Kind::Lumber?30:28);
    }
    a.button({126,774,166,44},"Left","Prior",index==0?"First work site":"");
    a.button({304,774,166,44},"Right","Next",index+1>=count?"Last work site":"");
    if (!count) { a.line(540,175,840,"No village works have been built.",26,bookInk,true); return; }
    const Kind kind=s.buildings[index].kind;
    const int capacity=economy::plan(kind).jobs;
    const int hands=s.handsAt(index);
    const Forecast outlook=forecast(s);
    const Output& o=outlook.lots[index];
    a.line(540,158,900,kindName(kind)+"    /    Plot "+number(index+1),30,bookInk,true);
    a.line(540,205,890,kind==Kind::Lumber?"SITE RECORD    /    "+number(int(s.buildings[index].pos.x))+", "+number(int(s.buildings[index].pos.y))+" m    /    4 WORK PLACES":"VILLAGE STORES",14,0x755432,true);
    a.line(540,231,890,number(s.town.food)+" food    /    "+number(s.town.timber)+
        " timber    /    "+number(s.town.funds)+" funds    /    "+number(s.town.arms)+
        " equipment    /    "+number(s.town.ammunition)+" supplies",17,bookInk);
    a.block({540,266,915,1},bookRule);
    a.line(540,286,530,"ASSIGNED CREW",14,0x755432,true);
    a.line(540,313,530,number(s.productiveAt(index))+" working    /    "+number(hands)+" assigned",25,bookInk,true);
    a.line(540,350,530,number(s.presentAt(index))+" on site    /    "+number(s.enRouteAt(index))+
        " en route    /    target "+number(s.staffingTarget(index)),17,bookInk);
    a.line(540,391,530,"NEXT WORK SECOND",14,0x755432,true);
    std::string output, cost, detail;
    if (s.occupied()) {
        output="Work suspended during occupation.";
        detail="Your recorded shift stays here. The village can work again after its return.";
    } else if (kind==Kind::House) {
        output="Room for 4 additional civilians.";
        detail="Housing has no production crew. Available civilians wait for an assigned place.";
    } else if (kind==Kind::Farm) {
        output=signedAmount(o.food)+" food from this field";
        detail=o.productive?"Only workers who have arrived produce food. Household consumption is shown below.":
            o.enRoute?"Their places are reserved. Food production starts on arrival.":
            "This field is idle. Fill one place to put an available civilian to work.";
    } else if (kind==Kind::Lumber) {
        output=signedAmount(o.timber)+" timber from this yard";
        detail=o.productive?"Arrived workers supply timber for buildings and workshops.":
            o.enRoute?"Their places are reserved. Timber production starts on arrival.":
            "This yard is idle. Fill a place in this book or assign a named resident. Work starts on arrival.";
    } else {
        output=signedAmount(o.equipment)+" equipment    /    "+signedAmount(o.supplies)+" supplies";
        cost="Uses "+amount(-o.timber)+" timber and "+amount(-o.funds)+" funds.";
        detail=o.paid<o.present ? "Input shortage. "+number(o.paid)+" of "+number(o.present)+
            " workers can produce next second. Need more "+
            (o.shortTimber&&o.shortFunds?"timber and funds.":o.shortTimber?"timber.":"funds."):
            o.present?"The arrived crew has the inputs for the next work second.":
            o.enRoute?"The shift is reserved. Inputs are used only after workers arrive.":
            "No workshop crew assigned. Releasing a worker leaves more inputs in village stores.";
    }
    if(s.shift.away() && s.shift.lot==index && !s.occupied()) {
        bool covered=false;
        for(int seat=0;seat<hands;++seat)if(s.workerAt(index,seat)==s.shift.cover)covered=true;
        detail=s.shift.duty==Duty::Hurt?"Jonas Fiske is injured. ":"Jonas Fiske is at home. ";
        detail+=covered?s.civilianName(s.shift.cover)+
            (s.resident(s.shift.cover) && !s.residentWorking(s.shift.cover)?" has the place reserved. "+civilianStatus(s,s.shift.cover)+".":" is covering the shift."):
            "K   Check the Sawyer household for relief.";
    } else if(s.nextWorkHelp().lot==index && s.shift.duty==Duty::Late && s.defense==Defense::Approaching) {
        detail="Includes "+amount(s.fareBonus(index))+" extra from the late shift and any family cart.";
    } else if(s.nextWorkHelp().lot==index)detail=s.fare()==1?
        "Includes 0.05 food from the Sawyer harvest cart. Jonas Fiske must keep working this field.":
        "Includes 0.04 timber from the Sawyer team. Jonas Fiske must keep working this yard.";
    if(s.care.phase!=care::Phase::None && careAt(s,index)) {
        detail=s.civilianName(s.care.worker)+" / "+s.careStatus()+". U opens the household account.";
        if(s.care.cover)detail+=" Cover / "+s.civilianName(s.care.cover)+".";
    }
    a.line(540,419,545,output,20,bookInk,true);
    if (!cost.empty()) a.line(540,450,545,cost,17,bookInk);
    a.prose(540,483,530,detail,17,(s.occupied()||(o.paid<o.present&&kind==Kind::Workshop))?bookRust:bookInk);
    a.line(540,573,540,"VILLAGE BALANCE / SECOND",14,0x755432,true);
    a.line(540,600,545,s.occupied()?"Village stores frozen during occupation.":signedAmount(outlook.food)+" food    "+signedAmount(outlook.timber)+
        " timber    "+signedAmount(outlook.funds)+" funds",18,bookInk,true);
    a.line(540,629,545,s.occupied()?"The camp draws on its own supplies.":"Households use "+amount(outlook.civilianFood)+
        " food/s    /    tax "+signedAmount(outlook.taxes)+" funds/s",14,0x755432);
    a.block({1110,286,350,355},0xe7d8bb);
    a.line(1130,303,310,"THE NAMED SHIFT",15,0x755432,true);
    for (int seat=0; seat<capacity; ++seat) {
        const Bounds r{1122,337.f+seat*54.f,326,48};
        const int id=s.workerAt(index,seat);
        a.f.buttons.push_back({r,{},Act::JobSeat,seat,{}});
        if (seat==focusedSeat) a.block(r,0xd9c59f);
        a.line(1134,r.y+3,300,id?s.civilianName(id):"Unfilled place",18,bookInk,id!=0);
        a.line(1134,r.y+28,300,id?civilianStatus(s,id,s.occupied()):
            "Available for assignment",13,0x755432);
    }
    if (!capacity) a.prose(1130,349,300,"This household has no work shift. Its residents can take a place at another site.",18,bookInk);
    a.line(1130,580,310,"Click a name or use Up / Down.",15,0x755432);
    a.line(1130,607,310,"J shows the site and selected person.",14,0x755432);
    a.button({540,665,300,50},"Minus","Release one",refusal(s,index,false));
    a.button({858,665,300,50},"Equals","Fill one place",refusal(s,index,true));
    a.button({1176,665,134,50},"Up","Prior",focusedSeat<=0?"First place":"");
    a.button({1322,665,134,50},"Down","Next",focusedSeat+1>=capacity?"Last place":"");
    const auto* hover=a.f.hit(a.mx,a.my);
    std::string hint=hover&&!hover->reason.empty()?hover->reason:
        "Select a named place, then J to show the site and person. Esc keeps the camera where it was.";
    if (hover && hover->reason.empty()) {
        if (hover->act==Act::JobLot) hint="Choose this plot to inspect its real crew, stores and output.";
        else if (hover->act==Act::JobSeat) hint="Choose a named place in the shift. The civilian ID stays with this person.";
        else if (hover->key=="Minus") hint=s.idleWorkers()?"Release the last person on this shift to the available reserve.":
            "Release the last person on this shift. Other open work targets may take the available hand.";
        else if (hover->key=="Equals") hint="Assign the next available civilian to this shift. Staffing itself costs no funds.";
    }
    if(careAt(s,index)) {
        a.button({540,735,250,42},"U","A Call Home");
        a.line(810,746,645,s.care.phase==care::Phase::None?
            "A household needs a word. Read the request before deciding.":s.careStatus(),16,bookInk);
    } else a.prose(540,737,915,hint,17,s.occupied()?bookRust:bookInk);
    const int next=s.nextVolunteer();
    a.line(540,786,915,next?(s.idleWorkers()>0?"Next available / local volunteer    ":"Local muster would take assigned worker    ")+
        s.civilianName(next)+"    /    Civilian "+number(next):
        "No civilian is available for local muster.",16,bookInk,true);
    a.line(540,817,915,"Local [R] uses 1 civilian, 2 food, 2 funds and equipment. Outside [T] costs 12 funds.",15,0x755432);
}
} // namespace rev::desk::jobs
