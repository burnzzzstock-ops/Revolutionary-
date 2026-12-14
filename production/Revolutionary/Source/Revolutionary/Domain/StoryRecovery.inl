// Included inside Story. Shared simulation methods, not an engine/UI adapter.
    void enableRecovery() { recovery.enabled=true; }
    bool occupied() const { return recovery.occupied(); }
    bool busy(int id) const { return recovery::busy(recovery,id); }
    bool control(int id) { return !busy(id) && Village::control(id); }
    bool walk(Point delta) {
        if(occupied() && officer && find(officer) && find(officer)->pos.x+delta.x>mill::Join)return false;
        if(busy(officer) || !officer || !find(officer))return false;
        auto& at=people[officer-1].pos;
        const Point before=at;
        if(!Village::walk(delta))return false;
        if(barnSite() && mill::intersects(mill::farmBarn(barnSite()),before,at,.23)){
            at=before;return false;
        }
        return true;
    }
    bool recruit(bool local) { return afterWarAction(!occupied() && Village::recruit(local)); }
    bool commission(int id) { return afterWarAction(!occupied() && Village::commission(id)); }
    bool council(Policy policy) { return afterWarAction(!occupied() && Village::council(policy)); }
    bool order(Point target) {
        if(occupied() && target.x>mill::Join) {
            message="Recover Alder Brook before crossing the high road.";
            return false;
        }
        if(barnSite() && target.x>mill::Bend && target.y < -6.) {
            message="Keep the company north of the growing fields. Walk the farm with an officer.";
            return false;
        }
        return (!recovery.active() || recovery.recovered || recovery.returning) && Village::order(target);
    }
    bool retreat(bool occupation=false) {
        if(!recovery.enabled || recovery.active() || page!=4 || hold ||
           (defense!=Defense::Approaching && defense!=Defense::Lost))return false;
        Story next=*this;
        next.defense=Defense::Lost;next.raid=45*Hz;next.pressure=std::min(59,pressure);next.blocked=true;
        if(!next.beginRecovery(occupation))return false;
        *this=std::move(next);return true;
    }
    bool beginRecovery(bool occupation) {
        if(away())return false;
        if(!recovery.enabled || recovery.active() || page!=4 || hold || defense!=Defense::Lost)return false;
        Story next=*this;auto& r=next.recovery;
        next.shiftAccident();
        r.outcome=occupation?recovery::Outcome::Occupied:recovery::Outcome::Withdrawn;
        r.entered=ticks;
        if(occupation) {
            next.evacuateCare();
            r.camp=next.pack;next.pack={};
            r.foodFraction=next.carry.armyFood;next.carry.armyFood=0;
            for(auto& p:next.people) {
                if(company::personal(p))r.members.push_back(p.id);
                if(!p.force && p.issuedAmmo){r.allocations.push_back({p.id,p.issuedAmmo});p.issuedAmmo=0;}
            }
        }
        next.blocked=true;
        recovery::regroup(next,recovery::Refuge);recovery::next(r);
        if(!recovery::valid(next))return false;
        next.message=occupation?"Alder Brook is occupied. The escaped company holds at the ridge camp.":
            "The company withdraws. The village holds, but the crossing and wagon are lost to the road.";
        *this=std::move(next);return true;
    }
    const Member* recoverySpeaker() const {
        if(recovery.event<0 || recovery.event>=6)return nullptr;
        return recoveryPresent(recovery::events[recovery.event].speaker);
    }
    Offer recoveryOffer(int expected,int choice) const {
        Offer o;
        if(!recovery.active() || expected!=recovery.event || expected<0 || expected>=6 || choice<0 || choice>2) {
            o.reason="No matching recovery proposal.";return o;
        }
        const auto& e=recovery::events[expected];
        if(choice==2) {
            o.label="Record the unmet obligation and continue the withdrawal";o.cost="No goods or rewards";
            if(expected>=2 || recoveryAffordable(e.options[0],expected) || recoveryAffordable(e.options[1],expected))
                o.reason="Only an exhausted withdrawal can record an unmet obligation.";
        } else {
            const auto& c=e.options[choice];o.label=c.label;
            o.cost=expected>=4?"Village   ":occupied()?"Carried camp   ":"Personal pack   ";
            auto add=[&](int n,const char* name){if(n)o.cost+=std::to_string(n)+name;};
            add(c.cost.food," food   ");add(c.cost.timber," timber   ");add(c.cost.funds," funds   ");add(c.cost.ammunition," supplies   ");
            o.cost+="Support "+sign(c.support);
            for(auto change:c.reactions)if(const auto* p=recoveryPresent(change.id)) {
                if(!o.reactions.empty())o.reactions+="     ";o.reactions+=p->name+" "+sign(change.change);
            }
            if(!recoveryAffordable(c,expected))o.reason="The named store cannot afford this proposal.";
        }
        if(recovery.shiftRemaining)o.reason="The assigned camp shift is still working.";
        if(!count())o.reason="No personal survivors remain.";
        return o;
    }
    bool chooseRecovery(int expected,int choice) {
        if(!recoveryOffer(expected,choice).reason.empty())return false;
        Story next=*this;auto& r=next.recovery;
        if(choice<2) {
            const auto& c=recovery::events[expected].options[choice];
            if(expected>=4 ? !economy::spend(next.town,c.cost) : !recovery::spend(next,r,c.cost))return false;
            next.recoveryReactions(c.reactions,c.support,c.receipt);
            if(expected==5) {
                r.repairHold=c.hold*Hz;next.blocked=r.repairHold>0;
                next.trail+=char('A'+choice);next.page=5;
            }
        }
        r.choices[expected]=choice;r.settled[expected]=ticks;recovery::next(r);
        if(!recovery::valid(next))return false;
        next.receipt=next.recoveryReceipt();next.message=next.receipt;
        *this=std::move(next);return true;
    }
    bool canCampShift() const {
        const auto& r=recovery;
        if(r.phase!=recovery::Phase::WinterCamp || !occupied() || r.event<2 || r.event>3 || r.shiftRemaining ||
           r.shiftStarted[r.event-2])return false;
        const auto& e=recovery::events[r.event];
        if(recoveryAffordable(e.options[0],r.event) || recoveryAffordable(e.options[1],r.event))return false;
        for(int id:r.members)if(const auto* p=find(id);p && company::personal(*p))return true;
        return false;
    }
    bool startCampShift() {
        if(!canCampShift())return false;
        Story next=*this;auto& r=next.recovery;const int index=r.event-2;
        int n=0;for(int id:r.members)if(const auto* p=next.find(id);p && company::personal(*p)) {
            r.shiftWorkers[index][n++]=id;if(n==3)break;
        }
        r.shiftFood[index]=std::min(2,r.camp.food);r.camp.food-=r.shiftFood[index];
        r.shiftStarted[index]=ticks;r.shiftRemaining=recovery::ShiftTicks;
        if(next.busy(next.officer))next.officer=0;
        if(!recovery::valid(next))return false;
        next.message="Camp hands begin ninety seconds of work. Village and wagon stores remain closed.";
        *this=std::move(next);return true;
    }
    bool startReturn() {
        if(recovery.phase!=recovery::Phase::Retake || recovery.returning || !count())return false;
        recovery.returning=true;recovery.returnTicks=0;
        recovery::regroup(*this,{25,13});Village::order(Crossing);
        message="Hold a living personal companion within seven metres of the crossing for twelve consecutive seconds.";
        return true;
    }
    bool fallBack() {
        if(!recovery.returning)return false;
        recovery.returning=false;recovery.returnTicks=0;recovery::regroup(*this,recovery::Refuge);
        message="The company falls back. The crossing is still lost.";return true;
    }
    std::string recoveryReceipt() const {
        for(int i=5;i>=0;--i)if(recovery.choices[i]>=0) {
            const int c=recovery.choices[i];
            if(c==2)return "Neither proposal can be supplied. The company records the obligation as unmet.";
            if(c==3)return recovery.shiftWorkers[i-2][2]?recovery::ShiftReceipt:
                "Camp hands complete the shift. Camp holds; town stays shut.";
            return recovery::events[i].options[c].receipt;
        }
        return {};
    }
    std::string recoveryObjective() const {
        if(!recovery.active())return {};
        if(!count())return "No survivors remain. Load an earlier ledger or begin a new campaign.";
        if(recovery.repairHold)return "Roofs first. The crossing reopens in "+std::to_string((recovery.repairHold+Hz-1)/Hz)+" seconds.";
        if(recovery.shiftRemaining)return "Camp hands working: "+std::to_string((recovery.shiftRemaining+Hz-1)/Hz)+" seconds remain.";
        if(recovery.returning)return "Hold the crossing: "+std::to_string(recovery.returnTicks/Hz)+" / 12 seconds. Fall back to reset.";
        switch(recovery.phase) {
            case recovery::Phase::Withdrawal:return "After the Crossing. Settle the two withdrawal accounts.";
            case recovery::Phase::WinterCamp:return "Ridge camp. Settle the camp proposals or assign a full work shift.";
            case recovery::Phase::Retake:return "Return to Alder Brook. Begin the attempt, then hold the crossing.";
            case recovery::Phase::ReturnHome:return "Both sites recovered. Settle village relief and fund real repairs.";
            case recovery::Phase::Complete:return "Road repairs complete. Attend the departure petition.";
            default:return {};
        }
    }
    std::string saveChapter() const {
        if(!recovery.enabled)return saveLegacy();
        if(!recovery::valid(*this))return {};
        const auto state=recovery::encode(recovery);
        return disk::pack(1,std::string("ALDER2 ")+recovery::ContentHash+"\n"+std::to_string(state.size())+"\n"+state+saveLegacy());
    }
    bool loadChapter(const std::string& data) {
        const auto record=disk::unpack(data);
        if(record.status!=disk::Status::Valid || record.generation!=1)return false;
        if(record.body.compare(0,7,"ALDER1 ")==0)return loadLegacy(data);
        const auto eol=record.body.find('\n');
        if(eol==std::string::npos || record.body.substr(0,eol)!=std::string("ALDER2 ")+recovery::ContentHash)return false;
        const auto end=record.body.find('\n',eol+1);
        if(end==std::string::npos || end-eol>8)return false;
        std::istringstream length(record.body.substr(eol+1,end-eol-1));size_t bytes=0;
        if(!(length>>bytes) || bytes>65536 || bytes>record.body.size()-end-1)return false;
        Story next;
        if(!next.loadLegacy(record.body.substr(end+1+bytes),false) ||
           !recovery::decode(record.body.substr(end+1,bytes),next.recovery) || !next.recovery.enabled ||
           !recovery::valid(next) || next.saveChapter()!=data)return false;
        next.migrateHouseholds();
        next.recallText();next.message="Campaign and recovery ledger restored.";
        *this=std::move(next);return true;
    }
private:
    const Member* recoveryPresent(int id) const {
        const auto* p=find(id);
        return p && company::personal(*p) && recovery::near(p->pos,band,12) &&
            (!occupied() || recovery::contains(recovery.members,id))?p:nullptr;
    }
    bool recoveryAffordable(const recovery::Choice& c,int event) const {
        return event>=4 ? recovery.recovered && !occupied() && economy::affordable(town,c.cost) :
            recovery::canSpend(*this,recovery,c.cost);
    }
    template<size_t N> void recoveryReactions(const story::Reaction (&changes)[N],int delta,const char* note) {
        support=std::clamp(support+delta,0,100);
        for(auto change:changes)if(recoveryPresent(change.id)) {
            auto& p=people[change.id-1];p.loyalty=std::clamp(p.loyalty+change.change,0,100);
            company::recordEvent(p,note);
        }
    }
    void tickRecovery() {
        const bool inCamp=occupied();
        std::vector<std::pair<int,Point>> working;
        for(const auto& p:people)if(busy(p.id))working.push_back({p.id,p.pos});
        blocked=true;Village::stepRecovery(1,inCamp,ticks%Hz==Hz-1?householdWork():economy::CartHelp{},barnSite());
        for(const auto& p:working)people[p.first-1].pos=p.second;
        if(inCamp) {
            ++recovery.occupiedTicks;
            if(ticks%Hz==0) {
                const auto amount=std::max(0,recovery.camp.food*1000+recovery.foodFraction-count()*4);
                recovery.camp.food=amount/1000;recovery.foodFraction=amount%1000;
            }
        }
        if(recovery.shiftRemaining) {
            bool hands=false;for(const auto& p:people)if(busy(p.id) && company::personal(p))hands=true;
            if(hands && !--recovery.shiftRemaining) {
                const int event=recovery.event;
                const char* note=recovery.shiftWorkers[event-2][2]?recovery::ShiftReceipt:
                    "Camp hands complete the shift. Camp holds; town stays shut.";
                recoveryReactions(recovery::ShiftReactions,1,note);
                recovery.choices[event]=3;recovery.settled[event]=ticks;recovery::next(recovery);
                receipt=recoveryReceipt();message=receipt;
            }
        }
        if(recovery.returning) {
            bool holds=false;for(const auto& p:people)if(company::personal(p) && recovery::near(p.pos,Crossing,7))holds=true;
            recovery.returnTicks=holds?recovery.returnTicks+1:0;
            if(!count())fallBack();
            else if(recovery.returnTicks>=recovery::ReturnTicks)finishReturn();
        }
        if(recovery.repairHold && !--recovery.repairHold){blocked=false;message="Roof work and crossing inspection finished. The wagon may resume.";}
    }
    void finishReturn() {
        if(occupied()) {
            pack.food+=recovery.camp.food;pack.ammunition+=recovery.camp.ammunition;
            carry.armyFood=recovery.foodFraction;
            for(auto a:recovery.allocations)people[a.id-1].issuedAmmo=a.amount;
            recovery.camp={};recovery.foodFraction=0;recovery.allocations.clear();
        }
        recovery.returning=false;recovery.returnTicks=0;recovery.recovered=true;recovery.recoveredAt=ticks;
        recovery::next(recovery);defense=Defense::Won;raid=45*Hz;pressure=std::max(60,pressure);
        delay=0;destination=pending=band;blocked=true;
        message="Both sites recovered. Remaining carried goods returned once; the stranded wagon awaits repairs.";
    }
public:
