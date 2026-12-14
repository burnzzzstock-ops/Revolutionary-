#pragma once
#include "WarPage.h"

namespace rev::desk::harvest {
using Copy=std::string;
inline Copy n(int x){return std::to_string(x);}
inline Copy seconds(int ticks){return n((ticks+Hz-1)/Hz)+" s";}
inline bool planted(const Story& s) {
    return s.farm.sownYear==s.war.year() && s.farm.harvestYear!=s.war.year();
}
inline Copy problem(const Story& s,int site,const Copy& k) {
    const auto& f=s.farm;
    const auto month=s.war.calendarMonth();
    if(s.occupied() || s.defense==Defense::Approaching || s.officer)return "Return to village command first.";
    if(k=="Space") {
        if(s.paused)return "Resume the game before advancing a month.";
        return s.warProblem();
    }
    if(k=="B") {
        const auto why=milltrade::access(s,true,s.occupied());
        if(!why.empty())return why;
        if(s.pack.food<1)return "Your pack is empty.";
        if(s.town.food>1000000000-12)return "Make room at home.";
        return {};
    }
    if(k=="Enter" && !f.active()) {
        if(s.war.outcome!=war::Outcome::Ongoing)return "The last growing season has ended.";
        return regionalfarm::purchaseProblem(f,s,site,s.war.month);
    }
    if(!f.active())return "Reserve the holding first.";
    if(k=="Enter" && f.stage==1)return "Close the book to let the builders work.";
    const Copy need=milltrade::access(s,false,s.occupied());
    if(!need.empty())return need;
    if(k=="Enter" && !f.stage) {
        if(!s.millBook.active())return "Trade four food with Ruth first. Press 8 and Enter.";
        if(!s.clearFarmSite())return "Move the company clear of the barn.";
        return {};
    }
    if(f.stage!=2)return "Finish the barn first.";
    if(k=="Enter") {
        if(s.war.outcome!=war::Outcome::Ongoing)return "The war has ended.";
        if(f.sownYear==s.war.year())return "Seed for this year has already been paid.";
        if(month<3 || month>5)return "Plant between March and May.";
        if(!f.crew)return "Assign at least one worker.";
        if(s.pack.food<2)return "Bring two food in the pack for seed.";
    }
    if(k=="T") {
        if(s.ordersBusy() || s.contracts.priority!=harvestcontract::Priority::Off)
            return "Thomas is assigned to standing orders.";
        if(f.cart)return "Thomas is already on the road.";
        if(!f.bin)return "The field bin is empty.";
    }
    if(k=="C") {
        if(s.ordersBusy() || s.contracts.priority!=harvestcontract::Priority::Off)
            return "End standing orders and wait for Thomas to return.";
        if(!f.depot)return "The depot is empty.";
        if(s.pack.food>=inventory::PackLimit.food)return "Make room in the company pack.";
    }
    return {};
}
inline void action(Story& s,const Copy& k,int& index,Copy& note) {
    auto& f=s.farm;
    if(!f.active() && (k=="Q" || k=="E")){index=(index+(k=="Q"?4:1))%5;return;}
    if(f.stage==2 && (k=="1" || k=="2" || k=="3" || k=="R")) {
        const int count=k=="R"?0:k[0]-'0';
        if(count==3 && (s.ordersBusy() || s.contracts.priority!=harvestcontract::Priority::Off)) {
            note="Thomas is on freight duty. End orders and wait for his return.";return;
        }
        if(s.assignFarm(count))
            note=count?"New hands count from the next full month.":"Gideon is back at the sawmill.";
        return;
    }
    if(k!="Enter" && k!="T" && k!="C" && k!="Space" && k!="B")return;
    if((k=="B" || k=="Space") && f.stage!=2)return;
    note=problem(s,index+215,k);
    if(!note.empty())return;
    if(k=="Space") {
        const int before=f.produced;
        if(!s.warMonth() || s.war.outcome!=war::Outcome::Ongoing)note=s.message;
        else if(s.war.calendarMonth()==9)note="Harvest delivered to the field bin. "+n(f.produced-before)+" food.";
        else note="Council settled "+council::date(s.war)+". Local work stays held.";
    } else if(k=="B") {
        const int amount=std::min(12,s.pack.food);
        s.pack.food-=amount;s.town.food+=amount;
        note=n(amount)+" food moved from the pack to Alder Brook.";
    } else if(k=="T") {
        if(s.haulFarm())note="Thomas has the cart. Press F to watch the delivery.";
    } else if(k=="C") {
        const int amount=s.collectFarm(12);
        note=n(amount)+" food collected. Trade with Ruth or carry it home.";
    } else if(!f.active()) {
        if(regionalfarm::purchase(f,s,index+215,s.war.month))
            note="Paid. Open Mill Road with 8 and march east with E.";
    } else if(!f.stage) {
        if(regionalfarm::deliver(f,s))note="Gideon and Mercy have the timber. Press F to watch them work.";
    } else if(regionalfarm::sow(f,s))note="Two food sown. Keep the Mill fed through August.";
}
template<class Art>
void paint(Art& a,const Story& s,int index,const Copy& notice) {
    constexpr unsigned farmPine=0x102928,farmLeaf=0x245048,farmCream=0xfff8e9,farmGold=0xf2c475,farmMist=0xbad1c6;
    const auto& f=s.farm;
    const auto& p=regionalfarm::plan(215+index);
    const auto trial=[&](const Copy& k){return problem(s,index+215,k);};
    const auto row=[&](float y,const Copy& t){a.line(1051,y,470,t,19,farmCream,true);};
    const auto hint=[&](float y,const Copy& t){a.line(1051,y,471,t,17,farmMist);};
    a.panel({1018,28,554,844},farmPine);
    a.block({1018,28,554,5},farmGold);
    a.line(1051,57,465,"Mill Hollow Farm",32,farmCream,true);
    a.line(1051,110,475,council::date(s.war)+"    /    TIME HELD    /    PLOT "+n(index+1),17,farmGold,true);
    a.block({1051,151,486,1},farmLeaf);
    Copy help;
    if(f.stage<2) {
        row(177,!f.active()?"Choose a field":!f.stage?"Timber aboard":"Raising the barn");
        hint(218,"Site "+n(index+1)+" of 5     /     "+seconds(p.deliveryTicks)+" by handcart");
        if(!f.active()) {
            a.button({1051,264,236,48},"Q","West plot");
            a.button({1301,264,236,48},"E","East plot");
        } else if(!f.stage) {
            hint(264,"The company carries your building supplies.");
            hint(294,"March east, trade with Ruth, then return here.");
        } else {
            const int duration=regionalfarm::duration(f);
            a.block({1051,265,480,6},farmLeaf);
            a.block({1051,265,480.f*f.elapsed/duration,6},farmGold);
            hint(292,seconds(duration-f.elapsed)+" left     /     Gideon and Mercy");
        }
        row(351,!f.active()?"35 timber and 20 funds":"35 timber and 20 funds paid");
        hint(389,"Home     "+n(s.town.timber)+" timber    /    "+n(s.town.funds)+" funds");
        hint(427,"Company     "+n(s.pack.food)+" food    /    Mill     "+n(s.millBook.food)+" food");
        a.prose(1051,485,470,"Build with two local hands. Sow two food in spring and pay attention to the sawmill. Every summer month with a fed crew earns grain in September.",18,farmCream);
        const auto need=trial("Enter");
        a.button({1051,604,486,48},"Enter",!f.active()?"Fund this plot":!f.stage?"Deliver and build":"Building",need);
        help=!need.empty()?need:!f.active()?"Reserve one plot permanently. A shorter haul brings grain to the store sooner.":"Press Enter to begin.";
    } else {
        row(171,n(f.crew)+" of 3 hands    /    "+(f.crew?"Sawmill idle":"Sawyer available"));
        hint(207,!f.crew?"Crew released":f.crew==1?"Gideon Hale":f.crew==2?"Gideon Hale and Mercy Bell":
            f.cart?"Gideon and Mercy    /    Thomas hauling":"Gideon Hale, Mercy Bell and Thomas Voss");
        const bool reserved=s.ordersBusy() || s.contracts.priority!=harvestcontract::Priority::Off;
        for(int j=0;j<4;++j)a.button({1051.f+125*j,244,111,43},j?n(j):"R",
            j==0?"Rest":j==1?"Solo":j==2?"Pair":"All",j==3 && reserved?"Thomas is driving.":"");
        row(312,planted(s)?"Growing    /    "+n(f.growth*4)+" food earned":
            f.harvestYear==s.war.year()?"September yield    /    "+n(f.yields[size_t(s.war.year()-1775)])+" food":"Sow from March to May");
        hint(348,"Mill food   "+n(s.millBook.food)+"     /     Pack   "+n(s.pack.food)+"     /     Seed   2");
        hint(380,f.cart?"Thomas on the road     /     "+seconds(f.cart)+" left":
            planted(s)?(f.monthFed?"Eligible this month    "+n(f.monthCrew)+" hands":"Hunger stopped growth this month."):
            "Field and depot share 48 spaces.");
        a.button({1051,423,231,48},"Enter","Sow seed",trial("Enter"));
        a.button({1293,423,244,48},"Space","Next month",trial("Space"));
        row(494,"Field   "+n(f.bin)+"      Cart   "+n(f.transit)+"      Depot   "+n(f.depot));
        a.button({1051,538,232,46},"T","Send cart",trial("T"));
        a.button({1294,538,243,46},"C","Take up to 12",trial("C"));
        const bool home=milltrade::assembled(s,milltrade::HomeSquare);
        a.button({1051,600,232,46},"O","Grain orders");
        if(home)a.button({1294,600,243,46},"B","Store at home",trial("B"));
        else a.line(1294,610,243,"All harvests   "+n(f.produced),17,farmMist);
        if(s.contracts.active() && (s.ordersBusy() || s.contracts.priority!=harvestcontract::Priority::Off))
            help=s.ordersStatus();
        else help=!s.warActive()?"Finish six petitions and open the Council with 7 to advance months.":
            f.depot?"Collect at Mill Hollow. At Alder Brook, B moves pack food to the town.":
            f.cart?"Press F and let the cart reach the store.":f.bin?"Send the handcart from Mill Hollow, twelve food at a time.":
            planted(s)?"Space settles a real Council month. Keep the Mill fed and staffed from June through August.":
            trial("Enter").empty()?"Sow before advancing May. Space settles a real Council month.":trial("Enter");
    }
    a.block({1051,679,486,1},farmLeaf);
    a.prose(1051,704,474,notice.empty()?help:notice,17,farmGold);
    a.button({1051,792,159,48},"8","Mill Road");
    a.button({1221,792,141,48},"F","Watch");
    a.button({1374,792,163,48},"Esc","Close");
}
} // namespace rev::desk::harvest
