// This is a choice about one of the real positions in the Work Book.
// All times below are simulation ticks. Reading either book holds the clock.
    bool canPlanShift() const {
        return page==4 && !recovery.active() && shift.duty==Duty::Normal &&
            (defense==Defense::Quiet || (defense==Defense::Approaching && raid<12*Hz)) &&
            jonasLot()>=0;
    }
    bool lateSite() const {
        const int lot=jonasLot();
        return lot>=0 && (buildings[lot].kind==Kind::Farm || buildings[lot].kind==Kind::Lumber);
    }
    void shiftMemory(int delta,const char* text) {
        if(present(Sawyer)) {
            auto& daniel=people[Sawyer-1];
            daniel.loyalty=std::clamp(daniel.loyalty+delta,0,100);
            company::recordEvent(daniel,text);
        }
        message=text;
    }
    bool planShift(bool sendHome) {
        if(!canPlanShift())return false;
        const int lot=jonasLot();
        if(sendHome) {
            if(!reserveHand(lot,Duty::Shelter))return false;
            shiftMemory(6,"Jonas came home before the column reached the brook.");
        } else {
            if(!lateSite())return false;
            shift={Duty::Late,lot,staffingTarget(lot),0,0};
            shiftMemory(0,"Jonas took the late shift for the crossing.");
        }
        return true;
    }
    bool canCover() const {
        return !occupied() && shift.away() && !shift.cover &&
            staffingTarget(shift.lot)==shift.seats-1 && idleWorkers()>0;
    }
    bool relief() {
        if(!canCover() || !coverHand())return false;
        message=civilianName(shift.cover)+" took the empty place.";
        return true;
    }
    bool canTend() const {
        return shift.duty==Duty::Hurt && !occupied() && defense==Defense::Won;
    }
    bool tend() {
        if(!canTend() || town.food<4 || !releaseHand())return false;
        town.food-=4;
        shiftMemory(0,"The village fed the Fiske household. Jonas is fit for work.");
        return true;
    }
    void shiftAccident() {
        if(shift.duty!=Duty::Late)return;
        if(lateSite() && reserveHand(jonasLot(),Duty::Hurt)) {
            shiftMemory(-6,"Jonas hurt his leg bringing the last cart home.");
        } else {
            shift.duty=Duty::Finished;
            message="Jonas had already left the late shift.";
        }
    }
    void settleShift() {
        if(shift.duty==Duty::Shelter) {
            if(releaseHand())shiftMemory(0,"Jonas returned from shelter. The road is open.");
        } else if(shift.duty==Duty::Late) {
            const bool earned=lateSite();
            shift.duty=Duty::Finished;
            shiftMemory(earned?2:0,earned?"Jonas finished his shift and brought the cart home.":
                "Jonas had left the late shift before the watch ended.");
        }
    }
    void shiftAfterTick(Defense before) {
        if(shift.duty==Duty::Late && before==Defense::Approaching &&
           (defense==Defense::Lost || (raid==25*Hz && pressure<25)))shiftAccident();
        if(defense!=Defense::Won || occupied())return;
        if(before!=Defense::Won) {settleShift();return;}
        if(shift.duty==Duty::Hurt && --shift.rest==0) {
            if(releaseHand())shiftMemory(0,"Jonas is walking again and ready for work.");
        }
    }
