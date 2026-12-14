#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/RidgeSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

void ARevolutionaryController::DrawRidge()
{
    if(State.ridgeClosed && RidgeDebris.IsEmpty()) {
        FRandomStream River(17750504);
        for(int32 N=0;N<46;++N) {
            const double X=170.5+(N%12)*1.38+River.FRandRange(-.24f,.24f);
            const double Y=69.6+(N/12)*.96+River.FRandRange(-.33f,.33f);
            const double Z=rev::ridge::height({X,Y});
            const double Size=.48+.49*River.FRand();
            auto* Rock=Piece(TEXT("Sphere"),{X,Y},Z-.08,{2.3*Size,1.95*Size,Size},N%2?0x584737:0x735d43,
                             River.FRandRange(-27.f,27.f));
            RidgeDebris.Add(Rock);
        }
        for(int32 N=0;N<7;++N) {
            const rev::Point Log{172.+2.*N,71.+std::sin(N*5.)};
            RidgeDebris.Add(Piece(TEXT("Cube"),Log,rev::ridge::height(Log)+.46,
                {3.2,.27,.22},0x563a24,N*23.-61.));
        }
    }
    if(!RidgeDebris.IsEmpty() && RidgeDebris[0]->IsVisible()!=State.ridgeClosed)
        for(auto& Part:RidgeDebris)Part->SetVisibility(State.ridgeClosed);
}

void ARevolutionaryController::WatchRidge()
{
    FollowTeam(false);
    bFollowWorker=false;
    bPatrolCamera=false;
    WatchedCivilian=0;
    bWatchRidge=true;
    Height=9.2;Orbit=-13.;Obliquity=1.22;
}

bool ARevolutionaryController::TestRidge()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("RidgeSave="),TestId);
    if(!Writing && !FParse::Value(FCommandLine::Get(),TEXT("RidgeRestore="),TestId))return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if(Ok) {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevRidge_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::north::writeRidge(Journal,State,UI)):rev::desk::north::readRidge(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_RIDGE_%s_%s tick=%d y=%.2f choice=%d unloaded=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.y,
        State.ridgeBook.choice,int32(State.ridgeBook.unloaded));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Ridge journal"));
    return true;
}

bool ARevolutionaryController::SetupRidge(int32 Index)
{
    using namespace rev::desk::north;
    auto& UI=Desk->SmokeDesk();
    if(!Index) {
        if(!rev::desk::north::start(State,UI) || !climb(State))return false;
        TrackCompany();
        Height=8.7;Orbit=-150.;Obliquity=1.48;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    } else if(Index==1) {
        if(!meet(State,UI))return false;
        Focus=State.band;
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    } else if(Index==2) {
        if(!watch(State,UI))return false;
        State.step(rev::orchardeconomy::Journey+2*rev::Hz);
        WatchRidge();
        Desk->SetVisibility(ESlateVisibility::Hidden);
    } else {
        if(!mend(State))return false;
        State.step(rev::orchardeconomy::Journey);
        FollowTeam(false);
        Focus={177.,146.};Height=24.;Orbit=-148.;Obliquity=.84;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckRidge(int32 Index)
{
    const auto& Book=State.ridgeBook;
    int32 Residents=0;
    for(const auto& Person:rev::orchardeconomy::People) {
        rev::Point At;
        if(VillageCast->FindMember(10000+Person.id,At))++Residents;
    }
    const bool Obstructed=!RidgeDebris.IsEmpty() && RidgeDebris[0]->IsVisible();
    bool Ok=Residents==4 && State.count()==24 && !State.save().empty() && State.ridgeClosed==Obstructed;
    if(Index==0)Ok=Ok && !State.ridgeClosed && State.ridgeTick>0 && !Book.visited && bFollowCompany;
    if(Index==1)Ok=Ok && Book.visited && !Book.choice && State.ridgeClosed && Desk->HoldsClock();
    if(Index==2)Ok=Ok && Book.choice==2 && State.ridgeClosed && bWatchRidge &&
        Book.repair>=rev::orchardeconomy::Journey && Book.repair<rev::orchardeconomy::OpenAt;
    if(Index==3)Ok=Ok && !State.ridgeClosed && State.ridgeArrived() && Book.choice==2 &&
        Book.repair==rev::orchardeconomy::Duration;
    UE_LOG(LogTemp,Display,TEXT("RV_RIDGE view=%d tick=%d closed=%d crew=%d choice=%d people=%d y=%.2f ok=%d"),
        Index,State.ticks,int32(State.ridgeClosed),Book.repair,Book.choice,Residents,State.band.y,int32(Ok));
    return Ok;
}
