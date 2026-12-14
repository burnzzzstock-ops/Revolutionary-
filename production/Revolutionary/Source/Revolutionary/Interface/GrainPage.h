#pragma once
#include "WarPage.h"

namespace rev::desk::grain {
using namespace harvestcontract;
using Text = std::string;
inline Text qty(int count) {return std::to_string(count);}
inline const Force* company(const Story& s,int id) {
    if(id)for(const auto& force:s.forces)
        if(force.strategy.leader==id)return &force;
    return nullptr;
}
inline int preferred(const Story& s) {
    if(company(s,s.contracts.leader))return s.contracts.leader;
    for(const auto& f:s.forces)if(f.strategy.leader)return f.strategy.leader;
    return 0;
}
inline Text name(const Story& s,int id) {
    const auto* p=id?s.find(id):nullptr;
    return p?p->name:"No commander";
}
inline Text orderName(const Story& s) {
    switch(s.contracts.priority) {
    case Priority::Households:return "Mill families";
    case Priority::Home:return "Alder Brook";
    case Priority::Independent:return name(s,s.contracts.leader);
    default:return "Manual hauling";
    }
}
inline Text destination(const Story& s,const Receipt& r) {
    return r.target==Target::Home?"Alder Brook":r.target==Target::Households?"Mill families":name(s,r.leader);
}
inline Text progress(const Receipt& r) {
    if(r.status==Status::Returned)return "Returned with grain";
    if(r.status==Status::Returning)return r.remaining?"Refused, coming back":"Awaiting space";
    if(r.status==Status::Outbound)return r.remaining?"On the road":"Awaiting receipt";
    if(r.broken)return "Trust lost after receipt";
    if(r.petition)return "Received, request sent";
    if(r.target==Target::Independent)return "Received, no pledge";
    return r.remaining?"Paid, returning empty":"Delivered";
}
inline Text account(const Story& s) {
    const auto& c=s.contracts;
    if(!c.active() || unsafe(s))return s.ordersStatus();
    if(c.fieldApproach || s.farm.cart)
        return (c.fieldApproach?"Empty cart to field   /   ":"Field to Mill depot   /   ")+
            qty((c.fieldApproach+s.farm.cart+Hz-1)/Hz)+" seconds left";
    if(!c.receipts.empty()) {
        const auto& r=c.receipts.back();
        if(r.remaining) {
            const Text label=r.status==Status::Delivered?"Empty return":r.status==Status::Returning?
                "Refused load returning":destination(s,r)+"   /   "+qty(payload(r))+" food";
            return label+"   /   "+qty((r.remaining+Hz-1)/Hz)+" seconds left";
        }
    }
    if(c.priority==Priority::Households && !s.farm.bin && !s.farm.depot)return "Waiting for grain.";
    return s.ordersStatus();
}
inline int pages(const Story& s) {return std::max(1,(int(s.contracts.receipts.size())+3)/4);}
inline void action(Story& s,const Text& key,int& leader,int& page,Text& note) {
    if(key=="PgUp" || key=="PgDn") {
        page=std::clamp(page+(key=="PgUp"?-1:1),0,pages(s)-1);return;
    }
    if(key=="Q" || key=="E") {
        std::vector<int> ids;
        for(const auto& f:s.forces)if(f.strategy.leader)ids.push_back(f.strategy.leader);
        const int count=int(ids.size());
        if(!count){note="Commission a companion first.";return;}
        const int now=int(std::find(ids.begin(),ids.end(),leader)-ids.begin());
        leader=ids[size_t((now+count+(key=="Q"?-1:1))%count)];
        return;
    }
    if(key!="1" && key!="2" && key!="3" && key!="R")return;
    const auto priority=key=="1"?Priority::Households:key=="2"?Priority::Home:
                        key=="3"?Priority::Independent:Priority::Off;
    const int id=priority==Priority::Independent?leader:0;
    note=s.ordersProblem(priority,id);
    if(!note.empty())return;
    const int crew=s.farm.crew;
    if(!s.setOrders(priority,id)){note="No order was placed. Review the stores.";return;}
    page=0;
    note=priority==Priority::Off?"No new trips. Thomas will finish his journey.":
         crew==3?"Thomas left the field to drive. Two hands remain.":"Priority set. Watch Thomas with F.";
}
template<class Art>
void paint(Art& a,const Story& s,int leader,int page,const Text& note) {
    constexpr unsigned pagePine=0x102b29,pageLeaf=0x25524a,pagePaper=0xf4e8d2,pageRule=0xd3bfa1,
        pageCream=0xfff9e8,pageMist=0xc7d9cf,pageInk=0x162f2b,pageUmber=0x784629,pageGold=0xf1c47f;
    const auto& c=s.contracts;
    const auto& farm=s.farm;
    const auto* force=company(s,leader);
    const auto* person=force?s.find(leader):nullptr;
    const auto choose=[&](float y,const Text& key,const Text& label,Priority p,int id=0) {
        const bool on=p==c.priority && (!id || c.leader==id);
        a.button({102,y,330,49},key,label,s.ordersProblem(p,id));
        if(on)a.block({102,y,5,49},pageGold);
    };
    a.panel({62,44,1476,812},pagePine);
    a.block({62,44,1476,5},pageGold);
    a.line(102,78,683,"Standing grain orders",36,pageCream,true);
    a.line(103,134,712,council::date(s.war)+"     /     MILL HOLLOW     /     TIME HELD",17,pageGold,true);
    a.line(895,81,606,"First claim     /     "+orderName(s),24,pageCream,true);
    a.line(895,126,605,"Field   "+qty(farm.bin)+"     Depot   "+qty(farm.depot)+"     Town   "+
        qty(s.town.food)+" food     "+qty(s.town.funds)+" funds",18,pageMist);
    a.block({102,179,1396,1},pageLeaf);
    a.line(102,203,670,"Who gets the next load?",24,pageCream,true);
    a.line(102,246,673,"Each trip costs 2 funds. Thomas eats 1 locally or 2 on the road.",17,pageMist);
    choose(294,"1","Mill families",Priority::Households);
    choose(360,"2","Alder Brook",Priority::Home);
    choose(426,"3","Independent company",Priority::Independent,leader);
    choose(492,"R","End standing orders",Priority::Off);
    a.line(458,306,308,"Fill the Mill to 24 first.",17,pageCream);
    a.line(458,373,308,"Keep 8 at the Mill first.",17,pageCream);
    a.line(458,437,306,"Keep 8, send up to 12 a year.",17,pageCream);
    a.line(458,504,306,"Finish the trip, then stop.",17,pageCream);
    a.block({102,565,646,1},pageLeaf);
    if(person && leader<=24)a.picture({102,590,98,98},leader);
    const float left=person && leader<=24?222.f:102.f;
    a.line(left,583,747-left,person?person->name:"No independent company",23,pageCream,true);
    if(person) {
        a.line(left,620,747-left,qty(person->loyalty)+" loyalty   /   "+qty(force->stores.food)+
               " food   /   "+generals::objective(force->strategy.mission),16,pageMist);
        const Text need=generals::message(force->strategy.need);
        const int received=toGeneral(c,farm.harvestYear,force->strategy.force);
        const Text report=c.refused && c.force==force->strategy.force?"Refused. Renew the offer to try again.":
            received?qty(received)+" of 12 received. The commander decides where to go.":
            need.empty()?"The commander decides whether to support you.":need;
        a.line(left,655,747-left,report,16,pageGold);
    } else a.line(left,630,747-left,"Commission a trusted companion to send support.",17,pageMist);
    const bool sponsored=s.promise.companion && s.promise.outcome==ridgepromise::Outcome::Delivered;
    if(sponsored)a.button({504,705,240,41},"P","Winter share");
    if(s.forces.size()>1) {
        a.button({102,705,190,41},"Q","Previous");
        a.button({302,705,190,41},"E","Next leader");
    } else if(sponsored)a.line(102,715,394,"In transit loads keep their route.",16,pageMist);
    else a.line(102,710,648,"Surplus goes home. The current load keeps its destination.",17,pageMist);
    a.block({782,199,716,550},pagePaper);
    a.line(812,223,632,"Thomas Voss   /   Cart register",25,pageInk,true);
    a.line(812,266,655,"Mill families have "+qty(s.millBook.food)+" food.   "+
        (farm.crew==3?"Orders take Thomas off the field.":qty(farm.crew)+" field hands assigned."),17,pageUmber,true);
    a.prose(812,302,649,account(s),18,pageInk);
    a.block({812,374,656,1},pageRule);
    a.line(812,390,63,"YEAR",15,pageUmber,true);
    a.line(884,390,192,"RECEIVER",15,pageUmber,true);
    a.line(1086,390,60,"FOOD",15,pageUmber,true);
    a.line(1164,390,72,"RATION",15,pageUmber,true);
    a.line(1241,390,233,"RESULT",15,pageUmber,true);
    int food=0,rations=0;
    for(const auto& r:c.receipts) {
        rations+=r.ration;
        if(r.status==Status::Delivered)food+=payload(r);
    }
    for(int j=0;j<4;++j) {
        const int row=int(c.receipts.size())-1-4*page-j;
        if(row<0)break;
        const auto& r=c.receipts[size_t(row)];
        const float y=429.f+j*43;
        a.line(812,y,63,qty(r.year),16,pageUmber);
        a.line(884,y,192,destination(s,r),17,pageInk,true);
        a.line(1086,y,54,qty(payload(r)),17,pageInk,true);
        a.line(1164,y,64,qty(r.ration),17,pageInk);
        a.line(1241,y,233,progress(r),16,pageInk);
        a.block({812,y+31,656,1},pageRule);
    }
    if(c.receipts.empty()) {
        a.prose(812,449,635,"After harvest, Thomas gathers grain from the field and sets out from the depot. A closed road holds the cart. Refused loads come back.",19,pageInk);
    }
    a.line(812,613,658,qty(food)+" delivered     /     "+qty(rations)+" eaten on the way     /     "+
        qty(int(c.receipts.size())*2)+" funds spent",17,pageInk,true);
    if(pages(s)>1) {
        a.button({812,673,187,44},"PgUp","Newer",page?"":"Latest page");
        a.button({1011,673,187,44},"PgDn","Older",page+1<pages(s)?"":"Oldest page");
        a.line(1273,684,184,"Page "+qty(page+1)+" of "+qty(pages(s)),17,pageUmber,true);
    } else a.line(812,677,627,"A returned load restores its cargo. Fare and rations are spent.",16,pageUmber);
    a.prose(102,777,771,note.empty()?"Press F to let time pass. Open the farm with 9 and press O to return.":note,17,pageGold);
    a.button({917,776,267,51},"F","Follow Thomas");
    a.button({1202,776,296,51},"9","Back to farm");
}
} // namespace rev::desk::grain
