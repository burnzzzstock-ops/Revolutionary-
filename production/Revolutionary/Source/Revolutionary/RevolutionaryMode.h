#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Domain/Story.h"
#include "RevolutionaryMode.generated.h"

class ACameraActor;
class UVillageCastComponent;
class URevolutionaryDeskWidget;
class UStaticMeshComponent;
class UStaticMesh;

UCLASS()
class ARevolutionaryMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARevolutionaryMode();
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
    UPROPERTY(Transient) TObjectPtr<ACameraActor> ViewCamera;
    UPROPERTY(Transient) TObjectPtr<URevolutionaryDeskWidget> Desk;
    UPROPERTY(Transient) TObjectPtr<AActor> Stage;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> DynamicPieces;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Lots;
    UPROPERTY(Transient) TMap<FString,TObjectPtr<UStaticMesh>> MeshCache;
    double Accumulated = 0;
    double Yaw = 0, Pitch = -7, Height = 48;
    rev::Point Focus{15,0};
    int32 LastView = -1;
    bool bPointerMode = false;
    uint32 DisplayMask = 0;
    int32 DisplayCount = -1;
    UPROPERTY(Transient) TObjectPtr<UVillageCastComponent> VillageCast;
    void SetupStage();
    void DrawVillage();
    void SetView(float Seconds);
    void ReadActions();
    void UpdateLots();
    UStaticMeshComponent* Piece(const TCHAR* Shape, rev::Point At, double Z, FVector Size,
                                uint32 Tint, double Heading=0, const TCHAR* KitId=nullptr);
    void MovePiece(int32 Index, rev::Point At, double Z, bool bVisible=true, double Heading=0);
};

