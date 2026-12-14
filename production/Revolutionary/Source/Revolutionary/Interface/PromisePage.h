#pragma once
#include "Domain/Story.h"

namespace rev::desk::appeal {
inline std::string need(const Story& s){
    const auto& r=s.ridgeBook;
    if(!ridgepromise::present(s))return "Gather everyone at Orchard Ridge after the Reeds return.";
    if(s.pack.food<4)return "Collect four food from Alder Brook before you make the offer.";
    if(r.food>20)return "The store has no room yet. Wait for the next meal.";
    if(r.timber<4 || r.funds<2)return "Wait for the families to replenish their timber and funds.";
    if(!ridgepromise::stocked(s))return "Wait for the next exchange. Check the timer on the road page.";
    return {};
}
inline std::string witness(const Story& s,int id){
    const auto* m=s.present(id);
    if(!m || m->health<=0 || !inventory::nearby(m->pos,s.band,40.))return "Choose someone serving here with the company.";
    if(m->loyalty<70)return "Choose a companion with at least 70 loyalty.";
    return need(s);
}
template<class Art> void paint(Art& a,const Story& s,int who,int generalId,const std::string& notice){
    using namespace ridgepromise;
    constexpr unsigned spruce=0x102d29, ivory=0xfff3d9, amber=0xf4c478, sheet=0xf4e9d2,
        pen=0x173831, clay=0x853c23, fine=0xc5ad87, moss=0x32594e;
    const auto num=[](int n){return std::to_string(n);};
    const auto& p=s.promise;
    const auto& r=s.ridgeBook;
    const auto* m=s.find(p.companion?p.companion:who);
    const auto* g=s.find(p.general?p.general:generalId);
    const bool paid=p.pledge!=Pledge::None, end=p.outcome==Outcome::Delivered || p.outcome==Outcome::Declined || p.attempts==2;
    const bool ask=!end && !paid && p.attempts==1;
    const int meals=end?p.hungerAt:r.hungry;
    const int adjust=bonus(p.pledge)-std::min(12,meals*2);
    const int reed=end && p.attempts?p.reed:orchardeconomy::reedTrust(r)+adjust;
    const int vale=end && p.attempts?p.vale:orchardeconomy::valeTrust(r)+adjust;
    a.panel({64,48,1472,804},spruce);
    a.block({64,48,1472,4},amber);
    a.line(116,86,960,"ORCHARD RIDGE    /    THE SECOND VISIT",18,amber,true);
    a.line(116,122,997,"Whose word will they take?",36,ivory,true);
    a.button({1220,99,260,49},"Esc","Orchard road");
    a.block({550,193,935,537},sheet);
    a.line(118,203,390,p.companion?"SIGNED BY":"YOUR COMPANY",17,amber,true);
    if(m){
        if(m->id>0 && m->id<=24)a.picture({117,247,258,258},m->id);
        else a.line(118,350,390,"Alder Brook",28,ivory,true);
        a.line(118,524,416,m->name,27,ivory,true);
        a.line(118,575,413,"Loyalty  "+num(m->loyalty)+"    /    Village funds  "+num(s.town.funds),18,amber);
    }
    if(ask){
        a.button({116,648,178,50},"Q","Previous");
        a.button({310,648,178,50},"E","Next");
    }else a.line(118,654,412,"Pack food  "+num(s.pack.food)+"    /    Support  "+num(s.support),19,ivory);
    a.line(597,224,820,r.choice==1?"You fed both households.":r.choice==2?"The road came first.":"You bought the surplus.",26,pen,true);
    a.prose(597,274,838,r.choice==1?"Esther Reed     We kept a place at our table for you. Did you bring enough for both houses?":
        r.choice==2?"Hannah Vale     My boys ate the last of the beans while we waited for the road. Who will stand by your word?":
        "Amos Reed     You took home a good load last time. Can you spare us a little of your own?",19,pen);
    a.block({597,347,836,2},fine);
    a.line(597,372,254,"Reed trust   "+num(reed),21,reed>=60?moss:clay,true);
    a.line(878,372,261,"Vale trust   "+num(vale),21,vale>=60?moss:clay,true);
    a.line(1159,372,271,"Missed meals   "+num(meals),18,clay);
    a.line(597,416,836,"Both need 60 trust. Each missed meal costs 2 trust, up to 12.",18,pen);
    if(end){
        const bool won=p.outcome==Outcome::Delivered;
        a.line(597,491,840,won?"Both households signed.":p.outcome==Outcome::Declined?"You withdrew the offer.":"The families declined the second offer.",27,pen,true);
        a.line(597,544,840,won?"Exchange "+num(p.receiptTrade)+"     /     4 food given, 4 timber and 2 funds received.":"No exchange was made. Ordinary trade remains open.",19,pen);
        a.line(597,596,840,"Support   +"+num(p.supportAward)+"     /     Loyalty spent   "+num(p.paidLoyalty)+"     /     Funds spent   "+num(p.paidFunds),18,clay,true);
        a.line(597,654,840,won?"Carry the goods to Alder Brook. Unload them on the road page.":"Return to the road to trade or go home.",17,moss);
    }else if(ask){
        const auto why=witness(s,who);
        a.button({597,470,386,49},"1","Stake 8 loyalty",why);
        a.line(1010,483,424,"Both families gain 12 trust",17,pen);
        a.button({597,530,386,49},"2","Guarantee 6 funds",!why.empty()?why:s.town.funds<6?"The village needs six funds.":"");
        a.line(1010,543,424,"Both families gain 20 trust",17,pen);
        a.button({597,590,386,49},"G",g?std::string("Ask ")+g->name:"No general",p.general?"The general already answered.":!g?"Commission a companion first.":need(s));
        a.line(1010,603,424,p.general?"Declined. Choose a local pledge.":"If agreed, both gain 20 trust",17,pen);
        a.button({597,650,386,49},"X","Withdraw offer");
        a.line(1010,663,424,"No pledge or support earned",17,pen);
    }else{
        a.line(597,484,832,paid?"One last hearing    /    Trust added   +"+num(bonus(p.pledge)):"The families ask for 4 food from your pack.",22,pen,true);
        a.line(597,533,838,"Receive 4 timber, 2 funds and up to 4 village support if both agree.",18,pen);
        a.button({597,602,405,58},"Enter",paid?"Renew the offer":"Make the offer",need(s));
        a.button({1023,602,405,58},"X","Withdraw offer");
    }
    a.prose(116,771,1362,!notice.empty()?notice:end?"Esc returns to the road. Press H there to head home.":!need(s).empty()?need(s):
        ask?"The first offer failed. Choose one pledge. Its cost is final, even if the families refuse again.":
        paid?"Your pledge stands even if you withdraw. Confirm the delivery with Enter.":"You may leave without deciding. The road page also offers ordinary trade.",18,amber);
}
}
