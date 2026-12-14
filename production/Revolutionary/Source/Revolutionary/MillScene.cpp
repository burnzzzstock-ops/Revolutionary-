#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/MillSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

#include "Characters/FarmTraffic.h"
#include "GrainConvoy.h"
#include "Domain/OrchardTrack.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace {
using FFieldParts=TArray<TObjectPtr<UStaticMeshComponent>>;

// The same 67 authored crowns leave three real work aisles. All seedlings
// share one mesh and one instance buffer. Till the ground before sowing.
void PlantBeds(AActor* Host,FFieldParts& Parts,int Site,int Growth) {
    const auto& Bed=rev::regionalfarm::plan(Site).layout;
    TArray<FTransform> Earth,Leaves;
    FRandomStream Scatter(1775+Site);
    Earth.Emplace(FRotator::ZeroRotator,FVector(100.*Site,-625.,319.),FVector(11.,5.28,.046));
    for(const auto& P:Bed.crowns) {
        const double Rotation=Scatter.FRand()*360.;
        const double Size=(.76+.13*Scatter.FRand())*(.29+.071*Growth);
        Earth.Emplace(FRotator(0.,Rotation,0.),FVector(P.x*100.,P.y*100.,321.8),FVector(.76,.74,.13));
        const double Stretch=.97+.13*Scatter.FRand();
        if(Growth>0)Leaves.Emplace(FRotator(0.,Rotation,0.),FVector(P.x*100.,P.y*100.,327.),
                                    FVector(Size,Size,Size*Stretch));
    }
    // Keep a distinct low base beneath the rounded planting holes.
    for(int32 Type=0;Type<3;++Type) {
        if(Type==2 && Leaves.IsEmpty())continue;
        const TCHAR* Path=Type==2?TEXT("/Game/Revolutionary/Landscape/Woodland/SM_RV_Greens.SM_RV_Greens"):
            Type==1?TEXT("/Engine/BasicShapes/Sphere.Sphere"):TEXT("/Engine/BasicShapes/Cube.Cube");
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);
        if(!Mesh)continue;
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Host);
        Batch->SetupAttachment(Host->GetRootComponent());
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetStaticMesh(Mesh);
        if(Type==2) {
            Batch->ComponentTags.Add(TEXT("SeasonCrop"));
            Batch->AddInstances(Leaves,false,false,false);
        } else {
            auto* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Revolutionary/Landscape/M_RV_Furrow.M_RV_Furrow"));
            if(Ground)if(auto* Layer=Batch->CreateDynamicMaterialInstance(0,Ground))
                Layer->SetVectorParameterValue(TEXT("Approach"),FLinearColor(float(Site),-6.25f,1.f));
            if(!Type)Batch->AddInstance(Earth[0],false);
            else {
                Earth.RemoveAt(0);
                Batch->AddInstances(Earth,false,false,false);
            }
        }
        Batch->RegisterComponent();
        Parts.Add(Batch);
    }
}

// Cart items occupy the first slots only during an active trip. The rest
// of this scene is rebuilt only on a site, construction or crop change.
void PlaceFarmCart(FFieldParts& Parts,const rev::farmtraffic::Cart& Delivery) {
    if(!Delivery.live || Parts.Num()<4)return;
    const auto At=Delivery.at;
    const FRotator Heading(0.,rev::farmtraffic::yaw(Delivery.forward),0.);
    const FVector Axle(At.x*100.,At.y*100.,rev::mill::height(At.x,At.y)*100.);
    Parts[0]->SetWorldLocationAndRotation(Axle,Heading);
    for(int32 Index=1;Index<=2;++Index) {
        const auto Center=Axle+Heading.RotateVector(FVector(0.,Index==1?-56.3:56.3,39.5));
        const auto Spin=FRotator(-FMath::RadiansToDegrees(Delivery.travel/.395),0.,0.);
        Parts[Index]->SetWorldLocationAndRotation(Center,Heading.Quaternion()*Spin.Quaternion());
    }
    for(int32 K=3;K<Parts.Num() && Parts[K]->ComponentHasTag(TEXT("SeasonLoad"));++K) {
        FVector Local=FVector::ZeroVector;
        if(Delivery.produce)Local=FVector(((K-3)/2-1)*45.,K%2?-18.:18.,57.);
        Parts[K]->SetWorldLocationAndRotation(Axle+Heading.RotateVector(Local),Heading);
    }
}
}

void ARevolutionaryController::PlaceMill()
{
    // Tangent sections keep the existing world-space pasture and its continuous
    // wheel tracks. Adjacent endpoints differ by under 2 mm from the smooth grade.
    for(int32 I=0;I<44;++I) {
        const double A=rev::mill::Join+I*2.5;
        const double Z=rev::mill::height(A,10.);
        const double Rise=rev::mill::height(A+2.5,10.)-Z;
        const double Tilt=FMath::RadiansToDegrees(FMath::Atan2(Rise,2.5));
        const auto Rotation=FRotator(Tilt,0.,0.);
        const auto Center=FVector(A+1.25,0.,Z+Rise*.5)-Rotation.RotateVector(FVector(0.,0.,.5));
        auto* Slope=Piece(TEXT("Cube"),{Center.X,0},Center.Z,
            {std::hypot(2.5,Rise)+.004,2000.,1.},0x74824b);
        Slope->SetRelativeRotation(Rotation);
        if(PastureMaterial)Slope->SetMaterial(0,PastureMaterial);
    }
    auto* Upland=Piece(TEXT("Cube"),{596.,0.},2.70,{800.,2000.,1.},0x74824b);
    if(PastureMaterial)Upland->SetMaterial(0,PastureMaterial);
    const auto Add=[&](const TCHAR* Asset,double X,double Y,double Heading,double Scale) {
        auto* Item=Piece(TEXT("Cube"),{X,Y},.65,{1.,1.,1.3},0xb28755,Heading,Asset);
        Item->AddLocalOffset(FVector(0.,0.,320.));
        Item->SetRelativeScale3D(FVector(Scale));
        MillPieces.Add(Item);
        return Item;
    };
    const TCHAR* Kits[]={TEXT("EnglishBarn"),TEXT("TimberDwelling"),TEXT("TimberDwelling"),
                         TEXT("TimberDwelling"),TEXT("VillageSmithy")};
    int32 Index=0;
    for(const auto& Lot:rev::mill::Buildings) {
        auto* Building=Add(Kits[Index++],Lot.x,Lot.y,Lot.y<0.?90.:-90.,1.);
        const auto Extent=Building->Bounds.BoxExtent*.01;
        const double Scale=FMath::Min(Lot.halfX/FMath::Max(.1,Extent.X),Lot.halfY/FMath::Max(.1,Extent.Y));
        Building->SetRelativeScale3D(FVector(FMath::Min(Scale,1.12)));
    }
    for(int32 J=0;J<4;++J) {
        Add(J%2?TEXT("Crate"):TEXT("GrainSack"),237.05+J*.72,-7.53,12.*J,.93);
        Add(TEXT("Barrel"),235.75+J*.65,7.45,0.,1.);
    }
    for(const double Side:{-1.,1.})for(int32 J=0;J<14;++J)
        Add(TEXT("SplitRail"),199.+3.*J,Side*18.9,90.,1.);
    // Mesh bases are at grade. Normalize carried packs separately from scenery.
    for(int32 N=0;N<6;++N) {
        auto* Bag=Piece(TEXT("Cube"),{},.25,{.3,.3,.5},0xb08f58,0,N<3?TEXT("GrainSack"):TEXT("Crate"));
        const auto Extent=Bag->GetStaticMesh()->GetBounds().BoxExtent;
        Bag->SetRelativeScale3D(FVector(10./Extent.X,15./Extent.Y,18./Extent.Z));
        Bag->SetVisibility(false);
        MillCargo.Add(Bag);
    }
    UE_LOG(LogTemp,Display,TEXT("RV_MILL_STAGE structures=%d props=%d packs=%d"),Index,MillPieces.Num(),MillCargo.Num());
}

void ARevolutionaryController::DrawMill()
{
    if(MillPieces.Num() && MillPieces[0]->IsVisible()!=bMillVisible)
        for(auto& Item:MillPieces)Item->SetVisibility(bMillVisible);
    // The long-distance rig stays alive across both streaming regions.
    // Its receipt owns the sacks. The farm rig takes over only on field pickup.
    const auto Freight=rev::convoy::sample(State.contracts,State.farm);
    if(Freight.visible && FreightPieces.IsEmpty()) {
        for(int32 I=0;I<9;++I) {
            const TCHAR* Asset=I==0?TEXT("Handcart_Bed"):I<=2?TEXT("Handcart_Wheel"):TEXT("GrainSack");
            auto* Part=Piece(TEXT("Cube"),{},0.,{1.,1.,1.},0x926a49,0.,Asset);
            Part->ComponentTags.Add(I<3?TEXT("FreightRig"):TEXT("FreightLoad"));
            if(I>2) {
                const auto Half=Part->GetStaticMesh()->GetBounds().BoxExtent;
                Part->SetRelativeScale3D(FVector(19./Half.X,15./Half.Y,22./Half.Z));
            }
            FreightPieces.Add(Part);
        }
    }
    if(!FreightPieces.IsEmpty()) {
        const int32 Count=Freight.visible?3+(Freight.cargo+1)/2:0;
        for(int32 I=0;I<FreightPieces.Num();++I)
            if(FreightPieces[I]->IsVisible()!=(I<Count))FreightPieces[I]->SetVisibility(I<Count);
        if(Freight.visible) {
            const FRotator Facing(Freight.pitch,Freight.yaw,Freight.roll);
            const FVector Axle=FVector(Freight.axle.x,Freight.axle.y,Freight.height)*100.;
            FreightPieces[0]->SetWorldLocationAndRotation(Axle,Facing);
            for(int32 I=1;I<=2;++I) {
                const auto Center=Axle+Facing.RotateVector(FVector(0.,I==1?-56.3:56.3,39.5));
                const double Angle=I==1?Freight.leftWheel:Freight.rightWheel;
                const FRotator Spin(FMath::RadiansToDegrees(Angle),0.,0.);
                FreightPieces[I]->SetWorldLocationAndRotation(Center,Facing.Quaternion()*Spin.Quaternion());
            }
            for(int32 I=3;I<Count;++I) {
                const int32 Row=(I-3)/2;
                const double Offset=(Row-.5*((Count-2)/2-1))*45.;
                const FVector Bag(Offset,I==Count-1 && Count%2==0?0.:I%2?-18.:18.,57.);
                FreightPieces[I]->SetWorldLocationAndRotation(Axle+Facing.RotateVector(Bag),Facing);
            }
        }
    }
    const auto& Manifest=State.ridgeBook;
    const bool Returning=State.millBook.carrying() || (Manifest.active() &&
        (!Manifest.unloaded || Manifest.exportTimber || Manifest.exportFunds));
    int32 Shown=0;
    if(!State.occupied() && (Returning || (rev::mill::extended(State) && State.pack.food>=4))) {
        for(const auto& Person:State.people) {
            if(!rev::company::personal(Person) || Person.id==State.officer || !Person.health ||
               Person.role!=rev::Role::Companion)continue;
            rev::Point At{};double Heading=0.;
            if(!VillageCast->Carrier(Person.id,At,Heading))continue;
            auto* Bag=MillCargo[(Returning?3:0)+Shown].Get();
            const FRotator Facing(0.,Heading,0.);
            const FVector Back=FVector(At.x,At.y,rev::ridge::height(At)+1.03)*100.
                +Facing.RotateVector(FVector(-21.,0.,0.));
            Bag->SetWorldLocationAndRotation(Back,Facing);
            if(++Shown==3)break;
        }
    }
    for(int32 J=0;J<MillCargo.Num();++J)
        MillCargo[J]->SetVisibility((J>=3)==Returning && J%3<Shown);

    using FarmStage=rev::farmtraffic::Phase;
    const auto& Plot=State.farm;
    const bool Survey=Desk && Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::Farm;
    const int32 Site=Plot.active()?Plot.site:215+(Survey?FMath::Clamp(Desk->SmokeDesk().farmSite,0,4):0);
    const auto Phase=rev::farmtraffic::phase(Plot);
    const int32 Growth=rev::farmtraffic::foliage(Plot);
    const auto Cart=rev::farmtraffic::cart(Plot);
    // Each visible sack represents up to four food. Bag counts never write
    // back to the ledger and a collected or departed stack disappears.
    const int32 Stored=(Plot.bin+3)/4,Received=(Plot.depot+3)/4,Loaded=(Plot.transit+1)/2;
    const int32 Stamp=bMillVisible && (Survey || Plot.active())?
        (((((Site-215)*6+int32(Phase))*11+Growth)*13+Stored)*13+Received)*7+Loaded:-1;
    if(FarmDisplay!=Stamp) {
        for(auto& Part:FarmPieces)if(Part)Part->DestroyComponent();
        FarmPieces.Reset();
        FarmDisplay=Stamp;
        if(Stamp<0)return;
        const auto& Layout=rev::regionalfarm::plan(Site).layout;
        const double X=Layout.barn.x,Y=Layout.barn.y;
        auto KitPart=[&](const TCHAR* Asset,double PX,double PY,double Z,double Angle=0.) {
            auto* Part=Piece(TEXT("Cube"),{PX,PY},Z,{1.,1.,1.},0x926a49,Angle,Asset);
            Part->SetRelativeLocation(FVector(PX,PY,Z)*100.);
            FarmPieces.Add(Part);
            return Part;
        };
        auto Sack=[&](double PX,double PY,double Z,double Angle) {
            auto* Part=KitPart(TEXT("GrainSack"),PX,PY,Z,Angle);
            const auto Half=Part->GetStaticMesh()->GetBounds().BoxExtent;
            Part->SetRelativeScale3D(FVector(19./Half.X,15./Half.Y,22./Half.Z));
            return Part;
        };
        if(Cart.live) {
            KitPart(TEXT("Handcart_Bed"),0.,0.,0.);
            for(int32 I=0;I<2;++I)KitPart(TEXT("Handcart_Wheel"),0.,0.,0.);
            if(Cart.produce) {
                for(int32 I=0;I<Loaded;++I)Sack(0.,0.,0.,0.)->ComponentTags.Add(TEXT("SeasonLoad"));
            } else KitPart(TEXT("Handcart_Load"),0.,0.,0.)->ComponentTags.Add(TEXT("SeasonLoad"));
        }
        auto Strip=[&](double PX,double PY,double Z,FVector Dimensions,uint32 Tint) {
            FarmPieces.Add(Piece(TEXT("Cube"),{PX,PY},3.2+Z,Dimensions,Tint));
        };
        // Corner poles mark the selected parcel before there is a building.
        // A narrow gold cord separates the barn yard from the planting strip.
        if(Phase<=FarmStage::Delivering) {
            for(const double Edge:{Layout.field.left,Layout.field.right}) {
                for(const double End:{Layout.yard.low,Layout.field.low,Layout.field.high}) {
                    Strip(Edge,End,.47,{.105,.105,.94},0x805331);
                    Strip(Edge,End,.85,{.125,.125,.12},0xf4d68b);
                }
                Strip(Edge,-10.675,.29,{.028,14.15,.028},0xe7c979);
            }
            for(const double End:{Layout.yard.low,Layout.field.low,Layout.field.high})
                Strip(X,End,.29,{11.,.028,.028},0xe7c979);
            for(int32 Row=0;Row<5;++Row)
                Strip(X,-7.82+Row*.915,.012,{10.45,.19,.023},0xb9a26a);
        }
        // Worn twin wheelways lead to the unloading bay, clear of the crops.
        for(const double Edge:{-.563,.563})
            Strip(X+7.2+Edge,-8.,.007,{.16,10.4,.015},0x96734f);
        if(Phase>=FarmStage::Foundation) {
            const TCHAR* Asset=Phase==FarmStage::Foundation?TEXT("TimberDwelling_Foundation"):
                Phase==FarmStage::Framing?TEXT("TimberDwelling_Frame"):TEXT("EnglishBarn");
            auto* Structure=KitPart(Asset,X,Y,3.2,90.);
            const auto Extent=Structure->Bounds.BoxExtent*.01;
            const double Size=FMath::Min(4.1/FMath::Max(.1,Extent.X),3.35/FMath::Max(.1,Extent.Y));
            Structure->SetRelativeScale3D(FVector(Size));
            // Recenter asymmetric roofs and porch overhangs inside the reserved yard.
            const auto Delta=FVector(X,Y,3.2)*100.-Structure->Bounds.Origin;
            Structure->AddWorldOffset(FVector(Delta.X,Delta.Y,Delta.Z+Structure->Bounds.BoxExtent.Z));
            if(Phase!=FarmStage::Ready)KitPart(TEXT("Handcart_Load"),X-4.88,Y,2.663,90.);
            if(Phase==FarmStage::Ready) {
                PlantBeds(Stage.Get(),FarmPieces,Site,Growth);
                KitPart(TEXT("Barrel"),X+4.84,Y-2.1,3.2);
                KitPart(TEXT("Crate"),X+4.84,Y-1.14,3.2,7.);
                for(int32 I=0;I<Stored;++I)
                    Sack(X-5.16+(I%2)*.52,Y-1.55+(I/2)*.57,3.2,4.*(I%3));
            }
        }
        for(int32 I=0;I<Received;++I)
            Sack(237.1+(I%3)*.55,-5.05-(I/3)*.54,3.2,9.*(I%2));
        UE_LOG(LogTemp,Display,TEXT("RV_FARM_DRAW site=%d phase=%d growth=%d sacks=%d/%d/%d pieces=%d"),
            Site,int32(Phase),Growth,Stored,Loaded,Received,FarmPieces.Num());
    }
    PlaceFarmCart(FarmPieces,Cart);
}

void ARevolutionaryController::TrackCompany()
{
    FollowTeam(false);
    bFollowCompany=true; bFollowWorker=false; bPatrolCamera=false;
    WatchedCivilian=0;Focus=State.band;
    Orbit=State.pending.y>5.?-9.:State.pending.x>State.band.x?-32.:29.;
    Height=14.;Obliquity=.82;
}

bool ARevolutionaryController::TestMill()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("MillSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("MillRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevMill_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeMill(Journal,State,UI)):rev::desk::readMill(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_MILL_%s_%s tick=%d x=%.2f cargo=%d trades=%d returns=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.x,
        int32(State.millBook.carrying()),State.millBook.trades,State.millBook.returns);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Mill Road journal"));
    return true;
}

// Play all four views from a single fresh game. Advance the walking sequence
// between samples in native ticks. Never copy coordinates or grant test supplies.
bool ARevolutionaryController::SetupMill(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if(Index==0) {
        if(!rev::desk::beginRoad(State,UI) || !rev::desk::crossSeam(State,UI) ||
           !rev::desk::reachRoad(State,111.))return false;
        TrackCompany();
        Height=9.5;Orbit=-50.;Obliquity=1.18;
    } else if(Index==1) {
        if(!rev::desk::reachRoad(State,198.) || !UI.key(State,"Tab") || !State.officer)return false;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    } else if(Index==2) {
        if(!UI.key(State,"Tab") || State.officer || !rev::desk::reachMill(State,UI) ||
           !rev::desk::loadMill(State,UI) || !UI.key(State,"Esc"))return false;
        Focus={222.,0};Height=23.;Orbit=-22.;Obliquity=.92;
    } else {
        if(!UI.key(State,"8") || !rev::desk::returnRoad(State,UI))return false;
        Focus=State.band;
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckMill(int32 Index)
{
    const auto& UI=Desk->SmokeDesk();
    const auto& Account=State.millBook;
    const auto* Leader=State.find(State.officer);
    int32 Loads=0;
    for(const auto& Part:MillCargo)if(Part->IsVisible())++Loads;
    bool Good=State.count()==24 && !State.save().empty() && MillPieces.Num()>=5;
    for(int32 N=0;N<5 && Good;++N)Good=MillPieces[N]->ComponentHasTag(TEXT("Kit"));
    if(Index<3) {
        Good=Good && bMillVisible && Loads==3;
        rev::Point P;
        for(const auto& Resident:rev::milltrade::Residents)
            Good=Good && VillageCast->FindMember(10000+Resident.id,P);
    }
    if(Index==0)Good=Good && State.band.x>111 && State.band.x<196 && bFollowCompany;
    if(Index==1)Good=Good && Leader && Leader->pos.x>202 && Leader->pos.x<233;
    if(Index==2)Good=Good && Account.carrying() && State.band.x>231 && !Leader;
    if(Index==3)Good=Good && Account.returns==1 && State.band.x<12.1 &&
        UI.page()==rev::desk::StoryDesk::Page::Mill && UI.holdsClock();
    UE_LOG(LogTemp,Display,TEXT("RV_MILL view=%d tick=%d x=%.2f officer=%d eye_x=%.2f loads=%d trades=%d returns=%d ok=%d"),
        Index,State.ticks,State.band.x,State.officer,Leader?Leader->pos.x:0.,Loads,
        Account.trades,Account.returns,int32(Good));
    return Good;
}
