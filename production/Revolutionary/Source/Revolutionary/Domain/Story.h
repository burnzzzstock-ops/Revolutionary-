#pragma once

#include "Company.h"
#include "MillTrade.h"
#include "SeasonFarm.h"
#include "HarvestContracts.h"
#include "OrchardEconomy.h"
#include "RidgePromise.h"
#include "WinterShare.h"
#include "Frontier.h"
#include "Skirmish.h"
#include "WatchTrail.h"
#include "ScoutParty.h"
#include "WagonAmbush.h"
#include "RaidCargo.h"
#include "HomeFront.h"
#include "BritishHunt.h"
#include "SawyerRoad.h"
#include "Ranging.h"
#include "Relief.h"
#include "Counterattack.h"
#include "Aftercare.h"
#include "StoryContent.h"
#include "CampaignClock.h"
#include "WarCampaign.h"
#include "Haul.h"
#include "GeneralBridge.h"
#include "Record.h"
#include "Recovery.h"
#include <sstream>
#include <locale>

namespace rev {
struct Offer {
    std::string label, cost, reactions, reason, group;
    std::array<int,company::PartySize> members{};
};

// Optional authored chapter. The sandbox can still instantiate Village directly.
struct Story : Village {
    int page=0, hold=0, leader=0, reply=0;
    std::string trail, receipt, answer;
    recovery::State recovery{};
    milltrade::State millBook{};
    regionalfarm::State farm{};
    harvestcontract::State contracts{};
    orchardeconomy::State ridgeBook{};
    ridgepromise::State promise{};
    winter::State winterShare{};
    int barnSite() const { return farm.stage ? farm.site : 0; }
    bool clearFarmSite() const {
        const auto barn=mill::farmBarn(farm.site);
        for(const auto& person:people)
            if(company::personal(person) && mill::inside(barn,person.pos.x,person.pos.y,.23))return false;
        return true;
    }
    Story() { message="Alder Brook. Build one farm, then open the petition with N."; }

#include "StoryRecovery.inl"
    int warFraction=0; // elapsed game time below one second, in 1/Hz units
#include "StoryWar.inl"
#include "WarJournal.inl"
#include "MillJournal.inl"
#include "FarmJournal.inl"
#include "OrdersJournal.inl"
#include "OrchardEconomyJournal.h"
#include "RidgePromise.inl"
#include "WinterJournal.inl"
#include "WatchJournal.inl"
#include "BirchJournal.inl"
#include "RiderJournal.inl"
#include "FieldStores.inl"
#include "HomeJournal.inl"

    bool afterWarAction(bool ok) {
        if(ok && warActive())syncWar();
        return ok;
    }
    void tickWar(Defense previous) {
        tickRidge();
        if(contracts.active()) {
            harvestcontract::advance(contracts,*this);
            winter::settle(*this);
        }
        if(farm.active() || millBook.active())regionalfarm::advance(farm,millBook,*this,occupied());
        if(!warActive())return;
        syncWar();
        if(war.outcome!=war::Outcome::Ongoing)return;
        // The host already scales the number of simulation ticks for slow motion.
        const int units=warFraction+(previous==Defense::Approaching?1:int(time::CampaignRate));
        if(units<Hz || warAdvanceSeconds(units/Hz))
            warFraction=war.outcome==war::Outcome::Ongoing?units%Hz:0;
    }

    // The signed public slip is the single durable source of this agreement, also in
    // pre-0.9 saves. Never infer it from a mutable loyalty score or a limited history.
    static constexpr int Sawyer = 8, Jonas = 3;
    int fare() const { return trail.size()<3?0:trail[2]=='A'?1:trail[2]=='B'?2:0; }
    int jonasLot() const {
        int start=0, available=workers();
        for(int lot=0;lot<int(buildings.size()) && start<available;++lot) {
            const int end=std::min(available,start+staffingTarget(lot));
            for(;start<end;++start) if(laborOrder[start]==Jonas)return lot;
        }
        return -1;
    }
#include "StoryShift.inl"
    bool fareDelivered() const {
        return trips>1 || (trips==1 && (wagon==0 || wagon>=haul::Leg));
    }
    economy::CartHelp householdWork() const {
        economy::CartHelp help{};
        help.dependents=int(shift.away())+2*int(site.active())+2*int(care.reserved());
        if(!fare() || occupied() || !fareDelivered())return help;
        const int lot=jonasLot();
        if(lot<0)return help;
        const auto work=buildings[lot].kind;
        const bool late=shift.duty==Duty::Late && defense==Defense::Approaching;
        if(work==Kind::Farm && (fare()==1 || late))return {lot,(fare()==1?50:0)+(late?120:0),0,help.dependents};
        if(work==Kind::Lumber && (fare()==2 || late))return {lot,0,(fare()==2?40:0)+(late?80:0),help.dependents};
        return help;
    }
    economy::CartHelp nextWorkHelp() const {
        // Production precedes the wagon on a shared tick. If an interrupted first
        // delivery may arrive sooner, replay only the intervening fraction of a
        // second on a copy. This also handles a full store or a suspended route.
        const int left=Hz-ticks%Hz-1;
        if(trips==1 && wagon>0 && wagon<haul::Leg && haul::Leg-wagon<=left && !blocked && !closed()) {
            Story next=*this;
            next.paused=false;
            next.step(left);
            return next.householdWork();
        }
        return householdWork();
    }
    int fareBonus(int lot) const {
        const auto help=householdWork();
        return lot==help.lot?help.food+help.timber:0;
    }
    economy::Report workReport() const {return Village::workReport(occupied(),householdWork());}
    economy::Report nextWorkReport() const {
        Story next=*this;
        next.paused=false;
        next.step(Hz-ticks%Hz-1);
        return next.Village::workReport(next.occupied(),next.householdWork(),1);
    }
    int productiveAt(int lot) const {
        const auto report=workReport();
        return lot<0 || lot>=int(report.lots.size())?0:report.lots[lot].productive;
    }
    bool residentWorking(int id) const {return Village::residentWorking(id,occupied(),householdWork());}
    int roadTrust(int id) const { return id==Sawyer && fare()==2?85:generals::Trust; }
    int roadLeader() const {
        for(const auto& f:forces) if(f.leader==leader)return f.strategy.leader;
        return 0;
    }
    const story::Scene& scene() const { return story::scenes[std::clamp(page,0,5)]; }
    const Member* present(int id) const {
        const auto* m=find(id);
        return m && company::personal(*m)?m:nullptr;
    }
    const Member* speaker() const { return page<6?present(scene().speaker):nullptr; }
    bool hasFarm() const {
        return std::count_if(buildings.begin(),buildings.end(),[](Building b){return b.kind==Kind::Farm;})>=3;
    }
    bool setStaffing(int index,int target) {
        return !occupied() && Village::setStaffing(index,target);
    }
    std::string assignmentProblem(int id,int lot) const {
        return occupied()?"The village is occupied.":Village::assignmentProblem(id,lot);
    }
    bool assignResident(int id,int lot) {
        return !occupied() && Village::assignResident(id,lot);
    }
    std::string enlistProblem(int id) const {
        return occupied()?"The village is occupied.":Village::enlistProblem(id);
    }
    bool enlistResident(int id) {return afterWarAction(!occupied() && Village::enlistResident(id));}
    int careRequestCandidate() const {return occupied()?0:Village::careRequestCandidate();}
    std::string careRequestProblem(int id) const {return occupied()?"The village is occupied.":Village::careRequestProblem(id);}
    bool requestCare(int id=0) {return !occupied() && Village::requestCare(id);}
    std::string careProblem(care::Choice choice) const {return occupied()?"The village is occupied.":Village::careProblem(choice);}
    bool chooseCare(care::Choice choice) {return afterWarAction(!occupied() && Village::chooseCare(choice));}
    bool build(Kind kind) {
        if(occupied())return false;
        if(!page && buildings.size()+int(site.active())>=15 && !hasFarm() && kind!=Kind::Farm) {
            message="The council reserved the last plot for a farm [1].";
            return false;
        }
        return Village::build(kind);
    }
    std::string houseProblem(Point center) const {
        if(occupied())return "The village must be recovered before building a homestead.";
        if(!page && buildings.size()>=14 && !hasFarm())return "Open the promised farm before using the last household place.";
        return Village::houseProblem(center);
    }
    bool startHouse(Point center) {
        return houseProblem(center).empty() && Village::startHouse(center);
    }
    std::string yardProblem(Point center) const {
        if(occupied())return "Recover the village before building a timber yard.";
        if(!page && buildings.size()>=14 && !hasFarm())return "Open the promised farm before using the last work plot.";
        return Village::yardProblem(center);
    }
    bool startYard(Point center) {return yardProblem(center).empty() && Village::startYard(center);}
    std::string objective() const {
        if(recovery.active() && (recovery.phase!=recovery::Phase::Complete || recovery.repairHold))return recoveryObjective();
        if(page==0 && !hasFarm())return "Open another farm [1] to feed the arrivals from Boston.";
        if(page==1 && people.size()<=24) return "Muster a local worker [R] or hire an outsider [T].";
        if(page==2 && (!officerId(Role::Lieutenant)||!officerId(Role::Sergeant)))return "Restore both field offices before sending the first load.";
        if(page==3 && wagon<haul::Leg) {
            if(blocked) return "Resume the supply route [X] to reach the far bank.";
            if(!wagon) return "The first wagon needs a surplus. Check stocks and reserve policy [V].";
            return "Watch the wagon reach the company store. The carter is waiting there.";
        }
        if(page==4) {
            if(hold) return "Yield the road for "+std::to_string((hold+Hz-1)/Hz)+" more seconds.";
            if(defense==Defense::Lost) return blocked?
                "Reopen the road [X]. Collect supplies at camp, then rally [C] and retry [B].":
                "Collect supplies at camp, then rally [C] and retake the crossing [B].";
            if(defense==Defense::Approaching) {
                if(canPlanShift())return "K   Decide Jonas's shift before the column arrives.";
                if(shift.duty==Duty::Late && raid<25*Hz && lateSite())return "Protect Jonas. Reach 25 progress by 20s remaining.";
                if(shift.duty==Duty::Hurt)return "Jonas is hurt. K   Find a relief hand.";
                return "Keep your company together at the crossing.";
            }
            if(defense==Defense::Quiet && canPlanShift())return "K   Jonas's shift    /    C   Rally    /    B   Defend";
            if(defense!=Defense::Won) return "Rally the company [C]. Start the defense [B] when ready.";
        }
        return {};
    }
    bool waitingCart() const {return page==3 && wagon>=haul::Leg;}
    bool closed() const {return (recovery.active() && (recovery.phase!=recovery::Phase::Complete || recovery.repairHold)) || page<3 || waitingCart() || hold>0 ||
        (page==4 && (defense==Defense::Approaching || defense==Defense::Won));}
    bool defend() {
        if(recovery.active() && (recovery.phase!=recovery::Phase::Complete || recovery.repairHold))return false;
        if(page<4 || hold || (page==4 && defense==Defense::Won) || page==5){
            message="Finish the current petition [N] first.";return false;
        }
        if(!Village::defend()) return false;
        if(page==4) blocked=true;
        return afterWarAction(true);
    }
    void toggleRoute() {
        if(closed()) {message="The story has stopped the wagon. See petitions [N].";return;}
        blocked=!blocked;
        message=blocked?"Supply service suspended.":"Supply service resumed.";
    }
    void step(int n=1) {
        if(paused) return;
        while(n-->0 && ticks<2000000000) {
            if(recovery.active() && (recovery.phase!=recovery::Phase::Complete || recovery.repairHold)) {
                const auto oldDefense=defense;
                tickRecovery();shiftAfterTick(oldDefense);tickWar(oldDefense);continue;
            }
            if(party.active)walkRaidRoute();
            const auto oldScouts=scouting::capture(party,*this);
            const bool pausedByPlayer=blocked;
            const auto previous=defense;
            blocked=blocked||closed();
            const int signer=reply?roadLeader():0;
            const auto work=ticks%Hz==Hz-1?householdWork():economy::CartHelp{};
            if(party.active)stepScouting(work,barnSite(),party.ids);
            else Village::step(1,work,barnSite());
            shiftAfterTick(previous);
            if(reply && roadLeader()!=signer)recallText();
            if(hold) --hold;
            blocked=pausedByPlayer || (previous!=Defense::Lost && defense==Defense::Lost) ||
                (page==4 && (defense==Defense::Approaching || defense==Defense::Won));
            if(recovery.enabled && !recovery.active() && page==4 && previous==Defense::Approaching && defense==Defense::Lost)
                beginRecovery(true);
            const bool onRelief=reliefTrip && rangingPatrol.fight.active();
            if(sawyer::visible(detachment))advanceSawyer();
            else advanceRangers();
            tickFieldStores(onRelief);
            tickWar(previous);
            if(party.active)advanceRaid(oldScouts);
            if(watchStarted) {
                frontier::step(works,*this);
                if(patrol.active())
                    skirmish::step(patrol,*this,[&](Point at){ return frontier::cover(works,at); },frontier::lookout(works));
            }
        }
    }
    int nextCandidate(int current,int direction) const {
        const int n=int(people.size());
        for(int i=1;i<=n;++i) {
            int id=1+(current-1+n+direction*i+n)%n;
            if(present(id))return id;
        }
        return 0;
    }
    static std::string sign(int n) {return (n>0?"+":"")+std::to_string(n);}
    Offer offer(int ix,int selected) const {
        Offer o;
        if(recovery.active() && recovery.phase!=recovery::Phase::Complete){o.reason="Settle the recovery ledger first.";return o;}
        if(page>=6 || ix<0 || ix>1){o.reason="No petition.";return o;}
        const auto& option=scene().options[ix];
        o.label=option.label;
        o.cost=option.army?"Camp   ":"Village   ";
        auto add=[&](int n,const char* what){ if(n) o.cost+="-"+std::to_string(n)+what; };
        add(option.cost.food," food   ");add(option.cost.timber," timber   ");
        add(option.cost.funds," funds   ");add(option.cost.ammunition," supplies   ");
        o.cost+="Support "+sign(option.support);
        for(auto& reaction:option.reactions) if(auto* m=present(reaction.id)){
            if(!o.reactions.empty())o.reactions+="     ";
            o.reactions+=m->name+" "+sign(reaction.change);
        }
        o.reason=objective();
        if(!o.reason.empty())return o;
        if(!economy::affordable(option.army?army:town,option.cost))o.reason="Insufficient stores";
        if(option.effect==story::Effect::Commission) {
            const auto plan=company::preview(*this,selected);
            o.members=plan.ids;
            if(!plan.ready() && o.reason.empty())
                o.reason=plan.reason==company::Refusal::Away?"Recall your company before granting a commission.":
                    plan.reason==company::Refusal::Trust?"Leader needs 60 loyalty":"Choose a leader with six volunteers";
            for(int id:o.members) if(auto* m=present(id)) {
                if(!o.group.empty())o.group+=", ";
                o.group+=m->name;
                if(m->role==Role::Lieutenant)o.group+=" (Lt)";
                if(m->role==Role::Sergeant)o.group+=" (Sgt)";
            }
        }
        return o;
    }

    bool choose(int expected,int ix,int nominee=2) {
        if(expected!=page || !offer(ix,nominee).reason.empty())return false;
        const auto& option=scene().options[ix];
        Story temp=*this;
        if(option.effect==story::Effect::Commission) {
            if(!temp.commission(nominee))return false;
            temp.leader=nominee;
        } else if(!economy::spend(option.army?temp.army:temp.town,option.cost))return false;
        // Use the pre-transfer roster. The grant and all seven people move only once.
        for(auto& reaction:option.reactions) if(auto* original=present(reaction.id)) {
            auto& person=temp.people[reaction.id-1];
            person.loyalty=std::clamp(original->loyalty+reaction.change,0,100);
            company::recordEvent(person,std::string(scene().title)+" / "+option.id);
        }
        temp.support=std::clamp(support+option.support,0,100);
        temp.hold=option.hold*Hz;
        if(option.effect==story::Effect::Repair)temp.blocked=false;
        temp.trail+=char('A'+ix);
        ++temp.page;
        temp.receipt=option.receipt;
        temp.message=temp.receipt;
        *this=std::move(temp);
        return true;
    }
    void recallText() {
        receipt=page?story::scenes[page-1].options[trail.back()-'A'].receipt:"";
        answer=reply==1?story::reply_defer:reply==2?story::reply_accept:reply==3?story::reply_decline:"";
        // Old letters with no dispatched request remain the original historical replies.
        for(const auto& f:forces) if(leader==f.leader && reply && f.strategy.lastSerial>0) {
            if(reply==1)answer="Too few hands or provisions. I have to see to my own people first.";
            if(reply==2)answer=f.strategy.leader==Sawyer && fare()==1?
                "You kept your word to my family. We will take the bridge watch while our stores hold.":
                "We can spare a watch at the bridge. I must put my own people first if supplies run short.";
            if(reply==3)answer=f.strategy.leader==Sawyer && fare()==2?
                "Feed settled the bill, but my daughter kept the slip. I will choose my own road.":
                "My people have heard promises before. I will choose our road.";
        }
        if(recovery.active() && page<6)receipt=recoveryReceipt();
    }
    bool letter() {
        using namespace generals;
        if(page!=6 || !leader || reply)return false;
        for(const auto& f:forces) if(f.leader==leader) {
            const auto& plan=f.strategy;
            const auto* sender=find(plan.leader);
            if(!sender || sender->health<=0 || plan.lastSerial!=0)return false;
            const Reply response=deliver(*this,leader,{plan.lastSerial+1,Petition::ProtectRoute},roadTrust(sender->id));
            if(response==Reply::None || response==Reply::NoSurvivors)return false;
            reply=response==Reply::Shortage?1:response==Reply::Agreed?2:3;
            recallText();
            return afterWarAction(true);
        }
        return false;
    }
    std::string saveLegacy() const {
        const auto data=Village::save();
        if(data.empty())return {};
        return disk::pack(1,"ALDER1 "+(trail.empty()?"-":trail)+" "+std::to_string(hold)+" "+
            std::to_string(leader)+" "+std::to_string(reply)+"\n"+data);
    }
    bool loadLegacy(const std::string& data,bool migrate=true) {
        const auto record=disk::unpack(data);
        const auto eol=record.body.find('\n');
        if(record.status!=disk::Status::Valid || record.generation!=1 || eol>50)return false;
        std::istringstream in(record.body.substr(0,eol));
        Story temp;
        std::string tag;
        if(!(in>>tag>>temp.trail>>temp.hold>>temp.leader>>temp.reply) || tag!="ALDER1")return false;
        if(temp.trail=="-")temp.trail.clear();
        temp.page=int(temp.trail.size());
        if(temp.page>6 || temp.trail.find_first_not_of("AB")!=std::string::npos ||
           temp.hold<0 || temp.hold>12*Hz || temp.reply<0 || temp.reply>3 ||
           temp.leader<0 || (!temp.leader && temp.reply) ||
           !temp.Village::load(record.body.substr(eol+1),false))return false;
        if((temp.page==6 && temp.trail.back()=='A')!=(temp.leader>0))return false;
        if(temp.leader && (!temp.find(temp.leader) || temp.find(temp.leader)->role!=Role::General))return false;
        // The authored road letter can only be issued once. A pre-0.9 letter has
        // no request serial, so keep it as written and never dispatch it again.
        for(const auto& force:temp.forces) if(temp.leader==force.leader && force.strategy.lastSerial) {
            const auto& plan=force.strategy;
            const int expected=plan.answer==generals::Reply::Agreed?2:plan.answer==generals::Reply::Shortage?1:3;
            if(plan.lastSerial!=1 || plan.petition!=generals::Petition::ProtectRoute ||
               temp.reply!=expected || plan.answer==generals::Reply::NoSurvivors ||
               plan.answer==generals::Reply::Danger)return false;
        }
        if((temp.page>=1 || temp.buildings.size()==16)&&!temp.hasFarm())return false;
        if(temp.page>=2&&temp.people.size()<=24)return false;
        if(temp.page<3&&(temp.wagon||temp.trips))return false;
        if(temp.page<4 && (temp.defense!=Defense::Quiet || temp.shift.duty!=Duty::Normal))return false;
        if(temp.page>=5 && (temp.shift.duty==Duty::Shelter || temp.shift.duty==Duty::Late))return false;
        // A legacy chapter without the recovery ledger can retry page four
        // after a full loss. Keep the original injury across that second alarm.
        if(temp.page==4 && temp.shift.duty==Duty::Hurt && temp.defense==Defense::Approaching &&
           temp.raid<25*Hz && temp.ticks-temp.raid<haul::Leg+45*Hz)return false;
        if(temp.shift.duty==Duty::Late && temp.defense==Defense::Lost)return false;
        if(temp.shift.duty==Duty::Shelter && temp.defense==Defense::Won)return false;
        if((temp.shift.duty==Duty::Returned || temp.shift.duty==Duty::Healed ||
            temp.shift.duty==Duty::Finished) && temp.defense==Defense::Quiet)return false;
        if(temp.page>=4&&(!temp.trips || (temp.trips==1 && temp.wagon>0 && temp.wagon<haul::Leg)))return false;
        if(temp.hold&&(temp.page!=4 || temp.trail.back()!='A'||temp.wagon<haul::Leg||temp.defense!=Defense::Quiet))return false;
        if(temp.page==4&&temp.closed()&&!temp.hold&&!temp.blocked)return false;
        if(temp.page==5&&temp.defense!=Defense::Won)return false;
        if(temp.page==6&&temp.defense==Defense::Quiet)return false;
        if(temp.saveLegacy()!=data)return false;
        if(migrate)temp.migrateHouseholds();
        temp.recallText();
        *this=std::move(temp);return true;
    }
};
} // namespace rev
