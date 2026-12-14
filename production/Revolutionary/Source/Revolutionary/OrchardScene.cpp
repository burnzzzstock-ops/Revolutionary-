#include "RevolutionaryMode.h"
#include "Domain/OrchardTrack.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace {
// Decoration reads the same metre-space grade as the travellers. All pieces
// are non-colliding. The domain remains the sole owner of traversable space.
double Ground(double X,double Y) { return rev::ridge::height({X,Y}); }
FVector Normal(double X,double Y) {
    constexpr double H=.05;
    return FVector(-(Ground(X+H,Y)-Ground(X-H,Y))/(2.*H),
                   -(Ground(X,Y+H)-Ground(X,Y-H))/(2.*H),1.).GetSafeNormal();
}
UInstancedStaticMeshComponent* Batch(AActor* Host,const TCHAR* MeshPath,
    const TArray<FTransform>& Items,UMaterialInterface* Material,uint32 RGB,bool Shadows) {
    if(Items.IsEmpty())return nullptr;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,MeshPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh)return nullptr;
    auto* Result=NewObject<UInstancedStaticMeshComponent>(Host);
    Result->SetupAttachment(Host->GetRootComponent());
    Result->SetMobility(EComponentMobility::Movable);
    Result->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Result->SetCanEverAffectNavigation(false);
    Result->SetStaticMesh(Mesh);
    Result->SetCastShadow(Shadows);
    Result->ComponentTags.Add(TEXT("OrchardScenery"));
    if(Material)if(auto* Tint=Result->CreateDynamicMaterialInstance(0,Material))
        Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
            FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB))));
    Result->AddInstances(Items,false,false,false);
    Result->RegisterComponent();
    return Result;
}
void Strip(TArray<FTransform>& Items,rev::Point A,rev::Point B,double Width,double Lift) {
    const double DX=B.x-A.x,DY=B.y-A.y,Length=std::hypot(DX,DY);
    if(Length<.001)return;
    const int Steps=FMath::Max(1,FMath::CeilToInt(Length));
    for(int I=0;I<Steps;++I) {
        const double T=(I+.5)/Steps,X=A.x+DX*T,Y=A.y+DY*T;
        const double Lo=double(I)/Steps,Hi=double(I+1)/Steps;
        const double Rise=Ground(A.x+DX*Hi,A.y+DY*Hi)-Ground(A.x+DX*Lo,A.y+DY*Lo);
        const FVector Forward(DX/Steps,DY/Steps,Rise);
        const auto Turn=FRotationMatrix::MakeFromXZ(Forward,Normal(X,Y)).Rotator();
        Items.Emplace(Turn,FVector(X,Y,Ground(X,Y)+Lift)*100.,
            FVector(Forward.Size()+.025,Width,.018));
    }
}
}

void ARevolutionaryController::PlaceOrchard()
{
    TArray<FTransform> GroundTiles,Lane,Ruts,GrassEdges,AppleTrees,Stones;
    // Two-metre tangent tiles feather into the unchanged Mill ground. This
    // is one instance buffer, not thousands of scene actors or collision bodies.
    // Patch bounds exactly enclose the domain's compact-support height blend.
    for(double X=133.;X<217.;X+=2.)for(double Y=5.;Y<215.;Y+=2.) {
        const double Z=Ground(X,Y);
        if(Z-rev::mill::height(X,Y)<.012)continue;
        const auto Turn=FRotationMatrix::MakeFromZX(Normal(X,Y),FVector::ForwardVector).Rotator();
        const FVector Center=FVector(X,Y,Z-.008)-Turn.RotateVector(FVector(0.,0.,.35));
        GroundTiles.Emplace(Turn,Center*100.,FVector(2.035,2.035,.7));
    }
    const auto Road=[&](const rev::ridge::Track& Track,double Width) {
        const int Count=FMath::CeilToInt(Track.length());
        for(int I=0;I<Count;++I) {
            const double A=Track.length()*I/Count,B=Track.length()*(I+1)/Count;
            Strip(Lane,Track.at(A),Track.at(B),Width,.016);
            for(double Side:{-.563,.563})Strip(Ruts,Track.at(A,Side),Track.at(B,Side),.15,.029);
        }
    };
    Road(rev::ridge::Foot,3.93);
    Road(rev::ridge::Cart,2.45);
    // The original east-west road owns the cart's long incoming spur.
    Strip(Lane,{171.,150.},{184.,150.},11.8,.018);
    for(int I=0;I<5;++I) {
        const auto& Lot=rev::ridge::Lots[I];
        rev::Point A{},B{};
        if(I==4){A={Lot.x,Lot.y-Lot.halfY};B={Lot.x,155.};}
        else if(Lot.x<178.){A={Lot.x+Lot.halfX,Lot.y};B={174.5,Lot.y};}
        else {A={Lot.x-Lot.halfX,Lot.y};B={182.,Lot.y};}
        Strip(Lane,A,B,1.65,.02);
    }
    // The legacy pasture is compiled for individual components. Meadow has the
    // instanced-static-mesh permutation and uses continuous world-space noise.
    Batch(Stage.Get(),TEXT("/Engine/BasicShapes/Cube.Cube"),GroundTiles,
        FieldMaterial.Get(),0x7f8f50,false);
    Batch(Stage.Get(),TEXT("/Engine/BasicShapes/Cube.Cube"),Lane,FieldMaterial.Get(),0x9d8966,false);
    Batch(Stage.Get(),TEXT("/Engine/BasicShapes/Cube.Cube"),Ruts,FieldMaterial.Get(),0x827052,false);

    // Fitted buildings stay wholly inside the existing domain obstacles.
    const TCHAR* Buildings[]={TEXT("EnglishBarn"),TEXT("TimberDwelling"),
        TEXT("VillageSmithy"),TEXT("EnglishBarn"),TEXT("TimberDwelling")};
    for(int I=0;I<5;++I) {
        const auto& Lot=rev::ridge::Lots[I];
        const double Heading=I==4?-90.:Lot.x<178.?0.:180.;
        auto* House=Piece(TEXT("Cube"),{Lot.x,Lot.y},2.,{6.,5.,4.},0xb2946a,Heading,Buildings[I]);
        const auto Half=House->Bounds.BoxExtent*.01;
        const double Scale=FMath::Min(1.12,FMath::Min((Lot.halfX-.20)/FMath::Max(.1,Half.X),
            (Lot.halfY-.20)/FMath::Max(.1,Half.Y)));
        House->SetRelativeScale3D(House->GetRelativeScale3D()*Scale);
        House->UpdateBounds();
        const FVector Target(Lot.x*100.,Lot.y*100.,Ground(Lot.x,Lot.y)*100.);
        House->AddWorldOffset(Target-House->Bounds.Origin+FVector(0.,0.,House->Bounds.BoxExtent.Z));
        House->ComponentTags.Add(TEXT("OrchardScenery"));
        // Short plinths meet the exact grade beneath each house footprint.
        auto* Footing=Piece(TEXT("Cube"),{Lot.x,Lot.y},0.,
            {Lot.halfX*1.78,Lot.halfY*1.78,.16},0x77756b);
        Footing->SetWorldLocation(FVector(Lot.x,Lot.y,Ground(Lot.x,Lot.y)-.075)*100.);
    }
    // Compact broadleaf silhouettes stand in for orchard cultivars. These are
    // the existing original Maple mesh, not a claim of a new botanical asset.
    // May foliage carries no ripe fruit or fictional inventory.
    FRandomStream Scatter(17750521);
    for(int Plot=5;Plot<7;++Plot) {
        const auto& Lot=rev::ridge::Lots[Plot];
        for(int Row=0;Row<(Plot==5?2:1);++Row)for(int Col=0;Col<3;++Col) {
            const double X=Lot.x+(Col-1)*2.85,Y=Lot.y+(Row-(Plot==5?.5:0.))*3.05;
            const double Size=.35+.025*Scatter.FRand();
            AppleTrees.Emplace(FRotator(0.,Scatter.FRand()*360.,0.),FVector(X,Y,Ground(X,Y))*100.,
                FVector(Size,Size*.96,Size*.85));
            // A modest earth ring stays inside the reserved orchard rectangle.
            GrassEdges.Emplace(FRotator::ZeroRotator,FVector(X,Y,Ground(X,Y)+.012)*100.,FVector(1.35,1.35,.025));
        }
        for(int K=0;K<11;++K) {
            const double X=Lot.x-Lot.halfX+.45+K*(2.*Lot.halfX-.9)/10.,Y=Lot.y+Lot.halfY-.23;
            Stones.Emplace(FRotator(0.,Scatter.FRand()*180.,0.),FVector(X,Y,Ground(X,Y)-.07)*100.,FVector(.50,.43,.47));
        }
    }
    Batch(Stage.Get(),TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_Maple.SM_RV_Maple"),AppleTrees,nullptr,0,true);
    Batch(Stage.Get(),TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),GrassEdges,FieldMaterial.Get(),0x746340,false);
    Batch(Stage.Get(),TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_Stone.SM_RV_Stone"),Stones,nullptr,0,true);
    // Work props occupy already blocked lots. The live freight and repair
    // controller owns all sacks, people and washout state separately.
    for(int I=0;I<3;++I) {
        auto* Prop=Piece(TEXT("Cube"),{161.5+.6*I,136.9},.3,{.5,.5,.6},0x99754c,
            I*7.,I==1?TEXT("Barrel"):TEXT("Crate"));
        Prop->UpdateBounds();
        Prop->AddWorldOffset(FVector(0.,0.,Ground(161.5+.6*I,136.9)*100.-
            (Prop->Bounds.Origin.Z-Prop->Bounds.BoxExtent.Z)));
        Prop->ComponentTags.Add(TEXT("OrchardScenery"));
    }
    UE_LOG(LogTemp,Display,TEXT("RV_ORCHARD_STAGE ground=%d lane=%d ruts=%d buildings=5 orchard_trees=%d"),
        GroundTiles.Num(),Lane.Num(),Ruts.Num(),AppleTrees.Num());
}
