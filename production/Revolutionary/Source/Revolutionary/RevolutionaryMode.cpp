#include "RevolutionaryMode.h"
#include "VillageScenery.h"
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
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformMisc.h"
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

void ARevolutionaryController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    bWorkFrames=FParse::Param(FCommandLine::Get(),TEXT("WorkFrames"));
    bVillageFrame=bWorkFrames || FParse::Param(FCommandLine::Get(),TEXT("VillageFrame"));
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
    FString TestId;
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
                Ok=Journal.restore(Older,true)==Result::Previous && Older.save()==State.save() &&
                   Journal.restore(State)==Result::Loaded && rev::desk::shiftSnapshot(Expected,Script) &&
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
        if (!Desk->SmokeDesk().key(State,"Enter") || Desk->AtTitle())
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
        CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent())->SetForwardShadingPriority(1);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1,.88f,.70f));
    }
    auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>();
    if (Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->SetActorRotation(FRotator(-58,215,0));
        Fill->GetLightComponent()->SetIntensity(1.28f);
        Fill->GetLightComponent()->SetCastShadows(false);
        CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent())->SetAtmosphereSunLight(false);
        Fill->GetLightComponent()->SetLightColor(FLinearColor(.64f,.80f,1));
    }
    if (auto* Mist=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        Mist->GetComponent()->SetFogDensity(.024f);
        Mist->GetComponent()->SetFogInscatteringColor(Pigment(0x98b9c7));
    }
    Piece(TEXT("Cube"),{-465.5,0},-.51,{1000,2000,1},0x697e45);
    Piece(TEXT("Cube"),{541.5,0},-.51,{1000,2000,1},0x71804a);
    Piece(TEXT("Cube"),{38,0},-.30,{7,2000,.15},0x476f82);
    Piece(TEXT("Cube"),{-91,0},0,{250,5,.03},0xaf9065);
    Piece(TEXT("Cube"),{166.5,0},0,{250,5,.03},0xaf9065);
    // Preserve the nine-metre crossing used by the existing navigation domain.
    for (int32 Plank=0; Plank<26; ++Plank)
        Piece(TEXT("Cube"),{33.2+Plank*.385,0},.01,{.378,9,.12},Plank%3==0?0x97704e:0xb18c62);
    for (double Side : {-4.5,4.5})
    {
        Piece(TEXT("Cube"),{38,Side},.6,{10,.14,.18},0x55371f);
        for (int32 Post=0;Post<6;++Post)
            Piece(TEXT("Cube"),{33.2+1.92*Post,Side},.46,{.18,.2,1.08},0x775436);
    }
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
    Grove.Grove();
    Grove.Foothills();
    Grove.Roads();
    Grove.Meadow();
    Grove.FarBank();
    Grove.Commit(Stage.Get(),FieldMaterial.Get());
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.78,{3.4,1.6,1.5},0x754726,0,TEXT("SupplyWagon")));
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.68,{3.4,1.6,1.25},0x98734e,0,TEXT("SupplyWagonEmpty")));
    Team.Setup(Stage.Get(),FieldMaterial.Get());
    VillageCast=NewObject<UVillageCastComponent>(Stage.Get());
    VillageCast->RegisterComponent();
    VillageCast->Prepare();
}

void ARevolutionaryController::UpdateLots()
{
    uint32 Mask=0;
    for (const auto& B:State.buildings) Mask=(Mask<<2)|static_cast<uint32>(B.kind);
    if (Mask==DisplayMask && DisplayCount==static_cast<int32>(State.buildings.size())) return;
    DisplayMask=Mask; DisplayCount=static_cast<int32>(State.buildings.size());
    for (auto& Part:Lots) if (Part) Part->DestroyComponent();
    Lots.Reset();
    rev::scenery::FPlanting Scenery;
    for (const auto& B:State.buildings)
    {
        const bool Farm=B.kind==rev::Kind::Farm;
        const bool Wood=B.kind==rev::Kind::Lumber;
        const double Side=B.pos.y>0?1.:-1.;
        const double PathLength=FMath::Abs(B.pos.y)-2.;
        Lots.Add(Piece(TEXT("Cube"),{B.pos.x,Side*(2+PathLength*.5)},0,{2.25,PathLength,.018},0xb19a74));
        if (Wood)
        {
            Scenery.Timber(B.pos.x,B.pos.y);
            continue;
        }
        const TCHAR* Asset=Farm?TEXT("EnglishBarn"):
            B.kind==rev::Kind::Workshop?TEXT("VillageSmithy"):TEXT("TimberDwelling");
        auto* Building=Piece(TEXT("Cube"),B.pos,1.8,FVector(7,6,3.6),
            Farm?0x994735:0xdac097,B.pos.y<0?90:-90,Asset);
        Lots.Add(Building);
        if (!Building->ComponentHasTag(TEXT("Kit")))
            Lots.Add(Piece(TEXT("Cube"),B.pos,3.95,{7.5,6.6,.7},0x474241));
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
    if (bVisible) Part->SetWorldLocationAndRotation(WorldPoint(At,Part->ComponentHasTag(TEXT("Kit"))?0.:Z),
        FRotator(0,Heading,0));
}

void ARevolutionaryController::DrawVillage()
{
    UpdateLots();
    const bool Loaded=State.cargo.food>0 || State.cargo.ammunition>0;
    const double Heading=State.wagon<rev::Hz*22?0.:180.;
    MovePiece(0,State.wagonPosition(),.78,Loaded,Heading);
    MovePiece(1,State.wagonPosition(),.68,!Loaded,Heading);
    const auto Cart=State.wagonPosition();
    Team.Update(Cart.x,Cart.y,Heading,State.ticks,State.wagon);
    VillageCast->Present(State,State.occupied());
}
void ARevolutionaryController::ReadActions()
{
    using rev::disk::Result;
    if (!Desk->AtTitle() && !Desk->HoldsClock() && WasInputKeyJustPressed(EKeys::F10))
    {
        bCleanView=!bCleanView;
        Desk->SetVisibility(bCleanView?ESlateVisibility::Hidden:ESlateVisibility::HitTestInvisible);
    }
    // Keep the camera and simulation live, but never click an invisible command.
    if (bCleanView) return;
    if (!Desk->AtTitle() && WasInputKeyJustPressed(EKeys::F5))
    {
        const Result Saved=rev::disk::saveStory(State);
        Desk->Notify(Saved==Result::Saved?"Return Fare saved.":Saved==Result::Unsupported?
            "Newer chapter format. Slots protected.":"Could not verify the save. Previous copy preserved.");
        Desk->UpdateDesk(*this,State,false);
        return;
    }
    if (WasInputKeyJustPressed(EKeys::F9))
    {
        const Result Loaded=rev::disk::loadStory(State,IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
        if (Loaded==Result::Loaded || Loaded==Result::Recovered || Loaded==Result::Previous)
        {
            LastView=-1; Focus=State.band; Accumulated=0.;
            VillageCast->ResetPoses();
            Desk->ResetDesk();
            Desk->Notify(Loaded==Result::Loaded?"Return Fare restored.":Loaded==Result::Previous?
                "Restored previous chapter save.":"Recovered chapter from intact save.");
        }
        else Desk->Notify(Loaded==Result::NoPrevious?"No earlier chapter save.":Loaded==Result::Unsupported?
            "Chapter requires a newer build.":"No valid chapter save available.");
        Desk->UpdateDesk(*this,State,false);
        return;
    }
    Desk->UpdateDesk(*this,State,true);
    const int FocusLot=Desk->SmokeDesk().takeFocusLot();
    if (FocusLot>=0 && FocusLot<int(State.buildings.size()))
    {
        if(State.officer) State.control(0);
        const auto& Lot=State.buildings[FocusLot];
        Focus=Lot.pos;
        if(Lot.kind==rev::Kind::Farm && Focus.x < -21.) Focus.x-=10.;
        else if(Lot.kind!=rev::Kind::House) Focus.y+=Focus.y>0?-2.:2.;
        Height=16; Orbit=Focus.y>0?165.:-15.; Obliquity=.95;
    }
    if (Desk->ConsumedDeskInput() || Desk->HoldsClock()) return;
    if (!State.officer && WasInputKeyJustPressed(EKeys::RightMouseButton) && !Desk->BlocksWorldPointer())
    {
        FVector Origin, Direction;
        if (DeprojectMousePositionToWorld(Origin,Direction) && Direction.Z<-.001)
        {
            const FVector Hit=(Origin-Direction*(Origin.Z/Direction.Z))*.01;
            State.order(FVector::Dist2D(Hit,FVector(38,0,0))<=4.5?rev::Crossing:rev::Point{Hit.X,Hit.Y});
            Desk->UpdateDesk(*this,State,false);
        }
    }

}

void ARevolutionaryController::SetView(float Seconds)
{
    const auto* Person=State.find(State.officer);
    const bool Pointer=!Person || Desk->HoldsClock();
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
        if (LastView!=State.officer) { Yaw=0; Pitch=-7; }
        LastView=State.officer;
    }
    const double Forward=(IsInputKeyDown(EKeys::W)?1.:0.)-(IsInputKeyDown(EKeys::S)?1.:0.);
    const double Right=(IsInputKeyDown(EKeys::D)?1.:0.)-(IsInputKeyDown(EKeys::A)?1.:0.);
    const double Speed=IsInputKeyDown(EKeys::LeftShift)?1.8:1.;
    if (Person)
    {
        if (!Pointer)
        {
            float DX=0,DY=0;
            GetInputMouseDelta(DX,DY);
            Yaw+=DX*.17;
            Pitch=FMath::Clamp(Pitch+DY*.17,-75.,75.);
            const FVector Move=FRotator(0,Yaw,0).RotateVector(FVector(Forward,Right,0).GetSafeNormal())
                *Seconds*Speed*3.5*(State.slow?.25:1.);
            if (!Move.IsNearlyZero()) State.walk({Move.X,Move.Y});
        }
        ViewCamera->GetCameraComponent()->SetFieldOfView(88);
        ViewCamera->SetActorLocationAndRotation(WorldPoint(Person->pos,1.66),FRotator(Pitch,Yaw,0));
    }
    else
    {
        if (!bVillageFrame && !Desk->HoldsClock())
        {
            Orbit=FRotator::NormalizeAxis(Orbit+Seconds*50.*(int(IsInputKeyDown(EKeys::Right))-int(IsInputKeyDown(EKeys::Left))));
            Obliquity=FMath::Clamp(Obliquity+Seconds*(int(IsInputKeyDown(EKeys::Down))-int(IsInputKeyDown(EKeys::Up))),.18,1.65);
            const FVector Pan=FRotator(0,Orbit,0).RotateVector(FVector(Right,-Forward,0))*Seconds*Speed*23;
            Focus.x=FMath::Clamp(Focus.x+Pan.X,-48.,86.);
            Focus.y=FMath::Clamp(Focus.y+Pan.Y,-40.,40.);
            if (WasInputKeyJustPressed(EKeys::Home)) { Focus={-3,0}; Height=59; Orbit=0; Obliquity=.65; }
            if (WasInputKeyJustPressed(EKeys::MouseScrollUp)) Height=FMath::Max(12.,Height-5.);
            if (WasInputKeyJustPressed(EKeys::MouseScrollDown)) Height=FMath::Min(90.,Height+5.);
        }
        if (bWorkFrames && VillageFrameIndex==2)
        {
            Focus=State.wagonPosition();
            Focus.x+=.9;
            Height=6.2; Obliquity=1.27; Orbit=-26;
        }
        ViewCamera->GetCameraComponent()->SetFieldOfView(70);
        const FVector Aim=WorldPoint(Focus,0);
        const FVector Eye=Aim+FRotator(0,Orbit,0).RotateVector(FVector(0,Height*Obliquity,Height)*100.);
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
    if (!Desk->HoldsClock() && !State.paused)
    {
        Accumulated+=DT*rev::Hz*(State.slow?.25:1.);
        const int32 Whole=FMath::FloorToInt(Accumulated);
        Accumulated-=Whole;
        State.step(Whole);
    }
    SetView(DT);
    DrawVillage();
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
        if(bWorkFrames)
        {
            auto& Model=Desk->SmokeDesk();
            if(VillageFrameIndex==1)
            {
                if(!Model.key(State,"J") || Model.takeFocusLot()!=2)
                {
                    FinishVillageFrame(22,TEXT("Work site camera not requested."));
                    return;
                }
                Focus={17.,13.}; Height=16; Obliquity=.95; Orbit=165.;
            }
            else if(VillageFrameIndex==2)
            {
                if(!rev::desk::beginDelivery(State,Model))
                {
                    FinishVillageFrame(23,TEXT("Dispatch did not start."));
                    return;
                }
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
    if (FrameSamples.Num()<96 || Now-SampleStarted<5.) return;
    FrameSamples.Sort();
    const int32 Count=FrameSamples.Num();
    double Total=0.;
    for (double Ms:FrameSamples) Total+=Ms;
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_FRAME_TIMING view=%d samples=%d mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f fps=%.2f"),
        VillageFrameIndex,Count,Total/Count,FrameSamples[(Count-1)/2],FrameSamples[(Count*95-1)/100],
        FrameSamples[(Count*99-1)/100],FrameSamples.Last(),1000.*Count/Total);
    const TCHAR* Names[]={TEXT("overview.png"),TEXT("village-close.png"),TEXT("panorama.png"),TEXT("crossing.png")};
    const TCHAR* WorkNames[]={TEXT("work-book.png"),TEXT("timber-yard.png"),TEXT("delivery.png"),TEXT("officer.png")};
    VillageFramePath=FPaths::Combine(VillageFrameDirectory,bWorkFrames?WorkNames[VillageFrameIndex]:Names[VillageFrameIndex]);
    if (IFileManager::Get().FileExists(*VillageFramePath))
    {
        FinishVillageFrame(19,TEXT("Refusing to overwrite an existing capture."));
        return;
    }
    VillageFramePhaseStarted=Now;bVillageFramePending=true;
    // Local UE 5.9 signature: filename, UI, suffix, HDR, view rect, game-viewport-only.
    FScreenshotRequest::RequestScreenshot(VillageFramePath,true,false,false,FIntRect(),true);
}
