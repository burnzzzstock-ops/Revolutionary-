#include "RevolutionaryMode.h"
#include "Components/StaticMeshComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include <cmath>

namespace
{
    bool BirchApproach(rev::Story& Chapter)
    {
        Chapter.followTrail(false);
        for(int32 Tick=0;Tick<400 && Chapter.leg;++Tick)Chapter.step();
        Chapter.step(40);
        if(Chapter.leg || !Chapter.op.active() || !rev::ambush::cover(Chapter.scoutPosition()) ||
           !rev::scouting::conceal(Chapter.party,Chapter))return false;
        while(Chapter.op.active() && Chapter.op.wagon.x<(Chapter.westTrail?-27.:-6.))Chapter.step();
        return Chapter.op.active() && !Chapter.op.revealed && Chapter.party.hidden &&
            rev::skirmish::left(Chapter.op.fight)==rev::ambush::Guards;
    }

    bool BirchOpenFire(rev::Story& Chapter)
    {
        auto& Op=Chapter.op;
        const auto& Fight=Op.fight;
        const int32 Rounds=Chapter.pack.ammunition;
        if(!rev::ambush::fire(Op,Chapter,Chapter.party,Fight.enemies[1].pos) ||
           !rev::ambush::reload(Op,Chapter,Chapter.party))return false;
        Chapter.step(2);
        return Op.active() && Op.revealed && Fight.hits==1 && Fight.volleyFlash && Fight.volleyShots>0 &&
               Fight.reload==rev::skirmish::Reload-2 && Rounds-Chapter.pack.ammunition==1+Fight.volleyShots;
    }

    bool BirchTow(rev::Story& Chapter)
    {
        auto& Op=Chapter.op;
        auto& Fight=Op.fight;
        for(int32 Tick=0;Tick<750 && Op.active();++Tick)
        {
            if(!Fight.volleyReload)rev::ambush::volley(Op,Chapter,Chapter.party);
            if(Fight.loaded && Op.active())
            {
                auto* Target=rev::skirmish::foremost(Fight,Chapter.scoutPosition(),40.);
                if(Target && !rev::ambush::fire(Op,Chapter,Chapter.party,Target->pos))return false;
            }
            if(!Fight.loaded && !Fight.reload && Op.active() &&
               !rev::ambush::reload(Op,Chapter,Chapter.party))return false;
            Chapter.step();
        }
        if(!Op.captured() || rev::skirmish::left(Fight))return false;
        if(Chapter.party.hidden && !rev::scouting::conceal(Chapter.party,Chapter))return false;
        Chapter.leg=9;
        Chapter.rally=Op.wagon;
        for(int32 Tick=0;Tick<400 && Chapter.leg;++Tick)Chapter.step();
        Chapter.step(45);
        if(!Chapter.takePlunder(5))return false;
        Chapter.followTrail(true);
        Chapter.step(70);
        return rev::spoils::hauling(Chapter.loot) && Chapter.leg && Chapter.tow.y< -22. &&
               !rev::inventory::nearby(Chapter.tow,Op.wagon,1.) &&
               rev::inventory::nearby(Chapter.tow,Chapter.scoutPosition(),4.);
    }

    bool BirchHome(rev::Story& Chapter)
    {
        for(int32 Tick=0;Tick<800 && Chapter.leg;++Tick)Chapter.step();
        Chapter.step(80);
        const auto Before=Chapter.town;
        const auto Goods=rev::spoils::load(Chapter.loot);
        if(!Chapter.endRaid() || !Chapter.loot.delivered || Chapter.party.active ||
           Chapter.town.food!=Before.food+Goods.food || Chapter.town.ammunition!=Before.ammunition+Goods.ammunition ||
           Chapter.town.timber!=Before.timber+Goods.timber || Chapter.town.funds!=Before.funds+Goods.funds ||
           !rev::spoils::construct(Chapter.loot,Chapter))return false;
        Chapter.step(11);
        return Chapter.loot.lodge && !Chapter.save().empty() && Chapter.homecoming==Chapter.ticks-11;
    }
}

bool ARevolutionaryController::TestBirch()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("BirchSave="),TestId);
    if(!Writing && !FParse::Value(FCommandLine::Get(),TEXT("BirchRestore="),TestId))return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if(Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevBirch_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        if(Writing)
        {
            Ok=Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
               SetupBirch(0) && Journal.save(State)==Result::Saved &&
               SetupBirch(1) && SetupBirch(2) && Journal.save(State)==Result::Saved;
        }
        else
        {
            // A pair made on this build must replay identically. The previous
            // build used different reload times and returns. Exercise both old
            // saves all the way through delivery rather than comparing poses.
            const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("PriorBirch"));
            rev::Story Prior;
            Ok=Journal.restore(Prior,true)==Result::Previous && Journal.restore(State)==Result::Loaded &&
               Prior.party.active && Prior.party.hidden && !Prior.op.revealed && Prior.op.active() &&
               State.op.captured() && rev::spoils::hauling(State.loot) &&
               BirchOpenFire(Prior) && BirchTow(Prior) && (Legacy || Prior.save()==State.save()) &&
               BirchHome(Prior) && BirchHome(State) && (Legacy || Prior.save()==State.save()) &&
               rev::homefront::speaker(State,State.sorties) &&
               rev::homefront::answer(State,State.sorties,1) &&
               !rev::homefront::answer(State,State.sorties,1);
            if(Ok) {
                rev::Story Reviewed;
                Ok=State.control(0) && State.sawyerReady() && State.signSawyer() &&
                   Reviewed.load(State.save()) && !Reviewed.signSawyer() && Reviewed.find(8)->force==8;
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_BIRCH_%s_%s tick=%d officer=%d hauling=%d lodge=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.officer,
        int32(rev::spoils::hauling(State.loot)),int32(State.loot.lodge));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Birch Road journal"));
    return true;
}

bool ARevolutionaryController::SetupRiders(int32 Index)
{
    using Phase=rev::relief::Phase;
    if(Index==0) {
        auto& UI=Desk->SmokeDesk();
        if(UI.atTitle() && !UI.key(State,"P"))return false;
        FocusWatch();
        OpenScoutRoll();
        if(!bSelectParty)return false;
        bSelectParty=false;
        if(!State.leaveBrook(Muster,true) || !BirchApproach(State) || !BirchOpenFire(State) ||
           !BirchTow(State) || !BirchHome(State) || !State.control(0) ||
           !rev::homefront::answer(State,State.sorties,1) || !State.signSawyer() || !State.switchWatch())return false;
        State.step(14*rev::Hz);
        bRangerView=true;
        if(!State.hasRangers())return false;
    } else if(Index==1) {
        for(int32 T=0;T<50*rev::Hz && State.courier.phase!=Phase::Riding;++T)State.step();
        if(State.courier.phase!=Phase::Riding)return false;
        State.step(rev::relief::eta(State.courier)/2);
    } else if(Index==2) {
        State.step(rev::relief::eta(State.courier));
        if(State.courier.phase!=Phase::Waiting)return false;
    } else if(Index==3) {
        if(!State.answerRider(rev::relief::Choice::Send))return false;
        if(FParse::Param(FCommandLine::Get(),TEXT("AfterRelief"))) {
            State.step(rev::relief::eta(State.courier));
            for(int32 T=0;T<13*rev::Hz && !State.rangingPatrol.flash && State.rangingPatrol.fight.active();++T)State.step();
            if(!State.rangingPatrol.relieved)return false;
        } else State.step(rev::relief::eta(State.courier)*3/5);
    } else return false;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

// Four consecutive captures in the same live chapter. Every transition
// uses a field order, including the ride out, the return and the spending.
bool ARevolutionaryController::SetupHomeFront(int32 Index)
{
    using Care=rev::aftercare::Phase;
    State.paused=false;
    bRangerView=bScoutMap=bHomeView=bWatchAim=false;
    if(Index==0) {
        if(!SetupRiders(0) || !SetupRiders(1) || !SetupRiders(2) ||
           !State.answerRider(rev::relief::Choice::Lead))return false;
        bRangerView=false;
        State.step(14*rev::Hz);
        if(State.courier.result!=rev::relief::Result::Led || !State.supportVolley())return false;
        for(int32 T=0;T<30*rev::Hz && !State.cacheWindow;++T)State.step();
        if(!State.cacheWindow || !State.nearStores())return false;
        FrameClearing();
    } else if(Index==1) {
        if(!State.takeChest(true))return false;
        State.step(8*rev::Hz+rev::Hz/5);
        const auto& Stand=State.counterattack;
        for(int32 T=0;T<rev::counter::Last && Stand.active() && Stand.fight.volleyReload;++T)State.step();
        if(!State.standVolley())return false;
        const auto* Target=State.roadTarget();
        if(!Target || !State.standShot(Target->pos,-1.6))return false;
        State.step();
        const auto* Enemy=State.roadTarget();
        if(!Enemy)return false;
        const auto At=State.scoutPosition();
        Yaw=FMath::RadiansToDegrees(std::atan2(Enemy->pos.y-At.y,Enemy->pos.x-At.x));
        Pitch=-1.6;
    } else if(Index==2) {
        for(int32 T=0;T<rev::counter::Last && State.counterattack.active();++T) {
            State.step();
            if(State.counterattack.active() && !State.counterattack.fight.volleyReload && !State.standVolley())return false;
        }
        if(State.chests!=2 || !State.chestBearer(0) || !State.chestBearer(1))return false;
        State.followTrail(true);
        for(int32 T=0;T<65*rev::Hz && State.leg;++T)State.step();
        State.step(2*rev::Hz);
        if(State.leg || !State.endRaid() || !State.control(0) || (State.onWatch && !State.switchWatch()))return false;
        for(int32 T=0;T<36*rev::Hz && State.sickroom.phase!=Care::Request;++T)State.step();
        if(!State.homeReady() || State.depotChests()!=2 || State.sickroom.phase!=Care::Request)return false;
        bHomeView=true;
    } else if(Index==3) {
        if(!State.spendChest(true) || !State.spendChest(false) ||
           !rev::aftercare::answer(State.sickroom,State,rev::aftercare::Choice::Treat))return false;
        State.step(rev::aftercare::RecoveryTime);
        if(!State.clinicBuilt || State.depotChests() || State.sickroom.phase!=Care::Resolved)return false;
        bHomeView=true;
    } else return false;
    State.paused=true;
    LastView=State.officer;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::SetupBirch(int32 Index)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("HomeFront")))return SetupHomeFront(Index);
    if(FParse::Param(FCommandLine::Get(),TEXT("Riders")))return SetupRiders(Index);
    auto& UI=Desk->SmokeDesk();
    if(FParse::Param(FCommandLine::Get(),TEXT("RoadContact"))) {
        // Run both encounters in one chapter. Only the camera is staged.
        if(Index==0) {
            if(UI.atTitle() && !UI.key(State,"P"))return false;
            FocusWatch();
            OpenScoutRoll();
            if(!bSelectParty)return false;
            bSelectParty=false;
            if(!State.leaveBrook(Muster,FParse::Param(FCommandLine::Get(),TEXT("WestHollow"))) ||
               !BirchApproach(State) || !BirchOpenFire(State) || !BirchTow(State))return false;
            const auto* Enemy=State.roadTarget();
            if(!Enemy)return false;
            const auto At=State.scoutPosition();
            Yaw=FMath::RadiansToDegrees(std::atan2(Enemy->pos.y-At.y,Enemy->pos.x-At.x));
            Pitch=-1.6;bWatchAim=false;bScoutMap=false;
        } else if(Index==1) {
            State.step(2);
            const auto* Enemy=State.roadTarget();
            if(!Enemy)return false;
            const auto At=State.scoutPosition();
            Focus={(At.x+Enemy->pos.x)*.5,(At.y+Enemy->pos.y)*.5};
            Height=14.2;Obliquity=1.29;Orbit=1.;HomeViewZ=.85;
            bScoutMap=true;
        } else if(Index==2) {
            if(!BirchHome(State) || !State.control(0) || !rev::homefront::answer(State,State.sorties,1) ||
                !State.signSawyer())return false;
            rev::scouting::State Roster;
            if(!rev::scouting::prepare(Roster,State) || !State.leaveBrook(Roster,State.westTrail))return false;
            State.followTrail(false);
            State.step(rev::sawyer::First+1);
            if(!State.aiding() || !State.detachment.flash)return false;
            bScoutMap=true;Focus=rev::sawyer::ForkCentre;Focus.y+=2.2;Height=13.7;Obliquity=1.18;Orbit=-5.;HomeViewZ=.82;
        } else if(Index==3) {
            if(!State.supportVolley())return false;
            State.step(2);
            const auto* Enemy=State.roadTarget();
            if(!Enemy)return false;
            const auto At=State.scoutPosition();
            Yaw=FMath::RadiansToDegrees(std::atan2(Enemy->pos.y-At.y,Enemy->pos.x-At.x));
            Pitch=-2.;bScoutMap=false;
        } else return false;
        LastView=State.officer;
        Desk->UpdateDesk(*this,State,false);
        return true;
    }
    if(Index==0)
    {
        if(UI.atTitle() && !UI.key(State,"P"))return false;
        if(!State.onWatch || !State.officer || UI.holdsClock())return false;
        FocusWatch();
        OpenScoutRoll();
        if(!bSelectParty)return false;
        bSelectParty=false;
        if(!State.leaveBrook(Muster,FParse::Param(FCommandLine::Get(),TEXT("WestHollow"))) || !BirchApproach(State))return false;
        const auto Here=State.scoutPosition();
        const auto Target=State.op.fight.enemies[1].pos;
        const double DX=Target.x-Here.x,DY=Target.y-Here.y;
        Yaw=std::atan2(DY,DX)*57.29577951308232;
        Pitch=std::atan2(-.39,std::hypot(DX,DY))*57.29577951308232;
        bWatchAim=true;
        bScoutMap=false;
    }
    else if(Index==1)
    {
        if(!BirchOpenFire(State))return false;
        bWatchAim=false;
        bScoutMap=true;
        Focus={State.westTrail?-20.:-2.,-32.};Height=14.5;Obliquity=1.18;Orbit=-8.;HomeViewZ=.85;
    }
    else if(Index==2)
    {
        if(!BirchTow(State))return false;
        bScoutMap=true;
        Focus=State.tow;
        Focus.y+=1.2;
        Height=9.5;Obliquity=1.16;Orbit=-24.;HomeViewZ=.95;
    }
    else if(Index==3)
    {
        if(!BirchHome(State) || !State.control(0))return false;
        if(State.westTrail && FParse::Param(FCommandLine::Get(),TEXT("ReviewOrders"))) {
            if(!rev::homefront::answer(State,State.sorties,1) || !State.sawyerReady())return false;
            bReviewSawyer=true;
        }
        bScoutMap=false;
        Focus={-5.,-3.};Height=12.2;Obliquity=.98;Orbit=6.;HomeViewZ=1.2;
    }
    else return false;
    LastView=State.officer;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckBirch(int32 Index)
{
    if(FParse::Param(FCommandLine::Get(),TEXT("HomeFront"))) {
        rev::Story Copy;
        const auto& Stand=State.counterattack;
        const bool Field=Index<2;
        bool Good=State.paused && !bRangerView && bHomeView==!Field && State.party.active==Field &&
            bScoutMap==(Index==0) && State.onWatch==Field && State.cacheVisible()==!CachePieces.IsEmpty() &&
            State.clinicBuilt==!ClinicPieces.IsEmpty() && Copy.load(State.save()) && Copy.save()==State.save();
        if(Index==0)Good=Good && State.cacheWindow && State.nearStores();
        if(Index==1)Good=Good && Stand.active() && Stand.alliedShots==3 && Stand.fight.volleyFlash &&
            Stand.fight.flash && Desk->HasPowder() && !WatchFire.IsEmpty() && WatchFire[0]->IsVisible();
        if(Index==2)Good=Good && State.depotChests()==2 && State.sickroom.phase==rev::aftercare::Phase::Request;
        if(Index==3)Good=Good && State.clinicBuilt && !State.depotChests() &&
            State.sickroom.phase==rev::aftercare::Phase::Resolved;
        UE_LOG(LogTemp,Display,TEXT("RV_BIRCH view=%d home=1 cache=%d volley=%d chests=%d patient=%d clinic=%d ok=%d"),
            Index,State.cacheWindow,Stand.fight.volleyShots,State.depotChests(),State.sickroom.patient,
            int32(State.clinicBuilt),int32(Good));
        return Good;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("Riders"))) {
        rev::Story Copy;
        const bool Good=bRangerView && State.hasRangers() && !State.party.active && !State.onWatch &&
            !Desk->HoldsClock() && Copy.load(State.save()) && Copy.save()==State.save();
        UE_LOG(LogTemp,Display,TEXT("RV_BIRCH view=%d patrol=%d rider=%d phase=%d ok=%d"),Index,
            int32(State.rangingPatrol.phase),State.courier.rider,int32(State.courier.phase),int32(Good));
        return Good;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("RoadContact"))) {
        rev::Story Restored;
        const bool Passed=State.party.active && State.onWatch && State.officer && !Desk->HoldsClock() &&
            Restored.load(State.save()) && Restored.save()==State.save() &&
            (Index<=1?(State.pursuit.active() && rev::spoils::hauling(State.loot) && PrizeCart && PrizeCart->IsVisible()):
             (State.aiding() && State.detachment.kills==2 && State.detachment.helped==(Index==2?0:2)));
        UE_LOG(LogTemp,Display,TEXT("RV_BIRCH view=%d hunters=%d independent=%d helped=%d ok=%d"),Index,
            rev::skirmish::left(State.pursuit.fight),State.detachment.kills,State.detachment.helped,int32(Passed));
        return Passed;
    }
    const auto& Fight=State.op.fight;
    bool Ok=Index>=0 && Index<4 && State.onWatch && !Desk->HoldsClock() && !State.save().empty();
    if(Index<3)Ok=Ok && State.party.active && State.officer && PrizeCart && PrizeCart->IsVisible() &&
        !RoadProps.IsEmpty() && RoadProps[0]->IsVisible();
    if(Index==0)Ok=Ok && State.party.hidden && !State.op.revealed && bWatchAim && !bScoutMap &&
        rev::skirmish::sight(Fight,State.scoutPosition(),WatchAim(),Pitch)==&Fight.enemies[1];
    if(Index==1)Ok=Ok && bScoutMap && State.op.revealed && Fight.volleyFlash && Fight.reload && Fight.hits==1;
    if(Index==2)Ok=Ok && bScoutMap && State.op.captured() && rev::spoils::hauling(State.loot) &&
        State.tow.y< -22. && rev::inventory::nearby(State.tow,State.scoutPosition(),4.);
    if(Index==3)Ok=Ok && !State.party.active && State.loot.delivered && State.loot.lodge &&
        !LodgeProps.IsEmpty() && LodgeProps[0]->IsVisible() && State.homecoming>0;
    UE_LOG(LogTemp,Display,TEXT("RV_BIRCH view=%d tick=%d officer=%d guards=%d volley=%d hauling=%d lodge=%d ok=%d"),
        Index,State.ticks,State.officer,rev::skirmish::left(Fight),Fight.volleyShots,
        int32(rev::spoils::hauling(State.loot)),int32(State.loot.lodge),int32(Ok));
    return Ok;
}
