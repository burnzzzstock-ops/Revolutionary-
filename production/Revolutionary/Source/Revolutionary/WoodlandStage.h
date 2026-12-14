#pragma once
#include "CoreMinimal.h"
#include "Characters/WoodlandPlan.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace rev::woods {
inline UMaterialInterface* Surface(const TCHAR* Label)
{
    const FString Path=FString::Printf(TEXT("/Game/Revolutionary/Landscape/Woodland/M_RV_%s.M_RV_%s"),Label,Label);
    return LoadObject<UMaterialInterface>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
}

// Seven instance buffers. Only the art host uses these. No simulation RNG or
// collision is consumed, and a missing set falls back before adding any mesh.
inline bool Dress(AActor* Stage)
{
    const TCHAR* Names[]={TEXT("Oak"),TEXT("Maple"),TEXT("Pine"),TEXT("Shrub"),
                          TEXT("Grass"),TEXT("Reed"),TEXT("Stone")};
    constexpr int32 Kinds=UE_ARRAY_COUNT(Names);
    UStaticMesh* Models[Kinds]={};
    TArray<FTransform> Poses[Kinds];
    for(int32 K=0;K<Kinds;++K)
    {
        const FString Path=FString::Printf(TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_%s.SM_RV_%s"),Names[K],Names[K]);
        Models[K]=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if (!Models[K] || !Models[K]->GetMaterial(0) || Models[K]->GetMaterial(0)->GetName()!=TEXT("M_RV_Spring"))
            return false;
    }
    const auto Plants=plant();
    for(const auto& P:Plants)
        Poses[int32(P.kind)].Emplace(FRotator(0,P.yaw,0),FVector(P.x*100.,P.y*100.,P.z*100.),FVector(P.sx,P.sy,P.sz));
    for(int32 K=0;K<Kinds;++K)
    {
        auto* Group=NewObject<UInstancedStaticMeshComponent>(Stage);
        Group->SetupAttachment(Stage->GetRootComponent());
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);
        Group->SetStaticMesh(Models[K]);
        Group->ComponentTags.Add(TEXT("Woodland"));
        const bool Blade=K==int32(Species::Grass) || K==int32(Species::Reed);
        Group->SetCastShadow(!Blade);
        if (Blade) Group->SetCullDistances(10000,12500);
        Group->AddInstances(Poses[K],false,false,false);
        Group->RegisterComponent();
        if (Group->GetInstanceCount()!=Poses[K].Num()) return false;
        UE_LOG(LogTemp,Display,TEXT("RV_PLANTED kind=%s count=%d"),Names[K],Group->GetInstanceCount());
    }
    UE_LOG(LogTemp,Display,TEXT("RV_WOODLAND_READY instances=%d"),int32(Plants.size()));
    return true;
}
}
