#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/WinterSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

bool ARevolutionaryController::TestWinter()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("WinterSave="),TestId);
    if(!Writing && !FParse::Value(FCommandLine::Get(),TEXT("WinterRestore="),TestId))return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if(Ok) {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevWinter_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::wintertest::writeWinter(Journal,State,UI)):rev::desk::wintertest::readWinter(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_WINTER_%s_%s tick=%d y=%.2f choice=%d unloaded=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.y,
        State.ridgeBook.choice,int32(State.ridgeBook.unloaded));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Winter journal"));
    return true;
}


bool ARevolutionaryController::SetupWinter(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if(!Index) {
        if(!rev::desk::wintertest::harvest(State,UI))return false;
        ViewFarm(true);
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    }else if(Index==1){
        if(!UI.key(State,"1") || !UI.key(State,"Esc") || !UI.key(State,"2") ||
           !rev::desk::watchThomas(State,UI) ||
           !rev::desk::reachShipment(State,rev::harvestcontract::Target::Home,28))return false;
        FollowFreight();
        Height=4.3;Orbit=18.;Obliquity=1.56;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }else if(Index==2){
        for(int32 I=0;I<40*rev::Hz && State.winterShare.missed<0;++I)State.step();
        if(!rev::desk::wintertest::agenda(State,UI))return false;
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    }else{
        if(!UI.key(State,"1") || !rev::desk::watchThomas(State,UI))return false;
        for(int32 I=0;I<600*rev::Hz && !State.winterShare.finish;++I)State.step();
        if(!rev::desk::wintertest::agenda(State,UI))return false;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}
bool ARevolutionaryController::CheckWinter(int32 Index)
{
    const auto& ShareState=State.winterShare;
    const auto* Witness=State.find(1);
    const int32 Loyalty=Witness?Witness->loyalty:-1;
    const bool Visible=!FreightPieces.IsEmpty() && FreightPieces[0]->IsVisible();
    bool Ok=State.validOrders() && !State.save().empty() && State.farm.produced==36;
    if(!Index)Ok=Ok && Desk->HoldsClock() && !ShareState.active() && Loyalty==81;
    if(Index==1)Ok=Ok && !Desk->HoldsClock() && Visible && ShareState.active() && ShareState.missed<0;
    if(Index==2)Ok=Ok && Desk->HoldsClock() && ShareState.missed==3 && !ShareState.finish && Loyalty==75;
    if(Index==3)Ok=Ok && Desk->HoldsClock() && ShareState.finish==4 && Loyalty==78;
    UE_LOG(LogTemp,Display,TEXT("RV_WINTER view=%d tick=%d visible=%d loyalty=%d share=%d ok=%d"),
        Index,State.ticks,int32(Visible),Loyalty,State.millBook.donatedFood,int32(Ok));
    return Ok;
}
