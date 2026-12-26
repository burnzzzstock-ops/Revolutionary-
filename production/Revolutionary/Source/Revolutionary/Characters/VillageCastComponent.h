#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CastFrame.h"
#include "VillageCastComponent.generated.h"

namespace rev::skirmish { struct State; }
namespace rev::cast::road { struct Rank; }
namespace rev { struct Story; }
namespace rev::orchardeconomy { struct State; }
namespace rev::regionalfarm { struct State; }
namespace rev::harvestcontract { struct State; }
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimSequence;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UPoseableMeshComponent;
class UInstancedStaticMeshComponent;

USTRUCT()
struct FRVStageFigure {
    GENERATED_BODY()
    UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> Skin;
    UPROPERTY(Transient) TObjectPtr<UPoseableMeshComponent> WorkSkin;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Head;
    rev::cast::Motion Motion;
    rev::Point From, Display;
    double OldYaw=0., DisplayYaw=0.;
    int32 PortraitId = 0;
    int32 LookId = -1;
    int32 LastClip = -1;
    bool bVisibleThisFrame = false;
};

UCLASS()
class UVillageCastComponent final : public UActorComponent {
    GENERATED_BODY()
  public:
    void Prepare();
    void Present(const rev::Village &Village,bool Occupied=false,rev::economy::CartHelp Help={},bool MillOpen=false,double Fraction=1.,
                 const rev::regionalfarm::State* Farm=nullptr, const rev::harvestcontract::State* Contracts=nullptr,
                 const rev::orchardeconomy::State* Ridge=nullptr,const rev::skirmish::State* Patrol=nullptr,bool Ambush=false,bool ShowOfficer=false,
                 const rev::Story* Expedition=nullptr);
    bool Carrier(int32 Id,rev::Point& At,double& Yaw) const {
        const auto* Person=Figures.Find(Id);
        if(!Person || !Person->bVisibleThisFrame)return false;
        At=Person->Display;Yaw=Person->DisplayYaw;
        return true;
    }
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
    bool CheckPortrait(int32 Key,int32 Id,bool bWorking=false) const;

  private:
    UPROPERTY(Transient) TMap<int32, FRVStageFigure> Figures;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Officer;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Militia;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Civil;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Enoch;
    UPROPERTY(Transient) TObjectPtr<USkeletalMesh> Reuben;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Idle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walk;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Coats;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> BodyShape;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> HeadShape;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> BoxShape;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> EarShape;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> WorkTint;
    UPROPERTY(Transient) TMap<uint32,TObjectPtr<UInstancedStaticMeshComponent>> PropBatches;
    TMap<uint32,TArray<FTransform>> PropPoses;
    std::vector<rev::cast::Figure> Frame;
    double FrontYaw = 0;
    bool bReady = false;
    USkeletalMesh* PortraitMesh(int32 Id) const;
    void Bind(FRVStageFigure &Row, const rev::cast::Figure &Person,int32 PortraitId);
    void Release(FRVStageFigure &Row);
    void PoseWorker(FRVStageFigure& Row,const rev::craft::Cue& Cue,const FVector& Feet,bool bRefresh);
    void PoseHands(FRVStageFigure& Row,const rev::craft::Hands& Hands,double Weight,bool bRefresh,bool bMounted=false);
    void PoseCourier(FRVStageFigure& Row,const FVector& Feet,double Speed,int32 Tick);
    void PoseFieldKit(const rev::cast::road::Rank& Rank,const FVector& Feet,double Heading,bool bWalk);
    void PosePennant(const FVector& Feet,double Heading,int32 Tick);
    void UploadProps();
};
