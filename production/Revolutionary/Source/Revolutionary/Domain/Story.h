#pragma once

#include "Company.h"
#include "StoryContent.h"
#include "Haul.h"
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
    Story() { message="Alder Brook. Build one farm, then open the petition with N."; }

#include "StoryRecovery.inl"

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
    bool build(Kind kind) {
        if(occupied())return false;
        if(!page && buildings.size()>=15 && !hasFarm() && kind!=Kind::Farm) {
            message="The council reserved the last plot for a farm [1].";
            return false;
        }
        return Village::build(kind);
    }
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
            if(defense==Defense::Approaching) return "Hold the crossing until the detachment withdraws.";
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
        return true;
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
                tickRecovery();continue;
            }
            const bool pausedByPlayer=blocked;
            const auto previous=defense;
            blocked=blocked||closed();
            Village::step();
            if(hold) --hold;
            blocked=pausedByPlayer || (previous!=Defense::Lost && defense==Defense::Lost) ||
                (page==4 && (defense==Defense::Approaching || defense==Defense::Won));
            if(recovery.enabled && !recovery.active() && page==4 && previous==Defense::Approaching && defense==Defense::Lost)
                beginRecovery(true);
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
        auto add=[&](int n,const char* what){ if(n) o.cost+=std::to_string(n)+what; };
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
                o.reason=plan.reason==company::Refusal::Trust?"Leader needs 60 loyalty":"Choose a leader with six volunteers";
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
        if(recovery.active() && page<6)receipt=recoveryReceipt();
    }
    bool letter() {
        if(page!=6 || !leader || reply)return false;
        for(const auto& f:forces) if(f.leader==leader) {
            const int size=int(std::count_if(people.begin(),people.end(),
                [this](const Member& m){return m.force==leader && m.health>0;}));
            if(!size)return false;
            reply=f.stores.food<2*size?1:f.strategy.mission==generals::Mission::GuardRoute?2:3;
            recallText();return true;
        }
        return false;
    }
    std::string saveLegacy() const {
        const auto data=Village::save();
        if(data.empty())return {};
        return disk::pack(1,"ALDER1 "+(trail.empty()?"-":trail)+" "+std::to_string(hold)+" "+
            std::to_string(leader)+" "+std::to_string(reply)+"\n"+data);
    }
    bool loadLegacy(const std::string& data) {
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
           !temp.Village::load(record.body.substr(eol+1)))return false;
        if((temp.page==6 && temp.trail.back()=='A')!=(temp.leader>0))return false;
        if(temp.leader && (!temp.find(temp.leader) || temp.find(temp.leader)->role!=Role::General))return false;
        if((temp.page>=1 || temp.buildings.size()==16)&&!temp.hasFarm())return false;
        if(temp.page>=2&&temp.people.size()<=24)return false;
        if(temp.page<3&&(temp.wagon||temp.trips))return false;
        if(temp.page<4&&temp.defense!=Defense::Quiet)return false;
        if(temp.page>=4&&(!temp.trips || (temp.trips==1 && temp.wagon>0 && temp.wagon<haul::Leg)))return false;
        if(temp.hold&&(temp.page!=4 || temp.trail.back()!='A'||temp.wagon<haul::Leg||temp.defense!=Defense::Quiet))return false;
        if(temp.page==4&&temp.closed()&&!temp.hold&&!temp.blocked)return false;
        if(temp.page==5&&temp.defense!=Defense::Won)return false;
        if(temp.page==6&&temp.defense==Defense::Quiet)return false;
        if(temp.saveLegacy()!=data)return false;
        temp.recallText();
        *this=std::move(temp);return true;
    }
};
} // namespace rev
