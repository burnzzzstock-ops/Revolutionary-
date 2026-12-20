#pragma once
#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "DraftMotion.h"

namespace rev::draft {
// Cosmetic only. Components belong to the stage, so replacing the stage needs
// no GC-visible pointers on the controller. One upload per shape/tint per tick.
class FTeam {
    struct FGroup {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
        TArray<FTransform> Poses;
    };
    TMap<uint32,FGroup> Groups;
    bool Ready=false;
    int LastTick=-1,LastWagon=-1;
    double LastX=0,LastY=0,LastHeading=0,Blend=0;

    void Pose(double X,double Y,double Heading,int Tick,int Wagon,double Amount) {
        for(auto& Pair:Groups) Pair.Value.Poses.Reset();
        const FQuat Rotation=FRotator(0,Heading,0).Quaternion();
        const FVector Offset(X,Y,0);
        build(Tick,Wagon,Amount,[&](const Part& P){
            const V Mid=(P.a+P.b)*.5, Span=P.b-P.a;
            const FVector Axis(Span.x,Span.y,Span.z);
            const FVector Cross=FMath::Abs(Axis.Y)>.99*Axis.Size()?FVector::ForwardVector:FVector::RightVector;
            const FQuat Q=FRotationMatrix::MakeFromZY(Axis,Cross).ToQuat();
            const FVector Position=Offset+Rotation.RotateVector(FVector(Mid.x,Mid.y,Mid.z));
            const uint32 Key=(uint32(P.shape)<<24)|P.rgb;
            Groups.FindOrAdd(Key).Poses.Emplace(Rotation*Q,Position*100.,FVector(P.depth,P.width,Axis.Size()));
        });
    }
public:
    void Reset() { LastTick=LastWagon=-1; Blend=0.; }
    void SetVisible(bool Show) {
        for(auto& Pair:Groups)if(auto* Part=Pair.Value.Mesh.Get())
            if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
    }
    void Setup(AActor* Stage,UMaterialInterface* Tint) {
        for(auto& Pair:Groups)
            if(auto* Old=Pair.Value.Mesh.Get()) Old->DestroyComponent();
        Groups.Reset();
        Ready=false;
        LastTick=LastWagon=-1; Blend=0;
        if(!Stage || !Stage->GetRootComponent()) return;
        const auto& Start=cartPose(0);
        Pose(Start.at.x,Start.at.y,Start.yaw,0,0,0.);
        if(Tint && !Tint->CheckMaterialUsage(MATUSAGE_InstancedStaticMeshes)) Tint=nullptr;
        const TCHAR* Names[]={TEXT("Sphere"),TEXT("Cylinder"),TEXT("Cube"),TEXT("Cone")};
        UStaticMesh* Shapes[4]={};
        for(auto& Pair:Groups) {
            const uint32 K=Pair.Key>>24, RGB=Pair.Key&0xffffffu;
            if(!Shapes[K]) {
                const FString Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Names[K],Names[K]);
                Shapes[K]=LoadObject<UStaticMesh>(nullptr,*Path);
            }
            if(!Shapes[K]) continue;
            auto* C=NewObject<UInstancedStaticMeshComponent>(Stage);
            Stage->AddInstanceComponent(C);
            C->SetupAttachment(Stage->GetRootComponent());
            C->SetMobility(EComponentMobility::Movable);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetStaticMesh(Shapes[K]);
            if(auto* Material=C->CreateDynamicMaterialInstance(0,Tint))
                Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                    FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))));
            C->AddInstances(Pair.Value.Poses,false,false,false);
            C->RegisterComponent();
            Pair.Value.Mesh=C;
        }
        Ready=true;
    }
    void Update(double X,double Y,double Heading,int Tick,int Wagon) {
        if(!Ready || (Tick==LastTick && Wagon==LastWagon && Heading==LastHeading && X==LastX && Y==LastY)) return;
        const int Elapsed=Tick-LastTick;
        if(LastTick<0 || Elapsed<=0 || Elapsed>Hz) Blend=0.;
        else if(Wagon!=LastWagon) Blend=std::min(1.,Blend+.35*Elapsed);
        else Blend=std::max(0.,Blend-.20*Elapsed);
        Pose(X,Y,Heading,Tick,Wagon,Blend);
        for(auto& Pair:Groups)
            if(auto* C=Pair.Value.Mesh.Get())
                C->BatchUpdateInstancesTransforms(0,Pair.Value.Poses,false,true,true);
        LastTick=Tick; LastWagon=Wagon; LastX=X; LastY=Y; LastHeading=Heading;
    }
};
}
