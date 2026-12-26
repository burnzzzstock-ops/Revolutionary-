#include "VillageCastComponent.h"
#include "Domain/Skirmish.h"
#include "AlliedPatrol.h"
#include "RoadCast.h"
#include "FieldArt.h"
#include "SaddleMotion.h"
#include "FarmTraffic.h"
#include "GrainConvoy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Domain/MillTrade.h"
#include "Domain/OrchardEconomy.h"
#include "Components/InstancedStaticMeshComponent.h"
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
    BoxShape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    EarShape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (FParse::Param(FCommandLine::Get(), TEXT("VillageBlockout")))
        return;
    Officer = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_Officer"));
    Militia = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_Militiaman"));
    Civil = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_Civilian"));
    Enoch = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_EnochPike"));
    Reuben = CharacterAsset<USkeletalMesh>(TEXT("SK_RV_ReubenFiske"));
    WorkTint = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Revolutionary/Landscape/M_RV_Meadow.M_RV_Meadow"),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(WorkTint && !WorkTint->CheckMaterialUsage(MATUSAGE_InstancedStaticMeshes))WorkTint=nullptr;
    Idle = CharacterAsset<UAnimSequence>(TEXT("A_RV_Idle"));
    Walk = CharacterAsset<UAnimSequence>(TEXT("A_RV_Walk"));
    auto *Cloth = CharacterAsset<UMaterialInterface>(TEXT("M_RV_Militia"));
    double OtherYaw = 0, BandYaw = 0;
    if (!CheckSkin(Officer.Get(), FrontYaw) || !CheckSkin(Civil.Get(), OtherYaw) ||
        !CheckSkin(Militia.Get(), BandYaw) || Militia->GetSkeleton()!=Officer->GetSkeleton() ||
        FMath::Abs(FRotator::NormalizeAxis(FrontYaw - BandYaw)) > 1. ||
        FMath::Abs(FRotator::NormalizeAxis(FrontYaw - OtherYaw)) > 1. || !Idle || !Walk || !Cloth ||
        Officer->GetSkeleton() != Civil->GetSkeleton() || Idle->GetSkeleton() != Officer->GetSkeleton() ||
        Walk->GetSkeleton() != Officer->GetSkeleton() || FMath::Abs(Idle->GetPlayLength() - 3.f) > .05f ||
        FMath::Abs(Walk->GetPlayLength() - 1.f) > .05f) {
        UE_LOG(LogTemp, Warning, TEXT("Alder Brook cast incomplete or incompatible. Using colored stand-ins."));
        return;
    }
    for(const auto* Face : {Enoch.Get(),Reuben.Get()}) {
        double Angle=0.;
        if(!CheckSkin(Face,Angle) || Face->GetSkeleton()!=Civil->GetSkeleton() ||
           Face->GetLODNum()!=2 || FMath::Abs(FRotator::NormalizeAxis(FrontYaw-Angle))>1.) {
            UE_LOG(LogTemp,Warning,TEXT("Incompatible household skin. Check the Alder Brook cast import."));
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("RV_PORTRAIT skin=%s lods=%d bones=%d"),*Face->GetName(),
            Face->GetLODNum(),Face->GetRefSkeleton().GetRawBoneNum());
    }
    // Same wardrobe order as Figure::wardrobe(). A released officer keeps
    // his distinctive coat. His men wear their own homespun cloth.
    const FLinearColor Tints[] = {
        FLinearColor::White, FLinearColor::White, FLinearColor(11.f, .38f, .23f),
        FLinearColor(.46f, 1.6f, 1.65f), FLinearColor(2.87f, 2.75f, .68f),
        FLinearColor(9.4f, 3.5f, .46f),
        // Everyday cloth uses the same atlas tile. Stable IDs keep these
        // dyes and builds when someone transfers from a yard to a house.
        FLinearColor(1.93f, 1.17f, .83f), FLinearColor(.63f, 1.8f, 3.65f),
        FLinearColor(1.96f, 2.45f, 2.03f), FLinearColor(1.64f, 1.38f, .91f),
        FLinearColor(.77f,1.02f,1.62f),FLinearColor(1.27f,.72f,.71f),
        FLinearColor(2.85f,2.93f,2.31f),FLinearColor(.86f,1.23f,.93f)};
    for (const auto &Tint : Tints) {
        auto *Dye = UMaterialInstanceDynamic::Create(Cloth, this);
        if (!Dye)
            return;
        const bool LongCoat = Coats.Num() == 1 || Coats.Num() == 2 || Coats.Num() == 5;
        Dye->SetVectorParameterValue(TEXT("CoatTile"), FLinearColor(LongCoat ? 0.f : 1.f, 3.f, 0.f));
        Dye->SetVectorParameterValue(TEXT("CoatDye"), Tint);
        Coats.Add(Dye);
    }
    UE_LOG(LogTemp,Display,TEXT("RV_CIVILIAN skin=%s lods=%d bones=%d"),*Civil->GetName(),
        Civil->GetLODNum(),Civil->GetRefSkeleton().GetRawBoneNum());
    bReady = true;
    UE_LOG(LogTemp, Display, TEXT("Alder Brook skeletal cast ready. Imported forward yaw %.1f."), FrontYaw);
}

void UVillageCastComponent::Release(FRVStageFigure &Row) {
    if (Row.WorkSkin)
        Row.WorkSkin->DestroyComponent();
    if (Row.Skin)
        Row.Skin->DestroyComponent();
    if (Row.Body)
        Row.Body->DestroyComponent();
    if (Row.Head)
        Row.Head->DestroyComponent();
    Row = FRVStageFigure{};
}

USkeletalMesh* UVillageCastComponent::PortraitMesh(int32 Id) const {
    return Id==73 ? Enoch.Get() : Id==75 ? Reuben.Get() : nullptr;
}

bool UVillageCastComponent::CheckPortrait(int32 Key,int32 Id,bool bWorking) const {
    const auto* Row=Figures.Find(Key);
    const auto* Expected=PortraitMesh(Id);
    if (!Expected || !Row || !Row->bVisibleThisFrame || Row->PortraitId!=Id ||
        !Row->Skin || Row->Skin->GetSkeletalMeshAsset()!=Expected) return false;
    const bool Active=Row->WorkSkin && Row->WorkSkin->IsVisible();
    if (Active && Row->WorkSkin->GetSkinnedAsset()!=Expected) return false;
    return Row->Skin->IsVisible()!=Active && (!bWorking || Active);
}

void UVillageCastComponent::Bind(FRVStageFigure &Row, const rev::cast::Figure &Person,int32 PortraitId) {
    Release(Row);
    Row.LookId = Person.wardrobe();
    Row.PortraitId = PortraitId;
    const Look Appearance = Person.look;
    if (bReady) {
        auto *Skin = NewPart<USkeletalMeshComponent>(GetOwner());
        // Local volunteers join in their own clothes. Service changes the
        // waistcoat dye, never their face or their physical proportions.
        auto* Named=PortraitMesh(PortraitId);
        Skin->SetSkeletalMeshAsset(Named ? Named : Appearance==Look::Civilian ? Civil.Get() :
            Appearance==Look::Militia ? Militia.Get() : Officer.Get());
        int32 DyeIndex=Row.LookId;
        if (Appearance==Look::Civilian || Named)
        {
            const int32 CivilId=Named?PortraitId:Person.key-rev::cast::CivilBase;
            const int32 Variants[]={6,7,3,8,9,10,11,12,13};
            DyeIndex=Appearance==Look::Civilian?Variants[CivilId % UE_ARRAY_COUNT(Variants)]:
                Person.independent?4:0;
            const double Stature=.958+.014*double((CivilId*3)%7);
            const double CivilWidth=.96+.02*double((CivilId*7)%5);
            Skin->SetRelativeScale3D(FVector(CivilWidth,CivilWidth,Stature));
        }
        if(Appearance==Look::Militia && Person.independent)DyeIndex=rev::cast::field::dye(Person.key);
        Skin->SetMaterial(0, Coats[DyeIndex].Get());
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

// Solve in the imported component frame. Bone distances and the anatomical
// left/right signs come from the reference skeleton, not an assumed FBX axis.
static void PoseWorkingArms(UPoseableMeshComponent& Mesh,const FReferenceSkeleton& Rig,
                            double Front,const rev::craft::Hands& Hands,double Weight,bool bMounted) {
    const auto& Local=Rig.GetRefBonePose();
    if(Local.Num()!=22)return;
    const FQuat Basis=FRotator(0,Front,0).Quaternion();
    const FVector Forward=Basis.GetForwardVector(),Side=Basis.GetRightVector();
    const int32 Waist=Rig.FindBoneIndex(TEXT("spine_01")),Neck=Rig.FindBoneIndex(TEXT("neck"));
    FTransform Bones[22];
    auto Apply=[&](int32 I,const FQuat& Turn) {
        Bones[I].SetRotation((Turn*Bones[I].GetRotation()).GetNormalized());
        Mesh.SetBoneTransformByName(Rig.GetBoneName(I),Bones[I],EBoneSpaces::ComponentSpace);
    };
    for(int32 I=0;I<22;++I) {
        const int32 Parent=Rig.GetParentIndex(I);
        Bones[I]=Parent<0?Local[I]:Local[I]*Bones[Parent];
        if(I==Waist)Apply(I,FQuat(Side,FMath::DegreesToRadians(Hands.bend*(.82+.18*Weight)))*
            FQuat(FVector::UpVector,FMath::DegreesToRadians(Hands.twist)));
        if(I==Neck)Apply(I,FQuat(Side,FMath::DegreesToRadians(Hands.nod-Hands.bend*.26)));
    }
    for(const TCHAR* Suffix:{TEXT("_l"),TEXT("_r")}) {
        const int32 Upper=Rig.FindBoneIndex(FName(*(FString(TEXT("upperarm"))+Suffix)));
        const int32 Lower=Rig.FindBoneIndex(FName(*(FString(TEXT("lowerarm"))+Suffix)));
        const int32 Hand=Rig.FindBoneIndex(FName(*(FString(TEXT("hand"))+Suffix)));
        if(Upper<0 || Lower<0 || Hand<0)continue;
        const FVector Shoulder=Bones[Upper].GetTranslation();
        const FVector First=Bones[Lower].GetTranslation()-Shoulder;
        const FVector Second=Bones[Hand].GetTranslation()-Bones[Lower].GetTranslation();
        const double A=First.Size(),B=Second.Size();
        if(A<1. || B<1.)continue;
        const double Sign=FVector::DotProduct(Shoulder,Side)>0.?1.:-1.;
        const auto Palm=Sign>0.?Hands.right:Hands.left;
        const FVector Contact=Basis.RotateVector(FVector(Palm.x,Palm.y,Palm.z)*100.);
        // The civilian hand curls around a bore running along the FBX
        // forward axis. Place the centre of that bore on the handle. For
        // the rake the two fists share the shaft but reach from either side.
        const FVector Handle=Basis.RotateVector(FVector(Hands.tail.x-Hands.tip.x,
            Hands.tail.y-Hands.tip.y,Hands.tail.z-Hands.tip.z)).GetSafeNormal();
        const bool Rake=Hands.tip.z<.35;
        const FVector Shaft=Rake?Handle:-Handle;
        const FVector Inward=Forward*.68-Side*Sign*.81-FVector::UpVector*(Rake?.21:.82);
        const FVector PalmDirection=FVector::VectorPlaneProject(Inward,Shaft).GetSafeNormal();
        const FQuat Grip=FRotationMatrix::MakeFromXZ(Shaft,-PalmDirection).ToQuat()*Basis.Inverse();
        const FVector Knuckles=Forward*2.7-Side*(Sign*.35)-FVector::UpVector*8.5;
        const FVector Reach=Contact-Grip.RotateVector(Knuckles)-Shoulder;
        const FVector Direction=Reach.GetSafeNormal();
        const double D=FMath::Clamp(Reach.Size(),FMath::Abs(A-B)+.1,A+B-.1);
        const double Along=(A*A-B*B+D*D)/(2.*D);
        const FVector Pole=Side*Sign*.78-Forward*.81-FVector::UpVector;
        const FVector Out=FVector::VectorPlaneProject(Pole,Direction).GetSafeNormal();
        const FVector Elbow=Direction*Along+Out*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        const FVector Forearm=Direction*D-Elbow;
        Apply(Upper,FQuat::FindBetweenNormals(First.GetSafeNormal(),Elbow.GetSafeNormal()));
        Bones[Lower].SetTranslation(Shoulder+Elbow);
        Apply(Lower,FQuat::FindBetweenNormals(Second.GetSafeNormal(),Forearm.GetSafeNormal()));
        Bones[Hand].SetTranslation(Shoulder+Direction*D);
        Apply(Hand,Grip);

        // Leave the arm rig unchanged. Bend both legs around the saddle
        // using the actual thigh and calf lengths of this volunteer.
        const int32 Thigh=Rig.FindBoneIndex(FName(*(FString(TEXT("thigh"))+Suffix)));
        const int32 Calf=Rig.FindBoneIndex(FName(*(FString(TEXT("calf"))+Suffix)));
        const int32 Foot=Rig.FindBoneIndex(FName(*(FString(TEXT("foot"))+Suffix)));
        if(Thigh<0 || Calf<0 || Foot<0)continue;
        if(!bMounted) {
            // The same person can dismount and fire a volley on this tick.
            for(int32 I:{Thigh,Calf,Foot})Apply(I,FQuat::Identity);
            continue;
        }
        const FVector Hip=Bones[Thigh].GetTranslation();
        const FVector Femur=Bones[Calf].GetTranslation()-Hip;
        const FVector Shin=Bones[Foot].GetTranslation()-Bones[Calf].GetTranslation();
        const auto Boot=rev::cast::courier::boot(Sign);
        const FVector Target=Basis.RotateVector(FVector(Boot.x,Boot.y,Boot.z)*100.);
        const FVector Leg=(Target-Hip).GetSafeNormal();
        const double Span=FMath::Clamp((Target-Hip).Size(),1.,Femur.Size()+Shin.Size()-.1);
        const double ForwardReach=(Femur.SizeSquared()-Shin.SizeSquared()+Span*Span)/(2.*Span);
        const FVector PoleOut=FVector::VectorPlaneProject(Forward+Side*(.57*Sign),Leg).GetSafeNormal();
        const FVector Knee=Leg*ForwardReach+PoleOut*FMath::Sqrt(FMath::Max(0.,Femur.SizeSquared()-ForwardReach*ForwardReach));
        Apply(Thigh,FQuat::FindBetweenNormals(Femur.GetSafeNormal(),Knee.GetSafeNormal()));
        Bones[Calf].SetTranslation(Hip+Knee);
        Apply(Calf,FQuat::FindBetweenNormals(Shin.GetSafeNormal(),(Leg*Span-Knee).GetSafeNormal()));
        Bones[Foot].SetTranslation(Hip+Leg*Span);
        Apply(Foot,FQuat::Identity);
    }
}

void UVillageCastComponent::PoseHands(FRVStageFigure& Row,const rev::craft::Hands& Hands,
                                     double Weight,bool bRefresh,bool bMounted) {
    if(!Row.WorkSkin) {
        auto* Pose=NewPart<UPoseableMeshComponent>(GetOwner());
        Pose->SetSkinnedAssetAndUpdate(Row.Skin->GetSkeletalMeshAsset());
        Pose->SetMaterial(0,Row.Skin->GetMaterial(0));
        Pose->RegisterComponent();
        Row.WorkSkin=Pose;
    }
    if(bRefresh || !Row.WorkSkin->IsVisible() || Row.Skin->IsVisible()) {
        Row.WorkSkin->SetWorldTransform(Row.Skin->GetComponentTransform());
        PoseWorkingArms(*Row.WorkSkin,Row.Skin->GetSkeletalMeshAsset()->GetRefSkeleton(),FrontYaw,Hands,Weight,bMounted);
    }
    Row.Skin->SetVisibility(false);
    Row.WorkSkin->SetVisibility(true);
}

void UVillageCastComponent::PoseWorker(FRVStageFigure& Row,const rev::craft::Cue& Cue,
                                      const FVector& Feet,bool bRefresh) {
    const auto Hands=rev::craft::sample(Cue);
    PoseHands(Row,Hands,Cue.weight,bRefresh);
    const FQuat Rotation=FRotator(0,Row.Motion.yaw,0).Quaternion();
    const FVector Scale3D=Row.Skin->GetComponentScale();
    rev::craft::pieces(Cue,Hands,[&](const rev::craft::Piece& Part) {
        const FVector A=FVector(Part.a.x,Part.a.y,Part.a.z)*Scale3D;
        const FVector B=FVector(Part.b.x,Part.b.y,Part.b.z)*Scale3D;
        const FVector Axis=B-A;
        const FVector Cross=FMath::Abs(Axis.Y)>.99*Axis.Size()?FVector::ForwardVector:FVector::RightVector;
        const FQuat Align=FRotationMatrix::MakeFromZY(Axis,Cross).ToQuat();
        const auto Mid=Feet+Rotation.RotateVector((A+B)*50.);
        PropPoses.FindOrAdd((uint32(Part.shape)<<24)|Part.tint).Emplace(
            Rotation*Align,Mid,FVector(Part.depth,Part.width,Axis.Size()));
    });
}

// A blue swallowtail with a gold stripe marks Daniel in either view. The pole
// travels with his left shoulder. The cloth follows the wind, not his aim.
void UVillageCastComponent::PosePennant(const FVector& Feet,double Heading,int32 Tick) {
    constexpr uint32 Ash=0x734429,Brass=0xd4a04a,Blue=0x186276,Flax=0xffd077;
    const FVector Staff=Feet+FRotator(0.,Heading,0.).RotateVector(FVector(-18.,-19.,0.));
    PropPoses.FindOrAdd(0x1000000u|Ash).Emplace(FQuat::Identity,Staff+FVector(0,0,175),FVector(.034,.034,1.46));
    PropPoses.FindOrAdd(0x1000000u|Brass).Emplace(FQuat::Identity,Staff+FVector(0,0,249),FVector(.057,.057,.075));
    const double Phase=Tick*(4.6/rev::Hz);
    const auto Edge=[&](double U) {
        return Staff+FVector(76.*U,14.*U+U*9.*std::sin(Phase-U*5.),222.-U*(6.+3.*std::cos(Phase-U*5.)));
    };
    constexpr int32 Panels=8;
    for(int32 I=0;I<Panels;++I) {
        const FVector A=Edge(double(I)/Panels),B=Edge(double(I+1)/Panels);
        const auto Rotation=(B-A).Rotation().Quaternion();
        const double Width=((B-A).Size()+.5)*.01;
        const double Gap=I<4?0.:(I-3)*3.;
        for(double Side:{-1.,1.}) {
            const FVector Mid=(A+B)*.5+FVector(0.,0.,Side*(10.+Gap*.5));
            PropPoses.FindOrAdd(I==1?Flax:Blue).Emplace(Rotation,Mid,FVector(Width,.012,(20.-Gap)*.01));
        }
    }
}

#include "MountedCast.inl"

void UVillageCastComponent::UploadProps() {
    for(auto& Group:PropPoses) {
        auto& Batch=PropBatches.FindOrAdd(Group.Key);
        if(!Batch) {
            Batch=NewPart<UInstancedStaticMeshComponent>(GetOwner());
            UStaticMesh* Forms[]={BoxShape.Get(),BodyShape.Get(),HeadShape.Get(),EarShape.Get()};
            Batch->SetStaticMesh(Forms[(Group.Key>>24)&3u]);
            if(Group.Key&(1u<<26))Batch->SetCastShadow(false);
            if(auto* Dye=Batch->CreateDynamicMaterialInstance(0,WorkTint.Get()))
                Dye->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                    FColor(uint8(Group.Key>>16),uint8(Group.Key>>8),uint8(Group.Key))));
            Batch->RegisterComponent();
        }
        if(Batch->GetInstanceCount()!=Group.Value.Num()) {
            Batch->ClearInstances();
            if(!Group.Value.IsEmpty())Batch->AddInstances(Group.Value,false,true,false);
        } else if(!Group.Value.IsEmpty()) {
            Batch->BatchUpdateInstancesTransforms(0,Group.Value,true,true,true);
        }
    }
}

void UVillageCastComponent::Present(const rev::Village &Village,bool Occupied,rev::economy::CartHelp Help,bool MillOpen,double Fraction,
                                    const rev::regionalfarm::State* Farm,const rev::harvestcontract::State* Contracts,
                                    const rev::orchardeconomy::State* Ridge,const rev::skirmish::State* Patrol,bool Ambush,bool ShowOfficer,
                                    const rev::Story* Expedition) {
    for(auto& Group:PropPoses)Group.Value.Reset();
    rev::cast::project(Village,Frame,Occupied,Help);
    const auto RoadLine=Expedition && !Occupied?rev::cast::road::sample(*Expedition):rev::cast::road::Line{};
    if(!Occupied)rev::cast::appendPatrols(Village,Frame,RoadLine.away);
    RoadLine.append(Frame);
    if(ShowOfficer)if(const auto* Lead=Village.find(Village.officer))
        Frame.push_back({Lead->id,rev::cast::Look::Officer,Lead->pos,180.});
    if(Patrol && !RoadLine.engaged) {
        int Key=Ambush?38000:37000;
        for(const auto& Redcoat:Patrol->enemies) {
            ++Key;
            if(!Redcoat.alive())continue;
            const double Angle=Redcoat.windup?std::atan2(Redcoat.aim.y-Redcoat.pos.y,
                Redcoat.aim.x-Redcoat.pos.x)*57.295779513:Ambush?0.:180.;
            Frame.push_back({Key,rev::cast::Look::British,Redcoat.pos,Angle,!Redcoat.windup});
        }
    }
    const auto Freight=Contracts && Farm?rev::convoy::sample(*Contracts,*Farm):rev::convoy::Pose{};
    if(Contracts && Contracts->active())rev::convoy::reserveLane(Frame);
    if(MillOpen || Freight.visible) {
        // Separate character namespace. Local civilian keys already occupy 20001+.
        const rev::regionalfarm::State EmptyPlot{};
        for(int Index=0;Index<4;++Index) {
            if(!MillOpen && Index!=3)continue;
            auto Guest=Index==3 && Freight.visible?rev::convoy::teamster(Freight):
                rev::farmtraffic::resident(Farm?*Farm:EmptyPlot,Index,Village.ticks);
            if(Occupied || Village.defense==rev::Defense::Approaching)Guest.task={};
            Frame.push_back(Guest);
        }
    }
    if(MillOpen && Ridge) {
        using namespace rev::orchardeconomy;
        const auto& Book=*Ridge;
        const bool Active=!Occupied && Village.defense!=rev::Defense::Approaching;
        const bool AtCut=Book.repair>=Journey && Book.repair<OpenAt;
        for(int32 Index=0;Index<4;++Index) {
            const auto& Local=People[Index];
            rev::Point Foot=Index<2?workerPosition(Book,Index):
                Index==2?rev::Point{183.6,150.}:rev::Point{184.3,143.5};
            const bool Moving=Index<2 && busy(Book) && !AtCut;
            rev::cast::Figure Neighbor{10000+Local.id,rev::cast::Look::Civilian,Foot,
                AtCut && Index<2?-90.:Index==0?12.:173.,Moving};
            if(Active && !Moving && (AtCut || Book.food) && Index!=2) {
                Neighbor.onStation=true;
                Neighbor.task=rev::craft::station(Index==0 && !AtCut?rev::Kind::Lumber:rev::Kind::Workshop,
                    Local.id,Village.ticks);
            }
            Frame.push_back(Neighbor);
        }
    }
    for (auto &Pair : Figures)
        Pair.Value.bVisibleThisFrame = false;
    for (const auto &Person : Frame) {
        auto &Row = Figures.FindOrAdd(Person.key);
        const int32 FaceId=rev::cast::portrait(Village,Person.key);
        if (Row.LookId != Person.wardrobe() || Row.PortraitId!=FaceId)
            Bind(Row, Person, FaceId);
        Row.bVisibleThisFrame = true;
        auto &M = Row.Motion;
        const int32 OldTick = M.tick;
        if(OldTick!=Village.ticks) {
            Row.From=M.at;
            Row.OldYaw=M.yaw;
        }
        M.update(Person, Village.ticks);
        const auto* Rank=RoadLine.find(Person.key);
        if(Rank && (!Rank->roaming || !M.walk || Rank->raised>0.))M.yaw=Rank->yaw();
        if(OldTick<0 || OldTick>Village.ticks || Village.ticks-OldTick>3 ||
           std::hypot(M.at.x-Row.From.x,M.at.y-Row.From.y)>1.) {
            Row.From=M.at;Row.OldYaw=M.yaw;
        }
        // The grips and wheel spokes share the very same saved sample.
        const bool CarrierOnTrip=Freight.visible && Person.key==10000+Freight.worker;
        if(CarrierOnTrip)M.yaw=Freight.workerYaw;
        const bool FieldMove=Rank && Rank->roaming && M.walk;
        const double Blend=(M.at.x>45. || FieldMove) && !CarrierOnTrip?FMath::Clamp(Fraction,0.,1.):1.;
        Row.Display={FMath::Lerp(Row.From.x,M.at.x,Blend),FMath::Lerp(Row.From.y,M.at.y,Blend)};
        Row.DisplayYaw=Row.OldYaw+std::remainder(M.yaw-Row.OldYaw,360.)*Blend;
        const auto& Position=Row.Display;
        const FVector Feet(Position.x*100.,Position.y*100.,100.*rev::ridge::height(Position));
        if(Rank && Person.key==rev::Story::Sawyer)PosePennant(Feet,Row.DisplayYaw,Village.ticks);
        if(Rank && Rank->roaming && !Rank->mounted)PoseFieldKit(*Rank,Feet,Row.DisplayYaw,M.walk);
        if(Expedition && Expedition->chests && !Occupied) {
            for(int32 Slot=0;Slot<Expedition->chests;++Slot) {
                if(Expedition->chestBearer(Slot)!=Person.key)continue;
                // Lash the captured case to the actual carrier. Hand-offs and
                // unloading are reflected immediately by the next frame.
                const auto Turn=FRotator(0.,Row.DisplayYaw,0.).Quaternion();
                const auto Lash=[&](uint32 Dye,FVector Local,FVector Size) {
                    PropPoses.FindOrAdd(Dye).Emplace(Turn,Feet+Turn.RotateVector(Local),Size);
                };
                Lash(0x946239,{-26.,0.,124.},{.215,.441,.355});
                Lash(0xba8c55,{-26.,0.,142.},{.228,.452,.046});
                for(double Side:{-1.,1.}) {
                    Lash(0x453b33,{-26.,Side*14.,125.},{.236,.029,.405});
                    Lash(0x614433,{-5.,Side*14.,145.},{.31,.034,.034});
                }
                Lash(0xb68d4a,{-37.5,0.,137.},{.034,.064,.084});
                break;
            }
        }
        if (Row.Skin) {
            Row.Skin->SetWorldLocationAndRotation(Feet, FRotator(0, Row.DisplayYaw - FrontYaw, 0));
            const int32 Clip = M.walk ? 1 : 0;
            if (Row.LastClip != Clip) {
                Row.Skin->PlayAnimation(M.walk ? Walk.Get() : Idle.Get(), true);
                Row.Skin->SetPlayRate(0.f);
                Row.LastClip = Clip;
            }
            // The simulation clock drives every sample, including quarter-speed and modal pauses.
            if (OldTick != M.tick)
                Row.Skin->SetPosition(static_cast<float>(M.seconds), false);
            // Keep the bench, grip and tool through a breather. A worker
            // who has left, lost supplies or changed jobs cannot keep it.
            if(Rank && Rank->mounted)
                PoseCourier(Row,Feet,rev::relief::speed(Expedition->courier),Village.ticks);
            else if(Rank && (Rank->raised>0. || Rank->roaming) && (!M.walk || Rank->flash))
                PoseHands(Row,Rank->hands(),1.,OldTick!=M.tick);
            else if(Person.task.equipped() && !M.walk)
                PoseWorker(Row,Person.task,Feet,OldTick!=M.tick);
            else if(Row.WorkSkin) {
                Row.WorkSkin->SetVisibility(false);
                Row.Skin->SetVisibility(true);
            }
        } else {
            Row.Body->SetWorldLocation(Feet + FVector(0, 0, 71));
            Row.Head->SetWorldLocation(Feet + FVector(0, 0, 158));
        }
    }
    UploadProps();
    for (auto It = Figures.CreateIterator(); It; ++It)
        if (!It.Value().bVisibleThisFrame) {
            Release(It.Value());
            It.RemoveCurrent();
        }
}

bool UVillageCastComponent::Smoke(bool bRequireWalk) const {
    if (!bReady || Figures.IsEmpty())
        return false;
    bool bSawWalk = false, bResident = false, bMilitia = false;
    for (const auto &Pair : Figures) {
        if (!Pair.Value.Skin || !Pair.Value.Skin->GetSingleNodeInstance() || Pair.Value.LastClip < 0)
            return false;
        const auto* SkinAsset=Pair.Value.Skin->GetSkeletalMeshAsset();
        const auto* Named=PortraitMesh(Pair.Value.PortraitId);
        if (Named && !CheckPortrait(Pair.Key,Pair.Value.PortraitId))return false;
        if (Pair.Value.LookId==int(Look::Civilian)) {
            const auto* Expected=Named?Named:Civil.Get();
            if(SkinAsset!=Expected || (Pair.Value.WorkSkin &&
                Pair.Value.WorkSkin->GetSkinnedAsset()!=Expected))return false;
            bResident=true;
        }
        if(Pair.Value.LookId==int(Look::Militia)) {
            if(SkinAsset!=(Named?Named:Militia.Get()))return false;
            bMilitia=true;
        }
        if (Pair.Value.LastClip == 1)
            bSawWalk = true;
    }
    return bResident && bMilitia && (!bRequireWalk || bSawWalk);
}
