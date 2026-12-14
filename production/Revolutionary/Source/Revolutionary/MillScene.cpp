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
        Add(J%2?TEXT("Crate"):TEXT("GrainSack"),229.1+J*.63,-4.33,12.*J,.93);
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
    const bool Returning=State.millBook.carrying();
    int32 Shown=0;
    if(!State.occupied() && (Returning || (rev::mill::extended(State) && State.pack.food>=4))) {
        for(const auto& Person:State.people) {
            if(!rev::company::personal(Person) || Person.id==State.officer || !Person.health ||
               Person.role!=rev::Role::Companion)continue;
            rev::Point At{};double Heading=0.;
            if(!VillageCast->Carrier(Person.id,At,Heading))continue;
            auto* Bag=MillCargo[(Returning?3:0)+Shown].Get();
            const FRotator Facing(0.,Heading,0.);
            const FVector Back=FVector(At.x,At.y,rev::mill::height(At.x,At.y)+1.03)*100.
                +Facing.RotateVector(FVector(-21.,0.,0.));
            Bag->SetWorldLocationAndRotation(Back,Facing);
            if(++Shown==3)break;
        }
    }
    for(int32 J=0;J<MillCargo.Num();++J)
        MillCargo[J]->SetVisibility((J>=3)==Returning && J%3<Shown);
}

void ARevolutionaryController::TrackCompany()
{
    FollowTeam(false);
    bFollowCompany=true; bFollowWorker=false; bPatrolCamera=false;
    WatchedCivilian=0;Focus=State.band;
    Orbit=State.pending.x>State.band.x?-32.:29.;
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
