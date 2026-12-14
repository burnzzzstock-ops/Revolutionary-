#include "VillageCastComponent.h"
#include "AlliedPatrol.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ReferenceSkeleton.h"

namespace {
using Look = rev::cast::Look;
template <class T> T *CharacterAsset(const TCHAR *Name) {
    const FString Path = FString::Printf(TEXT("/Game/Revolutionary/Characters/AlderBrook/%s.%s"), Name, Name);
    return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}
bool CheckSkin(const USkeletalMesh *Mesh, double &Heading) {
    if (!Mesh || !Mesh->GetSkeleton() || Mesh->GetMaterials().Num() != 1 || Mesh->GetLODNum() < 2)
        return false;
    const auto &Bones = Mesh->GetRefSkeleton();
    if (Bones.GetRawBoneNum() != 22 || Bones.GetBoneName(0) != FName(TEXT("root")))
        return false;
    const int32 Foot = Bones.FindBoneIndex(TEXT("foot_l"));
    const int32 Toe = Bones.FindBoneIndex(TEXT("ball_l"));
    if (Foot == INDEX_NONE || Toe == INDEX_NONE || Bones.GetParentIndex(Toe) != Foot)
        return false;
    // Derive actual facing from the imported reference pose, including converted axes.
    const auto &Pose = Bones.GetRefBonePose();
    FTransform Leg = Pose[Foot];
    for (int32 Id = Bones.GetParentIndex(Foot); Id != INDEX_NONE; Id = Bones.GetParentIndex(Id))
        Leg = Leg * Pose[Id];
    const FVector Forward = Leg.TransformVector(Pose[Toe].GetTranslation());
    if (Forward.Size2D() < 6. || Forward.Size2D() > 24.)
        return false;
    Heading = Forward.Rotation().Yaw;
    const auto Height = Mesh->GetBounds().BoxExtent.Z * 2.;
    return Height >= 170. && Height <= 195.;
}
template <class T> T *NewPart(AActor *Owner) {
    T *Part = NewObject<T>(Owner);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    return Part;
}
} // namespace

void UVillageCastComponent::Prepare() {
    BodyShape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    HeadShape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (FParse::Param(FCommandLine::Get(), TEXT("VillageBlockout")))
        return;
    Officer = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_Officer"));
    Civil = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_Militiaman"));
    Idle = CharacterAsset<UAnimSequence>(TEXT("A_RV_Idle"));
    Walk = CharacterAsset<UAnimSequence>(TEXT("A_RV_Walk"));
    auto *Cloth = CharacterAsset<UMaterialInterface>(TEXT("M_RV_Militia"));
    double OtherYaw = 0;
    if (!CheckSkin(Officer.Get(), FrontYaw) || !CheckSkin(Civil.Get(), OtherYaw) ||
        FMath::Abs(FRotator::NormalizeAxis(FrontYaw - OtherYaw)) > 1. || !Idle || !Walk || !Cloth ||
        Officer->GetSkeleton() != Civil->GetSkeleton() || Idle->GetSkeleton() != Officer->GetSkeleton() ||
        Walk->GetSkeleton() != Officer->GetSkeleton() || FMath::Abs(Idle->GetPlayLength() - 3.f) > .05f ||
        FMath::Abs(Walk->GetPlayLength() - 1.f) > .05f) {
        UE_LOG(LogTemp, Warning, TEXT("Alder Brook cast incomplete or incompatible. Using colored stand-ins."));
        return;
    }
    // Same wardrobe order as Figure::wardrobe(). Ochre identifies released
    // companies. The two coat tiles have different underlying weave colors.
    const FLinearColor Tints[] = {
        FLinearColor::White, FLinearColor::White, FLinearColor(11.f, .38f, .23f),
        FLinearColor(.46f, 1.6f, 1.65f), FLinearColor(2.87f, 2.75f, .68f),
        FLinearColor(9.4f, 3.5f, .46f)};
    for (const auto &Tint : Tints) {
        auto *Dye = UMaterialInstanceDynamic::Create(Cloth, this);
        if (!Dye)
            return;
        const bool LongCoat = Coats.Num() == 1 || Coats.Num() == 2 || Coats.Num() == 5;
        Dye->SetVectorParameterValue(TEXT("CoatTile"), FLinearColor(LongCoat ? 0.f : 1.f, 3.f, 0.f));
        Dye->SetVectorParameterValue(TEXT("CoatDye"), Tint);
        Coats.Add(Dye);
    }
    bReady = true;
    UE_LOG(LogTemp, Display, TEXT("Alder Brook skeletal cast ready. Imported forward yaw %.1f."), FrontYaw);
}

void UVillageCastComponent::Release(FRVStageFigure &Row) {
    if (Row.Skin)
        Row.Skin->DestroyComponent();
    if (Row.Body)
        Row.Body->DestroyComponent();
    if (Row.Head)
        Row.Head->DestroyComponent();
    Row = FRVStageFigure{};
}

void UVillageCastComponent::Bind(FRVStageFigure &Row, const rev::cast::Figure &Person) {
    Release(Row);
    Row.LookId = Person.wardrobe();
    const Look Appearance = Person.look;
    if (bReady) {
        auto *Skin = NewPart<USkeletalMeshComponent>(GetOwner());
        Skin->SetSkeletalMeshAsset(Appearance == Look::Officer || Appearance == Look::British ? Officer.Get()
                                                                                              : Civil.Get());
        Skin->SetMaterial(0, Coats[Row.LookId].Get());
        Skin->RegisterComponent();
        Row.Skin = Skin;
        return;
    }
    auto MakeShape = [this](UStaticMesh *Shape, FVector Scale, FColor Tint) {
        auto *Piece = NewPart<UStaticMeshComponent>(GetOwner());
        Piece->SetStaticMesh(Shape);
        Piece->SetRelativeScale3D(Scale);
        Piece->RegisterComponent();
        if (Shape)
            if (auto *Color = Piece->CreateDynamicMaterialInstance(0))
                Color->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Tint));
        return Piece;
    };
    const FColor Colors[] = {FColor(110, 72, 52), FColor(41, 82, 120), FColor(177, 48, 40),
                             FColor(87, 118, 87), FColor(178, 126, 52), FColor(192, 142, 60)};
    Row.Body = MakeShape(BodyShape.Get(), FVector(.52, .49, 1.42), Colors[Row.LookId]);
    Row.Head = MakeShape(HeadShape.Get(), FVector(.34, .34, .35), FColor(194, 138, 105));
}

void UVillageCastComponent::ResetPoses() {
    for (auto &Pair : Figures)
        Pair.Value.Motion = {};
}

void UVillageCastComponent::Present(const rev::Village &Village,bool Occupied) {
    rev::cast::project(Village, Frame,Occupied);
    if(!Occupied)rev::cast::appendPatrols(Village, Frame);
    for (auto &Pair : Figures)
        Pair.Value.bVisibleThisFrame = false;
    for (const auto &Person : Frame) {
        auto &Row = Figures.FindOrAdd(Person.key);
        if (Row.LookId != Person.wardrobe())
            Bind(Row, Person);
        Row.bVisibleThisFrame = true;
        auto &M = Row.Motion;
        const int32 OldTick = M.tick;
        M.update(Person, Village.ticks);
        const bool Deck = FMath::Abs(M.at.x - rev::Crossing.x) <= 5. && FMath::Abs(M.at.y) <= 4.4;
        const FVector Feet(M.at.x * 100., M.at.y * 100., Deck ? 7. : FMath::Abs(M.at.y) < 2.5 ? 1.5 : 0.);
        if (Row.Skin) {
            Row.Skin->SetWorldLocationAndRotation(Feet, FRotator(0, M.yaw - FrontYaw, 0));
            const int32 Clip = M.walk ? 1 : 0;
            if (Row.LastClip != Clip) {
                Row.Skin->PlayAnimation(M.walk ? Walk.Get() : Idle.Get(), true);
                Row.Skin->SetPlayRate(0.f);
                Row.LastClip = Clip;
            }
            // The simulation clock drives every sample, including quarter-speed and modal pauses.
            if (OldTick != M.tick)
                Row.Skin->SetPosition(static_cast<float>(M.seconds), false);
        } else {
            Row.Body->SetWorldLocation(Feet + FVector(0, 0, 71));
            Row.Head->SetWorldLocation(Feet + FVector(0, 0, 158));
        }
    }
    for (auto It = Figures.CreateIterator(); It; ++It)
        if (!It.Value().bVisibleThisFrame) {
            Release(It.Value());
            It.RemoveCurrent();
        }
}

bool UVillageCastComponent::Smoke(bool bRequireWalk) const {
    if (!bReady || Figures.IsEmpty())
        return false;
    bool bSawWalk = false;
    for (const auto &Pair : Figures) {
        if (!Pair.Value.Skin || !Pair.Value.Skin->GetSingleNodeInstance() || Pair.Value.LastClip < 0)
            return false;
        if (Pair.Value.LastClip == 1)
            bSawWalk = true;
    }
    return !bRequireWalk || bSawWalk;
}
