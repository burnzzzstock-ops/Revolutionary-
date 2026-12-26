#include "RevolutionaryMode.h"
#include "GameFramework/HUD.h"
#include "WorkerLens.h"
#include "Characters/CartPath.h"
#include "Private/Tests/FareSmoke.h"
#include "Private/Tests/BrookSmoke.h"
#include "VillageScenery.h"
#include "WoodlandStage.h"
#include "CrossingScenery.h"
#include "Camera/CameraActor.h"
#include "Characters/VillageCastComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/StorySmoke.h"
#include "Private/Tests/ShiftSmoke.h"
#include "Private/Tests/ResidentsSmoke.h"
#include "Private/Tests/HomesteadSmoke.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformMisc.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"

namespace
{
    FVector WorldPoint(rev::Point P, double Z)
    {
        return FVector(P.x, P.y, Z) * 100.0;
    }

    FLinearColor Pigment(uint32 RGB)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
    }
}

ARevolutionaryMode::ARevolutionaryMode()
{
    PlayerControllerClass = ARevolutionaryController::StaticClass();
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
}

void ARevolutionaryMode::InitializeHUDForPlayer_Implementation(APlayerController* NewPlayer)
{
    if (HUDClass) Super::InitializeHUDForPlayer_Implementation(NewPlayer);
}

void ARevolutionaryController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    bWorkFrames=FParse::Param(FCommandLine::Get(),TEXT("WorkFrames"));
    bWatchFrames=FParse::Param(FCommandLine::Get(),TEXT("WatchFrames"));
    bFeedFrames=FParse::Param(FCommandLine::Get(),TEXT("FeedFrames"));
    bFareFrames=bFeedFrames || FParse::Param(FCommandLine::Get(),TEXT("FareFrames"));
    bHaulFrames=FParse::Param(FCommandLine::Get(),TEXT("HaulFrames"));
    bCareFrames=FParse::Param(FCommandLine::Get(),TEXT("CareFrames"));
    bShiftFrames=bCareFrames || FParse::Param(FCommandLine::Get(),TEXT("ShelterFrames"));
    bStandFrames=FParse::Param(FCommandLine::Get(),TEXT("StandFrames"));
    bYardFrames=FParse::Param(FCommandLine::Get(),TEXT("YardFrames"));
    bRaisingFrames=FParse::Param(FCommandLine::Get(),TEXT("RaisingFrames"));
    bSawyerFrames=FParse::Param(FCommandLine::Get(),TEXT("SawyerFrames"));
    bSiteFrames=FParse::Param(FCommandLine::Get(),TEXT("SiteFrames"));
    bHouseFrames=FParse::Param(FCommandLine::Get(),TEXT("HouseFrames"));
    bBirchFrames=FParse::Param(FCommandLine::Get(),TEXT("BirchFrames"));
    bPatrolFrames=FParse::Param(FCommandLine::Get(),TEXT("PatrolFrames"));
    bWinterFrames=FParse::Param(FCommandLine::Get(),TEXT("WinterFrames"));
    bPromiseFrames=FParse::Param(FCommandLine::Get(),TEXT("PromiseFrames"));
    bRidgeFrames=FParse::Param(FCommandLine::Get(),TEXT("RidgeFrames"));
    bOrdersFrames=FParse::Param(FCommandLine::Get(),TEXT("OrdersFrames"));
    bHarvestFrames=FParse::Param(FCommandLine::Get(),TEXT("HarvestFrames"));
    bMillFrames=FParse::Param(FCommandLine::Get(),TEXT("MillFrames"));
    bWarFrames=FParse::Param(FCommandLine::Get(),TEXT("WarFrames"));
    bOathFrames=FParse::Param(FCommandLine::Get(),TEXT("OathFrames"));
    bResidentsFrames=bOathFrames || FParse::Param(FCommandLine::Get(),TEXT("ResidentsFrames"));
    bTradesFrames=FParse::Param(FCommandLine::Get(),TEXT("TradesFrames"));
    bCallFrames=FParse::Param(FCommandLine::Get(),TEXT("CallFrames"));
    bPortraitFrames=FParse::Param(FCommandLine::Get(),TEXT("PortraitFrames"));
    bVillageFrame=bBirchFrames || bPatrolFrames || bWinterFrames || bPromiseFrames || bRidgeFrames || bOrdersFrames || bHarvestFrames || bMillFrames || bWarFrames || bYardFrames || bRaisingFrames || bSawyerFrames || bCallFrames || bPortraitFrames || bTradesFrames || bResidentsFrames || bSiteFrames || bHouseFrames || bShiftFrames || bStandFrames || bWatchFrames || bFareFrames || bHaulFrames || bWorkFrames || FParse::Param(FCommandLine::Get(),TEXT("VillageFrame"));
    if (bVillageFrame)
    {
        VillageFrameStarted=VillageFramePhaseStarted=FPlatformTime::Seconds();
        if (FParse::Param(FCommandLine::Get(),TEXT("NullRHI")) ||
            FParse::Param(FCommandLine::Get(),TEXT("VillageSmoke")) ||
            FParse::Param(FCommandLine::Get(),TEXT("VillageCastSmoke")))
        {
            FinishVillageFrame(10,TEXT("Use a real renderer; VillageFrame cannot be combined with another smoke mode."));
            return;
        }
    }
    bAutoManageActiveCameraTarget = false;
    ViewCamera = GetWorld()->SpawnActor<ACameraActor>();
    Stage = GetWorld()->SpawnActor<AActor>();
    if (!Stage || !ViewCamera) {
        UE_LOG(LogTemp,Error,TEXT("Village stage failed"));
        if (bVillageFrame) FinishVillageFrame(11,TEXT("Stage or player camera creation failed."));
        return;
    }
    USceneComponent* Origin = NewObject<USceneComponent>(Stage);
    Stage->SetRootComponent(Origin);
    Origin->RegisterComponent();
    SetupStage();
    ViewCamera->GetCameraComponent()->bConstrainAspectRatio = false;
    SetViewTarget(ViewCamera);
    Desk = CreateWidget<URevolutionaryDeskWidget>(this,URevolutionaryDeskWidget::StaticClass());
    if (!Desk) {
        UE_LOG(LogTemp,Error,TEXT("Village widget failed"));
        if (bVillageFrame) FinishVillageFrame(12,TEXT("HUD creation failed."));
        return;
    }
    Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    Desk->AddToViewport();
    Desk->UpdateDesk(*this,State,false);
    SetView(0);
    DrawVillage();
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_STAGE_READY members=%d"),State.count());
    if(FParse::Param(FCommandLine::Get(),TEXT("ResumeTrial"))) {
        const bool Loaded=RestorePlayer(false);
        const bool Hollow=FParse::Param(FCommandLine::Get(),TEXT("CheckHollowStart"));
        const bool Depot=FParse::Param(FCommandLine::Get(),TEXT("CheckDepotStart"));
        const bool Hunt=FParse::Param(FCommandLine::Get(),TEXT("CheckHuntStart"));
        const bool Fork=FParse::Param(FCommandLine::Get(),TEXT("CheckForkStart"));
        const bool Patrol=FParse::Param(FCommandLine::Get(),TEXT("CheckPatrolStart"));
        const bool Rider=FParse::Param(FCommandLine::Get(),TEXT("CheckRiderStart"));
        const bool Clearing=FParse::Param(FCommandLine::Get(),TEXT("CheckStandStart"));
        const bool Infirmary=FParse::Param(FCommandLine::Get(),TEXT("CheckCareStart"));
        if(Clearing || Infirmary) {
            bool Ok=Loaded && State.paused && !bRangerView;
            const auto Snapshot=State.save();
            State.step(20);
            Ok=Ok && Snapshot==State.save();
            if(Clearing) {
                Ok=Ok && bScoutMap && State.cacheWindow && State.takeChest(true);
                State.paused=false;
                for(int N=0;N<rev::counter::Last && State.counterattack.active();++N) {
                    State.step();
                    if(N>=5*rev::Hz && State.counterattack.active() && !State.counterattack.fight.volleyReload)
                        Ok=Ok && State.standVolley();
                }
                Ok=Ok && State.chests==2 && RestorePlayer(true) && State.party.active && !State.paused;
            } else {
                Ok=Ok && bHomeView && State.depotChests()==2 && State.spendChest(true) && State.spendChest(false) &&
                    rev::aftercare::answer(State.sickroom,State,rev::aftercare::Choice::Treat);
                State.paused=false;State.step(rev::aftercare::RecoveryTime);
                Ok=Ok && State.clinicBuilt && !State.depotChests() && State.sickroom.phase==rev::aftercare::Phase::Resolved &&
                    RestorePlayer(true) && State.chests==2 && !bHomeView;
            }
            UE_LOG(LogTemp,Display,TEXT("RV_QUICK_START %s ok=%d"),Clearing?TEXT("Stand"):TEXT("Care"),int32(Ok));
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Homeward replay"));
            return;
        }
        if(Patrol || Rider) {
            using Phase=rev::relief::Phase;
            using ResultOfAid=rev::relief::Result;
            bool Ok=Loaded && State.hasRangers() && State.paused && bRangerView &&
                !State.party.active && !State.onWatch && !Desk->HoldsClock();
            const auto Snapshot=State.save();
            State.step(60);
            Ok=Ok && Snapshot==State.save();
            State.paused=false;
            if(Patrol) {
                Ok=Ok && State.rangingPatrol.phase==rev::ranging::Phase::March;
                for(int32 Tick=0;Tick<60*rev::Hz && State.courier.phase!=Phase::Waiting;++Tick)State.step();
                Ok=Ok && State.courier.phase==Phase::Waiting;
                State.step(55*rev::Hz);
                Ok=Ok && State.courier.result==ResultOfAid::Unanswered &&
                    State.rangingPatrol.fight.outcome==rev::skirmish::Outcome::Breached;
            } else {
                auto Scouts=State;
                Ok=Ok && Scouts.answerRider(rev::relief::Choice::Lead);
                Scouts.step(14*rev::Hz);
                Ok=Ok && Scouts.courier.result==ResultOfAid::Led && Scouts.supportVolley() &&
                    State.answerRider(rev::relief::Choice::Send);
                State.step(50*rev::Hz);
                Ok=Ok && State.courier.result==ResultOfAid::Relieved &&
                    State.rangingPatrol.fight.outcome==rev::skirmish::Outcome::Held;
            }
            Ok=Ok && RestorePlayer(true) && !State.paused && !bRangerView &&
                (Patrol?State.rangingPatrol.phase==rev::ranging::Phase::March:State.courier.phase==Phase::Riding);
            UE_LOG(LogTemp,Display,TEXT("RV_QUICK_START %s ok=%d"),Patrol?TEXT("Patrol"):TEXT("Rider"),int32(Ok));
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Mounted messenger replay"));
            return;
        }
        if(Hunt || Fork) {
            bool Ok=Loaded && State.onWatch && State.party.active && State.paused && State.roadTarget();
            const auto Record=State.save();
            State.step(32);
            Ok=Ok && Record==State.save();
            State.paused=false;
            if(Hunt) {
                Ok=Ok && State.pursuit.active() && rev::hunt::volley(State.pursuit,State,State.party);
                State.followTrail(true);
                State.step(40*rev::Hz);
                Ok=Ok && State.endRaid() && State.loot.delivered &&
                    RestorePlayer(true) && State.op.captured() && !rev::spoils::loaded(State.loot);
            } else {
                Ok=Ok && State.aiding() && State.supportVolley() && State.detachment.helped==2;
                State.step(7*rev::Hz);
                Ok=Ok && State.detachment.fight.outcome==rev::skirmish::Outcome::Held &&
                    RestorePlayer(true) && State.find(8) && State.find(8)->force==8 && !State.party.active;
            }
            UE_LOG(LogTemp,Display,TEXT("RV_QUICK_START %s ok=%d"),Hunt?TEXT("Hunt"):TEXT("Fork"),int32(Ok));
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Road replay"));
            return;
        }
        if(Hollow || Depot) {
            bool Ok=Loaded && State.onWatch && !Desk->HoldsClock() && State.westTrail;
            if(Hollow)Ok=Ok && State.paused && State.party.hidden && rev::ambush::drilled(State.op,State,State.party);
            if(Depot)Ok=Ok && !State.officer && State.loot.delivered &&
                rev::homefront::speaker(State,State.sorties)==8 &&
                rev::homefront::answer(State,State.sorties,1) && State.sawyerReady();
            bReviewSawyer=true;
            Ok=Ok && RestorePlayer(true) && !bReviewSawyer && State.party.active &&
                (Hollow?State.op.phase==rev::ambush::Phase::Idle:State.op.captured());
            UE_LOG(LogTemp,Display,TEXT("RV_QUICK_START %s ok=%d"),Hollow?TEXT("Hollow"):TEXT("Depot"),int32(Ok));
            FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Shortcut replay"));
            return;
        }
    } else if(FParse::Param(FCommandLine::Get(),TEXT("BirchRun"))) {
        Desk->SmokeDesk().key(State,"P");
        FocusWatch();
        OpenScoutRoll();
    } else if(FParse::Param(FCommandLine::Get(),TEXT("LongWatch"))) {
        Desk->SmokeDesk().key(State,"P");
        FocusWatch();
    }
    if (TestBirch() || TestPatrol() || TestWinter() || TestPromise() || TestRidge() || TestOrders() || TestHarvest() || TestMill() || TestWar() || TestYard() || TestCall() || TestResidents()) return;
    FString TestId;
    const bool Laying=FParse::Value(FCommandLine::Get(),TEXT("HomeSave="),TestId);
    if (Laying || FParse::Value(FCommandLine::Get(),TEXT("HomeRestore="),TestId))
    {
        FGuid Parsed;
        bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
        if (Ok)
        {
            using namespace rev::disk;
            UnrealStorySlots Slots(FString(TEXT("RevHomeTest_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
            StoryJournal<UnrealStorySlots> Journal(Slots);
            if (Laying)
            {
                Ok=Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
                   Journal.save(State)==Result::Saved && rev::desk::homeSnapshot(State,Desk->SmokeDesk()) &&
                   Journal.save(State)==Result::Saved;
            }
            else
            {
                rev::Story Older,Expected;
                rev::desk::StoryDesk Script;
                Ok=Journal.restore(Older,true)==Result::Previous;
                Expected.orderedMarch=State.orderedMarch=Older.orderedMarch;
                Ok=Ok && Older.save()==State.save() && Journal.restore(State)==Result::Loaded && rev::desk::homeSnapshot(Expected,Script) &&
                   State.save()==Expected.save() && rev::desk::finishHome(State) &&
                   rev::desk::finishHome(Expected) && State.save()==Expected.save();
            }
        }
        UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_HOME_%s_%s crew=%d,%d elapsed=%d lots=%d hands=%d tick=%d"),
            Laying?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.site.crew[0],
            State.site.crew[1],State.site.elapsed,int32(State.buildings.size()),State.workers(),State.ticks);
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Homestead journal test"));
        return;
    }
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("WorkSave="),TestId);
    if(Writing || FParse::Value(FCommandLine::Get(),TEXT("WorkRestore="),TestId))
    {
        // Two separate game processes can exercise a verified round trip. Never address player slots.
        FGuid Parsed;
        bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
        if(Ok)
        {
            rev::disk::UnrealStorySlots Slots(FString(TEXT("RevShiftTest_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
            rev::disk::StoryJournal<rev::disk::UnrealStorySlots> Journal(Slots);
            using rev::disk::Result;
            if(Writing)
            {
                Ok=Slots.read(0).status==rev::disk::Status::Missing &&
                   Slots.read(1).status==rev::disk::Status::Missing &&
                   Journal.save(State)==Result::Saved && rev::desk::shiftSnapshot(State,Desk->SmokeDesk()) &&
                   Journal.save(State)==Result::Saved;
            }
            else
            {
                rev::Story Expected,Older;
                rev::desk::StoryDesk Script;
                Ok=Journal.restore(Older,true)==Result::Previous;
                Expected.orderedMarch=State.orderedMarch=Older.orderedMarch;
                Ok=Ok && Older.save()==State.save() && Journal.restore(State)==Result::Loaded && rev::desk::shiftSnapshot(Expected,Script) &&
                   State.save()==Expected.save() && State.workerAt(2,3)==3 &&
                   State.find(25) && State.find(25)->name==State.civilianName(10) &&
                   State.wagon>0 && State.cargo.food>0 && State.delay>0;
                if(Ok)
                {
                    Desk->ResetDesk();
                    Ok=rev::desk::completeDelivery(State,Desk->SmokeDesk()) &&
                       rev::desk::completeDelivery(Expected,Script) && State.save()==Expected.save();
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_SHIFT_%s_%s hand=%d staff=%d wagon=%d tick=%d"),
            Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.workerAt(2,3),
            State.handsAt(0),State.wagon,State.ticks);
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Shift journal test"));
        return;
    }
    if (bVillageFrame)
    {
        // Enter the fresh in-memory chapter through the real HUD; never read a save.
        if(bBirchFrames) {
            if(!SetupBirch(0)) { FinishVillageFrame(74,TEXT("Birch roll failed."));return; }
        }
        else if(bPatrolFrames) {
            if(!SetupPatrol(0)) { FinishVillageFrame(71,TEXT("Patrol start failed."));return; }
        }
        else if(bWinterFrames) {
            if(!SetupWinter(0)) { FinishVillageFrame(68,TEXT("Harvest share failed."));return; }
        }
        else if(bPromiseFrames) {
            if(!SetupPromise(0)) { FinishVillageFrame(65,TEXT("Return visit failed."));return; }
        }
        else if(bRidgeFrames) {
            if(!SetupRidge(0)) { FinishVillageFrame(62,TEXT("Ridge departure failed."));return; }
        }
        else if(bOrdersFrames) {
            if(!SetupOrders(0)) { FinishVillageFrame(59,TEXT("Grain orders failed."));return; }
        }
        else if(bHarvestFrames) {
            if(!SetupHarvest(0)) { FinishVillageFrame(56,TEXT("Farm survey failed."));return; }
        }
        else if(bMillFrames) {
            if(!SetupMill(0)) { FinishVillageFrame(53,TEXT("Road opening failed."));return; }
        }
        else if (bWarFrames)
        {
            if (!SetupWar(0)) { FinishVillageFrame(49,TEXT("Council opening failed.")); return; }
        }
        else if (bYardFrames || bRaisingFrames || bSawyerFrames)
        {
            if(!SetupYard(VillageFrameIndex)){ FinishVillageFrame(46,TEXT("Yard preparation failed.")); return; }
        }
        else if (bCallFrames || bPortraitFrames)
        {
            if (!SetupCall(0)) { FinishVillageFrame(43,TEXT("No household request.")); return; }
        }
        else if (bTradesFrames)
        {
            if (!SetupTrade(0)) { FinishVillageFrame(39,TEXT("No first shift.")); return; }
        }
        else if (bResidentsFrames)
        {
            if (!(bOathFrames?SetupOath(0):SetupResidents(0))) { FinishVillageFrame(36,TEXT("No household.")); return; }
        }
        else if (bSiteFrames || bHouseFrames)
        {
            if(!SetupHome(0)){ FinishVillageFrame(34,TEXT("No initial survey.")); return; }
        }
        else if(bShiftFrames || bStandFrames)
        {
            if(!SetWatchScene(0)){ FinishVillageFrame(31,TEXT("Opening shift missing.")); return; }
        }
        else if (bWatchFrames)
        {
            if (!SetupWatch(0)) { FinishVillageFrame(28,TEXT("Commissioned company missing.")); return; }
        }
        else if (bFareFrames || bHaulFrames)
        {
            auto& Model=Desk->SmokeDesk();
            if (!(bFareFrames?rev::desk::fareFrame(State,Model,bFeedFrames,0):rev::desk::haulFrame(State,Model,0)))
            {
                FinishVillageFrame(26,TEXT("Could not prepare the fare or haul sequence."));
                return;
            }
            if (bHaulFrames)
            {
                FollowTeam(true);
                Orbit=39.; Height=4.7; Obliquity=1.55;
                bCleanView=true;
                Desk->SetVisibility(ESlateVisibility::Hidden);
            }
        }
        else if (!Desk->SmokeDesk().key(State,"Enter") || Desk->AtTitle())
        {
            FinishVillageFrame(13,TEXT("Fresh chapter HUD did not leave its title screen."));
            return;
        }
        if(bWorkFrames && !rev::desk::openShifts(State,Desk->SmokeDesk()))
        {
            FinishVillageFrame(21,TEXT("Work book transfer failed."));
            return;
        }
        VillageFrameDirectory=FPaths::ConvertRelativePathToFull(FPaths::Combine(
            FPaths::ProjectSavedDir(),TEXT("VillageFrames"),FGuid::NewGuid().ToString(EGuidFormats::Digits)));
        if (!IFileManager::Get().MakeDirectory(*VillageFrameDirectory,true))
        {
            FinishVillageFrame(14,TEXT("Could not create unique screenshot output directory."));
            return;
        }
        Desk->UpdateDesk(*this,State,false);
        UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_FRAME_BEGIN directory=%s"),*VillageFrameDirectory);
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VillageCastSmoke")))
    {
        // Smoke probes the real spawned components without touching live saves.
        rev::Village Probe;
        bool Ok=VillageCast->Smoke() && Probe.order(rev::Crossing) && Probe.defend();
        VillageCast->Present(Probe);
        Probe.step(5);
        VillageCast->Present(Probe);
        Ok=Ok && VillageCast->Smoke(true);
        // Persist two real registers and check component reuse across saves
        // where the same company number can represent a different person.
        for(int32 Id:{73,75})
        {
            rev::Story Household;
            rev::desk::StoryDesk Book;
            Ok=Ok && rev::desk::moveIn(Household,Book);
            if(!Ok)break;
            VillageCast->Present(Household);
            Ok=VillageCast->CheckPortrait(rev::cast::CivilBase+Id,Id) && Household.enlistResident(Id);
            if(!Ok)break;
            const int32 Member=Household.resident(Id)->member;
            rev::Story Restored;
            Ok=Restored.load(Household.save()) && Restored.save()==Household.save();
            VillageCast->Present(Restored);
            rev::Point Where{};
            Ok=Ok && Member==25 && VillageCast->CheckPortrait(Member,Id) &&
                !VillageCast->FindCivilian(Id,Where) && VillageCast->Smoke();
            UE_LOG(LogTemp,Display,TEXT("RV_REBIND resident=%d member=%d verified=%d"),Id,Member,int(Ok));
        }
        if (Ok) { UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_CAST_PASS")); }
        else { UE_LOG(LogTemp,Error,TEXT("REVOLUTIONARY_CAST_FAILED")); }
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Revolutionary cast smoke"));
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("VillageSmoke")))
    {
        const bool Ok=rev::desk::runStorySmoke(State,Desk->SmokeDesk());
        SetView(0); DrawVillage();
        Desk->UpdateDesk(*this,State,false);
        if (Ok) { UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_SMOKE_PASS")); }
        else { UE_LOG(LogTemp,Error,TEXT("REVOLUTIONARY_SMOKE_FAILED")); }
        FPlatformMisc::RequestExitWithStatus(false, Ok?0:1,TEXT("Revolutionary village smoke"));
    }
}

void ARevolutionaryController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bVillageFramePending && FScreenshotRequest::GetFilename()==VillageFramePath)
        FScreenshotRequest::Reset();
    if (Desk) Desk->RemoveFromParent();
    if (IsValid(ViewCamera)) ViewCamera->Destroy();
    if (IsValid(Stage)) Stage->Destroy();
    Super::EndPlay(Reason);
}

UStaticMeshComponent* ARevolutionaryController::Piece(const TCHAR* Shape, rev::Point At, double Z,
    FVector Size, uint32 Tint, double Heading, const TCHAR* KitId)
{
    auto GetMesh = [this](const FString& Path) -> UStaticMesh*
    {
        if (const auto* Found=MeshCache.Find(Path)) return Found->Get();
        UStaticMesh* Value=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        MeshCache.Add(Path,Value);
        return Value;
    };
    UStaticMesh* Mesh=nullptr;
    if (KitId)
    {
        const FString KitPath=FString::Printf(TEXT("/Game/Revolutionary/Kit/%s/SM_%s.SM_%s"),KitId,KitId,KitId);
        Mesh=GetMesh(KitPath);
    }
    const bool Imported=Mesh!=nullptr;
    if (!Mesh) Mesh=GetMesh(FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shape,Shape));
    auto* Part=NewObject<UStaticMeshComponent>(Stage);
    Part->SetupAttachment(Stage->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeTransform(FTransform(FRotator(0,Heading,0), WorldPoint(At,Imported?0.:Z),
        Imported?FVector::OneVector:Size));
    Part->RegisterComponent();
    if (Imported) Part->ComponentTags.Add(FName(TEXT("Kit")));
    else if (Mesh)
    {
        if (auto* Material=Part->CreateDynamicMaterialInstance(0,FieldMaterial.Get()))
            Material->SetVectorParameterValue(TEXT("Color"),Pigment(Tint));
    }
    return Part;
}

void ARevolutionaryController::SetupStage()
{
    FieldMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Revolutionary/Landscape/M_RV_Meadow.M_RV_Meadow"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    if (Sun)
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->SetActorRotation(FRotator(-34,35,0));
        Sun->GetLightComponent()->SetIntensity(3.65f);
        auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        Light->SetForwardShadingPriority(1);
        if (FParse::Param(FCommandLine::Get(),TEXT("VillageUltra")))
        {
            // Keep the first cascades near the player. Contact shadows use cm,
            // so a zoom from a doorstep to the whole valley cannot stretch them.
            Light->ContactShadowLengthInWS=true;
            Light->ContactShadowLength=18.f;
            Light->ContactShadowCastingIntensity=.62f;
            Light->SetDynamicShadowDistanceMovableLight(23000.f);
            Light->SetDynamicShadowCascades(5);
            Light->MarkRenderStateDirty();
        }
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1,.88f,.70f));
    }
    auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>();
    if (Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->SetActorRotation(FRotator(-38,236,0));
        Fill->GetLightComponent()->SetIntensity(1.33f);
        Fill->GetLightComponent()->SetCastShadows(false);
        CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent())->SetAtmosphereSunLight(false);
        Fill->GetLightComponent()->SetLightColor(FLinearColor(.78f,.88f,1));
    }
    // A low, warm bounce from the ground keeps the underside of a hat
    // or sleeve readable against a sunlit field without another shadow pass.
    if (auto* Bounce=GetWorld()->SpawnActor<ADirectionalLight>())
    {
        auto* Body=CastChecked<UDirectionalLightComponent>(Bounce->GetLightComponent());
        Body->SetMobility(EComponentMobility::Movable);
        Bounce->SetActorRotation(FRotator(38.,302.,0.));
        Body->SetIntensity(.47f);
        Body->SetLightColor(FLinearColor(1.f,.82f,.66f));
        Body->SetCastShadows(false);
        Body->SetAtmosphereSunLight(false);
    }
    if (auto* Mist=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        Mist->GetComponent()->SetFogDensity(.022f);
        Mist->GetComponent()->SetStartDistance(3500.f);
        Mist->GetComponent()->SetFogInscatteringColor(Pigment(0xc0d2db));
    }
    auto* West=Piece(TEXT("Cube"),{-465.5,0},-.51,{1000,2000,1},0x697e45);
    auto* East=Piece(TEXT("Cube"),{541.5,0},-.51,{1000,2000,1},0x71804a);
    auto* River=Piece(TEXT("Cube"),{38,0},-.30,{7,2000,.15},0x476f82);
    auto* Pasture=rev::woods::Surface(TEXT("Pasture"));
    auto* Brook=rev::woods::Surface(TEXT("Brook"));
    auto* Morning=rev::woods::Surface(TEXT("Daybreak"));
    if (Pasture && Brook && Morning)
    {
        PastureMaterial=Pasture;
        West->SetMaterial(0,Pasture);
        East->SetMaterial(0,Pasture);
        River->SetMaterial(0,Brook);
        auto* Sky=Piece(TEXT("Sphere"),{0,0},0,{2780,2780,2780},0x98b9c7);
        Sky->SetCastShadow(false);
        Sky->SetMaterial(0,Morning);
        // Capture the same spring sky the player sees. A low diffuse floor
        // keeps shaded faces readable at street level when both directional
        // sources graze a cheek or a dark coat. Capture once, never per tick.
        if (auto* SkylightActor=GetWorld()->SpawnActor<ASkyLight>())
        {
            auto* SkylightComponent=SkylightActor->GetLightComponent();
            SkylightComponent->SetMobility(EComponentMobility::Movable);
            SkylightComponent->SkyDistanceThreshold=60000.f;
            SkylightComponent->SetLowerHemisphereColor(FLinearColor(.17f,.13f,.09f));
            SkylightComponent->SetIntensity(.38f);
            SkylightComponent->RecaptureSky();
            UE_LOG(LogTemp,Display,TEXT("RV_DAYLIGHT spring=1 hemisphere=warm capture=once"));
        }
        UE_LOG(LogTemp,Display,TEXT("RV_SURFACES_READY count=3"));
    }
    else
    {
        Piece(TEXT("Cube"),{-91,0},0,{250,5,.03},0xaf9065);
        Piece(TEXT("Cube"),{166.5,0},0,{250,5,.03},0xaf9065);
    }
    // Preserve the nine-metre crossing used by the existing navigation domain.
    for (int32 Plank=0; Plank<26; ++Plank)
        Piece(TEXT("Cube"),{33.2+Plank*.385,0},.01,{.378,9,.12},Plank%3==0?0x97704e:0xb18c62);
    for (double Side : {-4.5,4.5})
    {
        Piece(TEXT("Cube"),{38,Side},.6,{10,.14,.18},0x55371f);
        for (int32 Post=0;Post<6;++Post)
            Piece(TEXT("Cube"),{33.2+1.92*Post,Side},.46,{.18,.2,1.08},0x775436);
    }
    rev::scenery::dressBridge(Stage.Get(),FieldMaterial.Get());
    Piece(TEXT("Cube"),{0,-6},1.7,{6,6,3.4},0x8d4e34,90,TEXT("TimberDwelling"));
    Piece(TEXT("Cube"),{56,7},1.8,{6,5,3.6},0xddc49e,-90,TEXT("VillageSmithy"));
    Piece(TEXT("Cube"),{54,3},.5,{1,1,1},0xa47947,0,TEXT("Crate"));
    Piece(TEXT("Cylinder"),{55,3},.55,{.8,.8,1.1},0x614434,0,TEXT("Barrel"));
    for (int32 I=0;I<4;++I)
        Piece(TEXT("Cube"),{-4.8+I*.53,-3.6},.32,{.5,.6,.6},0xa47947,15*I,TEXT("Crate"));
    for (double Side : {-1.,1.})
        for (int32 I=0;I<9;++I)
            Piece(TEXT("Cube"),{-31.0+I*3.,Side*19.5},.45,{3,.1,.85},0x936944,90,TEXT("SplitRail"));
    for (double Side : {-1.,1.})
    {
        for (int32 I=0;I<7;++I)
        {
            Piece(TEXT("Cube"),{-42.,Side*(5.8+I*3.)},.5,{.76,3,1},0x76736b,0,TEXT("FieldstoneWall"));
            Piece(TEXT("Cube"),{-40.+I*3.,Side*4.55},.45,{3,.1,.85},0x936944,90,
                I==4?TEXT("FieldGate"):TEXT("SplitRail"));
        }
        for (int32 I=0;I<4;++I)
            Piece(TEXT("Cylinder"),{-27.7+.68*I,Side*(6.71+.16*I)},.4,{.58,.58,.8},0x694733,
                36*I,I==2?TEXT("GrainSack"):TEXT("Barrel"));
    }
    rev::scenery::FPlanting Grove;
    if (!rev::woods::Dress(Stage.Get()))
    {
        Grove.Grove();
        Grove.Meadow();
        Grove.FarBank();
    }
    if (!PastureMaterial) Grove.Foothills();
    if (!Pasture || !Brook || !Morning) Grove.Roads();
    Grove.Commit(Stage.Get(),FieldMaterial.Get());
    PlaceMill();
    PlaceOrchard();
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.78,{3.4,1.6,1.5},0x754726,0,TEXT("SupplyWagon")));
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.68,{3.4,1.6,1.25},0x98734e,0,TEXT("SupplyWagonEmpty")));
    if(auto* Driver=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Revolutionary/Characters/Teamster/SM_RV_Teamster.SM_RV_Teamster"),nullptr,LOAD_NoWarn|LOAD_Quiet))
    {
        auto* Part=NewObject<UStaticMeshComponent>(Stage.Get());
        Part->SetupAttachment(Stage->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(Driver);
        Part->ComponentTags.Add(FName(TEXT("Kit")));
        Part->RegisterComponent();
        DynamicPieces.Add(Part);
        UE_LOG(LogTemp,Display,TEXT("RV_TEAMSTER_READY seats=1"));
    }
    Team.Setup(Stage.Get(),FieldMaterial.Get());
    VillageCast=NewObject<UVillageCastComponent>(Stage.Get());
    VillageCast->RegisterComponent();
    VillageCast->Prepare();
}

void ARevolutionaryController::UpdateLots()
{
    // A restore can change the location of a finished house without
    // changing its kind, the number of lots or even the number of residents.
    bool Changed=DisplayLots.Num()!=static_cast<int32>(State.buildings.size());
    if (!Changed)
        for (int32 N=0;N<DisplayLots.Num();++N)
        {
            const auto& B=State.buildings[N];
            if (DisplayLots[N]!=FVector(B.pos.x,B.pos.y,int(B.kind))) { Changed=true; break; }
        }
    if (!Changed) return;
    DisplayLots.Reset();
    for (const auto& B:State.buildings) DisplayLots.Emplace(B.pos.x,B.pos.y,int(B.kind));
    ClearFrontage();
    for (auto& Part:Lots) if (Part) Part->DestroyComponent();
    Lots.Reset();
    rev::scenery::FPlanting Scenery;
    for (const auto& B:State.buildings)
    {
        const bool Farm=B.kind==rev::Kind::Farm;
        const bool Wood=B.kind==rev::Kind::Lumber;
        const double Side=B.pos.y>0?1.:-1.;
        const double PathLength=FMath::Abs(B.pos.y)-2.;
        auto* Approach=Piece(TEXT("Cube"),{B.pos.x,Side*(2+PathLength*.5)},-.008,
            {PastureMaterial?4.28:2.25,PathLength,.018},0xb19a74);
        if (PastureMaterial)
        {
            Approach->SetCastShadow(false);
            if (auto* Trail=Approach->CreateDynamicMaterialInstance(0,PastureMaterial.Get()))
                Trail->SetVectorParameterValue(TEXT("Approach"),FLinearColor(float(B.pos.x),float(B.pos.y),1.f,1.f));
        }
        Lots.Add(Approach);
        if (Wood)
        {
            if (auto* Model=YardMesh(B.pos,false)) Lots.Add(Model);
            else Scenery.Timber(B.pos.x,B.pos.y);
            continue;
        }
        const TCHAR* Asset=Farm?TEXT("EnglishBarn"):
            B.kind==rev::Kind::Workshop?TEXT("VillageSmithy"):TEXT("TimberDwelling");
        auto* Building=Piece(TEXT("Cube"),B.pos,1.8,FVector(7,6,3.6),
            Farm?0x994735:0xdac097,B.pos.y<0?90:-90,Asset);
        Lots.Add(Building);
        if (!Building->ComponentHasTag(TEXT("Kit")))
            Lots.Add(Piece(TEXT("Cube"),B.pos,3.95,{7.5,6.6,.7},0x474241));
        if (B.kind==rev::Kind::House)
            Scenery.DoorYard(B.pos.x,B.pos.y);
        if (Farm)
        {
            Lots.Add(Piece(TEXT("Cube"),{B.pos.x,B.pos.y+Side*4.2},.34,{.6,.6,.72},0xc4ac7a,0,TEXT("GrainSack")));
            if (B.pos.x < -21.) Scenery.Field(B.pos.x-12.4,B.pos.y);
        }
    }
    Scenery.Commit(Stage.Get(),FieldMaterial.Get(),&Lots);
}

void ARevolutionaryController::MovePiece(int32 Index, rev::Point At,double Z,bool bVisible,double Heading)
{
    auto* Part=DynamicPieces[Index].Get();
    Part->SetVisibility(bVisible);
    if (bVisible) Part->SetWorldLocationAndRotation(WorldPoint(At,rev::draft::cartPose(State.wagon).z+(Part->ComponentHasTag(TEXT("Kit"))?0.:Z)),
        FRotator(0,Heading,0));
}

void ARevolutionaryController::DrawVillage()
{
    UpdateLots();
    DrawHomestead();
    const bool Loaded=State.cargo.food>0 || State.cargo.ammunition>0;
    const auto& Cart=rev::draft::cartPose(State.wagon);
    MovePiece(0,Cart.at,.78,Loaded,Cart.yaw);
    MovePiece(1,Cart.at,.68,!Loaded,Cart.yaw);
    if(DynamicPieces.IsValidIndex(2)) MovePiece(2,Cart.at,0.,true,Cart.yaw);
    Team.Update(Cart.at.x,Cart.at.y,Cart.yaw,State.ticks,State.wagon);
    const double LookX=State.officer?State.find(State.officer)->pos.x:Focus.x;
    bMillVisible=Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Farm || LookX>(bMillVisible?83.:96.) || Height>64.;
    VillageCast->Present(State,State.occupied(),State.householdWork(),bMillVisible,
        Desk->HoldsClock() || State.paused?1.:Accumulated,&State.farm,&State.contracts,&State.ridgeBook,State.fieldFight().active()?&State.fieldFight():nullptr,State.party.active,bScoutMap && State.party.active,&State);
    DrawMill();
    DrawRidge();
}
void ARevolutionaryController::FollowTeam(bool Enable)
{
    bFollowCompany=false;
    bFollowFreight=false;
    bWatchRidge=false;
    bFollowBuilders=false;
    HomeViewZ=0.;
    if (bFollowTeam==Enable) return;
    if (Enable)
    {
        bPatrolCamera=false;
        BeforeTeam=Focus; OldHeight=Height; OldOrbit=Orbit; OldObliquity=Obliquity;
        Height=6.2; Obliquity=1.27; Orbit=-26;
    }
    else
    {
        Focus=BeforeTeam; Height=OldHeight; Orbit=OldOrbit; Obliquity=OldObliquity;
    }
    bFollowTeam=Enable;
    Desk->ShowWagonState(Enable);
}

void ARevolutionaryController::ShowWorkSite(int32 Index)
{
    if(Index<0 || Index>=int(State.buildings.size())) return;
    FollowTeam(false);
    if(State.officer) State.control(0);
    bPatrolCamera=false;
    const auto& Lot=State.buildings[Index];
    Focus=Lot.pos;
    WatchedCivilian=Desk->SmokeDesk().selectedWorker(State);
    if(Lot.kind==rev::Kind::Farm && Focus.x < -21.) Focus.x-=12.4;
    else if(Lot.kind!=rev::Kind::House) Focus.y+=Focus.y>0?-2.:2.;
    // A newly reassigned hand can still be under the old roof in the last
    // rendered frame. Read the new shift from the same projection as the cast.
    bFollowWorker=false;
    std::vector<rev::cast::Figure> Shift;
    if (WatchedCivilian>0) rev::cast::project(State,Shift,State.occupied(),State.householdWork());
    for (const auto& Hand:Shift)
        if (Hand.key==rev::cast::CivilBase+WatchedCivilian && Hand.lot==Index)
        {
            Focus=Hand.at;
            bFollowWorker=true;
            break;
        }
    Height=16; Obliquity=.95;
    const bool FromEast=Focus.x>Lot.pos.x;
    Orbit=Lot.pos.y>0?(FromEast?-155.:155.):(FromEast?-25.:25.);
    Desk->UpdateDesk(*this,State,false);
}

void ARevolutionaryController::FollowPatrol()
{
    FollowTeam(false);
    if(State.officer) State.control(0);
    WatchedCivilian=0;
    bFollowWorker=false;
    DrawVillage();
    bPatrolCamera=VillageCast->FindMember(State.roadLeader(),Focus);
    if(!bPatrolCamera) { Desk->Notify("This command is off the local road."); return; }
    Height=10.7; Obliquity=1.08; Orbit=33;
    Desk->UpdateDesk(*this,State,false);
}

void ARevolutionaryController::ShowWorkerMarker()
{
    rev::Point At{};
    bWorkerVisible=bCompanyVisible=false;
    if (WatchedCivilian && !LocateResident(WatchedCivilian,At))
    {
        WatchedCivilian=0;
        bFollowWorker=false;
    }
    const auto* Ally=bPatrolCamera?State.find(State.roadLeader()):nullptr;
    if(Ally && !VillageCast->FindMember(Ally->id,At)) Ally=nullptr;
    const bool Command=State.defense==rev::Defense::Approaching && !Ally && !WatchedCivilian;
    if (Command) At=State.band;
    if ((!WatchedCivilian && !Ally && !Command) || State.officer || bFollowTeam || bCleanView || Desk->HoldsClock())
    {
        Desk->WorkerMarker();
        return;
    }
    int32 W=0,H=0;
    GetViewportSize(W,H);
    FVector2D Screen;
    if (W<=0 || H<=0 || !ProjectWorldLocationToScreen(WorldPoint(At,rev::ridge::height(At)+(Command?3.15:1.94)),Screen))
    {
        Desk->WorkerMarker();
        return;
    }
    const rev::desk::Fit Fit{float(W),float(H)};
    if (Command)
    {
        bCompanyVisible=Desk->WorkerMarker("Your company  /  "+std::to_string(State.count()),
            (float(Screen.X)-Fit.left)/Fit.scale,(float(Screen.Y)-Fit.top)/Fit.scale,true);
        return;
    }
    std::string Label=Ally?"Independent  /  "+Ally->name:State.civilianName(WatchedCivilian);
    if (!Ally && bFollowWorker)
    {
        if (const auto* Neighbor=State.resident(WatchedCivilian))
        {
            const int32 Left=Neighbor->journeyDuration-Neighbor->journeyElapsed;
            if (Neighbor->member) Label+="  /  Company "+std::to_string(Neighbor->member);
            else if (Left>0) Label+="  /  "+std::to_string((Left+rev::Hz-1)/rev::Hz)+"s";
            else if (State.care.phase==rev::care::Phase::AtHome && State.care.worker==WatchedCivilian)
                Label+="  /  Home care";
            else if (State.care.cover==WatchedCivilian && State.care.reserved() &&
                State.residentWorking(WatchedCivilian)) Label+="  /  Cover";
            else if (State.residentWorking(WatchedCivilian)) Label+="  /  On site";
        }
    }
    bWorkerVisible=Desk->WorkerMarker(Label,
        (float(Screen.X)-Fit.left)/Fit.scale,(float(Screen.Y)-Fit.top)/Fit.scale);
    if (bWorkFrames && bWorkerVisible && !bObservedWorker && VillageFrameIndex==1 && WatchedCivilian==3)
    {
        bObservedWorker=true;
        UE_LOG(LogTemp,Display,TEXT("RV_WORKER_MARKER id=3 plot=3"));
    }
}

bool ARevolutionaryController::RestorePlayer(bool Previous)
{
    using rev::disk::Result;
    const Result Loaded=rev::disk::loadStory(State,Previous);
    const bool Ok=Loaded==Result::Loaded || Loaded==Result::Recovered || Loaded==Result::Previous;
    if (Ok)
    {
        FollowTeam(false);
        WatchedCivilian=0;
        bFollowWorker=false;
        Height=59.; Orbit=0.; Obliquity=.65;
        LastView=-1; Focus=State.band; Accumulated=0.;
        VillageCast->ResetPoses();
        Team.Reset();
        bPatrolCamera=false;
        Desk->ResetDesk();
        bReviewSawyer=bScoutMap=bSelectParty=false;
        bHomeView=State.paused && State.homeReady();
        bRangerView=!bHomeView && State.hasRangers() && !State.party.active && State.paused;
        bStayWithSawyer=false;RangerNoteUntil=0;RangerOrbit=0.;RangerScale=1.;
        if(State.onWatch)FocusWatch();
        if(State.cacheInField())FrameClearing();
        Desk->Notify(Loaded==Result::Loaded?(State.winterShare.active()?"Winter share restored. Press 9, O, P.":State.promise.active()?"Ridge appeal restored. Press 0, then P.":State.ridgeTick || State.ridgeClosed?"Orchard Ridge restored. Press 0 for the families.":State.contracts.active()?"Grain orders restored. Press 9, then O.":State.farm.active()?"Mill Hollow farm restored. Press 9 to inspect.":"Chapter restored."):Loaded==Result::Previous?
            "Restored previous chapter save.":"Recovered chapter from intact save.");
    }
    else if(State.onWatch) {
        WatchLine="Could not restore that slot. Your current watch is intact.";
        WatchSpeaker=0; WatchUntil=State.ticks+3*rev::Hz;
    }
    else Desk->Notify(Loaded==Result::NoPrevious?"No earlier chapter save.":Loaded==Result::Unsupported?
        "Chapter requires a newer build.":"No valid chapter save available.");
    Desk->UpdateDesk(*this,State,false);
    return Ok;
}

void ARevolutionaryController::ReadActions()
{
    using rev::disk::Result;
    if (!Desk->AtTitle() && !Desk->HoldsClock() && WasInputKeyJustPressed(EKeys::F10))
    {
        bCleanView=!bCleanView;
        Desk->SetVisibility(bCleanView?ESlateVisibility::Hidden:ESlateVisibility::HitTestInvisible);
    }
    if (!Desk->HoldsClock() && !State.officer && !State.occupied() && bFollowWorker &&
        WatchedCivilian>0 && WasInputKeyJustPressed(EKeys::End))
    {
        if (Height<2. && HomeViewZ<1.12) FramePortrait();
        else FrameCraft();
    }
    // Keep the camera and simulation live, but never click an invisible command.
    if (bCleanView) return;
    if (!Desk->AtTitle() && WasInputKeyJustPressed(EKeys::F5))
    {
        const Result Saved=rev::disk::saveStory(State);
        if(bHomeView) {
            State.message=Saved==Result::Saved?"Household and stores saved.":"Save failed. Existing slots protected.";
            return;
        }
        if(bRangerView) {
            RangerNote=Saved==Result::Saved?"Patrol saved.":"Save failed. Existing slots protected.";
            RangerNoteUntil=State.ticks+3*rev::Hz;
            return;
        }
        if(State.onWatch) {
            WatchLine=Saved==Result::Saved?"Long Watch saved.":"Save failed. Existing slots protected.";
            WatchSpeaker=0; WatchUntil=State.ticks+3*rev::Hz;
            return;
        }
        Desk->Notify(Saved==Result::Saved?"Chapter saved.":Saved==Result::Unsupported?
            "Newer chapter format. Slots protected.":"Could not verify the save. Previous copy preserved.");
        Desk->UpdateDesk(*this,State,false);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::F9))
    {
        RestorePlayer(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
        return;
    }
    if(ReadHome() || ReadRiders())return;
    if(!bReviewSawyer && !bSelectParty && !Desk->HoldsClock() && WasInputKeyJustPressed(EKeys::F6)) {
        if(State.switchWatch()) {
            Desk->ResetDesk();
            FocusWatch();
        }
        return;
    }
    if(State.onWatch) { ReadWatch(); return; }
    const bool WasFarm=Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Farm;
    Desk->UpdateDesk(*this,State,true);
    if(State.onWatch) {
        FocusWatch();
        if(Desk->SmokeDesk().birchRequested)OpenScoutRoll();
        return;
    }
    const auto CurrentBook=Desk->SmokeDesk().page();
    if(Desk->SmokeDesk().takeRidgeView()) { WatchRidge(); return; }
    if(Desk->SmokeDesk().takeFreightView()) { FollowFreight(); return; }
    if(CurrentBook==rev::desk::StoryDesk::Page::Farm) { ViewFarm(true); return; }
    if(WasFarm && CurrentBook==rev::desk::StoryDesk::Page::Village)ViewFarm(false);
    const int32 Resident=Desk->SmokeDesk().takeFollowResident();
    if (Resident>0)
    {
        if (!FollowResident(Resident)) Desk->Notify("This neighbor has left the village.");
        return;
    }
    if (Desk->SmokeDesk().takeCompanyView()) { TrackCompany(); return; }
    if (Desk->SmokeDesk().takeHouseView()) { ShowHomestead(); return; }
    if (Desk->TakeWagonRequest())
    {
        FollowTeam(!bFollowTeam);
        Desk->UpdateDesk(*this,State,false);
        return;
    }
    if(Desk->SmokeDesk().takeCrossingView()) {
        CenterCrossing();
        return;
    }
    if(Desk->SmokeDesk().takeRoadView()) { FollowPatrol(); return; }
    const int FocusLot=Desk->SmokeDesk().takeFocusLot();
    if (FocusLot>=0) { ShowWorkSite(FocusLot); return; }
    if (Desk->ConsumedDeskInput() || Desk->HoldsClock()) return;
    if (!State.officer && !State.occupied() && !Desk->BlocksWorldPointer() &&
        WasInputKeyJustPressed(EKeys::LeftMouseButton))
    {
        FVector RayOrigin,Ray;
        if (DeprojectMousePositionToWorld(RayOrigin,Ray) && OpenHouseAt(RayOrigin,Ray)) return;
    }
    if (!State.officer && WasInputKeyJustPressed(EKeys::RightMouseButton) && !Desk->BlocksWorldPointer())
    {
        FVector Origin, Direction;
        if (DeprojectMousePositionToWorld(Origin,Direction) && Direction.Z<-.001)
        {
            // Solve against the same rising road that supports the company.
            // Only a projected terrain point, never roof height, can issue orders.
            double Near=0.,Far=FMath::Max(0.,-Origin.Z/Direction.Z)+1.;
            for(int32 I=0;I<26;++I) {
                const double Distance=(Near+Far)*.5;
                const FVector P=(Origin+Direction*Distance)*.01;
                if(P.Z>rev::ridge::height({P.X,P.Y})) Near=Distance;
                else Far=Distance;
            }
            const FVector Hit=(Origin+Direction*Far)*.01;
            State.order(FVector::Dist2D(Hit,FVector(38,0,0))<=4.5?rev::Crossing:rev::Point{Hit.X,Hit.Y});
            Desk->UpdateDesk(*this,State,false);
        }
    }

}

void ARevolutionaryController::CenterCrossing()
{
    FollowTeam(false); bPatrolCamera=false; WatchedCivilian=0; bFollowWorker=false;
    Focus={49.,-2.8}; Orbit=0; Height=27; Obliquity=.82;
}

bool ARevolutionaryController::SetWatchScene(int32 Index)
{
    auto& Model=Desk->SmokeDesk();
    if(bShiftFrames)
    {
        if(!rev::desk::shiftScene(State,Model,bCareFrames,Index))return false;
    }
    else if(Index==0)
    {
        if(!rev::desk::startLiveWatch(State,Model))return false;
        CenterCrossing();
    }
    else if(Index==1)
    {
        if(!Model.key(State,"Tab") || State.officer!=1)return false;
    }
    else if(Index==2)
    {
        if(!Model.key(State,"Tab") || State.officer)return false;
        CenterCrossing();
        Focus={41.,0.}; Orbit=-21; Height=12; Obliquity=1.25;
    }
    else
    {
        Focus={53.,-2.}; Orbit=-5; Height=52; Obliquity=.63;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

void ARevolutionaryController::SetView(float Seconds)
{
    const auto* Person=bHomeView || bRangerView || (bScoutMap && State.party.active)?nullptr:State.find(State.officer);
    if (Person || State.occupied()) { FollowTeam(false); bPatrolCamera=false; }
    const bool Pointer=!Person || Desk->HoldsClock() || bSelectParty;
    if (LastView!=State.officer || Pointer!=bPointerMode)
    {
        bPointerMode=Pointer;
        bShowMouseCursor=Pointer;
        if (Pointer)
        {
            FInputModeGameAndUI Mode;
            Mode.SetHideCursorDuringCapture(false);
            Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            SetInputMode(Mode);
        }
        else
        {
            FInputModeGameOnly Mode;
            SetInputMode(Mode);
        }
        if (LastView!=State.officer) {
            Yaw=State.party.active?-120.:0.; Pitch=State.onWatch?-1.6:-7.;
            if(const auto* Threat=State.roadTarget()) {
                const auto Origin=State.scoutPosition();
                Yaw=FMath::RadiansToDegrees(std::atan2(Threat->pos.y-Origin.y,Threat->pos.x-Origin.x));
            }
        }
        LastView=State.officer;
    }
    if(bHomeView){HomeCamera();return;}
    if(bRangerView){RangerCamera(Seconds);return;}
    const double Forward=(IsInputKeyDown(EKeys::W)?1.:0.)-(IsInputKeyDown(EKeys::S)?1.:0.);
    const double Right=(IsInputKeyDown(EKeys::D)?1.:0.)-(IsInputKeyDown(EKeys::A)?1.:0.);
    const double Speed=IsInputKeyDown(EKeys::LeftShift)?1.8:1.;
    if (Person)
    {
        if (!Pointer && !bVillageFrame)
        {
            float DX=0,DY=0;
            GetInputMouseDelta(DX,DY);
            const double Sensitivity=State.onWatch && bWatchAim?.064:.17;
            Yaw+=DX*Sensitivity;
            Pitch=FMath::Clamp(Pitch+DY*Sensitivity,-75.,75.);
            const FVector Move=FRotator(0,Yaw,0).RotateVector(FVector(Forward,Right,0).GetSafeNormal())
                *Seconds*Speed*3.5*(State.slow?.25:1.);
            if (!Move.IsNearlyZero()) {
                if(State.party.active && !State.paused) {
                    State.leg=State.jam=0;
                    const double Pace=State.fieldSpeed()*(State.party.hidden?.52:1.);
                    State.scoutWalk({Move.X*Pace,Move.Y*Pace});
                } else State.walk({Move.X,Move.Y});
            }
        }
        if(State.party.active && State.leg>=12 && !bVillageFrame && !State.paused && !bWatchAim) {
            const auto Way=rev::ranging::path(State.rangingPatrol);
            const auto Destination=State.leg==12?rev::Point{Way[1].x,0.}:Way[State.leg-11];
            const auto Here=Person->pos;
            const auto Look=FMath::RadiansToDegrees(std::atan2(Destination.y-Here.y,Destination.x-Here.x));
            Yaw+=FRotator::NormalizeAxis(Look-Yaw)*FMath::Min(1.,double(Seconds)*5.);
        } else if(State.party.active && State.leg && !bVillageFrame && !State.paused && !bWatchAim && !State.roadTarget()) {
            const auto& At=Person->pos;
            const double Look=State.leg==9?FMath::RadiansToDegrees(std::atan2(State.rally.y-At.y,State.rally.x-At.x)):
                State.leg==10?(At.x>.35?180.:0.):State.leg==4?-151.:State.leg==1 || State.leg==8?-174.:State.leg<=3?-99.:89.;
            Yaw+=FRotator::NormalizeAxis(Look-Yaw)*FMath::Min(1.,double(Seconds)*3.);
        }
        ViewCamera->GetCameraComponent()->SetFieldOfView(State.onWatch && bWatchAim ? 42.f : 88.f);
        ViewCamera->SetActorLocationAndRotation(WorldPoint(Person->pos,1.66+rev::ridge::height(Person->pos)),FRotator(Pitch,Yaw,0));
    }
    else
    {
        const bool Surveying=Desk->SmokeDesk().placingHouse();
        if (!bVillageFrame && (!Desk->HoldsClock() || Surveying))
        {
            if (WasInputKeyJustPressed(EKeys::Home) ||
                (WasInputKeyJustPressed(EKeys::Escape) && !Desk->ConsumedDeskInput()))
            {
                FollowTeam(false);
                WatchedCivilian=0;
                bPatrolCamera=false;
                bFollowWorker=false;
            }
            if (Forward!=0. || Right!=0.) { FollowTeam(false); bFollowWorker=false; bPatrolCamera=false; }
            if (!Surveying) Orbit=FRotator::NormalizeAxis(Orbit+Seconds*50.*(int(IsInputKeyDown(EKeys::Right))-int(IsInputKeyDown(EKeys::Left))));
            if (!Surveying) Obliquity=FMath::Clamp(Obliquity+Seconds*(int(IsInputKeyDown(EKeys::Down))-int(IsInputKeyDown(EKeys::Up))),.18,bFollowWorker?4.2:1.65);
            const FVector Pan=FRotator(0,Orbit,0).RotateVector(FVector(Right,-Forward,0))*Seconds*Speed*23;
            Focus.x=FMath::Clamp(Focus.x+Pan.X,-48.,rev::mill::End);
            Focus.y=FMath::Clamp(Focus.y+Pan.Y,-40.,Focus.x>=110.?181.:40.);
            if (WasInputKeyJustPressed(EKeys::Home) && Surveying) ShowHomestead();
            else if (WasInputKeyJustPressed(EKeys::Home)) { Focus={-3,0}; Height=59; Orbit=0; Obliquity=.65; }
            const bool Close=bWatchRidge || bFollowFreight || bFollowBuilders || bFollowTeam || bFollowWorker;
            const double Step=bFollowWorker && Height<4.?.25:Close?1.:5.;
            if (WasInputKeyJustPressed(EKeys::MouseScrollUp)) Height=FMath::Max(bFollowWorker?1.:Close?4.:12.,Height-Step);
            if (WasInputKeyJustPressed(EKeys::MouseScrollDown)) Height=FMath::Min(90.,Height+Step);
        }
        if(bWatchRidge) {
            if(rev::orchardeconomy::busy(State.ridgeBook)) {
                const auto Worker=rev::orchardeconomy::workerPosition(State.ridgeBook,0);
                Focus={178.,Worker.y-1.5};
            } else {
                bWatchRidge=false;
                Focus=rev::ridge::Gate;
                Height=16.;
            }
        }
        if(bFollowFreight)PositionFreight();
        if(bFollowCompany) {
            const double Weight=1.-FMath::Exp(-12.*Seconds);
            Focus.x+=(State.band.x-Focus.x)*Weight;
            Focus.y+=(State.band.y-Focus.y)*Weight;
        }
        if (bFollowBuilders && (!State.site.active() || State.site.stage()!=0))
        {
            bFollowBuilders=false;
            if (State.site.active())
            {
                const auto P=State.site.pos;
                Focus=P;
                HomeViewZ=2.5;
                Height=13.9; Obliquity=1.15; Orbit=P.y<0?-10.:170.;
            }
        }
        if (bFollowBuilders)
        {
            const auto Target=rev::home::cartPosition(State.site);
            const double Weight=1.-FMath::Exp(-12.*Seconds);
            Focus.x+=(Target.x-Focus.x)*Weight;
            Focus.y+=(Target.y-Focus.y)*Weight;
        }
        else if (bFollowTeam)
        {
            Focus=rev::draft::cartPose(State.wagon).focus;
        }
        else if(bPatrolCamera)
        {
            rev::Point Target{};
            if(!VillageCast->FindMember(State.roadLeader(),Target)) bPatrolCamera=false;
            else {
                const double Weight=1.-FMath::Exp(-10.*Seconds);
                Focus.x+=(Target.x-Focus.x)*Weight;
                Focus.y+=(Target.y-Focus.y)*Weight;
            }
        }
        else if (bFollowWorker)
        {
            rev::Point Target{};
            if (LocateResident(WatchedCivilian,Target))
            {
                const double Weight=1.-FMath::Exp(-9.*Seconds);
                Focus.x+=(Target.x-Focus.x)*Weight;
                Focus.y+=(Target.y-Focus.y)*Weight;
            }
        }
        const bool Portrait=bFollowWorker && Height<2. && HomeViewZ>1.12;
        ViewCamera->GetCameraComponent()->SetFieldOfView(Portrait?46.f:70.f);
        const double Ground=rev::ridge::height(Focus);
        const FVector Aim=WorldPoint(Focus,Ground+(bFollowTeam?.82:bFollowBuilders?1.23:HomeViewZ));
        FVector Boom=FRotator(0,Orbit,0).RotateVector(FVector(0,Height*Obliquity,Height));
        if (bFollowWorker && Height<4.)
        {
            double Fraction=1.;
            const auto Obstacle=[&](double X,double Y,double DX,double DY)
            {
                const double Safe=rev::lens::clear({Focus.x,Focus.y,HomeViewZ},{Boom.X,Boom.Y,Boom.Z},
                    {{X-DX,Y-DY,0.},{X+DX,Y+DY,6.}});
                Fraction=FMath::Min(Fraction,Safe);
            };
            Obstacle(0.,-6.,4.9,3.8);
            Obstacle(56.,7.,5.,3.8);
            if(State.barnSite())Obstacle(State.barnSite(),-13.,4.5,3.75);
            for(const auto& B:rev::mill::Buildings)Obstacle(B.x,B.y,B.halfX,B.halfY);
            for(const auto& Lot:State.buildings)
            {
                const double X=Lot.pos.x,Y=Lot.pos.y;
                switch (Lot.kind)
                {
                    case rev::Kind::Farm: Obstacle(X,Y,5.05,3.95); break;
                    case rev::Kind::Lumber: Obstacle(X,Y,3.68,1.70); break;
                    case rev::Kind::Workshop: Obstacle(X,Y,4.70,3.22); break;
                    default: Obstacle(X,Y,3.97,2.97); break;
                }
            }
            if (Fraction<.45)
            {
                // A worker can pass very close to a gable. Lift the lens
                // above the person instead of moving it inside their head.
                Boom.X*=Fraction; Boom.Y*=Fraction;
                Boom.Z=FMath::Lerp(3.45,Boom.Z*.45,Fraction/.45);
            }
            else Boom*=Fraction;
        }
        else if(bWatchRidge || bFollowFreight || bFollowCompany || bFollowTeam || bFollowBuilders || bPatrolCamera || (bFollowWorker && State.resident(WatchedCivilian)))
        {
            // Non-colliding art still occludes the lens. Shorten only the view-side
            // part of the boom, easing toward an overhead shot near each roof.
            const auto ClearRoof=[&](double X,double Y,double HalfX,double HalfY)
            {
                const double Side=Y<Focus.y?-1.:1.;
                const double Rise=Boom.Y*Side;
                if(Rise<=.01)return;
                const double NearEdge=FMath::Max(.1,FMath::Abs(Y-Focus.y)-HalfY);
                if(Rise<=NearEdge)return;
                const double Along=NearEdge/Rise;
                const double Gap=FMath::Abs(Focus.x+Boom.X*Along-X);
                const double Ease=FMath::SmoothStep(HalfX,HalfX+2.5,Gap);
                const double Ratio=FMath::Lerp(Along,1.,Ease);
                Boom.X*=Ratio;
                Boom.Y*=Ratio;
            };
            ClearRoof(0.,-6.,4.9,3.8);
            ClearRoof(56.,7.,5.,3.8);
            if(State.barnSite())ClearRoof(State.barnSite(),-13.,4.5,3.75);
            for(const auto& B:rev::mill::Buildings)ClearRoof(B.x,B.y,B.halfX,B.halfY);
            for(const auto& B:rev::ridge::Lots)ClearRoof(B.x,B.y,B.halfX,B.halfY);
            for(const auto& Lot:State.buildings)
                ClearRoof(Lot.pos.x,Lot.pos.y,5.,4.5);
        }
        const FVector Eye=Aim+Boom*100.;
        ViewCamera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    }
}

void ARevolutionaryController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!Desk || !ViewCamera || !Stage) return;
    // Capture runs a fresh chapter with live simulation, never dispatching player or disk actions.
    if (!bVillageFrame) ReadActions();
    else Desk->UpdateDesk(*this,State,false);
    const float DT=FMath::Clamp(DeltaSeconds,0.f,.15f);
    if (!bReviewSawyer && !bBirchFrames && !bSelectParty && !bPatrolFrames && !Desk->HoldsClock() && !State.paused && !bHaulFrames && !bWatchFrames && !bSiteFrames)
    {
        Accumulated+=DT*rev::Hz*(State.slow?.25:1.);
        const int32 Whole=FMath::FloorToInt(Accumulated);
        Accumulated-=Whole;
        if(bMillFrames && State.officer) {
            for(int32 Step=0;Step<Whole;++Step) {
                if(State.find(State.officer)->pos.x<225.)State.walk({3.5/rev::Hz,0.});
                State.step();
            }
        } else State.step(Whole);
    }
    if(!State.party.active)bScoutMap=false;
    if(!bVillageFrame && State.party.active && !State.paused && State.ticks>=RaidChatter &&
       !State.cacheInField() && !State.chests && !State.aiding() && !State.pursuit.active() && (!State.op.active() || !State.op.revealed) && WatchUntil<=State.ticks && State.officer) {
        WatchLine=rev::scouting::talk(State.party,State,State.scouts.choice);
        WatchSpeaker=State.party.speaker;
        WatchUntil=State.ticks+5*rev::Hz;
        RaidChatter=State.ticks+13*rev::Hz;
    }
    SetView(DT);
    DrawVillage();
    if(State.watchStarted || !WatchStamp.empty()) DrawWatch();
    if(State.raided || State.hasRangers() || PrizeCart || !LodgeProps.IsEmpty() || !RoadProps.IsEmpty())DrawRaid();
    if(State.hasRangers() || !CachePieces.IsEmpty() || !ClinicPieces.IsEmpty())DrawFieldCache();
    if(!bRangerView && !bHomeView) {
        if(State.onWatch)WatchHud();
        else ShowWorkerMarker();
    }
    if(!bVillageFrame && (State.onWatch || State.hasRangers()))WatchAudio();
    if(bHomeView)HomeHud();else RiderHud();
    if (bVillageFrame) TickVillageFrame();
}

void ARevolutionaryController::FinishVillageFrame(uint8 Status,const TCHAR* Reason)
{
    if (bVillageFrameDone) return;
    bVillageFrameDone=true;
    if (Status==0)
    {
        UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_FRAME_PASS count=4 directory=%s"),*VillageFrameDirectory);
    }
    else
    {
        UE_LOG(LogTemp,Error,TEXT("REVOLUTIONARY_FRAME_FAILED status=%u reason=%s path=%s"),
            unsigned(Status),Reason,*VillageFramePath);
    }
    FPlatformMisc::RequestExitWithStatus(false,Status,TEXT("Revolutionary frame capture"));
}

// Four posed checks in a fresh process. No save, possession or order is issued by the camera.
bool ARevolutionaryController::SetupWatch(int32 Index)
{
    auto& Model=Desk->SmokeDesk();
    if(!(Index%2))
    {
        State=rev::Story{};
        Model=rev::desk::StoryDesk{};
        VillageCast->ResetPoses();
        Team.Reset();
        for(int Step=0;Step<4;++Step)
            if(!rev::desk::fareFrame(State,Model,Index==2,Step))return false;
        const auto Before=State.save();
        if(!Model.key(State,"G") || !Model.takeRoadView() || Model.holdsClock() ||
           Before.empty() || Before!=State.save())return false;
        FollowPatrol();
        int32 Visible=0;
        rev::Point Location{};
        for(const auto& Member:State.people) if(Member.force==State.leader && Member.health &&
            VillageCast->FindMember(Member.id,Location)) ++Visible;
        UE_LOG(LogTemp,Display,TEXT("RV_PATROL members=%d commander=%d x=%.2f y=%.2f"),Visible,State.roadLeader(),Focus.x,Focus.y);
        if(!bPatrolCamera || Visible!=7)return false;
    }
    else
    {
        if(!Model.key(State,"K") || !Model.key(State,"I") || Model.selectedId()!=8)return false;
        if(Index==3)
        {
            int32 Tries=25;
            while(Model.selectedId()!=13 && --Tries)Model.key(State,"E");
            if(!Tries)return false;
        }
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

void ARevolutionaryController::TickVillageFrame()
{
    if (bVillageFrameDone) return;
    const double Now=FPlatformTime::Seconds();
    if (Now-VillageFrameStarted>220.)
    {
        FinishVillageFrame(15,TEXT("Capture exceeded the 220-second in-game timeout."));
        return;
    }
    if (bVillageFramePending)
    {
        const int64 Size=IFileManager::Get().FileSize(*VillageFramePath);
        if (FScreenshotRequest::IsScreenshotRequested() || Size<33)
        {
            if (Now-VillageFramePhaseStarted>30.)
                FinishVillageFrame(16,TEXT("Screenshot request did not produce a PNG within 30 seconds."));
            return;
        }
        TArray<uint8> Bytes;
        if (Size>64*1024*1024 || !FFileHelper::LoadFileToArray(Bytes,*VillageFramePath))
        {
            FinishVillageFrame(17,TEXT("Could not verify the completed PNG file."));
            return;
        }
        static constexpr uint8 Signature[]={137,80,78,71,13,10,26,10};
        static constexpr uint8 End[]={73,69,78,68,174,66,96,130};
        const auto BigEndian=[&Bytes](int32 At) {
            return (uint32(Bytes[At])<<24)|(uint32(Bytes[At+1])<<16)|(uint32(Bytes[At+2])<<8)|uint32(Bytes[At+3]);
        };
        if (Bytes.Num()<33 || FMemory::Memcmp(Bytes.GetData(),Signature,8)!=0 ||
            FMemory::Memcmp(Bytes.GetData()+12,"IHDR",4)!=0 ||
            FMemory::Memcmp(Bytes.GetData()+Bytes.Num()-8,End,8)!=0 ||
            BigEndian(16)!=uint32(VillageFrameWidth) || BigEndian(20)!=uint32(VillageFrameHeight))
        {
            FinishVillageFrame(18,TEXT("PNG signature, completeness or viewport dimensions did not match."));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_FRAME_WRITTEN index=%d width=%d height=%d path=%s"),
            VillageFrameIndex,VillageFrameWidth,VillageFrameHeight,*VillageFramePath);
        bVillageFramePending=false;
        if (VillageFrameIndex==3)
        {
            FinishVillageFrame(0,TEXT("Four PNGs verified."));
            return;
        }
        ++VillageFrameIndex;
        VillageFrameWarmup=0;VillageFramePhaseStarted=Now;
        FrameSamples.Reset();PreviousFrameTime=0;
        if(bBirchFrames) {
            if(!SetupBirch(VillageFrameIndex)) { FinishVillageFrame(75,TEXT("Birch raid failed."));return; }
        }
        else if(bPatrolFrames) {
            if(!SetupPatrol(VillageFrameIndex)) { FinishVillageFrame(72,TEXT("Patrol action failed."));return; }
        }
        else if(bWinterFrames) {
            if(!SetupWinter(VillageFrameIndex)) { FinishVillageFrame(69,TEXT("Harvest decision failed."));return; }
        }
        else if(bPromiseFrames) {
            if(!SetupPromise(VillageFrameIndex)) { FinishVillageFrame(66,TEXT("Petition response failed."));return; }
        }
        else if(bRidgeFrames) {
            if(!SetupRidge(VillageFrameIndex)) { FinishVillageFrame(63,TEXT("Ridge arrival failed."));return; }
        }
        else if(bOrdersFrames) {
            if(!SetupOrders(VillageFrameIndex)) { FinishVillageFrame(60,TEXT("Freight route failed."));return; }
        }
        else if(bHarvestFrames) {
            if(!SetupHarvest(VillageFrameIndex)) { FinishVillageFrame(57,TEXT("Farm season failed."));return; }
        }
        else if(bMillFrames) {
            if(!SetupMill(VillageFrameIndex)) { FinishVillageFrame(54,TEXT("Mill route failed."));return; }
        }
        else if (bWarFrames)
        {
            if (!SetupWar(VillageFrameIndex)) { FinishVillageFrame(50,TEXT("Council control failed.")); return; }
        }
        else if (bYardFrames || bRaisingFrames || bSawyerFrames)
        {
            if(!SetupYard(VillageFrameIndex)){ FinishVillageFrame(46,TEXT("Yard preparation failed.")); return; }
        }
        else if (bCallFrames || bPortraitFrames)
        {
            if(!SetupCall(VillageFrameIndex)) { FinishVillageFrame(44,TEXT("Care journey failed.")); return; }
        }
        else if (bTradesFrames)
        {
            if(!SetupTrade(VillageFrameIndex)) { FinishVillageFrame(40,TEXT("Shift transfer failed.")); return; }
        }
        else if (bResidentsFrames)
        {
            if(!(bOathFrames?SetupOath(VillageFrameIndex):SetupResidents(VillageFrameIndex))) { FinishVillageFrame(37,TEXT("Household action failed.")); return; }
        }
        else if (bSiteFrames || bHouseFrames)
        {
            if(!SetupHome(VillageFrameIndex)){ FinishVillageFrame(35,TEXT("Construction failed.")); return; }
        }
        else if(bShiftFrames || bStandFrames)
        {
            if(!SetWatchScene(VillageFrameIndex)) {FinishVillageFrame(32,TEXT("Shift or live watch failed."));return;}
        }
        else if (bWatchFrames)
        {
            if(!SetupWatch(VillageFrameIndex)) { FinishVillageFrame(29,TEXT("Allied patrol or service record missing.")); return; }
        }
        else if (bFareFrames || bHaulFrames)
        {
            auto& Model=Desk->SmokeDesk();
            if (!(bFareFrames?rev::desk::fareFrame(State,Model,bFeedFrames,VillageFrameIndex):
                                rev::desk::haulFrame(State,Model,VillageFrameIndex)))
            {
                FinishVillageFrame(27,TEXT("Fare outcome, delivery or commitment failed."));
                return;
            }
            if(bHaulFrames)
            {
                static constexpr double Azimuth[]={-45.,-126.,46.,-12.};
                Orbit=Azimuth[VillageFrameIndex];
                Height=VillageFrameIndex==1?5.5:6.2;
                Obliquity=1.1;
            }
            Desk->UpdateDesk(*this,State,false);
        }
        else if(bWorkFrames)
        {
            auto& Model=Desk->SmokeDesk();
            if(VillageFrameIndex==1)
            {
                if(!Model.key(State,"J") || Model.takeFocusLot()!=2)
                {
                    FinishVillageFrame(22,TEXT("Work site camera not requested."));
                    return;
                }
                ShowWorkSite(2);
            }
            else if(VillageFrameIndex==2)
            {
                if(!bObservedWorker)
                {
                    FinishVillageFrame(25,TEXT("The selected civilian was never marked in the yard."));
                    return;
                }
                if(!rev::desk::beginDelivery(State,Model))
                {
                    FinishVillageFrame(23,TEXT("Dispatch did not start."));
                    return;
                }
                FollowTeam(true);
                bCleanView=true;
                Desk->SetVisibility(ESlateVisibility::Hidden);
            }
            else
            {
                if(!rev::desk::completeDelivery(State,Model))
                {
                    FinishVillageFrame(24,TEXT("Crossing arrival or handoff failed."));
                    return;
                }
                bCleanView=false;
                Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
            }
            Desk->UpdateDesk(*this,State,false);
        }
        else if (VillageFrameIndex==1) { Focus={7,-1}; Height=20; }
        else
        {
            bCleanView=true;
            Desk->SetVisibility(ESlateVisibility::Hidden);
            if (VillageFrameIndex==2) { Focus={-18,-2}; Height=21; Obliquity=1.44; Orbit=-38; }
            else { Focus={31,0}; Height=17; Obliquity=1.54; Orbit=-58; }
        }
        SetView(0);
        return;
    }
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
    {
        VillageFrameWarmup=0;VillageFramePhaseStarted=Now;
        FrameSamples.Reset();PreviousFrameTime=0;
        return;
    }
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->GetWindow().IsValid() ||
        !GEngine->GameViewport->GetGameViewportWidget().IsValid() || !FSlateApplication::IsInitialized()) return;
    if (!GEngine->GameViewport->Viewport) return;
    if (GEngine->GameViewport->Viewport->GetSceneHDREnabled())
    {
        FinishVillageFrame(20,TEXT("PNG capture requires an SDR viewport; disable HDR output for this run."));
        return;
    }
    GetViewportSize(VillageFrameWidth,VillageFrameHeight);
    if (VillageFrameWidth<=0 || VillageFrameHeight<=0) return;
    ++VillageFrameWarmup;
    // Give the first view extra time to populate PSOs and streaming resources.
    const double WarmSeconds=VillageFrameIndex==0?5.:1.;
    if (VillageFrameWarmup<30 || Now-VillageFramePhaseStarted<WarmSeconds) return;
    if (PreviousFrameTime>0.) FrameSamples.Add((Now-PreviousFrameTime)*1000.);
    else SampleStarted=Now;
    PreviousFrameTime=Now;
    if (FrameSamples.Num()<96 || Now-SampleStarted<(bStandFrames?12.:5.)) return;
    if ((bYardFrames || bRaisingFrames || bSawyerFrames) && !CaptureYard(VillageFrameIndex)) return;
    if ((bCallFrames || bPortraitFrames) && !CaptureCall(VillageFrameIndex)) return;
    if (bTradesFrames && !CaptureTrade(VillageFrameIndex)) return;
    if(bStandFrames && VillageFrameIndex==3 && State.defense==rev::Defense::Approaching)return;
    if (bHouseFrames)
    {
        constexpr int32 SecondsAt[]={23,37,52,65};
        if (State.ticks<SecondsAt[VillageFrameIndex]*rev::Hz) return;
    }
    if ((bSiteFrames || bHouseFrames) && !CheckHomeFrame(VillageFrameIndex))
    {
        FinishVillageFrame(36,TEXT("Survey, crew, stage mesh or dwelling did not match."));return;
    }
    if (bWorkFrames && VillageFrameIndex==1)
    {
        if (!bWorkerVisible || WatchedCivilian!=3 || State.workerAt(2,3)!=3)
        {
            FinishVillageFrame(26,TEXT("Selected worker marker missing at capture time."));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("RV_WORKER_CAPTURE id=3 plot=3"));
    }
    FrameSamples.Sort();
    const int32 Count=FrameSamples.Num();
    double Total=0.;
    for (double Ms:FrameSamples) Total+=Ms;
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_FRAME_TIMING view=%d samples=%d mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f fps=%.2f"),
        VillageFrameIndex,Count,Total/Count,FrameSamples[(Count-1)/2],FrameSamples[(Count*95-1)/100],
        FrameSamples[(Count*99-1)/100],FrameSamples.Last(),1000.*Count/Total);
    const TCHAR* Names[]={TEXT("overview.png"),TEXT("village-close.png"),TEXT("panorama.png"),TEXT("crossing.png")};
    const TCHAR* WorkNames[]={TEXT("work-book.png"),TEXT("timber-yard.png"),TEXT("delivery.png"),TEXT("officer.png")};
    const TCHAR* Cash[]={TEXT("title.png"),TEXT("fare.png"),TEXT("harvest.png"),TEXT("agreement.png")};
    const TCHAR* Feed[]={TEXT("record.png"),TEXT("shift.png"),TEXT("household.png"),TEXT("decline.png")};
    const TCHAR* Route[]={TEXT("driver.png"),TEXT("unloading.png"),TEXT("turn.png"),TEXT("home.png")};
    const TCHAR* Watch[]={TEXT("bridge-watch.png"),TEXT("general.png"),TEXT("patrol.png"),TEXT("companion.png")};
    if (bWatchFrames && !(VillageFrameIndex%2) && (!bPatrolCamera || !bWorkerVisible))
    {
        FinishVillageFrame(30,TEXT("Independent commander tag outside view."));
        return;
    }
    const TCHAR* Shelter[]={TEXT("who-comes-home.png"),TEXT("shelter.png"),TEXT("relief.png"),TEXT("returned.png")};
    const TCHAR* Injury[]={TEXT("late-shift.png"),TEXT("injury.png"),TEXT("refuge.png"),TEXT("care.png")};
    const TCHAR* Stand[]={TEXT("approach.png"),TEXT("lieutenant.png"),TEXT("hold.png"),TEXT("withdrawal.png")};
    if(bShiftFrames || bStandFrames)
    {
        if(bStandFrames && ((VillageFrameIndex==1 && State.officer!=1) ||
           (VillageFrameIndex==3 && (State.defense!=rev::Defense::Won || !State.heldAt ||
                                     State.shift.duty!=rev::Duty::Finished))))
        { FinishVillageFrame(33,TEXT("Missing officer or moving defense result."));return; }
        if (bStandFrames)
            UE_LOG(LogTemp,Display,TEXT("RV_COMMAND view=%d visible=%d officer=%d"),
                VillageFrameIndex,int(bCompanyVisible),State.officer);
        const auto Live=rev::crossing::inspect(State,State.alliedReady());
        UE_LOG(LogTemp,Display,TEXT("RV_BROOK view=%d tick=%d duty=%d cover=%d jonas=%d held=%d officer=%d progress=%d fit=%d morale=%d"),
               VillageFrameIndex,State.ticks,int32(State.shift.duty),State.shift.cover,State.jonasLot(),
               State.heldAt,State.officer,State.pressure,Live.fit,Live.morale);
    }
    if (VillageFrameIndex==0 && FParse::Param(FCommandLine::Get(),TEXT("VillageUltra")))
    {
        const auto Setting=[](const TCHAR* Name) {
            const auto* Value=IConsoleManager::Get().FindConsoleVariable(Name);
            return Value?Value->GetInt():-1;
        };
        UE_LOG(LogTemp,Display,TEXT("RV_ULTRA cascades=5 contact_cm=18 shadow=%d csm=%d screen=%d"),
            Setting(TEXT("sg.ShadowQuality")),Setting(TEXT("r.Shadow.MaxCSMResolution")),Setting(TEXT("r.ScreenPercentage")));
    }
    const TCHAR* SiteViews[]={TEXT("blocked-plot.png"),TEXT("home-site.png"),TEXT("builder-cart.png"),TEXT("footing.png")};
    const TCHAR* HouseViews[]={TEXT("timber-run.png"),TEXT("foundation.png"),TEXT("raising.png"),TEXT("new-home.png")};
    if (bResidentsFrames && !(bOathFrames?CheckOath(VillageFrameIndex):CheckResidentsFrame(VillageFrameIndex)))
    {
        FinishVillageFrame(38,TEXT("Household identity or presentation failed."));
        return;
    }
    if(bBirchFrames && !CheckBirch(VillageFrameIndex)) {
        FinishVillageFrame(76,TEXT("Birch raid verification failed."));return;
    }
    const TCHAR* BirchViews[]={TEXT("birch.png"),TEXT("ambush.png"),TEXT("prize.png"),TEXT("lodge.png")};
    if(bPatrolFrames && !CheckPatrol(VillageFrameIndex)) {
        FinishVillageFrame(73,TEXT("Patrol verification failed."));return;
    }
    const TCHAR* PatrolViews[]={TEXT("muster.png"),TEXT("fieldworks.png"),TEXT("sight.png"),TEXT("volley.png")};
    if(bWinterFrames && !CheckWinter(VillageFrameIndex)) {
        FinishVillageFrame(70,TEXT("Winter household receipt failed."));return;
    }
    const TCHAR* WinterViews[]={TEXT("ruth-request.png"),TEXT("westbound.png"),TEXT("missed-share.png"),TEXT("winter-share.png")};
    if(bPromiseFrames && !CheckPromise(VillageFrameIndex)) {
        FinishVillageFrame(67,TEXT("Household pledge verification failed."));return;
    }
    const TCHAR* PromiseViews[]={TEXT("return-visit.png"),TEXT("household-offer.png"),TEXT("backing.png"),TEXT("signed-accord.png")};
    if(bRidgeFrames && !CheckRidge(VillageFrameIndex)) {
        FinishVillageFrame(64,TEXT("Orchard Ridge verification failed."));return;
    }
    const TCHAR* RidgeViews[]={TEXT("ridge-march.png"),TEXT("reed-accord.png"),TEXT("road-crew.png"),TEXT("orchard-square.png")};
    if(bOrdersFrames && !CheckOrders(VillageFrameIndex)) {
        FinishVillageFrame(61,TEXT("Grain receipt or visible freight failed."));return;
    }
    const TCHAR* OrdersViews[]={TEXT("grain-orders.png"),TEXT("mill-relief.png"),TEXT("freight-road.png"),TEXT("home-receipt.png")};
    if(bHarvestFrames && !CheckHarvest(VillageFrameIndex)) {
        FinishVillageFrame(58,TEXT("Harvest state failed."));return;
    }
    const TCHAR* HarvestViews[]={TEXT("farm-survey.png"),TEXT("farm-raising.png"),TEXT("august-field.png"),TEXT("grain-cart.png")};
    if(bMillFrames && !CheckMill(VillageFrameIndex)) {
        FinishVillageFrame(55,TEXT("Mill route state failed."));return;
    }
    const TCHAR* MillViews[]={TEXT("mill-road.png"),TEXT("mill-approach.png"),TEXT("mill-square.png"),TEXT("return-account.png")};
    if (bWarFrames && !CheckWar(VillageFrameIndex))
    { FinishVillageFrame(51,TEXT("Unexpected War Council state.")); return; }
    const TCHAR* WarViews[]={TEXT("war-council.png"),TEXT("sixth-wagon.png"),TEXT("crown-victory.png"),TEXT("independence.png")};
    const TCHAR* OathViews[]={TEXT("enlisted.png"),TEXT("rank-and-file.png"),TEXT("march-east.png"),TEXT("brook-column.png")};
    const TCHAR* ResidentsViews[]={TEXT("at-the-door.png"),TEXT("new-neighbors.png"),TEXT("first-shift.png"),TEXT("in-service.png")};
    const TCHAR* TradeViews[]={TEXT("on-the-road.png"),TEXT("furrows.png"),TEXT("shavings.png"),TEXT("at-the-bench.png")};
    const TCHAR* CallViews[]={TEXT("a-call-home.png"),TEXT("homeward.png"),TEXT("cover-shift.png"),TEXT("home-again.png")};
    const TCHAR* PortraitViews[]={TEXT("enoch.png"),TEXT("beside-the-furrows.png"),TEXT("taking-over.png"),TEXT("family-history.png")};
    const TCHAR* YardViews[]={TEXT("held-ground.png"),TEXT("timber-survey.png"),TEXT("from-stores.png"),TEXT("stone-feet.png")};
    const TCHAR* BuildViews[]={TEXT("last-turn.png"),TEXT("sleepers.png"),TEXT("raising-bents.png"),TEXT("timber-shed.png")};
    const TCHAR* SawViews[]={TEXT("yard-register.png"),TEXT("first-boards.png"),TEXT("relief-hand.png"),TEXT("back-on-shift.png")};
    const auto* Views=bBirchFrames?BirchViews:bPatrolFrames?PatrolViews:bWinterFrames?WinterViews:bPromiseFrames?PromiseViews:bRidgeFrames?RidgeViews:bOrdersFrames?OrdersViews:bHarvestFrames?HarvestViews:bMillFrames?MillViews:bWarFrames?WarViews:bYardFrames?YardViews:bRaisingFrames?BuildViews:bSawyerFrames?SawViews:bCallFrames?CallViews:bPortraitFrames?PortraitViews:bTradesFrames?TradeViews:bOathFrames?OathViews:bResidentsFrames?ResidentsViews:bSiteFrames?SiteViews:bHouseFrames?HouseViews:bStandFrames?Stand:bShiftFrames?(bCareFrames?Injury:Shelter):bWatchFrames?Watch:bHaulFrames?Route:bFeedFrames?Feed:bFareFrames?Cash:bWorkFrames?WorkNames:Names;
    if (bFareFrames || bHaulFrames || bWatchFrames)
        UE_LOG(LogTemp,Display,TEXT("RV_JOURNEY view=%d fare=%d jonas=%d bonus=%d wagon=%d leader=%d reply=%d"),
            VillageFrameIndex,State.fare(),State.jonasLot(),State.fareBonus(State.jonasLot()),State.wagon,State.leader,State.reply);
    VillageFramePath=FPaths::Combine(VillageFrameDirectory,Views[VillageFrameIndex]);
    if (IFileManager::Get().FileExists(*VillageFramePath))
    {
        FinishVillageFrame(19,TEXT("Refusing to overwrite an existing capture."));
        return;
    }
    VillageFramePhaseStarted=Now;bVillageFramePending=true;
    // Local UE 5.9 signature: filename, UI, suffix, HDR, view rect, game-viewport-only.
    FScreenshotRequest::RequestScreenshot(VillageFramePath,true,false,false,FIntRect(),true);
}
