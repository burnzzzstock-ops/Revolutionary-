#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CastFrame.h"
#include "VillageCastComponent.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class UMaterialInstanceDynamic;
class UStaticMesh;

USTRUCT()
struct FRVStageFigure {
    GENERATED_BODY()
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Skin;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Head;
    rev::cast::Motion Motion;
    int32 LookId = -1;
    int32 LastClip = -1;
    bool bVisibleThisFrame = false;
};

UCLASS()
class UVillageCastComponent final : public UActorComponent {
    GENERATED_BODY()
  public:
    void Prepare();
    void Present(const rev::Village &Village,bool Occupied=false);
    void ResetPoses();
    bool Ready() const { return bReady; }
    bool FindMember(int32 Id,rev::Point& Location) const
    {
        const auto* Person = Id>0 ? Figures.Find(Id) : nullptr;
        if (!Person || !Person->bVisibleThisFrame) return false;
        Location=Person->Motion.at;
        return true;
    }
    bool FindCivilian(int32 Id,rev::Point& Location) const
    {
        const auto* Person = Id>0 ? Figures.Find(rev::cast::CivilBase + Id) : nullptr;
        if (!Person || !Person->bVisibleThisFrame) return false;
        Location=Person->Motion.at;
        return true;
    }
    bool Smoke(bool bRequireWalk = false) const;

  private:
    UPROPERTY(Transient) TMap<int32, FRVStageFigure> Figures;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Officer;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Civil;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Idle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walk;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Coats;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> BodyShape;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> HeadShape;
    std::vector<rev::cast::Figure> Frame;
    double FrontYaw = 0;
    bool bReady = false;
    void Bind(FRVStageFigure &Row, const rev::cast::Figure &Person);
    void Release(FRVStageFigure &Row);
};
