#include "RevolutionaryMode.h"
#include "Characters/VillageCastComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Interface/UnrealStorySlots.h"
#include "Private/Tests/OrdersSmoke.h"
#include "Components/StaticMeshComponent.h"
#include "GrainConvoy.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

bool ARevolutionaryController::TestOrders()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("OrdersSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("OrdersRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevOrders_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeOrders(Journal,State,UI)):rev::desk::readOrders(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_ORDERS_%s_%s tick=%d x=%.2f trips=%d relief=%d home=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.ticks,State.band.x,
        int32(State.contracts.receipts.size()),State.millBook.donatedFood,rev::desk::homeGrain(State));
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Orders journal"));
    return true;
}

void ARevolutionaryController::FollowFreight()
{
    FollowTeam(false);
    bFollowWorker=false;
    bPatrolCamera=false;
    WatchedCivilian=0;
    bFollowFreight=true;
    Height=5.3;
    Orbit=17.;
    Obliquity=1.12;
    HomeViewZ=.84;
    PositionFreight();
}

void ARevolutionaryController::PositionFreight()
{
    const auto Rig=rev::convoy::tracked(State.contracts,State.farm);
    if(Rig.visible) {
        Focus={(Rig.axle.x+Rig.carrier.x)*.5,(Rig.axle.y+Rig.carrier.y)*.5};
    } else {
        bFollowFreight=false;
        Focus=rev::convoy::Store;
        Height=12.;
        HomeViewZ=.65;
    }
}

bool ARevolutionaryController::SetupOrders(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    using rev::harvestcontract::Target;
    if(!Index) {
        if(!rev::desk::openOrders(State,UI) || !rev::desk::orderHome(State,UI))return false;
        ViewFarm(true);
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
    } else if(Index==1) {
        if(!rev::desk::watchThomas(State,UI) ||
           !rev::desk::reachShipment(State,Target::Households,20))return false;
        FollowFreight();
        Desk->SetVisibility(ESlateVisibility::Hidden);
        Orbit=-43.;
    } else if(Index==2) {
        if(!rev::desk::reachShipment(State,Target::Home,23))return false;
        FollowFreight();
        Height=4.1;Orbit=18.;Obliquity=1.56;
    } else {
        if(!rev::desk::returningHome(State))return false;
        FollowFreight();
        Height=4.8;Orbit=-24.;
        Desk->SetVisibility(ESlateVisibility::HitTestInvisible);
        if(!UI.key(State,"9") || !UI.key(State,"O"))return false;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckOrders(int32 Index)
{
    using namespace rev::harvestcontract;
    const auto& Ledger=State.contracts;
    const auto Rig=rev::convoy::tracked(Ledger,State.farm);
    const int32 HomeFood=rev::desk::homeGrain(State);
    const int32 Trips=int32(Ledger.receipts.size());
    const bool Visible=!FreightPieces.IsEmpty() && FreightPieces[0]->IsVisible();
    rev::Point Driver;
    const bool Found=VillageCast->FindMember(30004,Driver);
    int32 Bags=0;
    for(const auto& Piece:FreightPieces)if(Piece && Piece->IsVisible() &&
        Piece->ComponentHasTag(TEXT("FreightLoad")))++Bags;
    bool Ok=State.validOrders() && !State.save().empty() && Ledger.priority==Priority::Home &&
        State.farm.crew==2 && State.farm.produced==36 && State.count()==18;
    if(!Index)Ok=Ok && Desk->HoldsClock() && !Trips;
    else {
        Ok=Ok && Rig.visible && Found && Visible && Bags==(Rig.cargo+1)/2 &&
            FMath::Abs(Driver.x-Rig.carrier.x)<.5 && FMath::Abs(Driver.y-Rig.carrier.y)<.5;
        if(Index==1)Ok=Ok && !Desk->HoldsClock() && Trips==1 && Rig.local && Rig.loaded;
        if(Index==2)Ok=Ok && !Desk->HoldsClock() && Trips==2 && !Rig.local && Rig.loaded &&
                          State.millBook.donatedFood>0 && Rig.axle.x<54. && Rig.axle.x>12.5;
        if(Index==3)Ok=Ok && Desk->HoldsClock() && Trips==2 && Rig.homebound && !Rig.loaded &&
                          HomeFood>0 && Ledger.receipts.back().status==Status::Delivered;
    }
    UE_LOG(LogTemp,Display,TEXT("RV_ORDERS view=%d tick=%d receipts=%d driver=%d visible=%d cargo=%d home=%d aid=%d x=%.2f y=%.2f bags=%d ok=%d"),
        Index,State.ticks,Trips,int32(Found),int32(Visible),Rig.cargo,HomeFood,State.millBook.donatedFood,
        Rig.axle.x,Rig.axle.y,Bags,int32(Ok));
    return Ok;
}
