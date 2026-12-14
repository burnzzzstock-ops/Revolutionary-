#pragma once
#include "WorkBook.h"

namespace rev::desk::homes {
inline bool finished(const Story& s,int lot) {
    return lot>=0 && lot<int(s.buildings.size()) && s.buildings[lot].kind==Kind::House &&
           s.household(lot).size()==4;
}
inline int latest(const Story& s) {
    for(int i=int(s.buildings.size())-1;i>=0;--i)if(finished(s,i))return i;
    return -1;
}
inline int cycle(const Story& s,int from,int delta,bool house) {
    const int count=int(s.buildings.size());
    for(int n=1;n<=count;++n) {
        const int i=(from+count+n*delta)%count;
        if(house?finished(s,i):economy::plan(s.buildings[i].kind).jobs>0)return i;
    }
    return -1;
}
inline int firstJob(const Story& s) {return cycle(s,-1,1,false);}
inline std::string job(const Story& s,int lot) {
    if(lot<0 || lot>=int(s.buildings.size()))return "No workplace";
    return jobs::kindName(s.buildings[lot].kind)+"   /   Plot "+number(lot+1);
}
inline bool building(const Story& s,int id) {
    return s.site.active() && (s.site.crew[0]==id || s.site.crew[1]==id);
}
inline std::string state(const Story& s,const Resident& r) {
    if(r.member) {
        const auto* m=s.find(r.member);
        if(!m || m->health<=0)return "Fallen in service";
        if(m->force)return "Independent command";
        return "Company   /   "+number(m->health)+" health";
    }
    if(building(s,r.id))return "Building a house";
    if(r.journeyElapsed<r.journeyDuration)
        return (r.journeyLot>=0?"To plot "+number(r.journeyLot+1):std::string("Walking home"))+
            "   /   "+seconds(r.journeyDuration-r.journeyElapsed)+" left";
    const int plot=s.workerLot(r.id);
    return plot<0?"Available for work":job(s,plot);
}
inline std::string cannotFollow(const Story& s,int id) {
    const auto* r=s.resident(id);
    if(!r || r->member)return "This person has left civilian work.";
    return {};
}
inline std::string exchange(const Story& s,int id,int target) {
    const int from=s.workerLot(id);
    const int count=s.handsAt(target);
    if(count && count==economy::plan(s.buildings[target].kind).jobs) {
        const auto displaced=s.civilianName(s.workerAt(target,count-1));
        return from<0?displaced+" will leave this shift and become available.":
            displaced+" will take the open place on plot "+number(from+1)+".";
    }
    if(from>=0)return "One fewer worker on plot "+number(from+1)+". No other worker will move.";
    return "One available worker will join this crew. No fee.";
}
template<class Art>
void paint(Art& a,const Story& s,int lot,int seat,int target,const std::string& review,const std::string& note) {
    constexpr unsigned kBookPine=0x142c2c, kBookLeaf=0x28534b, kBookOver=0x3e7161, kBookPaper=0xf3e6cc, kBookWhite=0xfff8e9,
                       kBookInk=0x1c3533, kBookGold=0xf3c379, kBookMint=0xb7d0c7, kBookRule=0xc5b391, kBookSepia=0x755432, kBookRust=0x8a3821;
    const bool signing=!review.empty();
    a.panel({100,54,1400,792},kBookPine);
    a.block({100,54,1400,3},kBookGold);
    a.line(128,76,405,"Household register",28,kBookWhite,true);
    if(signing)a.button({1295,72,180,44},"Esc","Cancel");
    else a.button({1333,72,142,44},"Esc","Close");
    if(!finished(s,lot) || seat<0 || seat>=4 || target<0 || target>=int(s.buildings.size()))return;
    const auto ids=s.household(lot);
    const auto* chosen=s.resident(ids[seat]);
    if(!chosen)return;
    const auto& r=*chosen;
    const auto id=r.id;
    int homes=0,ordinal=0;
    for(int i=0;i<int(s.buildings.size());++i)if(finished(s,i)){
        ++homes;
        if(i==lot)ordinal=homes;
    }
    a.line(554,84,434,"HOME "+number(ordinal)+" OF "+number(homes)+"    /    PLOT "+number(lot+1)+"    /    CLOCK HELD",16,kBookGold,true);
    if(!signing && homes>1){
        a.button({998,72,155,44},"Q","Prior home");
        a.button({1164,72,157,44},"E","Next home");
    }
    a.block({552,133,948,713},kBookPaper);
    a.block({552,133,4,713},kBookGold);
    a.picture({126,150,400,225},27);
    a.line(127,397,393,"RESIDENTS    /    FOUR AT THIS ADDRESS",15,kBookGold,true);
    int civilians=0,working=0;
    for(int i=0;i<4;++i) {
        const auto* person=s.resident(ids[i]);
        if(!person)continue;
        if(!person->member) {
            ++civilians;
            if(s.workerLot(person->id)>=0 || building(s,person->id))++working;
        }
        const Bounds box{126,432.f+i*82,400,74};
        if(!signing)a.f.buttons.push_back({box,number(i+1),Act::Chapter,person->id,{}});
        const bool current=i==seat;
        a.block(box,current?kBookPaper:!signing && box.has(a.mx,a.my)?kBookOver:kBookLeaf);
        a.line(144,box.y+21,38,"0"+number(i+1),18,current?kBookSepia:kBookGold,true);
        a.line(190,box.y+9,321,person->name,19,current?kBookInk:kBookWhite,true);
        a.line(190,box.y+40,321,state(s,*person),16,current?kBookSepia:kBookMint);
    }
    a.line(129,785,398,signing?"Esc returns to the household.":"Select a name or press 1 to 4 or Up / Down.",16,kBookMint);
    a.line(592,162,627,signing?"VOLUNTEER    /    REVIEW THE TERMS":"ALDER BROOK    /    "+r.family,16,kBookSepia,true);
    a.line(592,192,605,r.name,34,kBookInk,true);
    a.line(592,243,860,"Age "+number(r.age)+"    /    "+r.trade+"    /    "+r.trait,19,kBookInk);
    const auto* head=s.resident(ids.front());
    const std::string tie=seat && head?r.relation+" of "+head->name:r.relation+"   /   "+r.family;
    a.line(592,279,860,tie,17,kBookSepia,true);
    a.block({592,320,866,1},kBookRule);
    if(signing) {
        const bool stale=review!=s.save();
        const auto price=economy::recruitPrice<Stock>(true);
        const int from=s.workerLot(id);
        a.line(592,350,868,"One worker leaves the village",26,kBookInk,true);
        a.prose(592,399,846,from<0?"One fewer civilian will be available for work. The household keeps its home.":
            job(s,from)+" loses one worker. The place stays open until you fill it in the Work Book.",19,kBookInk);
        a.block({592,477,866,132},0xe5d6b8);
        a.line(614,494,812,"FROM VILLAGE STORES",15,kBookSepia,true);
        a.line(614,528,812,number(price.food)+" food    /    "+number(price.funds)+" funds    /    "+
            number(price.arms)+" equipment    /    "+number(price.ammunition)+" supplies",21,kBookInk,true);
        a.line(614,569,812,"In store    "+number(s.town.food)+" food    /    "+number(s.town.funds)+
            " funds    /    "+number(s.town.arms)+" equipment    /    "+number(s.town.ammunition)+" supplies",17,kBookInk);
        a.line(592,640,862,"Village workers    "+number(s.workers())+" to "+number(s.workers()-1)+
            "        /        Company    "+number(s.count())+" to "+number(s.count()+1)+" of "+number(BandCap),20,kBookInk,true);
        a.line(592,692,860,stale?"The village has changed. Cancel and review the new terms.":
            "This volunteer joins the company permanently. Closing this offer costs nothing.",17,stale?kBookRust:kBookSepia);
        a.button({592,751,866,58},"Enter","Enlist "+r.name,stale?"Review the new terms.":"");
        return;
    }
    if(!r.member)a.button({1203,180,255,51},"F","Follow resident",cannotFollow(s,id));
    a.line(592,343,865,"THIS HOUSEHOLD    /    "+number(civilians)+" CIVILIANS    /    "+
        number(working)+" AT WORK    /    "+number(civilians-working)+" AVAILABLE",15,kBookSepia,true);
    a.line(592,376,864,"Food per second    "+jobs::amount(civilians*3)+" for this home    /    "+
        jobs::signedAmount(jobs::forecast(s).food)+" village balance before hauling",17,kBookInk);
    a.block({592,424,866,197},0xe5d6b8);
    if(r.member) {
        const auto* record=s.find(r.member);
        a.line(614,444,815,"COMPANY ROLL    /    "+number(r.member),15,kBookSepia,true);
        a.line(614,474,808,state(s,r),25,kBookInk,true);
        if(record) {
            a.line(614,519,809,"Loyalty "+number(record->loyalty)+"    /    "+record->relation,17,kBookInk);
            a.line(614,557,809,"Village workers   "+number(s.workers())+"     /     Personal company   "+
                number(s.count())+" of "+number(BandCap)+"     /     Carried food   "+number(s.pack.food),17,kBookSepia);
        }
        a.line(592,650,853,"No longer on a civilian shift",23,kBookInk,true);
        a.prose(592,696,838,r.name+" keeps this place in the family register. Choose another resident to take a shift, or return to the village and open the Work Book to fill a vacancy.",18,kBookInk);
        a.line(592,796,853,"J   Work Book from the village    /    Esc   Return to the village",16,kBookSepia,true);
        return;
    }
    const auto why=s.assignmentProblem(id,target);
    const auto muster=s.enlistProblem(id);
    a.line(614,444,490,"CHOOSE A WORKPLACE",15,kBookSepia,true);
    a.line(614,473,477,job(s,target),25,kBookInk,true);
    a.line(614,508,477,number(s.handsAt(target))+" on shift    /    "+
        number(economy::plan(s.buildings[target].kind).jobs)+" places",16,kBookInk);
    a.button({1104,466,156,46},"Left","Prior");
    a.button({1272,466,163,46},"Right","Next");
    a.prose(614,550,813,why.empty()?exchange(s,id,target):why,17,why.empty()?kBookInk:kBookRust);
    a.button({592,646,419,56},"Enter","Assign to this plot",why);
    a.button({1026,646,432,56},"R","Review enlistment",muster);
    const auto* hit=a.f.hit(a.mx,a.my);
    const std::string hint=hit && !hit->reason.empty()?hit->reason:!note.empty()?note:
        !muster.empty()?muster:"Choose a workplace, then press Enter. Follow with F to return to the village.";
    a.prose(592,732,855,hint,18,hit && !hit->reason.empty()?kBookRust:kBookInk);
    a.line(592,803,862,"VILLAGE    /    "+number(s.idleWorkers())+" available    /    "+number(s.town.food)+
        " food in store    /    "+number(s.count())+" in the company",16,kBookSepia,true);
}
} // namespace rev::desk::homes
