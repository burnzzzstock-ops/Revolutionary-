#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/HarvestSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

bool ARevolutionaryController::TestHarvest()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("HarvestSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("HarvestRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevHarvest_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeHarvest(Journal,State,UI)):rev::desk::readHarvest(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_HARVEST_%s_%s tick=%d x=%.2f cargo=%d trades=%d returns=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.x,
        int32(State.millBook.carrying()),State.millBook.trades,State.millBook.returns);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Harvest journal"));
    return true;
}

void ARevolutionaryController::ViewFarm(bool WithBook)
{
    FollowTeam(false);
    bFollowWorker=false;
    bPatrolCamera=false;
    WatchedCivilian=0;
    const double X=State.farm.active()?double(State.farm.site):215.+Desk->SmokeDesk().farmSite;
    Focus={X+(WithBook?4.9:1.65),-9.};
    Height=WithBook?14.3:11.3;
    Orbit=WithBook?0.:-13.;
    Obliquity=.91;
    HomeViewZ=.8;
}

bool ARevolutionaryController::SetupHarvest(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if(Index==0) {
        if(!rev::desk::surveyFarm(State,UI))return false;
        ViewFarm(true);
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    } else if(Index==1) {
        if(!rev::desk::startFarm(State,UI))return false;
        State.step(rev::regionalfarm::plan(State.farm.site).deliveryTicks+37*rev::Hz);
        Desk->SetVisibility(ESlateVisibility::Hidden);
        ViewFarm(false);
    } else if(Index==2) {
        if(!rev::desk::plantFarm(State,UI) || !rev::desk::toAugust(State,UI) || !UI.key(State,"F"))return false;
        State.step(16*rev::Hz);
        ViewFarm(false);
        Focus={216.8,-7.85};Height=7.4;Orbit=19.;Obliquity=1.3;
    } else {
        if(!UI.key(State,"9") || !rev::desk::dispatchHarvest(State,UI))return false;
        ViewFarm(false);
        Focus={221.8,-6.};Height=7.8;Orbit=-34.;Obliquity=1.15;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckHarvest(int32 Index)
{
    const auto& Plot=State.farm;
    int32 Greens=0,Visible=0;
    for(const auto& Part:FarmPieces)if(Part && Part->IsVisible()) {
        ++Visible;
        if(Part->ComponentHasTag(TEXT("SeasonCrop")))++Greens;
    }
    bool Ok=bMillVisible && Visible>0 && State.validFarm() && !State.save().empty() &&
        State.count()==18 && State.warActive() && State.war.month==Plot.month;
    if(Index==0)Ok=Ok && !Plot.active() && Desk->HoldsClock() && Desk->SmokeDesk().farmSite==1;
    if(Index>0) {
        Ok=Ok && Plot.site==216 && !Desk->HoldsClock();
        rev::Point At;
        for(const auto& Resident:rev::milltrade::Residents)
            Ok=Ok && VillageCast->FindMember(10000+Resident.id,At);
    }
    if(Index==1)Ok=Ok && Plot.stage==1 && Plot.crew==2;
    if(Index==2)Ok=Ok && Plot.stage==2 && Plot.crew==3 && Plot.growth==6 && Greens>0;
    if(Index==3)Ok=Ok && Plot.cart>0 && Plot.transit==12 && Plot.bin==24 &&
        !Greens && Plot.produced==36 && FarmPieces[0]->IsVisible();
    UE_LOG(LogTemp,Display,TEXT("RV_HARVEST view=%d tick=%d pieces=%d crops=%d stage=%d month=%d hands=%d yield=%d bin=%d cart=%d ok=%d"),
        Index,State.ticks,Visible,Greens,Plot.stage,Plot.month,Plot.crew,Plot.produced,Plot.bin,Plot.transit,int32(Ok));
    return Ok;
}
