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
    // Follow the same officer movement and collision checks as a held key.
    bool PatrolWalk(rev::Story& Chapter,rev::Point Stride,int32 Ticks)
    {
        for(int32 I=0;I<Ticks;++I)
        {
            if(!Chapter.walk(Stride))return false;
            Chapter.step();
        }
        return true;
    }

    bool PatrolShot(rev::Story& Chapter)
    {
        auto& Fight=Chapter.patrol;
        const int32 Before=Chapter.pack.ammunition;
        if(!rev::skirmish::fire(Fight,Chapter,Fight.enemies[0].pos) ||
           !rev::skirmish::reload(Fight,Chapter))return false;
        Chapter.step(7);
        return Fight.active() && Fight.hits==1 && Fight.reload==rev::skirmish::Reload-7 &&
               Chapter.pack.ammunition==Before-1;
    }
}

bool ARevolutionaryController::TestPatrol()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("PatrolSave="),TestId);
    if(!Writing && !FParse::Value(FCommandLine::Get(),TEXT("PatrolRestore="),TestId))return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if(Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevPatrol_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        if(Writing)
        {
            Ok=Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
               SetupPatrol(0) && SetupPatrol(1) && SetupPatrol(2) &&
               Journal.save(State)==Result::Saved && PatrolShot(State) && Journal.save(State)==Result::Saved;
        }
        else
        {
            // Replay the shot from the earlier generation. Compare the entire
            // chapter again after the volley, reload and next workshop shift.
            rev::Story Prior;
            Ok=Journal.restore(Prior,true)==Result::Previous && Journal.restore(State)==Result::Loaded &&
               State.onWatch && State.patrol.active() && State.scouts.guide && State.works.sites.size()==3 &&
               PatrolShot(Prior) && Prior.save()==State.save() &&
               rev::skirmish::volley(Prior.patrol,Prior) && rev::skirmish::volley(State.patrol,State);
            if(Ok)
            {
                State.step(rev::skirmish::Reload);
                for(int32 Tick=0;Tick<rev::skirmish::Reload;++Tick)Prior.step();
                Ok=State.patrol.loaded && State.patrol.volleyShots>0 &&
                   !State.save().empty() && State.save()==Prior.save();
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_PATROL_%s_%s tick=%d officer=%d hits=%d reload=%d volley=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.officer,
        State.patrol.hits,State.patrol.reload,State.patrol.volleyShots);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Long Watch journal"));
    return true;
}

bool ARevolutionaryController::SetupPatrol(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if(Index==0)
    {
        if(UI.atTitle() && !UI.key(State,"P"))return false;
        if(!State.onWatch || !State.officer || UI.holdsClock())return false;
        FocusWatch();
        // Step out of the first rank. Frame the sergeant beside the letter.
        if(!PatrolWalk(State,{.17,0},6) || !PatrolWalk(State,{0,.17},15))return false;
        WatchLine=rev::trail::interact(State.scouts,State,State.watchPhase(),true);
        WatchSpeaker=State.scouts.guide;
        WatchUntil=State.ticks+6*rev::Hz;
        if(!WatchSpeaker || WatchLine.empty())return false;
        Yaw=-97.;Pitch=-8.;
    }
    else if(Index==1)
    {
        WatchUntil=0;
        if(!State.control(0) || !State.order({28.5,0}))return false;
        using Work=rev::frontier::Kind;
        const rev::frontier::Site Plans[]={{Work::Rail,{32,0},0},{Work::Lookout,{26,-6},0},{Work::Workshop,{26,6},0}};
        for(const auto& Plot:Plans)
        {
            if(!rev::frontier::build(State.works,State,Plot))return false;
            State.step(State.works.remaining);
            if(State.works.remaining)return false;
        }
        Focus={27.4,0};Height=15.2;Obliquity=.88;Orbit=-36.;HomeViewZ=.72;
    }
    else if(Index==2)
    {
        if(!State.watchOfficer(rev::Role::Lieutenant) || !PatrolWalk(State,{.17,0},6) ||
           !PatrolWalk(State,{0,.175},12) || !rev::skirmish::start(State.patrol,State))return false;
        State.step(18*rev::Hz);
        const auto* Officer=State.find(State.officer);
        if(!Officer || !State.patrol.active())return false;
        const auto Target=State.patrol.enemies[0].pos;
        const double DX=Target.x-Officer->pos.x,DY=Target.y-Officer->pos.y;
        Yaw=std::atan2(DY,DX)*57.29577951308232;
        Pitch=std::atan2(-.39,std::hypot(DX,DY))*57.29577951308232;
        bWatchAim=true;
    }
    else if(Index==3)
    {
        if(!State.control(0) || !rev::skirmish::volley(State.patrol,State))return false;
        bWatchAim=false;
        Focus={35.4,0};Height=10.4;Obliquity=1.46;Orbit=9.;HomeViewZ=.85;
    }
    else return false;
    LastView=State.officer;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckPatrol(int32 Index)
{
    const auto& Fight=State.patrol;
    const auto* Officer=State.find(State.officer);
    bool Ok=State.onWatch && !Desk->HoldsClock() && !State.save().empty() &&
            !TrailProps.IsEmpty() && TrailProps[0]->IsVisible();
    if(Index==0)Ok=Ok && Officer && WatchSpeaker && State.find(WatchSpeaker) &&
        WatchLine.find(State.find(WatchSpeaker)->name)!=std::string::npos &&
        rev::inventory::nearby(Officer->pos,rev::trail::Sites[0].pos);
    if(Index>=1)Ok=Ok && State.works.sites.size()==3 && !State.works.remaining &&
        rev::frontier::lookout(State.works) && rev::frontier::cover(State.works,State.band) &&
        !WatchWorks.IsEmpty() && WatchWorks[0]->IsVisible();
    if(Index==1)Ok=Ok && !Officer && !Fight.active();
    if(Index==2)Ok=Ok && Officer && Fight.active() && bWatchAim &&
        rev::skirmish::sight(Fight,Officer->pos,WatchAim(),Pitch)==&Fight.enemies[0];
    if(Index==3)Ok=Ok && !Officer && Fight.active() && Fight.volleyShots>0 && Fight.volleyFlash>0;
    UE_LOG(LogTemp,Display,TEXT("RV_PATROL view=%d tick=%d officer=%d works=%d advancing=%d shots=%d ok=%d"),
        Index,State.ticks,State.officer,int32(State.works.sites.size()),rev::skirmish::left(Fight),
        Fight.volleyShots,int32(Ok));
    return Ok;
}
