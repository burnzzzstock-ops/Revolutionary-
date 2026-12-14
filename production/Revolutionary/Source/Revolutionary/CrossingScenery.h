#pragma once
#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace rev::scenery {
namespace crossing {
// The existing transverse planks finish at 7 cm. All bearings sit below
// them. Elevated fittings are outboard of the 8.8 m clear lane.
template<class Emit> inline void detail(Emit put) {
    constexpr unsigned oak=0x61422b, sap=0x876143, iron=0x483b30;
    constexpr unsigned stone=0x787369, shale=0x918979, worn=0xa57f58, grain=0x906c49;
    std::uint32_t state=17750421;
    auto roll=[&]() {state^=state<<13; state^=state>>17; state^=state<<5; return (state>>8)/16777216.;};
    for(double s:{-1.,1.}) {
        const double rail=s*4.5;
        // Longitudinal sills connect the post feet under the ends of the planks.
        for(int span=0;span<5;++span) {
            const double middle=34.16+span*1.92;
            put(false,oak,middle,rail,-.142,1.92,.196,.21,0.,0.);
            // Short paired knees let light through the rail openings.
            for(double d:{-1.,1.}) {
                put(false,sap,middle+d*.577,rail,.34,.824,.106,.105,-d*32.,0.);
                put(true,iron,middle+d*.327,rail,.494,.046,.046,.128,90.,90.);
            }
        }
        for(int j=0;j<6;++j) {
            const double x=33.2+1.92*j;
            put(false,sap,x,rail,1.015,.196,.194,.042,0.,0.);
            put(false,iron,x,rail,.885,.19,.19,.044,0.,0.);
            put(true,iron,x,rail,.603,.067,.067,.196,90.,90.);
            // Pegged pile bearings below water level, with an outboard raker.
            if(j>0 && j<5) {
                put(false,oak,x,s*4.52,-.397,.237,.234,.695,0.,0.);
                put(false,sap,x,s*4.722,-.295,.61,.114,.121,-48.,90.*s);
            }
        }
        // Splayed cheeks, overlapping the bank in two broken courses.
        for(double end:{-1.,1.}) {
            const double seat=38.+end*3.56;
            for(int layer=0;layer<2;++layer) {
                for(int j=0;j<4;++j) {
                    const double x=seat+end*(j*.516-.19*layer);
                    const double y=s*(4.85+.21*j);
                    const double rise=roll()*.047;
                    const double skew=roll()*5.-2.5;
                    put(false,(layer+j)%3?stone:shale,x,y,-.213+.222*layer,.569,.587,.234+rise,
                        0.,end*s*21.+skew);
                }
            }
            // A lower return beneath the deck spans the waterline to mid-lane.
            for(int k=0;k<7;++k)
                put(false,k%3?shale:stone,seat,s*(k+.5)*.654,-.193,.624,.642,.282,0.,0.);
        }
        for(int i=0;i<26;++i) {
            const double x=33.2+.385*i;
            put(true,iron,x,s*4.454,.071,.044,.044,.017,0.,0.);
            // Break at each board seam. Keep the scuffs below 3 mm proud,
            // following the road centreline and the wheelwright's .839 m track.
            const double bend=.16*std::sin(.28*x)+.065*std::sin(.72*x);
            if(roll()>.13) {
                const double width=.068+.062*roll();
                const double length=.232+.134*roll();
                put(false,i%3?worn:sap,x,bend+s*.839,.069,length,width,.006,0.,0.);
            }
            for(int n=0;n<3;++n) {
                const double offset=roll()*.282-.141;
                const double y=1.54+.99*n+.58*roll();
                const double length=.243+.524*roll();
                const double width=.009+.013*roll();
                put(false,i%3?grain:sap,x+offset,s*y,.068,width,length,.007,0.,0.);
            }
        }
    }
}
} // namespace crossing

inline void dressBridge(AActor* Stage,UMaterialInterface* Tint) {
    if(!Stage || !Stage->GetRootComponent()) return;
    TMap<uint32,TArray<FTransform>> Groups;
    crossing::detail([&](bool Round,uint32 Color,double X,double Y,double Z,double A,double B,double C,
                         double Pitch,double Yaw) {
        // Cylinder local axis is +Z. A quarter turn at yaw 90 points across the deck.
        Groups.FindOrAdd((uint32(Round)<<24)|Color).Emplace(
            FRotator(Pitch,Yaw,0.),FVector(X,Y,Z)*100.,FVector(A,B,C));
    });
    if(Tint && !Tint->CheckMaterialUsage(MATUSAGE_InstancedStaticMeshes)) Tint=nullptr;
    UStaticMesh* Shapes[]={
        LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),
        LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))
    };
    for(auto& Pair:Groups) {
        const uint32 Shape=Pair.Key>>24,Color=Pair.Key&0xffffffu;
        if(!Shapes[Shape]) continue;
        auto* C=NewObject<UInstancedStaticMeshComponent>(Stage);
        C->SetupAttachment(Stage->GetRootComponent());
        C->SetMobility(EComponentMobility::Movable);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetStaticMesh(Shapes[Shape]);
        C->SetCastShadow(!Shape && Color!=0xa57f58 && Color!=0x906c49);
        if(auto* M=C->CreateDynamicMaterialInstance(0,Tint))
            M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                FColor(uint8(Color>>16),uint8(Color>>8),uint8(Color))));
        C->AddInstances(Pair.Value,false,false,false);
        C->RegisterComponent();
    }
}
} // namespace rev::scenery
