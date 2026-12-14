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
    if(!s.occupied() && r.id==s.care.worker && s.care.phase==care::Phase::Returning)
        return "Returning to a shift";
    if(!s.occupied() && s.careBusy(r.id)) {
        if(r.id==s.care.relative)return "Resting with family";
        if(s.care.phase==care::Phase::WalkingHome)return "Going home to care";
        if(s.care.phase==care::Phase::AtHome)return "Caring at home";
    }
    return civilianStatus(s,r.id,s.occupied());
}
inline std::string cannotFollow(const Story& s,int id) {
    const auto* r=s.resident(id);
    if(!r || s.occupied())return "This household is unavailable.";
    if(r->member) {
        const auto* m=s.find(r->member);
        if(!m || m->health<=0)return "This volunteer fell in service.";
        if(m->force)return "This volunteer serves with an independent company.";
        if(s.officer)return "Return to command to follow a volunteer.";
    }
    return {};
}
inline std::string exchange(const Story& s,int id,int target) {
    const int from=s.workerLot(id);
    const int count=s.handsAt(target);
    if(count && count==economy::plan(s.buildings[target].kind).jobs) {
        const auto displaced=s.civilianName(s.workerAt(target,count-1));
        return (from<0?displaced+" will leave this shift and become available.":
            displaced+" will take the open place on plot "+number(from+1)+".")+
            " The new worker produces on arrival.";
    }
    if(from>=0)return "One fewer worker on plot "+number(from+1)+". The new shift starts on arrival.";
    return "A place is reserved now. Production starts on arrival. No fee.";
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
    int civilians=0,working=0,travelling=0;
    for(int i=0;i<4;++i) {
        const auto* person=s.resident(ids[i]);
        if(!person)continue;
        if(!person->member) {
            ++civilians;
            if(s.residentWorking(person->id) || building(s,person->id))++working;
            if(!building(s,person->id) && person->journeyElapsed<person->journeyDuration)++travelling;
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
    a.button({1203,180,255,51},"F",r.member?"Follow in ranks":"Follow resident",cannotFollow(s,id));
    a.line(592,343,865,"THIS HOUSEHOLD    /    "+number(civilians)+" CIVILIANS    /    "+
        number(working)+" WORKING    /    "+number(travelling)+" EN ROUTE",15,kBookSepia,true);
    a.line(592,376,864,"Household consumption    "+jobs::amount(s.occupied()?0:civilians*3)+" food/s    /    Village net "+
        jobs::signedAmount(jobs::forecast(s).food)+" food/s",17,kBookInk);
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
        a.prose(592,696,838,r.name+" keeps this place in the family register. "+(cannotFollow(s,id).empty()?
            "Press F to follow this volunteer in the ranks. Press End for a closer view.":cannotFollow(s,id)),18,kBookInk);
        a.line(592,796,853,"J   Work Book from the village    /    Esc   Return to the village",16,kBookSepia,true);
        return;
    }
    const auto why=s.assignmentProblem(id,target);
    const auto muster=s.enlistProblem(id);
    a.line(614,444,490,"CHOOSE A WORKPLACE",15,kBookSepia,true);
    a.line(614,473,477,job(s,target),25,kBookInk,true);
    a.line(614,508,477,number(s.productiveAt(target))+" working    /    "+number(s.handsAt(target))+" assigned    /    "+
        number(s.enRouteAt(target))+" en route",16,kBookInk);
    a.button({1104,466,156,46},"Left","Prior");
    a.button({1272,466,163,46},"Right","Next");
    a.prose(614,550,813,why.empty()?exchange(s,id,target):why,17,why.empty()?kBookInk:kBookRust);
    a.button({592,646,419,56},"Enter","Assign to this plot",why);
    a.button({1026,646,432,56},"R","Review enlistment",muster);
    const auto* hit=a.f.hit(a.mx,a.my);
    const std::string hint=hit && !hit->reason.empty()?hit->reason:!note.empty()?note:
        !muster.empty()?muster:"Choose a workplace, then press Enter. Follow with F to return to the village.";
    const auto* called=s.resident(s.care.phase==care::Phase::None?s.careRequestCandidate():s.care.worker);
    if(called && called->home==lot) {
        a.button({592,718,338,48},"U","A Call Home");
        const bool response=(hit && !hit->reason.empty()) || !note.empty();
        a.prose(950,723,498,response?hint:s.care.phase==care::Phase::None?
            "A family request is ready. Read it before deciding.":s.careStatus(),17,
            hit && !hit->reason.empty()?kBookRust:kBookInk);
    } else a.prose(592,732,855,hint,18,hit && !hit->reason.empty()?kBookRust:kBookInk);
    a.line(592,803,862,"VILLAGE    /    "+number(s.idleWorkers())+" available    /    "+number(s.town.food)+
        " food in store    /    "+number(s.count())+" in the company",16,kBookSepia,true);
}

// A separate sheet leaves the register's assignment and enlistment controls intact.
// Its text and actions consume the same domain request that the journal saves.
template<class Art>
void callPage(Art& a,const Story& s,bool history,int historyPage,const std::string& note) {
    constexpr unsigned callPine=0x142c2c,callPaper=0xf3e6cc,callWhite=0xfff8e9,callGold=0xf3c379,
        callInk=0x1c3533,callSepia=0x755432,callMuted=0xb7d0c7,callRust=0x8a3821;
    const auto& c=s.care;
    const auto* worker=s.resident(c.worker);
    const auto* relative=s.resident(c.relative);
    const auto name=s.civilianName(c.worker),patient=s.civilianName(c.relative);
    a.panel({100,54,1400,792},callPine);
    a.block({100,54,1400,3},callGold);
    a.block({552,133,948,713},callPaper);
    a.block({552,133,4,713},callGold);
    a.line(128,76,405,"A Call Home",28,callWhite,true);
    a.line(592,84,650,"ALDER BROOK    /    CLOCK HELD",16,callGold,true);
    a.button({1333,72,142,44},"Esc","Close");
    a.picture({126,150,400,225},29);
    a.line(128,399,395,"THE HOUSEHOLD",15,callGold,true);
    a.line(128,433,395,name,25,callWhite,true);
    a.prose(128,477,385,patient+" is unwell. Someone must sit with the family until the worst has passed.",18,callWhite);
    a.line(128,586,390,"THE RECORDED SHIFT",15,callGold,true);
    a.prose(128,621,383,job(s,c.lot),19,callWhite);
    a.prose(128,688,383,s.careStatus(),18,callMuted);
    if(!history && c.phase==care::Phase::Requested)
        a.button({128,744,394,42},"F","Follow the worker",s.occupied()?"The village is occupied.":"");
    a.line(128,794,391,"Reading this account holds village time.",15,callMuted);
    if(!worker || !relative) {
        a.prose(592,190,850,"This household request is no longer available.",24,callInk);
        return;
    }
    a.line(592,163,850,history?"The household remembers":"One shift at home",32,callInk,true);
    if(history) {
        std::vector<std::string> entries;
        for(const auto& line:worker->history)entries.push_back(name+" / "+line);
        for(const auto& line:relative->history)entries.push_back(patient+" / "+line);
        if(const auto* cover=s.resident(c.cover))
            for(const auto& line:cover->history)entries.push_back(cover->name+" / "+line);
        const int pages=std::max(1,(int(entries.size())+3)/4);
        const int page=std::clamp(historyPage,0,pages-1);
        a.line(592,215,848,"SAVED HOUSEHOLD RECORD    /    PAGE "+number(page+1)+" OF "+number(pages),16,callSepia,true);
        for(int row=0;row<4;++row) {
            const int index=int(entries.size())-1-(page*4+row);
            if(index<0)break;
            a.prose(592,257.f+row*101,846,entries[index],18,callInk);
        }
        a.button({592,742,260,52},"Up","Next page",page+1>=pages?"Last records":"");
        a.button({868,742,260,52},"Down","Prior page",page==0?"First records":"");
        a.button({1144,742,310,52},"I","Return to request");
        return;
    }
    const bool pending=c.phase==care::Phase::Requested;
    a.prose(592,220,850,name+" has reached the shift. Now word comes from the house. "+patient+
        " cannot manage alone. The family asks for a little of the time the village has claimed.",19,callInk);
    if(pending) {
        const int cover=s.careCoverCandidate();
        const std::string replacement=cover?s.civilianName(cover):"No named adult is available";
        const char* labels[]={"Let the worker go home","Pay for a named substitute","Keep the worker on this shift"};
        const char* prices[]={"2 food from village stores. Support +3 on return.","2 food and 8 funds from village stores","No goods spent. Support -3"};
        const std::string effects[]={"The place is vacant during care. After thirty seconds at home, a return journey begins.",
            replacement+" takes the place and walks there. Output resumes on arrival. Support +3 when care is complete.",
            "The worker stays at the job. The refusal remains in both family records."};
        for(int i=0;i<3;++i) {
            const float y=350.f+i*130;
            const auto why=s.careProblem(static_cast<care::Choice>(i+1));
            a.button({592,y,866,44},number(i+1),labels[i],why);
            a.line(598,y+53,854,prices[i],17,callSepia,true);
            a.prose(598,y+80,846,why.empty()?effects[i]:why,17,why.empty()?callInk:callRust);
        }
        a.button({592,760,300,50},"I","Household history");
        a.prose(916,763,538,note.empty()?"Esc leaves this request unanswered.":note,16,callSepia);
    } else {
        a.block({592,336,866,225},0xe5d6b8);
        a.line(614,357,818,"THE DECISION IS RECORDED",15,callSepia,true);
        a.prose(614,394,810,s.careStatus(),25,callInk);
        std::string detail=c.phase==care::Phase::Refused?"The worker keeps the shift. The family records the refusal and the village loses three support.":
            c.phase==care::Phase::Evacuated?"The departure closed this care arrangement. People and remaining stores follow the campaign ledger.":
            c.phase==care::Phase::Complete?"Care is complete. The household keeps the memory and the village gains three support.":
            "Care lasts thirty seconds after reaching home. The next shift produces only after the return walk.";
        if(c.phase==care::Phase::Complete && !worker->member && s.workerLot(c.worker)<0)
            detail+=" No place remained. Choose a new job in the register.";
        else if(c.returnLot>=0 && c.returnLot!=c.lot)
            detail+=" Return shift / "+job(s,c.returnLot)+".";
        if(c.cover)detail+=" Substitute / "+s.civilianName(c.cover)+".";
        a.prose(614,464,810,detail,18,callInk);
        const std::string followWhy=s.occupied()?"The village is occupied.":worker->member?"This person is now in the company.":"";
        a.button({592,592,419,52},"F","Follow "+name,followWhy);
        const auto* substitute=s.resident(c.cover);
        a.button({1027,592,431,52},"G","Follow substitute",s.occupied()?"The village is occupied.":
            !substitute || substitute->member?"No civilian substitute to follow.":"");
        a.button({592,660,419,52},"J","Inspect the work plot");
        a.button({1027,660,431,52},"L","Household register",s.occupied()?"The village is occupied.":"");
        a.button({592,760,300,50},"I","Household history");
        a.prose(916,763,538,note.empty()?"The decision, people and journeys persist in the saved ledger.":note,16,callSepia);
    }
}
} // namespace rev::desk::homes
