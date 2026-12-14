#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/PromiseSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

bool ARevolutionaryController::TestPromise()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("PromiseSave="),TestId);
    if(!Writing && !FParse::Value(FCommandLine::Get(),TEXT("PromiseRestore="),TestId))return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if(Ok) {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevPromise_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::visit::writePromise(Journal,State,UI)):rev::desk::visit::readPromise(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_PROMISE_%s_%s tick=%d y=%.2f choice=%d unloaded=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.y,
        State.ridgeBook.choice,int32(State.ridgeBook.unloaded));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Promise journal"));
    return true;
}

bool ARevolutionaryController::SetupPromise(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if(!Index){
        if(!rev::desk::visit::approach(State,UI))return false;
        TrackCompany();
        Height=7.;Orbit=-151.;Obliquity=1.31;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }else if(Index==1){
        if(!rev::desk::visit::arrive(State,UI) || !rev::desk::visit::offer(State,UI))return false;
        Focus=State.band;
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    }else if(Index==2){
        if(!rev::desk::visit::refuse(State,UI))return false;
    }else if(!rev::desk::visit::sign(State,UI))return false;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckPromise(int32 Index)
{
    const auto& Note=State.promise;
    const auto* Sponsor=State.find(1);
    bool Ok=Sponsor && State.ridgeBook.unloaded && !State.ridgeClosed && !State.save().empty();
    if(!Index)Ok=Ok && !Note.active() && bFollowCompany && !Desk->HoldsClock();
    else Ok=Ok && Note.active() && State.ridgeArrived() && Desk->HoldsClock() && Note.attempts==Index-1;
    if(Index==3)Ok=Ok && Note.supportAward==4 && Sponsor->loyalty==81;
    UE_LOG(LogTemp,Display,TEXT("RV_PROMISE view=%d tick=%d attempts=%d support=%d trades=%d loyalty=%d ok=%d"),
        Index,State.ticks,Note.attempts,State.support,State.ridgeBook.trades,Sponsor?Sponsor->loyalty:0,int32(Ok));
    return Ok;
}
