#include "RevolutionaryMode.h"
#include "Camera/CameraActor.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/CallSmoke.h"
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

bool ARevolutionaryController::LocateResident(int32 Civilian,rev::Point& At) const
{
    // The register owns the link even if a save reuses a company slot.
    if (const auto* Resident=State.resident(Civilian); Resident && Resident->member)
    {
        const auto* Person=State.find(Resident->member);
        return Person && !Person->force && Person->health>0 &&
            VillageCast->FindMember(Resident->member,At);
    }
    return VillageCast->FindCivilian(Civilian,At);
}

bool ARevolutionaryController::FollowResident(int32 Civilian)
{
    if (State.officer || State.occupied() || !State.resident(Civilian)) return false;
    DrawVillage();
    rev::Point At{};
    if (!LocateResident(Civilian,At)) return false;
    FollowTeam(false);
    bPatrolCamera=false;
    WatchedCivilian=Civilian;
    bFollowWorker=true;
    Focus=At;
    Height=6.7; HomeViewZ=.68; Obliquity=1.43;
    Orbit=At.y<0?-14.:166.;
    if(State.resident(Civilian)->member)
    {
        Height=5.6; Obliquity=1.36; HomeViewZ=1.05;
        Orbit=At.y<State.band.y?-146.:-34.;
    }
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
    Orbit=Grain?(Site.y>0?142.:38.):Gable?(East?-1.:1.)*(Site.y>0?115.:61.):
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

void ARevolutionaryController::FramePortrait()
{
    // Aim below the eye line, giving the hands room during a forward lean.
    FrameCraft();
    HomeViewZ=1.22;
    Height=.69;
    Obliquity=3.85;
    const int32 Job=State.workerLot(WatchedCivilian);
    if (const auto* Person=State.resident(WatchedCivilian); Person && Person->member)
    {
        // Look across the outer file from its open side.
        HomeViewZ=1.46; Height=.52; Obliquity=3.32;
        // The boom extends along local +Y. Negative yaw puts the lens
        // in front of the east-facing column on either side of the road.
        Orbit=Focus.y<State.band.y?-149.:-31.;
    }
    else if (Job>=0 && State.buildings[Job].kind==rev::Kind::Farm)
        Orbit=State.buildings[Job].pos.y<0?-43.:137.;
}

bool ARevolutionaryController::TestCall()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("CallSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("CallRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevCall_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeCall(Journal,State,Desk->SmokeDesk())):rev::desk::readCall(Journal,State);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_CALL_%s_%s worker=%d relative=%d cover=%d phase=%d tick=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),
        State.care.worker,State.care.relative,State.care.cover,int(State.care.phase),State.ticks);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Family journey test"));
    return true;
}

bool ARevolutionaryController::SetupCall(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    using Phase=rev::care::Phase;
    if (!Index)
    {
        if (!rev::desk::callAtFarm(State,UI))return false;
        if (bPortraitFrames)
        {
            if (!UI.key(State,"F") || UI.takeFollowResident()!=State.care.worker ||
                !FollowResident(State.care.worker))return false;
            FramePortrait();
        }
    }
    else if (Index==1)
    {
        if (bPortraitFrames) { FrameCraft(); Orbit=-58.; }
        else
        {
            if (!rev::desk::grantCover(State,UI) || !FollowResident(State.care.worker))return false;
            HomeViewZ=1.04; Height=1.68; Obliquity=3.07; Orbit=-42.;
        }
    }
    else if (Index==2)
    {
        if (bPortraitFrames && (!UI.key(State,"U") || !rev::desk::grantCover(State,UI))) return false;
        if (!rev::desk::reachCare(State,Phase::AtHome) || !UI.key(State,"U") ||
            !UI.key(State,"G") || UI.takeFollowResident()!=State.care.cover ||
            !FollowResident(State.care.cover))return false;
        if (bPortraitFrames) { FramePortrait(); Orbit=24.; }
        else FrameCraft();
    }
    else
    {
        if (!rev::desk::reachCare(State,Phase::Complete) || !UI.key(State,"U") ||
            (bPortraitFrames && !UI.key(State,"I")))return false;
    }
    bCleanView=Index<3 && (Index>0 || bPortraitFrames);
    Desk->SetVisibility(bCleanView?ESlateVisibility::Hidden:ESlateVisibility::HitTestInvisible);
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CaptureCall(int32 Index)
{
    const auto& Request=State.care;
    using Phase=rev::care::Phase;
    const bool Portrait=bPortraitFrames && Index<2;
    const Phase Expected=Portrait || !Index?Phase::Requested:Index==1?Phase::WalkingHome:
        Index==2?Phase::AtHome:Phase::Complete;
    const int FocusId=Index==2?Request.cover:Request.worker;
    rev::Point Here{};
    const bool Worker=VillageCast->FindCivilian(FocusId,Here) &&
        VillageCast->CheckPortrait(rev::cast::CivilBase+FocusId,FocusId,Portrait || Index==2);
    bool Active=false;
    if (Portrait || Index==2)
    {
        std::vector<rev::cast::Figure> Scene;
        rev::cast::project(State,Scene,State.occupied(),State.householdWork());
        for (const auto& Hand:Scene)
            if (Hand.key==rev::cast::CivilBase+FocusId && Hand.task.active() &&
                Hand.task.weight>.84 && Hand.task.phase>.29 && Hand.task.phase<.57)
                Active=Hand.lot==0 && Hand.onStation && State.residentWorking(FocusId);
        if (!Active && FPlatformTime::Seconds()-SampleStarted<11.)return false;
    }
    const bool Visible=bCleanView?(bFollowWorker && WatchedCivilian==FocusId && !Desk->HoldsClock()):
        (Desk->HoldsClock() && Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Call);
    const bool Ok=Worker && Visible && Request.phase==Expected && (!(Portrait || Index==2) || Active)
        && (Index!=3 || (State.residentWorking(FocusId) && State.presentAt(0)==3));
    UE_LOG(LogTemp,Display,TEXT("RV_CALL view=%d tick=%d worker=%d relative=%d cover=%d phase=%d focus=%d farm=%d active=%d ok=%d"),
        Index,State.ticks,Request.worker,Request.relative,Request.cover,int(Request.phase),FocusId,State.presentAt(0),int(Active),int(Ok));
    if (!Ok) FinishVillageFrame(45,TEXT("Family journey or work check failed."));
    return Ok;
}

// A new household, a real enlistment and a saved march. No positions are
// injected into the test scene. The UI issues the same orders as a player.
bool ARevolutionaryController::SetupOath(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if (!Index)
    {
        if (!rev::desk::firstShift(State,UI) || !rev::desk::joinRoll(State,UI))return false;
    }
    else if(Index==2)
    {
        if (!UI.key(State,"C") || (State.pending.x!=rev::Crossing.x && State.destination.x!=rev::Crossing.x))return false;
        HomeViewZ=.87; Height=8.5; Obliquity=1.42; Orbit=117.;
    }
    else
    {
        if(Index==3)
        {
            rev::Story Restored;
            const auto Saved=State.save();
            if(!Restored.load(Saved) || Restored.save()!=Saved)return false;
            State=std::move(Restored);
            VillageCast->ResetPoses();
            UI.reset();
            if(!UI.key(State,"L"))return false;
        }
        if(!UI.key(State,"F") || UI.takeFollowResident()!=73 || !FollowResident(73))return false;
        if(Index==1) FramePortrait();
        else { Height=8.2; Orbit=-49.; Obliquity=1.34; HomeViewZ=1.; }
    }
    bCleanView=Index==1 || Index==2;
    Desk->SetVisibility(bCleanView?ESlateVisibility::Hidden:ESlateVisibility::HitTestInvisible);
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckOath(int32 Index)
{
    const auto* Person=State.resident(73);
    const int Member=Person?Person->member:0;
    rev::Point At{};
    const bool Correct=State.orderedMarch && Member==25 && State.find(Member) &&
        State.find(Member)->name==State.civilianName(73) && State.workerLot(73)<0 &&
        State.workers()==75 && State.count()==25 && State.handsAt(0)==2 &&
        VillageCast->CheckPortrait(Member,73) && !VillageCast->FindCivilian(73,At) &&
        VillageCast->CheckPortrait(rev::cast::CivilBase+75,75) && LocateResident(73,At);
    const bool Tracking=Index?(!Desk->HoldsClock() && bFollowWorker && WatchedCivilian==73):
        Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Residents;
    double Gap=1.e6;
    for (const auto& A:State.people) for (const auto& B:State.people)
        if (A.id<B.id)Gap=FMath::Min(Gap,std::hypot(A.pos.x-B.pos.x,A.pos.y-B.pos.y));
    const bool Ok=Correct && Tracking && Gap>=.59999 && (!Index || Index<2 || At.x>12.) &&
        (Index!=3 || (bWorkerVisible && std::abs(State.band.x-rev::Crossing.x)<.1));
    UE_LOG(LogTemp,Display,TEXT("RV_OATH view=%d tick=%d resident=73 member=%d hands=%d count=%d x=%.2f gap=%.3f ok=%d"),
        Index,State.ticks,Member,State.workers(),State.count(),At.x,Gap,int(Ok));
    return Ok;
}
