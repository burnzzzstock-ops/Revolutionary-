#pragma once
#include "Domain/Story.h"

namespace rev::desk::hills {
inline std::string number(int n){return std::to_string(n);}
inline int cargoTimber(const orchardeconomy::State& r){return r.exportTimber+(r.unloaded?0:r.importTimber);}
inline int cargoFunds(const orchardeconomy::State& r){return r.exportFunds+(r.unloaded?0:r.importFunds);}
inline bool due(const orchardeconomy::State& r){return r.choice && (!r.unloaded || r.exportTimber || r.exportFunds);}
inline std::string clockLine(const Story& s){
    const auto& r=s.ridgeBook;
    if(s.paused)return "Paused   /   Esc then Space";
    if(s.delay)return "Courier   /   "+number((s.delay+Hz-1)/Hz)+" s";
    if(s.ridgeClosed && r.repair<0)return "Road washed out";
    if(orchardeconomy::busy(r)){
        const int until=s.ridgeClosed?orchardeconomy::OpenAt:orchardeconomy::Duration;
        return std::string(s.ridgeClosed?"Opens in ":"Crew back in ")+number((until-r.repair+Hz-1)/Hz)+" s";
    }
    if(s.ridgeArrived())return "Orchard Ridge";
    if(s.ridgeTick)return "Orchard road";
    return s.band.x>86?"Mill Road":s.band.x>32?"Morrow Crossing":"Alder Brook";
}
template<class Art> void paint(Art& a,const Story& s,const std::string& notice){
    constexpr unsigned ridgePine=0x122e2b,ridgeDeep=0x0f2525,ridgeHerb=0x32594e,ridgeCream=0xfff6de,
        ridgeGold=0xf5c576,ridgeInk=0x163632,ridgeWalnut=0x80451f,ridgeParchment=0xf3e6cc,ridgeRule=0xc8b692;
    const auto& r=s.ridgeBook;
    const bool atHome=milltrade::assembled(s,milltrade::HomeSquare);
    const bool there=s.ridgeArrived();
    const bool busy=orchardeconomy::busy(r);
    const auto goods=[](int boards,int funds){return number(boards)+" timber   /   "+number(funds)+" funds";};
    a.panel({62,49,1476,802},ridgePine);
    a.block({62,49,1476,4},ridgeGold);
    a.line(108,80,480,"Orchard Ridge",36,ridgeCream,true);
    a.line(110,139,570,"MASSACHUSETTS     /     THE NORTH ROAD",16,ridgeGold,true);
    a.line(643,99,418,"Time held   /   "+clockLine(s),19,ridgeCream,true);
    a.button({1076,87,201,48},"8","Mill Road");
    a.button({1291,87,202,48},"Esc","Close");
    a.block({62,190,563,552},ridgeDeep);
    a.block({625,190,913,552},ridgeParchment);
    a.line(108,218,475,"Alder Brook",24,ridgeCream,true);
    a.line(108,260,488,goods(s.town.timber,s.town.funds),19,ridgeGold);
    a.line(108,312,480,number(s.count())+" travelling   /   "+number(s.pack.food)+" pack food",21,ridgeCream,true);
    a.line(108,351,486,r.active()?"Aboard     "+goods(cargoTimber(r),cargoFunds(r)):"Load 4 timber and 12 funds for the ridge.",18,ridgeGold);
    if(!r.active())a.button({108,399,470,47},"Enter","Load the company",!atHome?"Assemble at Alder Brook first.":"");
    else if(due(r) && atHome)a.button({108,399,470,47},"Enter","Unload at Alder Brook");
    else if(atHome)a.button({108,399,470,47},"Enter",s.millBook.carrying()?"Unload Mill goods":"Provision from town",milltrade::problem(s.millBook,s,true,s.occupied()));
    else a.line(108,406,490,"Delivered     "+goods(r.returnedTimber,r.returnedFunds),18,ridgeCream);
    a.block({108,472,470,2},ridgeHerb);
    a.line(108,499,478,"Company orders",21,ridgeCream,true);
    const std::string locked=s.ridgeClosed?"Repair the road first.":"";
    a.button({108,552,470,46},"E",there?"At Orchard Ridge":"March to Orchard Ridge",
             there?"The company has arrived.":!r.active()?"Load the company first.":"");
    a.button({108,611,470,46},"H","March home",locked);
    a.button({108,670,470,46},"F","Follow company");
    a.line(670,219,807,!r.visited?"An offer from the ridge":s.ridgeClosed?"The washout at the bend":"A promise kept",26,ridgeInk,true);
    a.prose(670,266,802,!r.visited?
        "Hannah Vale has timber to spare. Follow Mill Road across the brook and take the fork north. Bring at least six food to keep every offer open.":
        !r.choice?"Hannah Vale asks for food. The Reeds can leave their work to reopen your way home. Which promise will you make?":
        r.choice==1?"Your company fed both households first. Word of your support reached Alder Brook.":
        r.choice==2?"You paid the Reeds to reopen the road first. Timber work waits until both of them return.":
        "You bought the surplus for Alder Brook. The Vales welcome the bargain. The Reeds worry about their winter stores.",18,ridgeInk);
    a.block({670,359,813,2},ridgeRule);
    a.line(670,382,404,"Amos & Esther Reed",21,ridgeInk,true);
    a.line(1090,382,401,"Hannah & Caleb Vale",21,ridgeInk,true);
    a.line(670,420,404,"Timber yard   /   "+number(orchardeconomy::reedTrust(r))+" trust",18,ridgeWalnut);
    a.line(1090,420,401,"Store   /   "+number(orchardeconomy::valeTrust(r))+" trust",18,ridgeWalnut);
    a.line(670,466,812,"Orchard stores     "+number(r.food)+" food   /   "+goods(r.timber,r.funds),19,ridgeHerb,true);
    if(!r.choice){
        const char* names[]={"Feed both families","Mend the road first","Buy the surplus"};
        const char* costs[]={"6 food, 4 funds     /     +2 village support","4 food, 8 funds and 2 timber","2 food, 12 funds     /     Take 8 timber and 6 funds"};
        for(int k=0;k<3;++k){
            const float y=522.f+k*65.f;
            a.button({670,y,288,48},number(k+1),names[k],s.ridgeProblem(k+1));
            a.line(978,y+12,504,costs[k],17,ridgeInk);
        }
    }else{
        if(r.repair<0)a.button({670,522,289,48},"R","Request repair",there?"":"Return to the ridge.");
        else if(busy)a.button({670,522,289,48},"R","Watch the Reeds");
        else a.line(670,533,289,"The road is open",20,ridgeHerb,true);
        a.line(978,534,504,busy?clockLine(s):r.repair<0?"Both Reeds leave the yard for 118 seconds.":"The Reeds are back at the yard.",17,ridgeInk);
        a.button({670,587,289,48},"T","Trade 4 pack food",there?"":"Assemble at the ridge.");
        a.line(978,599,504,"Receive 4 timber and 2 funds to carry home.",17,ridgeInk);
        const int wait=r.lastTrade<0?0:std::max(0,orchardeconomy::Interval-r.elapsed+r.lastTrade);
        if(r.unloaded || s.promise.active())a.button({1194,652,289,48},"P","Second visit",s.promise.active() || ridgepromise::present(s)?"":"Reassemble at the ridge after repairs.");
        a.line(670,670,514,"Exchanges  "+number(r.trades)+"   /   Missed meals  "+number(r.hungry)+
            (wait?"   /   Wait "+number((wait+Hz-1)/Hz)+" s":""),16,ridgeWalnut,true);
    }
    a.prose(109,770,1382,!notice.empty()?notice:
        !r.visited && there && s.pack.food<2?"Take the open road home for provisions. Bring at least two food.":s.ridgeStatus(),18,ridgeGold);
}
}
