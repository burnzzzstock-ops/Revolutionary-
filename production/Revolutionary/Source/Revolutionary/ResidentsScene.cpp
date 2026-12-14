#include "RevolutionaryMode.h"
#include "Camera/CameraActor.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/TradesSmoke.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"

bool ARevolutionaryController::OpenHouseAt(FVector Origin,FVector Direction)
{
    // Decorative meshes have no collision. Pick the nearest intersected house
    // volume, including the doorstep, instead of clicking through a sloped roof.
    if (Direction.Z>=-.001 || State.officer || State.occupied() || Desk->HoldsClock()) return false;
    Origin*=.01;
    double Best=-Origin.Z/Direction.Z;
    int32 Hit=-1;
    for (int32 I=6;I<int32(State.buildings.size());++I)
    {
        const auto& Lot=State.buildings[I];
        if (Lot.kind!=rev::Kind::House || State.household(I).empty()) continue;
        const double Side=rev::home::side(Lot.pos);
        const FVector Center(Lot.pos.x,Lot.pos.y-Side*.36,2.95);
        const FVector Extent(4.,3.45,2.95);
        double Near=0.,Far=Best;
        for (int Axis=0;Axis<3;++Axis)
        {
            const double Gap=Center[Axis]-Origin[Axis],Ray=Direction[Axis];
            if (FMath::Abs(Ray)<1.e-9)
            {
                if (FMath::Abs(Gap)>Extent[Axis]) { Far=-1.; break; }
                continue;
            }
            const double First=(Gap-Extent[Axis])/Ray,Last=(Gap+Extent[Axis])/Ray;
            Near=FMath::Max(Near,FMath::Min(First,Last));
            Far=FMath::Min(Far,FMath::Max(First,Last));
        }
        if (Near<Far) { Best=Near; Hit=I; }
    }
    if (Hit<0 || !Desk->SmokeDesk().openResidents(State,Hit)) return false;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::FollowResident(int32 Civilian)
{
    if (State.officer || State.occupied() || !State.resident(Civilian)) return false;
    DrawVillage();
    rev::Point At{};
    if (!VillageCast->FindCivilian(Civilian,At)) return false;
    FollowTeam(false);
    bPatrolCamera=false;
    WatchedCivilian=Civilian;
    bFollowWorker=true;
    Focus=At;
    Height=6.7; HomeViewZ=.68; Obliquity=1.43;
    Orbit=At.y<0?-14.:166.;
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::TestResidents()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("ResidentsSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("ResidentsRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevNeighbors_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeResidents(Journal,State,Desk->SmokeDesk())):rev::desk::readResidents(Journal,State);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_RESIDENTS_%s_%s civilian=%d members=%d hands=%d farm=%d tick=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),
        State.buildings.size()>6?rev::desk::neighbor(State):0,State.count(),State.workers(),State.handsAt(0),State.ticks);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Resident journal test"));
    return true;
}

bool ARevolutionaryController::SetupResidents(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if (Index==0)
    {
        if (!rev::desk::moveIn(State,UI)) return false;
        const auto At=State.buildings.back().pos;
        Focus=rev::home::entrance(At);
        Focus.y-=rev::home::side(At)*.79;
        HomeViewZ=1.37; Height=3.32; Obliquity=2.32;
        Orbit=At.y<0?-10.:170.;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }
    else if (Index==1)
    {
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
        const auto At=State.buildings.back().pos;
        const FVector Origin=ViewCamera->GetActorLocation();
        const FVector Ray=(FVector(At.x,At.y,2.)*100.-Origin).GetSafeNormal();
        if (!OpenHouseAt(Origin,Ray)) return false;
    }
    else if (Index==2)
    {
        if (!rev::desk::sendToWork(State,UI) || !FollowResident(rev::desk::neighbor(State))) return false;
    }
    else
    {
        const auto Saved=State.save();
        rev::Story Loaded;
        if (!Loaded.load(Saved) || Loaded.save()!=Saved) return false;
        State=Loaded;
        if (!rev::desk::joinRoll(State,UI)) return false;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckResidentsFrame(int32 Index)
{
    const int Id=rev::desk::neighbor(State);
    const auto* Person=State.resident(Id);
    const int Member=Person?Person->member:0;
    const bool Book=Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Residents;
    rev::Point At{};
    const bool Civilian=VillageCast->FindCivilian(Id,At);
    bool Ok=Person && Book==(Index==1 || Index==3) && Civilian==(Index!=3);
    if (!Index)
        for (int Hand:State.household(6)) Ok=Ok && VillageCast->FindCivilian(Hand,At);
    if (Index==2) Ok=Ok && WatchedCivilian==Id && bWorkerVisible && bFollowWorker && State.workerLot(Id)==0;
    if (Index==3) Ok=Ok && Member && State.find(Member) && State.find(Member)->name==State.civilianName(Id);
    UE_LOG(LogTemp,Display,TEXT("RV_RESIDENTS view=%d id=%d member=%d tick=%d tag=%d farm=%d hands=%d ok=%d"),
        Index,Id,Member,State.ticks,int(bWorkerVisible),State.handsAt(0),State.workers(),int(Ok));
    return Ok;
}

// Also available with the HUD hidden. Keep the camera at a human scale,
// looking from the open side of the workplace, with room for both hands.
void ARevolutionaryController::FrameCraft()
{
    if (!bFollowWorker || !WatchedCivilian) return;
    const int32 Job=State.workerLot(WatchedCivilian);
    const auto Site=Job>=0?State.buildings[Job].pos:Focus;
    const bool Grain=Job>=0 && State.buildings[Job].kind==rev::Kind::Farm && Site.x< -21.;
    HomeViewZ=.98;
    Height=1.35;
    Obliquity=3.18;
    const bool East=Focus.x>Site.x;
    const bool Gable=FMath::Abs(Focus.x-Site.x)>3.6 && FMath::Abs(Focus.y-Site.y)<3.55;
    Orbit=Grain?46.:Gable?(East?-1.:1.)*(Site.y>0?115.:61.):
        (Site.y>0?(East?-148.:148.):(East?-30.:30.));
}

bool ARevolutionaryController::SetupTrade(int32 Index)
{
    if(!rev::desk::visitTrade(State,Desk->SmokeDesk(),Index))return false;
    if(Index>0)
    {
        if(!FollowResident(rev::desk::neighbor(State)))return false;
        FrameCraft();
        bCleanView=true;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CaptureTrade(int32 Index)
{
    const int Id=rev::desk::neighbor(State);
    const int Lot=State.workerLot(Id);
    if (Lot!=(Index<2?0:Index))
    {
        FinishVillageFrame(41,TEXT("Wrong workplace.")); return false;
    }
    bool Active=false;
    std::vector<rev::cast::Figure> Scene;
    rev::cast::project(State,Scene,State.occupied(),State.householdWork());
    for(const auto& Hand:Scene)
        if (Hand.key==rev::cast::CivilBase+Id && Hand.lot==Lot && Hand.task.active())
        {
            Active=Hand.task.job==State.buildings[Lot].kind && Hand.onStation &&
                Hand.task.weight>.8 && Hand.task.phase>.25 && Hand.task.phase<.65;
        }
    // Wait through the breather and take the frame during an actual stroke.
    if (Index && !Active && FPlatformTime::Seconds()-SampleStarted<12.)return false;
    rev::Point At{};
    const bool Ok=VillageCast->FindCivilian(Id,At) && (Index?
        Active && bCleanView && bFollowWorker && WatchedCivilian==Id && State.residentWorking(Id):
        Desk->HoldsClock() && !Active && State.enRouteAt(Lot)==1);
    UE_LOG(LogTemp,Display,TEXT("RV_TRADE view=%d id=%d lot=%d assigned=%d present=%d road=%d active=%d tick=%d ok=%d"),
        Index,Id,Lot,State.handsAt(Lot),State.presentAt(Lot),State.enRouteAt(Lot),int(Active),State.ticks,int(Ok));
    if(!Ok)FinishVillageFrame(42,TEXT("Worker, arrival or pose missing."));
    return Ok;
}
