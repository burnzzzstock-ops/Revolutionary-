#include "RevolutionaryMode.h"
#include "Private/Tests/YardSmoke.h"
#include "Interface/UnrealStorySlots.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Characters/VillageCastComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"

bool ARevolutionaryController::TestYard()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("YardSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("YardRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevYard_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeYard(Journal,State,Desk->SmokeDesk())):rev::desk::readYard(Journal,State);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_YARD_%s_%s lots=%d crew=%d,%d elapsed=%d tick=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),int32(State.buildings.size()),
        State.site.crew[0],State.site.crew[1],State.site.elapsed,State.ticks);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Timber yard journal"));
    return true;
}

// Three independent trips through the real controls. The construction run
// stays live from dispatch until all four work spaces become available.
bool ARevolutionaryController::SetupYard(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    using namespace rev;
    if (bSawyerFrames)
    {
        if (!Index)
        {
            if (!desk::employSawyer(State,UI) || !UI.key(State,"J")) return false;
            for (int N=0;N<8 && UI.selectedLot()!=7;++N)
                if (!UI.key(State,"Right")) return false;
            if (UI.selectedLot()!=7 || !UI.holdsClock()) return false;
        }
        else
        {
            if (Index==1 && !UI.key(State,"Esc")) return false;
            if (Index==2 && !desk::reliefSawyer(State,UI)) return false;
            if (Index==3 && !desk::finishSawyer(State)) return false;
            const int Id=Index==2?State.care.cover:desk::neighbor(State);
            if (!FollowResident(Id)) return false;
            bCleanView=true;
            Desk->SetVisibility(ESlateVisibility::Hidden);
            FrameCraft();
            if (Index==1) { Orbit=34.; Height=2.72; Obliquity=2.67; HomeViewZ=1.34; }
            if (Index==2) { Orbit=-32.; Height=1.33; Obliquity=3.1; HomeViewZ=1.02; }
            if (Index==3) { Orbit=-28.; Height=4.6; Obliquity=2.23; HomeViewZ=1.17; }
        }
    }
    else if (bYardFrames)
    {
        if (!Index)
        {
            if (!desk::openYard(State,UI)) return false;
            const auto Before=State.save();
            UI.aimHouse({15.,-12.});
            if (!UI.key(State,"Enter") || !UI.placingYard() || State.save()!=Before) return false;
            ShowHomestead();
        }
        if (Index==1)
        {
            const auto Before=State.save();
            if (!UI.key(State,"E") || !UI.takeHouseView() || !UI.placementValid(State) ||
                UI.houseAim().x!=27. || UI.houseAim().y!=-14. || State.save()!=Before) return false;
            ShowHomestead();
        }
        if (Index==2)
        {
            if (!desk::dispatchYard(State,UI)) return false;
            State.step(6*Hz);
            ShowHomestead(); Height=6.5; Obliquity=.86; Orbit=-29.;
            Desk->SetVisibility(ESlateVisibility::Hidden);
        }
        if (Index==3)
        {
            State.step(home::delivery(State.site)-State.site.elapsed+2*Hz);
            Story Replay;
            const auto Bytes=State.save();
            if (!Replay.load(Bytes) || Replay.save()!=Bytes) return false;
            State=Replay;
            ShowHomestead(); Focus.y+=1.1; Height=10.7; Obliquity=1.04; Orbit=14.; HomeViewZ=.67;
            Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }
    else if (!Index)
    {
        if (!desk::openYard(State,UI) || !desk::dispatchYard(State,UI)) return false;
        ShowHomestead(); Height=4.82; Obliquity=1.35; Orbit=-31.;
    }
    else
    {
        FollowTeam(false);
        // Frame the two working benches as well as the footprint.
        Focus={27.,Index==3?-14.:-12.55};
        Height=Index==1?7.8:Index==2?6.95:5.35;
        Orbit=Index==1?16.:Index==2?-24.:28.;
        Obliquity=Index==1?1.24:1.78;
        HomeViewZ=Index==1?.54:Index==2?1.12:1.41;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CaptureYard(int32 Index)
{
    const auto& Job=State.site;
    const auto& UI=Desk->SmokeDesk();
    const int Lot=bSawyerFrames?7:6;
    const int Phase=Job.active()?Job.stage():-1;
    auto HasMesh=[](const auto& Parts,const TCHAR* Name)
    {
        for (const auto& Part:Parts)
            if (Part && Part->IsVisible() && GetNameSafe(Part->GetStaticMesh())==Name &&
                Part->GetComponentLocation().Equals(FVector(2700.,-1400.,0.),.1)) return true;
        return false;
    };
    int Id=0;
    bool Ok=false;
    if (bSawyerFrames)
    {
        Id=Index==2?State.care.cover:rev::desk::neighbor(State);
        rev::Point At{};
        Ok=Id>0 && State.workerLot(Id)==Lot && State.residentWorking(Id) && State.productiveAt(Lot)==1 &&
            HasMesh(Lots,TEXT("SM_RV_TimberYard")) && VillageCast->FindCivilian(Id,At);
        if (!Index) Ok=Ok && Desk->HoldsClock() && UI.selectedLot()==Lot;
        else
        {
            std::vector<rev::cast::Figure> Scene;
            rev::cast::project(State,Scene,State.occupied(),State.householdWork());
            bool Stroke=false;
            for (const auto& Hand:Scene)
                if (Hand.key==rev::cast::CivilBase+Id && Hand.lot==Lot && Hand.onStation &&
                    Hand.task.active() && Hand.task.job==rev::Kind::Lumber && Hand.task.weight>.8 &&
                    Hand.task.phase>.2 && Hand.task.phase<.67) Stroke=true;
            if (Ok && !Stroke && FPlatformTime::Seconds()-SampleStarted<13.) return false;
            Ok=Ok && Stroke && VillageCast->CheckPortrait(rev::cast::CivilBase+Id,Id,true) && bCleanView && WatchedCivilian==Id && bFollowWorker;
        }
    }
    else if (bYardFrames && Index<2)
    {
        Ok=UI.placingYard() && DisplaySurvey==Index && Desk->HoldsClock() &&
            SurveyPieces.Num()>=30 && !Job.active() && State.ticks==0;
    }
    else
    {
        const int Expected=bYardFrames?Index-2:Index;
        if (bRaisingFrames && Job.active())
        {
            const int Times[]={Job.delivery-2*rev::Hz,Job.delivery+6*rev::Hz,rev::home::frameAt(Job)+6*rev::Hz,rev::home::duration(Job)};
            if (Job.elapsed<Times[Index]) return false;
        }
        if (Expected==3)
            Ok=!Job.active() && State.buildings.size()==7 && State.buildings.back().kind==rev::Kind::Lumber &&
                !State.handsAt(Lot) && SitePieces.IsEmpty() && HasMesh(Lots,TEXT("SM_RV_TimberYard"));
        else
        {
            Ok=Job.active() && Job.kind==rev::Kind::Lumber && Phase==Expected && DisplayStage==Phase &&
                rev::desk::yardBenches(State);
            if (Expected==0) Ok=Ok && TimberCart && CartWheels.Num()==2 && rev::home::cargo(Job)==25;
            if (Expected==0 && bYardFrames)
            {
                // Sample the actors that were actually drawn during the road crossing.
                double Gap=1000.;
                int32 Count=0;
                for (const auto& Person:State.people)
                {
                    rev::Point Seen{};
                    if (!VillageCast->FindMember(Person.id,Seen)) continue;
                    ++Count;
                    for (int32 Seat=0;Seat<2;++Seat)
                    {
                        const auto Builder=rev::home::crewPosition(Job,Seat);
                        Gap=FMath::Min(Gap,std::hypot(Builder.x-Seen.x,Builder.y-Seen.y));
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("RV_YARD_PASSAGE people=%d gap=%.3f"),Count,Gap);
                Ok=Ok && Count==State.count() && Gap>=.59;
            }
            if (Expected==1) Ok=Ok && !TimberCart && SitePieces.Num()>=17 && rev::home::material(Job)==25;
            if (Expected==2) Ok=Ok && !TimberCart && HasMesh(SitePieces,TEXT("SM_RV_YardFrame"));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("RV_YARD view=%d tick=%d phase=%d survey=%d lots=%d id=%d present=%d ok=%d"),
        Index,State.ticks,Phase,DisplaySurvey,int32(State.buildings.size()),Id,
        int32(State.buildings.size())>Lot?State.productiveAt(Lot):0,int(Ok));
    if (!Ok) FinishVillageFrame(47,TEXT("Yard route, staffing or mesh missing."));
    return Ok;
}
