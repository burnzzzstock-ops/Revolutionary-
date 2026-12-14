#include "RevolutionaryMode.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/HomesteadPage.h"
#include "Domain/Yard.h"
#include "Characters/WorkPaths.h"
#include "Private/Tests/HomesteadSmoke.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMeshComponent* ARevolutionaryController::YardMesh(rev::Point Center,bool Skeleton)
{
    const FString Id=Skeleton?TEXT("SM_RV_YardFrame"):TEXT("SM_RV_TimberYard");
    const FString Path=TEXT("/Game/Revolutionary/TimberYard/")+Id+TEXT(".")+Id;
    if (!MeshCache.Contains(Path))
        MeshCache.Add(Path,LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet));
    UStaticMesh* Asset=MeshCache.FindChecked(Path).Get();
    if (!Asset || !Asset->GetMaterial(0)) return nullptr;
    auto* Shed=NewObject<UStaticMeshComponent>(Stage.Get());
    Shed->SetupAttachment(Stage->GetRootComponent());
    Shed->SetMobility(EComponentMobility::Movable);
    Shed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Shed->SetCanEverAffectNavigation(false);
    Shed->SetStaticMesh(Asset);
    Shed->SetRelativeLocationAndRotation(FVector(Center.x,Center.y,0.)*100.,FRotator(0.,Center.y<0.?0.:180.,0.));
    Shed->ComponentTags.Add(TEXT("Kit"));
    Shed->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("RV_YARD_MESH model=%s x=%.1f y=%.1f material=%s lods=%d"),
        *GetNameSafe(Asset),Center.x,Center.y,*GetNameSafe(Asset->GetMaterial(0)),Asset->GetNumLODs());
    return Shed;
}

void ARevolutionaryController::ShowHomestead()
{
    FollowTeam(false);
    WatchedCivilian=0; bFollowWorker=false; bPatrolCamera=false;
    const auto& UI=Desk->SmokeDesk();
    const auto P=UI.houseAim();
    if (UI.placingHouse())
    {
        Focus={P.x-6.,P.y*.62}; Height=31; Obliquity=.32; Orbit=0;
        if (UI.placingYard())
        {
            // Include the store, cart path and footprint in the clear part of the
            // screen to the right of the survey. Pointer movement never moves the lens.
            const double Span=FMath::Abs(P.x)+8.;
            Height=FMath::Max3(26.,1.11*Span,1.58*(FMath::Abs(P.y)+8.));
            Focus={P.x*.5-.205*Height,P.y*.53}; Obliquity=.22;
        }
    }
    else if (State.site.active() && State.site.stage()==0)
    {
        bFollowBuilders=true;
        Focus=rev::home::cartPosition(State.site);
        Height=5.6; Obliquity=1.3; Orbit=P.x<0?-26.:26.;
    }
    else
    {
        Focus=P; HomeViewZ=2.5; Height=13.9; Obliquity=1.15;
        Orbit=P.y<0?-10.:170.;
    }
}

// Only touch instances cleared for player sites. A load can bring an old
// meadow back. Never re-seed the wood or leave invisible holes after a restore.
void ARevolutionaryController::ClearFrontage()
{
    TSet<UInstancedStaticMeshComponent*> Dirty;
    for (const auto& Plant:ClearedPlants)
        if (auto* Batch=Plant.Batch.Get())
        {
            Batch->UpdateInstanceTransform(Plant.Index,Plant.Pose,false,false,true);
            Dirty.Add(Batch);
        }
    ClearedPlants.Reset();
    TArray<rev::Building> Homes;
    for (const auto& B:State.buildings)
        if (B.kind==rev::Kind::House || B.kind==rev::Kind::Lumber) Homes.Add(B);
    if (State.site.active()) Homes.Add(rev::Building{State.site.kind,State.site.pos});
    if (!Homes.IsEmpty())
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Batches(Stage.Get());
        for (auto* Batch:Batches)
        {
            if (!Batch->ComponentHasTag(TEXT("Woodland"))) continue;
            for (int32 Idx=0;Idx<Batch->GetInstanceCount();++Idx)
            {
                FTransform Pose;
                if (!Batch->GetInstanceTransform(Idx,Pose,false)) continue;
                const FVector At=Pose.GetLocation()*.01;
                for (const auto& B:Homes)
                {
                    const auto& P=B.pos;
                    if (P.y*At.Y<0) continue;
                    const double DX=FMath::Abs(At.X-P.x);
                    const bool Plot=DX<5.75 && (FMath::Abs(At.Y-P.y)<4.95 ||
                        (B.kind==rev::Kind::Lumber && (At.Y-P.y)*rev::home::side(P)<0. && FMath::Abs(At.Y-P.y)<7.85));
                    const bool Path=DX<1.28 && FMath::Abs(At.Y)<FMath::Abs(P.y);
                    const bool Verge=FMath::Abs(FMath::Abs(At.Y)-5.)<1.45 &&
                        At.X>=FMath::Min(0.,P.x)-1.25 && At.X<=FMath::Max(0.,P.x)+1.25;
                    if (!Plot && !Path && !Verge) continue;
                    ClearedPlants.Add(ClearedPlant{Batch,Idx,Pose});
                    Pose.SetScale3D(FVector::ZeroVector);
                    Batch->UpdateInstanceTransform(Idx,Pose,false,false,true);
                    Dirty.Add(Batch);
                    break;
                }
            }
        }
    }
    for (auto* Batch:Dirty) Batch->MarkRenderStateDirty();
}

void ARevolutionaryController::DrawHomestead()
{
    const auto& UI=Desk->SmokeDesk();
    const rev::Point Aim=UI.houseAim();
    const bool Yard=UI.placingYard();
    const int Survey=UI.placingHouse()?(UI.placementValid(State)?1:0):-1;
    if (Yard!=bDisplayYard || Survey!=DisplaySurvey || (Survey>=0 && (Aim.x!=DisplayAim.x || Aim.y!=DisplayAim.y)))
    {
        // Reuse one set of stakes. A mouse sweep never allocates more scene components.
        int32 Index=0;
        const double Sign=rev::home::side(Aim);
        const uint32 Ink=Survey==1?0x65ffaf:0xff5843;
        auto Mark=[&](double DX,double DY,double Z,FVector Size,uint32 Color,double Angle=0.)
        {
            if (!SurveyPieces.IsValidIndex(Index))
            {
                auto* NewPart=Piece(TEXT("Cube"),{},0.,Size,Color);
                NewPart->SetCastShadow(false);
                SurveyPieces.Add(NewPart);
            }
            auto* Part=SurveyPieces[Index++].Get();
            Part->SetVisibility(true);
            Part->SetRelativeTransform(FTransform(FRotator(0,Angle,0),
                FVector(Aim.x+DX,Aim.y+DY,Z)*100.,Size));
            if (auto* Paint=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
                Paint->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(
                    FColor(uint8(Color>>16),uint8(Color>>8),uint8(Color))));
        };
        bDisplayYard=Yard;
        if (Survey>=0 && Yard)
        {
            const auto Bounds=rev::yard::footprint(Aim);
            const double Low=Bounds.low-Aim.y, High=Bounds.high-Aim.y;
            constexpr double X=5.1;
            constexpr uint32 Oak=0x723d21, Gold=0xffc049, Chalk=0xfff0c9;
            const auto Line=[&](rev::Point A,rev::Point B,double Width,uint32 Color,double Level)
            {
                const double Angle=FMath::RadiansToDegrees(FMath::Atan2(B.y-A.y,B.x-A.x));
                Mark(.5*(A.x+B.x)-Aim.x,.5*(A.y+B.y)-Aim.y,Level,
                    {std::hypot(B.x-A.x,B.y-A.y),Width,.055},Color,Angle);
            };
            for (const double Side:{-1.,1.})
            {
                Mark(Side*X,(Low+High)*.5,.14,{.16,High-Low,.1},Ink);
                Mark(0.,Side<0.?Low:High,.14,{2.*X,.16,.1},Ink);
                for (const double Edge:{Low,High})
                {
                    Mark(X*Side,Edge,.56,{.12,.12,1.12},Oak);
                    Mark(X*Side,Edge,1.04,{.24,.24,.36},Ink);
                }
                // The storage bay and all four post centres match the Blender frames.
                Mark(0.,Side*1.32,.14,{6.4,.085,.08},Chalk);
                Mark(Side*3.2,0.,.14,{.085,2.64,.08},Chalk);
                for (const double Edge:{-1.,1.})
                    Mark(Side*2.95,Edge*1.08,.2,{.42,.42,.32},Oak);
            }
            const rev::Building Planned{rev::Kind::Lumber,Aim};
            for (int Seat=0;Seat<4;++Seat)
            {
                const auto A=rev::cast::workPath(Planned,Seat,0,0,false).at;
                const auto End=rev::cast::workPath(Planned,Seat,0,Seat<2?70:110,true).at;
                // Use the same stopping points as the live employee projection.
                Line(A,End,.12,Chalk,.13);
                Mark(A.x-Aim.x,A.y-Aim.y,.18,{.39,.39,.12},Ink,45.);
                Mark(End.x-Aim.x,End.y-Aim.y,.18,{.39,.39,.12},Ink,45.);
            }
            const auto Drop=rev::yard::entrance(Aim);
            for(const double Side:{-1.,1.})
                Mark(.59*Side,Drop.y-Aim.y+.38*Sign,.24,{1.51,.25,.15},Gold,Side*Sign*33.);
            if (Survey==1)
            {
                const auto Way=rev::yard::deliveryPath(State,Aim);
                for (size_t N=1;N<Way.size();++N)
                {
                    const auto A=Way[N-1],B=Way[N];
                    Line(A,B,.24,Gold,.135);
                    Mark(A.x-Aim.x,A.y-Aim.y,.16,{.53,.53,.11},Chalk,45.);
                }
                UE_LOG(LogTemp,Display,TEXT("RV_YARD_PLAN x=%.0f y=%.0f distance=%.2f nodes=%d"),
                    Aim.x,Aim.y,rev::yard::pathLength(Way),int(Way.size()));
            }
        }
        else if (Survey>=0)
        {
            constexpr double X=rev::home::HalfWidth,Y=rev::home::HalfDepth;
            for (double End:{-1.,1.})
            {
                Mark(X*End,0,.11,{.18,Y*2,.12},Ink);
                Mark(0,Y*End,.11,{X*2,.18,.12},Ink);
                for (double Corner:{-1.,1.})
                {
                    Mark(X*End,Y*Corner,.55,{.16,.16,1.1},0x663b21);
                    Mark(X*End,Y*Corner,1.1,{.28,.28,.35},Ink);
                    Mark((X-.53)*End,(Y-.53)*Corner,.17,{1.45,.17,.1},Ink,-45.*End*Corner);
                }
                Mark(End*.52,-Sign*(Y+.66),.14,{1.38,.21,.12},0xffe191,-End*Sign*38.);
                const double Length=FMath::Max(.05,FMath::Abs(Aim.y)-Y-3.4);
                Mark(.91*End,-Sign*(Y+1.25+Length*.5),.08,{.09,Length,.07},Ink);
            }
            Mark(0,-Sign*Y,.18,{2.5,.35,.2},0xffe191);
        }
        for (;Index<SurveyPieces.Num();++Index) SurveyPieces[Index]->SetVisibility(false);
        DisplayAim=Aim;
        DisplaySurvey=Survey;
    }

    const auto& Job=State.site;
    const int Phase=Job.active()?Job.stage():-1;
    const auto P=Job.pos;
    const double Sign=rev::home::side(P);
    const bool YardSite=Job.active() && Job.kind==rev::Kind::Lumber;
    if (Phase!=DisplayStage || P.x!=DisplaySite.x || P.y!=DisplaySite.y || YardSite!=bDisplayYardSite)
    {
        const bool NewSite=P.x!=DisplaySite.x || P.y!=DisplaySite.y || YardSite!=bDisplayYardSite;
        bDisplayYardSite=YardSite;
        for (auto& Part:SitePieces) Part->DestroyComponent();
        SitePieces.Reset();
        CartWheels.Reset();
        if (TimberCart) { TimberCart->DestroyComponent(); TimberCart=nullptr; }
        LastCartTick=-1;
        DisplayStage=Phase;
        DisplaySite=P;
        if (NewSite) ClearFrontage();
        if (Phase<0) return;
        const double Len=FMath::Abs(P.y)-2.;
        auto* Approach=Piece(TEXT("Cube"),{P.x,Sign*(2.+Len*.5)},-.008,
                            {PastureMaterial?4.28:2.25,Len,.018},0xb19a74);
        Approach->SetCastShadow(false);
        if (PastureMaterial)
            if (auto* Trail=Approach->CreateDynamicMaterialInstance(0,PastureMaterial.Get()))
                Trail->SetVectorParameterValue(TEXT("Approach"),FLinearColor(float(P.x),float(P.y),1.f,1.f));
        SitePieces.Add(Approach);
        if (Phase==0)
        {
            for (double End:{-1.,1.})
            {
                SitePieces.Add(Piece(TEXT("Cube"),{P.x+End*4.,P.y},.41,{.033,5.8,.033},0xe6c58b));
                SitePieces.Add(Piece(TEXT("Cube"),{P.x,P.y+End*2.9},.41,{8.,.033,.033},0xe6c58b));
                for (double Edge:{-1.,1.})
                {
                    SitePieces.Add(Piece(TEXT("Cube"),{P.x+End*4.,P.y+Edge*2.9},.41,{.13,.13,.82},0x95643c));
                    SitePieces.Add(Piece(TEXT("Cube"),{P.x+End*4.,P.y+Edge*2.9},.75,{.14,.14,.14},0xfad887));
                }
            }
            TimberCart=NewObject<USceneComponent>(Stage.Get());
            TimberCart->SetupAttachment(Stage->GetRootComponent());
            TimberCart->RegisterComponent();
            // All three assets come from the same metre-scale Blender assembly.
            // The bed and load share the origin. Only the two local axle pivots turn.
            auto Mount=[&](const TCHAR* Id,const TCHAR* Shape,FVector At,FVector Size,uint32 Color)
            {
                auto* Part=Piece(Shape,{},0.,Size,Color,0.,Id);
                Part->AttachToComponent(TimberCart.Get(),FAttachmentTransformRules::KeepRelativeTransform);
                Part->SetRelativeLocation(At*100.);
                SitePieces.Add(Part);
                return Part;
            };
            auto* Bed=Mount(TEXT("Handcart_Bed"),TEXT("Cube"),{},FVector(1.6,1.,.21),0x693f22);
            auto* Load=Mount(TEXT("Handcart_Load"),TEXT("Cube"),{},FVector(1.95,.75,.47),0xbe8d54);
            if (!Bed->ComponentHasTag(TEXT("Kit"))) Bed->SetRelativeLocation({0,0,48});
            if (!Load->ComponentHasTag(TEXT("Kit"))) Load->SetRelativeLocation({0,0,82});
            for (double Side:{-1.,1.})
            {
                auto* Wheel=Mount(TEXT("Handcart_Wheel"),TEXT("Cylinder"),{0.,Side*.563,.395},
                                  FVector(.79,.79,.09),0x4b3826);
                CartWheels.Add(Wheel);
            }
            UE_LOG(LogTemp,Display,TEXT("RV_HANDCART bed=%s load=%s wheel=%s wheels=%d"),
                *GetNameSafe(Bed->GetStaticMesh()),*GetNameSafe(Load->GetStaticMesh()),
                *GetNameSafe(CartWheels[0]->GetStaticMesh()),CartWheels.Num());
        }
        else
        {
            if (YardSite)
            {
                // Exposed stone feet and sill courses remain aligned with the imported posts.
                if (Phase==1)
                {
                    for (const double Edge:{-1.,1.})
                    {
                        for (const double Along:{-1.,1.})
                        {
                            const rev::Point Pier{P.x+2.95*Edge,P.y+1.08*Along};
                            SitePieces.Add(Piece(TEXT("Cube"),Pier,.065,{.50,.50,.16},0x817b70));
                            SitePieces.Add(Piece(TEXT("Cube"),Pier,.163,{.44,.44,.05},0xb1a897));
                        }
                        SitePieces.Add(Piece(TEXT("Cube"),{P.x,P.y+1.08*Edge},.27,{6.18,.24,.18},0x94572c));
                    }
                    for (int32 Joist=0;Joist<=6;++Joist)
                        SitePieces.Add(Piece(TEXT("Cube"),{P.x+(Joist-3)*.955,P.y},.375,{.138,2.47,.11},0xba8655));
                }
                else if (auto* Frame=YardMesh(P,true)) SitePieces.Add(Frame);
                UE_LOG(LogTemp,Display,TEXT("RV_YARD_SITE phase=%d pieces=%d"),Phase,SitePieces.Num());
            }
            else
            {
                const TCHAR* Id=Phase==1?TEXT("TimberDwelling_Foundation"):TEXT("TimberDwelling_Frame");
                auto* Model=Piece(TEXT("Cube"),P,.2,{7.8,5.6,.4},0x8f8a7a,P.y<0?90.:-90.,Id);
                SitePieces.Add(Model);
                UE_LOG(LogTemp,Display,TEXT("RV_SCAFFOLD phase=%d kit=%d mesh=%s"),Phase,
                    int(Model->ComponentHasTag(TEXT("Kit"))),*GetNameSafe(Model->GetStaticMesh()));
            }
            // Stacked at the roadside so the delivered load survives the cart.
            for (int32 K=0;K<(Phase==1?3:1);++K)
                for (int32 J=0;J<5;++J)
                    SitePieces.Add(Piece(TEXT("Cube"),{P.x+2.7+.05*((K+J)%3),P.y-Sign*(4.1+.16*J)},
                        .09+.16*K,{2.1,.15,.15},(J+K)%2?0xc38c50:0xa76d37));
        }
    }
    if (Phase!=0 || !TimberCart || LastCartTick==Job.elapsed) return;
    LastCartTick=Job.elapsed;
    const auto Here=rev::home::cartPosition(Job), Forward=rev::home::cartForward(Job);
    TimberCart->SetRelativeLocationAndRotation(FVector(Here.x,Here.y,0)*100.,
        FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Forward.y,Forward.x)),0));
    double Distance=0.;
    const auto Route=rev::home::path(Job);
    for (size_t K=1;K<Route.size();++K)
        Distance+=std::hypot(Route[K].x-Route[K-1].x,Route[K].y-Route[K-1].y);
    const double Turn=-Distance*(Job.elapsed/double(rev::home::delivery(Job)))/.395;
    for (auto& Wheel:CartWheels)
        Wheel->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Turn),0,
            Wheel->ComponentHasTag(TEXT("Kit"))?0.:90.));
}

// Site is a deterministic inspection sequence. House runs one live build from
// dispatch to occupancy. Both exercise the actual input dispatcher and meshes.
bool ARevolutionaryController::SetupHome(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if (Index==0)
    {
        if (!rev::desk::survey(State,UI)) return false;
        ShowHomestead();
        if (bSiteFrames)
        {
            UI.aimHouse(State.buildings.front().pos);
            Focus={-27.,-9.};
        }
        else
        {
            if (!rev::desk::startHome(State,UI)) return false;
            ShowHomestead();
        }
    }
    else if (bSiteFrames)
    {
        if (Index==1)
        {
            UI.aimHouse({-11.,-12.});
            if (!State.houseProblem(UI.houseAim()).empty()) return false;
            ShowHomestead();
        }
        if (Index==2)
        {
            if (!rev::desk::startHome(State,UI)) return false;
            State.step(22*rev::Hz);
            ShowHomestead();
            Height=3.45; Orbit=32; Obliquity=1.72;
            Desk->SetVisibility(ESlateVisibility::Hidden);
        }
        if (Index==3)
        {
            State.step(rev::home::Delivery+5*rev::Hz-State.site.elapsed);
            const auto Saved=State.save();
            rev::Story Restored;
            if (!Restored.load(Saved) || Restored.save()!=Saved) return false;
            State=Restored;
            ShowHomestead();
            Height=11.8; HomeViewZ=1.85; Orbit=12.; Obliquity=1.23;
            Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
    }
    else if (Index==2)
    {
        Focus={-11.,-12.}; HomeViewZ=2.35; Orbit=15.; Height=16.1; Obliquity=1.24;
    }
    else if (Index==3)
    {
        Focus={-11.,-11.8}; HomeViewZ=3.15; Orbit=-24.; Height=7.8; Obliquity=1.88;
        Desk->SetVisibility(ESlateVisibility::Hidden);
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckHomeFrame(int32 Index)
{
    const int Expected=bSiteFrames?Index-2:Index;
    const auto& Job=State.site;
    bool Ok=false;
    if (Expected<0)
        Ok=Desk->SmokeDesk().placingHouse() && DisplaySurvey==Index && !SurveyPieces.IsEmpty() &&
            SurveyPieces[0]->IsVisible() && !Job.active();
    else if (Expected<3)
    {
        Ok=Job.active() && rev::desk::crewAtWork(State) && DisplayStage==Expected && DisplaySurvey==-1;
        if (!Expected)
        {
            Ok=Ok && TimberCart && CartWheels.Num()==2 && rev::home::cargo(Job)==30;
            int32 Imported=0;
            for (const auto& Part:SitePieces)
                if (Part->GetAttachParent()==TimberCart.Get() && Part->ComponentHasTag(TEXT("Kit"))) ++Imported;
            Ok=Ok && Imported==4;
        }
        else
        {
            const auto* Part=SitePieces.IsValidIndex(1)?SitePieces[1].Get():nullptr;
            Ok=Ok && Part && Part->ComponentHasTag(TEXT("Kit")) && Part->IsVisible() &&
                GetNameSafe(Part->GetStaticMesh())==(Expected==1?TEXT("SM_TimberDwelling_Foundation"):TEXT("SM_TimberDwelling_Frame"));
        }
    }
    else if (!Job.active() && State.buildings.size()==7 && State.workers()==rev::Story{}.workers()+4 &&
        SitePieces.IsEmpty() && !TimberCart && State.buildings.back().kind==rev::Kind::House)
    {
        const auto P=State.buildings.back().pos;
        for (const auto& Part:Lots)
            if (Part->ComponentHasTag(TEXT("Kit")) && Part->IsVisible() &&
                GetNameSafe(Part->GetStaticMesh())==TEXT("SM_TimberDwelling") &&
                Part->GetComponentLocation().Equals(FVector(P.x,P.y,0)*100.,.1)) Ok=true;
    }
    UE_LOG(LogTemp,Display,TEXT("RV_HOME view=%d tick=%d phase=%d survey=%d crew=%d,%d hands=%d lots=%d ok=%d"),
        Index,State.ticks,Expected,DisplaySurvey,Job.crew[0],Job.crew[1],State.workers(),int32(State.buildings.size()),int(Ok));
    return Ok;
}
