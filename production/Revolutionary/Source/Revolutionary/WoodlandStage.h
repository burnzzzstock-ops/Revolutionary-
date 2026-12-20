#pragma once
#include "CoreMinimal.h"
#include "Characters/WoodlandPlan.h"
#include "Domain/OrchardRoad.h"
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
    auto Plants=plant();
    // Continue the same stand of trees beyond the original east bank. Generated
    // once from a separate seed so existing fields and surveyed sites never move.
    plan::Seed Stream{17750602};
    for(int32 I=0;I<18000;++I) {
        const double X=Stream.range(132.,337.),Y=Stream.range(-90.,90.);
        const bool Town=X>189. && X<251.;
        const double Edge=Town?20.:4.;
        if(std::abs(Y)<Edge)continue;
        const double Size=Stream.range(.72,1.33);
        Species Kind=Species::Grass;
        if(I<650 && std::abs(Y)>Edge+(Y>0.?13.:6.)) {
            Kind=I%4==0?Species::Oak:I%4==1?Species::Maple:Species::Pine;
        } else if(I<1450 && std::abs(Y)>Edge+1.)Kind=I%3?Species::Shrub:Species::Stone;
        Plants.push_back({Kind,X,Y,-.01,Stream.range(0,360),Size,Size,Size});
    }
    // A separate sequence keeps the original stand and its random draws stable.
    plan::Seed ridgePlants{17750628};
    for(int32 I=0;I<7200;++I) {
        const double X=ridgePlants.range(108.,269.),Y=ridgePlants.range(90.,249.);
        const double Size=ridgePlants.range(.69,1.21);
        Species Kind=I<411?(I%4==0?Species::Oak:I%4==1?Species::Maple:Species::Pine):
                     I<720?(I%4?Species::Shrub:Species::Stone):Species::Grass;
        Plants.push_back({Kind,X,Y,-.01,ridgePlants.range(0.,360.),Size,Size,Size});
    }
    // Short grass along the raised verges. Keep both tracks, the cut,
    // the crew routes and the seven house/orchard lots clear of plants.
    plan::Seed verge{17750703};
    for(int32 I=0;I<3400;++I) {
        const double X=verge.range(142.,210.),Y=verge.range(18.,183.);
        if(Y<128. && X>173.9 && X<181.9)continue;
        if(std::abs(X-172.4)<.65 || std::abs(X-183.7)<.65 || mill::inside(ridge::Cut,X,Y,.32))continue;
        if(Y>=126. && X>=168. && X<=185. && Y<162.)continue;
        bool Clear=true;
        for(const auto& Lot:ridge::Lots)
            if(mill::inside(Lot,X,Y,.4)){Clear=false;break;}
        if(!Clear)continue;
        const double Size=verge.range(.42,.94);
        Poses[int32(Species::Grass)].Emplace(FRotator(0.,verge.range(0,360),0.),
            FVector(X,Y,ridge::height({X,Y})-.02)*100.,FVector(Size));
    }
    // A strip of tall hardwoods frames the north wagon road. Keep the verge
    // open where the party enters so that both cameras can see the column.
    plan::Seed BirchSeed{17750518};
    for(int32 Index=0;Index<124;++Index) {
        const double Scale=BirchSeed.range(.72,1.25);
        Plants.push_back({Index%4==0?Species::Pine:Index%2?Species::Maple:Species::Oak,
            BirchSeed.range(-56.,31.),BirchSeed.range(-57.,-40.1),-.03,
            BirchSeed.range(0.,360.),Scale,Scale,Scale});
    }
    int32 Planted=Poses[int32(Species::Grass)].Num();
    for(const auto& P:Plants) {
        const bool Tree=P.kind==Species::Oak || P.kind==Species::Maple || P.kind==Species::Pine;
        if(P.x>=-50. && P.x<=32. && P.y>=-40. && P.y<=-30. &&
           (Tree || std::abs(P.y+35.)<2.8))continue;
        if(P.x>=-15 && P.x<=-8 && P.y>=-7 && P.y<=-1)continue;
        if(P.x>=-1 && P.x<9 && P.y< -7 && P.y> -31 && Tree)continue;
        if(ridge::removePlant({P.x,P.y},Tree?3.8:.44))continue;
        const double Ground=P.x>rev::mill::Join?ridge::height({P.x,P.y}):0.;
        ++Planted;
        Poses[int32(P.kind)].Emplace(FRotator(0,P.yaw,0),FVector(P.x*100.,P.y*100.,(P.z+Ground)*100.),FVector(P.sx,P.sy,P.sz));
    }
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
    UE_LOG(LogTemp,Display,TEXT("RV_WOODLAND_READY instances=%d"),Planted);
    return true;
}
}
