#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Domain/Story.h"
#include "Characters/DraftTeam.h"
#include "RevolutionaryMode.generated.h"

class ACameraActor;
class UVillageCastComponent;
class URevolutionaryDeskWidget;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

UCLASS()
class ARevolutionaryMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARevolutionaryMode();
    // This game owns a viewport widget. No engine AHUD is requested.
    virtual void InitializeHUDForPlayer_Implementation(APlayerController* NewPlayer) override;
};

// A single local controller drives the same fixed-tick model in either view.
// World meshes never own inventory, health, movement orders or roster identity.
UCLASS()
class ARevolutionaryController final : public APlayerController
{
    GENERATED_BODY()
protected:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    rev::Story State;
    rev::draft::FTeam Team;
    UPROPERTY(Transient) TObjectPtr<ACameraActor> ViewCamera;
    UPROPERTY(Transient) TObjectPtr<URevolutionaryDeskWidget> Desk;
    UPROPERTY(Transient) TObjectPtr<AActor> Stage;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> DynamicPieces;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Lots;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<UStaticMesh>> MeshCache;
    double Accumulated = 0;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> FieldMaterial;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> PastureMaterial;
    double Yaw = 0, Pitch = -7, Height = 59;
    rev::Point Focus{-3,0};
    int32 LastView = -1;
    int32 WatchedCivilian = 0;
    bool bFollowTeam = false, bFollowWorker = false, bObservedWorker = false;
    bool bWorkerVisible = false, bCompanyVisible = false;
    rev::Point BeforeTeam{};
    double HomeViewZ=0.;
    double OldHeight=59.,OldOrbit=0.,OldObliquity=.65;
    void ShowWorkSite(int32 Index);
    void FollowTeam(bool Enable);
    void ShowWorkerMarker();
    void FollowPatrol();
    bool bPatrolCamera = false;
    bool bWatchFrames = false;
    bool bYardFrames=false, bRaisingFrames=false, bSawyerFrames=false;
    bool bDisplayYard=false, bDisplayYardSite=false;
    bool SetupYard(int32 Index);
    bool CaptureYard(int32 Index);
    bool TestYard();
    UStaticMeshComponent* YardMesh(rev::Point Center,bool Skeleton);
    bool bSiteFrames=false, bHouseFrames=false, bFollowBuilders=false;
    bool bTradesFrames=false, bCallFrames=false, bPortraitFrames=false;
    bool TestCall();
    bool SetupCall(int32 Index);
    bool CaptureCall(int32 Index);
    void FramePortrait();
    bool SetupTrade(int32 Index);
    bool CaptureTrade(int32 Index);
    void FrameCraft();
    bool bResidentsFrames=false;
    bool SetupResidents(int32 Index);
    bool CheckResidentsFrame(int32 Index);
    bool OpenHouseAt(FVector Origin,FVector Direction);
    bool LocateResident(int32 Civilian,rev::Point& At) const;
    bool FollowResident(int32 Civilian);
    bool bOathFrames=false;
    bool bWarFrames=false;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> FreightPieces;
    bool bFollowFreight=false, bOrdersFrames=false;
    void FollowFreight();
    void PositionFreight();
    bool TestOrders();
    bool SetupOrders(int32 Index);
    bool CheckOrders(int32 Index);
    bool bHarvestFrames=false;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> FarmPieces;
    int32 FarmDisplay=-1;
    void ViewFarm(bool WithBook);
    bool TestHarvest();
    bool SetupHarvest(int32 Index);
    bool CheckHarvest(int32 Index);
    bool bMillFrames=false, bFollowCompany=false, bMillVisible=false;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> MillPieces;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> MillCargo;
    void PlaceMill();
    void PlaceOrchard();
    void DrawRidge();
    void WatchRidge();
    bool bWatchRidge=false, bRidgeFrames=false;
    bool bBirchFrames=false, bSelectParty=false, bScoutMap=false, bWestTrail=false;
    rev::scouting::State Muster{};
    bool bReviewSawyer=false;
    bool bRangerView=false,bStayWithSawyer=false;
    double RangerOrbit=0.,RangerScale=1.;
    int32 RangerNoteUntil=0;
    std::string RangerNote;
    bool ReadRiders();
    void RangerCamera(float Seconds);
    void RiderHud();
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> CachePieces;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> ClinicPieces;
    void DrawFieldCache();
    bool bHomeView=false;
    void HomeHud();
    void HomeCamera();
    bool ReadHome();
    bool SetupHomeFront(int32 Index);
    void FrameClearing();
    bool SetupRiders(int32 Index);
    int32 PickScout=0, RaidChatter=0, RaidSound=-1;
    int32 HeardCargo=0;
    rev::Point HeardTow{};
    rev::draft::FTeam PrizeTeam;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> PrizeCart;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LodgeProps;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RoadProps;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RaidPacks;
    void OpenScoutRoll();
    void ReadRaid();
    void DrawRaid();
    void RaidHud();
    bool TestBirch();
    bool SetupBirch(int32 Index);
    bool CheckBirch(int32 Index);
    bool bPatrolFrames=false, bSurveyWatch=false, bWatchAim=false;
    int32 HeardTick=-1, HeardWave=0, HeardShots=0, HeardVolley=0, HeardReload=0, HeardWound=0;
    uint32 HeardEnemies=0;
    void WatchAudio();
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> WatchWorks;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> TrailProps;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> WatchWeapon;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> WatchFire;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> WatchRanks;
    float WatchShoulder=0;
    rev::frontier::Site WatchPlan{};
    std::string WatchStamp, WatchLine;
    int32 WatchSpeaker=0, WatchUntil=0;
    float WatchMouseX=-1,WatchMouseY=-1;
    bool SetupPatrol(int32 Index);
    bool CheckPatrol(int32 Index);
    bool TestPatrol();
    void ReadWatch();
    void FocusWatch();
    void DrawWatch();
    void WatchHud();
    void PoseWatch();
    rev::Point WatchAim() const;
    bool bWinterFrames=false;
    bool TestWinter();
    bool SetupWinter(int32 Index);
    bool CheckWinter(int32 Index);
    bool bPromiseFrames=false;
    bool TestPromise();
    bool SetupPromise(int32 Index);
    bool CheckPromise(int32 Index);
    bool TestRidge();
    bool SetupRidge(int32 Index);
    bool CheckRidge(int32 Index);
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RidgeDebris;
    void DrawMill();
    void TrackCompany();
    bool TestMill();
    bool SetupMill(int32 Index);
    bool CheckMill(int32 Index);
    std::string WarChoice;
    bool TestWar();
    bool SetupWar(int32 Index);
    bool CheckWar(int32 Index);
    bool SetupOath(int32 Index);
    bool CheckOath(int32 Index);
    bool TestResidents();
    bool SetupHome(int32 Index);
    bool CheckHomeFrame(int32 Index);
    bool bShiftFrames=false, bCareFrames=false, bStandFrames=false;
    void CenterCrossing();
    bool SetWatchScene(int32 Index);
    bool SetupWatch(int32 Index);
    bool bPointerMode = false, bCleanView = false;
    double Orbit = 0, Obliquity = .65;
    TArray<double> FrameSamples;
    double PreviousFrameTime = 0, SampleStarted = 0;
    TArray<FVector> DisplayLots;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> SurveyPieces;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> SitePieces;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> TimberCart;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> CartWheels;
    struct ClearedPlant { TWeakObjectPtr<class UInstancedStaticMeshComponent> Batch; int32 Index; FTransform Pose; };
    TArray<ClearedPlant> ClearedPlants;
    rev::Point DisplaySite{}, DisplayAim{};
    int32 DisplayStage=-1, DisplaySurvey=-1, LastCartTick=-1;
    void DrawHomestead();
    void ShowHomestead();
    void ClearFrontage();
    UPROPERTY(Transient) TObjectPtr<UVillageCastComponent> VillageCast;
    bool bVillageFrame=false, bVillageFramePending=false, bVillageFrameDone=false, bWorkFrames=false;
    bool bFareFrames=false, bFeedFrames=false, bHaulFrames=false;
    int32 VillageFrameIndex=0, VillageFrameWarmup=0, VillageFrameWidth=0, VillageFrameHeight=0;
    double VillageFrameStarted=0, VillageFramePhaseStarted=0;
    FString VillageFrameDirectory, VillageFramePath;
    void TickVillageFrame();
    void FinishVillageFrame(uint8 Status,const TCHAR* Reason);
    void SetupStage();
    void DrawVillage();
    void SetView(float Seconds);
    void ReadActions();
    bool RestorePlayer(bool Previous);
    void UpdateLots();
    UStaticMeshComponent* Piece(const TCHAR* Shape, rev::Point At, double Z, FVector Size,
                                uint32 Tint, double Heading=0, const TCHAR* KitId=nullptr);
    void MovePiece(int32 Index, rev::Point At, double Z, bool bVisible=true, double Heading=0);
};
