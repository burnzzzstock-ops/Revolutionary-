#include "RevolutionaryMode.h"
#include "Characters/FieldArt.h"
#include "Components/StaticMeshComponent.h"

void ARevolutionaryController::DrawFieldCache()
{
    namespace art=rev::cast::field;
    const auto Clear=[](auto& Parts) {
        for(auto& Part:Parts)if(Part)Part->DestroyComponent();
        Parts.Reset();
    };
    const auto Place=[this](auto& Parts,rev::Point Origin,const art::Part& P) {
        const TCHAR* Shape=P.shape==art::Box?TEXT("Cube"):P.shape==art::Round?TEXT("Cylinder"):TEXT("Sphere");
        const rev::Point At={Origin.x+P.x,Origin.y+P.y};
        auto* Part=Piece(Shape,At,rev::ridge::height(Origin)+P.z,FVector(P.w,P.d,P.h),P.tint,P.yaw);
        if(P.pitch || P.roll)Part->SetRelativeRotation(FRotator(P.pitch,P.yaw,P.roll));
        Parts.Add(Part);
    };

    // The clinic remains after the depot has unpacked the cargo.
    if(!State.clinicBuilt) {
        if(!ClinicPieces.IsEmpty())Clear(ClinicPieces);
    } else if(ClinicPieces.IsEmpty()) {
        const auto Site=State.clinicSite();
        art::clinic([&](const auto& P){Place(ClinicPieces,Site,P);});
    }

    const int Grade=State.cacheVisible()?State.cacheGrade():0;
    if(Grade<=0) {
        if(!CachePieces.IsEmpty())Clear(CachePieces);
        return;
    }
    const auto Center=State.cachePosition();
    const bool InField=State.cacheInField();
    // Use the first course as a stable anchor across reloads. No meshes or
    // materials are made per frame while the layout stays the same.
    static const FName Deployed(TEXT("FieldCache"));
    static const FName Pair(TEXT("PairOfChests"));
    if(!CachePieces.IsEmpty()) {
        const auto* Anchor=CachePieces[0].Get();
        const auto At=Anchor->GetRelativeLocation();
        if(Anchor->ComponentHasTag(Deployed)==InField && Anchor->ComponentHasTag(Pair)==(Grade>1) &&
           FMath::Abs(At.X-100.*(Center.x+(Grade==1?0.:-.556)))<.1 &&
           FMath::Abs(At.Y-100.*(Center.y-(InField?1.:0.)))<.1)return;
        Clear(CachePieces);
    }
    art::cache([&](const auto& P){Place(CachePieces,Center,P);},Grade,InField);
    if(InField)CachePieces[0]->ComponentTags.Add(Deployed);
    if(Grade>1)CachePieces[0]->ComponentTags.Add(Pair);
}
