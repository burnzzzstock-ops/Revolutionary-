#include "RevolutionaryMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/StorySmoke.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformMisc.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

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
    bAutoManageActiveCameraTarget = false;
    ViewCamera = GetWorld()->SpawnActor<ACameraActor>();
    Stage = GetWorld()->SpawnActor<AActor>();
    if (!Stage || !ViewCamera) { UE_LOG(LogTemp,Error,TEXT("Village stage failed")); return; }
    USceneComponent* Origin = NewObject<USceneComponent>(Stage);
    Stage->SetRootComponent(Origin);
    Origin->RegisterComponent();
    SetupStage();
    ViewCamera->GetCameraComponent()->bConstrainAspectRatio = false;
    SetViewTarget(ViewCamera);
    Desk = CreateWidget<URevolutionaryDeskWidget>(this,URevolutionaryDeskWidget::StaticClass());
    if (!Desk) { UE_LOG(LogTemp,Error,TEXT("Village widget failed")); return; }
    Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    Desk->AddToViewport();
    Desk->UpdateDesk(*this,State,false);
    SetView(0);
    DrawVillage();
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_STAGE_READY members=%d"),State.count());
    if (FParse::Param(FCommandLine::Get(),TEXT("VillageSmoke")))
    {
        const bool Ok=rev::desk::runStorySmoke(State,Desk->SmokeDesk());
        SetView(0); DrawVillage();
        Desk->UpdateDesk(*this,State,false);
        if (Ok) UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_SMOKE_PASS"));
        else UE_LOG(LogTemp,Error,TEXT("REVOLUTIONARY_SMOKE_FAILED"));
        FPlatformMisc::RequestExitWithStatus(false, Ok?0:1,TEXT("Revolutionary village smoke"));
    }
}

void ARevolutionaryController::EndPlay(const EEndPlayReason::Type Reason)
{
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
        if (auto* Material=Part->CreateDynamicMaterialInstance(0))
            Material->SetVectorParameterValue(TEXT("Color"),Pigment(Tint));
    }
    return Part;
}

void ARevolutionaryController::SetupStage()
{
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    if (Sun)
    {
        Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Sun->SetActorRotation(FRotator(-43,32,0));
        Sun->GetLightComponent()->SetIntensity(4.5f);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1,.88f,.70f));
    }
    auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>();
    if (Fill)
    {
        Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        Fill->SetActorRotation(FRotator(-58,215,0));
        Fill->GetLightComponent()->SetIntensity(1.9f);
        Fill->GetLightComponent()->SetCastShadows(false);
        Fill->GetLightComponent()->SetLightColor(FLinearColor(.64f,.80f,1));
    }
    if (auto* Mist=GetWorld()->SpawnActor<AExponentialHeightFog>())
    {
        Mist->GetComponent()->SetFogDensity(.024f);
        Mist->GetComponent()->SetFogInscatteringColor(Pigment(0x98b9c7));
    }
    Piece(TEXT("Cube"),{-26,0},-.51,{121,180,1},0x82965b);
    Piece(TEXT("Cube"),{90,0},-.51,{97,180,1},0x84995e);
    Piece(TEXT("Cube"),{38,0},-.30,{7,180,.15},0x476f82);
    Piece(TEXT("Cube"),{-7,0},0,{83,5,.03},0xb99a72);
    Piece(TEXT("Cube"),{65,0},0,{47,5,.03},0xb99a72);
    // The authored 3m bridge is a separate import test. Keep the 9m gameplay deck here.
    Piece(TEXT("Cube"),rev::Crossing,.01,{10,9,.12},0x91704d);
    for (double Side : {-4.5,4.5})
        Piece(TEXT("Cube"),{38,Side},.6,{10,.14,.18},0x55371f);
    Piece(TEXT("Cube"),{0,-6},1.7,{6,6,3.4},0x8d4e34,90,TEXT("TimberDwelling"));
    Piece(TEXT("Cube"),{56,7},1.8,{6,5,3.6},0xddc49e,-90,TEXT("VillageSmithy"));
    Piece(TEXT("Cube"),{54,3},.5,{1,1,1},0xa47947,0,TEXT("Crate"));
    Piece(TEXT("Cylinder"),{55,3},.55,{.8,.8,1.1},0x614434,0,TEXT("Barrel"));
    FRandomStream Forest(1775);
    for (int32 I=0;I<140;++I)
    {
        const double X=Forest.FRandRange(-68.f,95.f);
        if (FMath::Abs(X-38.)<5) continue;
        const double Y=Forest.FRandRange(35.f,72.f)*(I%2?1.:-1.);
        const double H=Forest.FRandRange(4.f,9.f);
        Piece(TEXT("Cylinder"),{X,Y},H*.25,{.55,.55,H*.5},0x66462c);
        Piece(TEXT("Sphere"),{X,Y},H*.7,{H*.66,H*.66,H*.85},I%3==0?0x405c31:0x57733a);
    }
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.78,{3.4,1.6,1.5},0x754726,0,TEXT("SupplyWagon")));
    DynamicPieces.Add(Piece(TEXT("Cube"),{},.68,{3.4,1.6,1.25},0x98734e,0,TEXT("SupplyWagonEmpty")));
    for (int32 I=0;I<18;++I)
        DynamicPieces.Add(Piece(TEXT("Cylinder"),{},.85,{.64,.64,1.65},0xac4034));
    for (int32 I=0;I<6;++I)
        DynamicPieces.Add(Piece(TEXT("Cylinder"),{},.8,{.5,.5,1.55},0xceaa7b));
}

void ARevolutionaryController::UpdateLots()
{
    uint32 Mask=0;
    for (const auto& B:State.buildings) Mask=(Mask<<2)|static_cast<uint32>(B.kind);
    if (Mask==DisplayMask && DisplayCount==static_cast<int32>(State.buildings.size())) return;
    DisplayMask=Mask; DisplayCount=static_cast<int32>(State.buildings.size());
    for (auto& Part:Lots) if (Part) Part->DestroyComponent();
    Lots.Reset();
    for (const auto& B:State.buildings)
    {
        const bool Farm=B.kind==rev::Kind::Farm;
        const bool Wood=B.kind==rev::Kind::Lumber;
        const TCHAR* Asset=Farm?TEXT("EnglishBarn"):Wood?nullptr:
            B.kind==rev::Kind::Workshop?TEXT("VillageSmithy"):TEXT("TimberDwelling");
        auto* Building=Piece(TEXT("Cube"),B.pos,Wood?.8:1.8,Wood?FVector(7,4,1.6):FVector(7,6,3.6),
            Farm?0x994735:Wood?0x977351:0xdac097, B.pos.y<0?90:-90,Asset);
        Lots.Add(Building);
        if (!Building->ComponentHasTag(TEXT("Kit")) && !Wood)
            Lots.Add(Piece(TEXT("Cube"),B.pos,3.95,{7.5,6.6,.7},0x474241));
        if (Farm) for (int32 Row=0;Row<6;++Row)
            Lots.Add(Piece(TEXT("Cube"),{B.pos.x-8.2+Row*.45,B.pos.y},.12,{.31,7,.35},0xc5a04d));
    }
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
    for (int32 I=0;I<18;++I)
        MovePiece(I+2,{State.enemyX()+I/6*1.3,(I%6-2.5)*1.35},.85,State.defense==rev::Defense::Approaching);
    for (int32 I=0;I<6;++I)
    {
        auto P=State.buildings[I].pos;
        double U=.5+.5*FMath::Sin(State.ticks*.014+I);
        MovePiece(I+20,{P.x*(1.-U),P.y*(1.-U)+(P.y<0?-4.:4.)*U},.8,State.workers()>I);
    }
    int32 Index=0;
    for (const auto& M:State.people)
    {
        if (M.force || M.health<=0) continue;
        if (Index==ArmyPieces)
        {
            DynamicPieces.Add(Piece(TEXT("Cylinder"),{},.76,{.53,.53,1.45},0x284a66));
            DynamicPieces.Add(Piece(TEXT("Sphere"),{},1.60,{.34,.34,.37},0xc88f6d));
            DynamicPieces.Add(Piece(TEXT("Cylinder"),{},1.78,{.53,.53,.10},0x242b30));
            ++ArmyPieces;
        }
        const int32 Base=26+Index*3;
        const bool Show=M.id!=State.officer;
        MovePiece(Base,M.pos,.76,Show);
        MovePiece(Base+1,M.pos,1.60,Show);
        MovePiece(Base+2,M.pos,1.78,Show);
        ++Index;
    }
    for (int32 I=26+Index*3;I<DynamicPieces.Num();++I) DynamicPieces[I]->SetVisibility(false);
}
void ARevolutionaryController::ReadActions()
{
    using rev::disk::Result;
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
    if (WasInputKeyJustPressed(EKeys::Home)) { Focus={15,0}; Height=48; }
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
        if (!Desk->HoldsClock())
        {
            Focus.x=FMath::Clamp(Focus.x+Right*Seconds*Speed*23,-48.,86.);
            Focus.y=FMath::Clamp(Focus.y-Forward*Seconds*Speed*23,-40.,40.);
            if (WasInputKeyJustPressed(EKeys::MouseScrollUp)) Height=FMath::Max(12.,Height-5.);
            if (WasInputKeyJustPressed(EKeys::MouseScrollDown)) Height=FMath::Min(90.,Height+5.);
        }
        ViewCamera->GetCameraComponent()->SetFieldOfView(70);
        const FVector Aim=WorldPoint(Focus,0);
        const FVector Eye=Aim+FVector(0,Height*.65,Height)*100.;
        ViewCamera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    }
}

void ARevolutionaryController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!Desk || !ViewCamera || !Stage) return;
    ReadActions();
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
}


