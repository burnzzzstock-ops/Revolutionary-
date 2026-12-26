#include "RevolutionaryMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Interface/RevolutionaryDeskWidget.h"

void ARevolutionaryController::OpenScoutRoll()
{
    if(!State.scoutReady())return;
    Muster={};
    if(!rev::scouting::prepare(Muster,State))return;
    bSelectParty=true;bWestTrail=false;
    bSurveyWatch=bWatchAim=bScoutMap=false;
    WatchUntil=0;
    PickScout=Muster.ids.size()>2?Muster.ids[2]:1;
    State.message="Pick four to six companions. Nathaniel and Isaac will both take the road.";
}

void ARevolutionaryController::ReadRaid()
{
    const auto Key=[this](const FKey& K){return WasInputKeyJustPressed(K);};
    if(bSelectParty) {
        if(Key(EKeys::Escape) || Key(EKeys::B)) {
            bSelectParty=false; State.message="The roll is closed. B assembles the scouts.";return;
        }
        if(Key(EKeys::One) || Key(EKeys::Two)) {
            bWestTrail=Key(EKeys::Two);
            State.message=bWestTrail?"Isaac Ward    We can cut them off early. The low trail gives us less time to hide.":
                "Nathaniel Mercer    Stay by the bend. We can see their colours from there.";
        }
        const int Dir=int(Key(EKeys::Right)||Key(EKeys::D))-int(Key(EKeys::Left)||Key(EKeys::A));
        if(Dir) {
            const int Count=int(State.people.size());
            for(int32 Step=0;Step<Count;++Step) {
                PickScout=(PickScout-1+Count+Dir)%Count+1;
                const auto* Candidate=State.find(PickScout);
                if(Candidate && rev::company::personal(*Candidate) && Candidate->role==rev::Role::Companion)break;
            }
        }
        if(Key(EKeys::E))rev::scouting::toggle(Muster,State,PickScout);
        if(Key(EKeys::Enter) && State.leaveBrook(Muster,bWestTrail)) {
            bSelectParty=false;
            LastView=HeardTick=RaidSound=-1;
            RaidChatter=State.ticks+2*rev::Hz;
        }
        return;
    }
    auto& Party=State.party;
    auto& Op=State.op;
    if(Key(EKeys::SpaceBar)||Key(EKeys::Escape)) { State.paused=!State.paused;return; }
    if(Key(EKeys::T)) {State.slow=!State.slow;return;}
    if(Key(EKeys::Tab) && State.officer) {
        bScoutMap=!bScoutMap;
        if(bScoutMap && State.cacheInField())FrameClearing();
        else if(bScoutMap) {
            Focus=State.scoutPosition();
            if(const auto* Contact=State.roadTarget()) {
                Focus.x=(Focus.x+Contact->pos.x)*.5;
                Focus.y=(Focus.y+Contact->pos.y)*.5;
            }
            Height=17.;Orbit=0.;Obliquity=State.roadTarget()?1.2:.6;HomeViewZ=.5;
            if(State.aiding() && !State.onRangerLine()) {
                Focus=rev::sawyer::ForkCentre;
                Focus.y+=2.2;Height=14.;
            }
        }
        bWatchAim=false;return;
    }
    if(Key(EKeys::Z) || Key(EKeys::X)) {
        if(State.watchOfficer(Key(EKeys::X)?rev::Role::Sergeant:rev::Role::Lieutenant)) {
            bScoutMap=false;State.leg=State.jam=0;WatchUntil=0;
        } else State.message="That officer is wounded. Stay with the other one.";
        return;
    }
    bWatchAim=!bScoutMap && State.officer && IsInputKeyDown(EKeys::RightMouseButton);
    if(Key(EKeys::C) && State.officer) {
        if(const auto* Contact=State.roadTarget()) {
            const auto Here=State.scoutPosition();
            if(bScoutMap) {
                Focus={(Here.x+Contact->pos.x)*.5,(Here.y+Contact->pos.y)*.5};
                Height=19.;Obliquity=1.2;
                if(State.aiding() && !State.onRangerLine()) {
                    Focus=rev::sawyer::ForkCentre;
                    Focus.y+=2.2;Height=14.;
                }
            } else {
                Yaw=FMath::RadiansToDegrees(std::atan2(Contact->pos.y-Here.y,Contact->pos.x-Here.x));
                Pitch=-1.4;
            }
            WatchUntil=0;
            return;
        }
    }
    if(State.cacheWindow && (Key(EKeys::One) || Key(EKeys::Two))) {
        if(State.takeChest(Key(EKeys::Two))) {
            WatchUntil=0;
            if(bScoutMap && State.counterattack.active())FrameClearing();
        }
        return;
    }
    if(State.paused || !State.officer)return;
    if(Key(EKeys::Q)) {
        if(rev::ranging::visible(State.rangingPatrol) &&
           rev::inventory::nearby(State.scoutPosition(),rev::ranging::centre(State.rangingPatrol),17.)) {
            WatchLine=State.rangerWord();WatchSpeaker=8;WatchUntil=State.ticks+5*rev::Hz;
            return;
        }
        if(rev::sawyer::visible(State.detachment) &&
            rev::inventory::nearby(State.scoutPosition(),rev::sawyer::position(State.detachment,8),17.)) {
            WatchLine=State.sawyerWord();WatchSpeaker=8;WatchUntil=State.ticks+5*rev::Hz;
            return;
        }
        WatchLine=rev::scouting::talk(Party,State,State.scouts.choice);
        WatchSpeaker=Party.speaker;WatchUntil=State.ticks+6*rev::Hz;
        RaidChatter=WatchUntil+9*rev::Hz;
        return;
    }
    if(Key(EKeys::F)) {
        WatchUntil=0;
        if(Op.captured() && !rev::spoils::loaded(State.loot)) {
            Party.hidden=false;State.leg=9;State.rally=Op.wagon;State.jam=0;
            State.message="Gather at the captured wagon.";
        } else if(Op.active() && !Op.revealed && State.leg>0 && State.leg<=4) {
            State.message="Stay on the trail. The ambush point is just ahead.";
        } else State.followTrail(Op.phase!=rev::ambush::Phase::Idle || State.reliefTrip);
        return;
    }
    if(Key(EKeys::H)) {
        State.leg=State.jam=0;
        rev::scouting::conceal(Party,State);WatchUntil=0;
        RaidChatter=State.ticks+2*rev::Hz;return;
    }
    if(Key(EKeys::E)) {
        WatchUntil=0;
        if(State.endRaid()) {
            bScoutMap=false;
            WatchLine=State.message;WatchSpeaker=0;WatchUntil=State.ticks+7*rev::Hz;
            State.control(0);
            Height=13.;Focus={-3.,-2.};Obliquity=.88;Orbit=10.;
        }
        return;
    }
    if(bScoutMap && Key(EKeys::RightMouseButton)) {
        FVector Origin,Ray;
        if(DeprojectMousePositionToWorld(Origin,Ray) && Ray.Z<-.001) {
            const auto Ground=(Origin-Ray*(Origin.Z/Ray.Z))*.01;
            if(Ground.X>=-47 && Ground.X<=32 && Ground.Y>=-39 && Ground.Y<=20) {
                State.rally={Ground.X,Ground.Y};
                State.leg=9;State.jam=0;Party.hidden=false;
            } else State.message="Keep the scouts on the near side of the river.";
        }
        return;
    }
    if(State.counterattack.active()) {
        WatchUntil=0;
        if(Key(EKeys::V))State.standVolley();
        if(Key(EKeys::R))rev::counter::reload(State.counterattack,State,Party);
        if(!bScoutMap && Key(EKeys::LeftMouseButton))State.standShot(WatchAim(),Pitch);
        return;
    }
    if(State.pursuit.active() || State.aiding()) {
        const bool Chase=State.pursuit.active();
        if(Key(EKeys::V)) {
            WatchUntil=0;
            if(Chase)rev::hunt::volley(State.pursuit,State,Party);
            else State.supportVolley();
        }
        if(Key(EKeys::R)) {
            if(Chase)rev::hunt::reload(State.pursuit,State,Party);
            else rev::skirmish::reload(State.friendlyFight(),State);
        }
        if(!bScoutMap && Key(EKeys::LeftMouseButton)) {
            WatchUntil=0;
            if(Chase)rev::hunt::fire(State.pursuit,State,Party,WatchAim(),Pitch);
            else State.supportShot(WatchAim(),Pitch);
        }
    }
    if(Op.active()) {
        if(Key(EKeys::V)) {WatchUntil=0;rev::ambush::volley(Op,State,Party);}
        if(Key(EKeys::R))rev::ambush::reload(Op,State,Party);
        if(!bScoutMap && Key(EKeys::LeftMouseButton)) {
            WatchUntil=0;rev::ambush::fire(Op,State,Party,WatchAim(),Pitch);
        }
    } else if(Op.captured()) {
        const FKey Choices[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int32 Choice=0;Choice<5;++Choice)if(Key(Choices[Choice])) {
            WatchUntil=0;
            if(State.takePlunder(Choice+1))Party.hidden=false;
            return;
        }
    }
}

void ARevolutionaryController::DrawRaid()
{
    const auto Clear=[](auto& Props) {
        for(auto& Part:Props)if(Part)Part->DestroyComponent();
        Props.Reset();
    };
    if(State.loot.lodge) {
        if(LodgeProps.IsEmpty()) {
#include "ScoutsLodge.inl"
        }
    } else Clear(LodgeProps);
    const bool Woods=State.party.active || rev::ranging::visible(State.rangingPatrol);
    if(Woods && RoadProps.IsEmpty()) {
#include "BirchWoods.inl"
    } else if(!Woods && !RoadProps.IsEmpty())Clear(RoadProps);
    const auto& Op=State.op;
    const bool Visible=State.party.active && (Op.active() || Op.captured());
    if(!Visible) {
        if(PrizeCart)PrizeCart->SetVisibility(false);
        PrizeTeam.SetVisible(false);
        Clear(RaidPacks);
        return;
    }
    if(!PrizeCart) {
        PrizeCart=Piece(TEXT("Cube"),{},.79,{3.4,1.6,1.5},0x774829,0,TEXT("SupplyWagon"));
        PrizeTeam.Setup(Stage.Get(),FieldMaterial.Get());
    }
    const bool Haul=rev::spoils::hauling(State.loot);
    const auto P=Haul?State.tow:Op.wagon;
    const double Heading=Haul?State.towYaw:0.;
    const bool Moving=Op.active() || (Haul && rev::march::distance(P,State.scoutPosition())>3.55);
    PrizeCart->SetVisibility(true);
    PrizeCart->SetWorldLocationAndRotation(FVector(P.x*100.,P.y*100.,PrizeCart->ComponentHasTag(TEXT("Kit"))?1.:79.),
        FRotator(0,Heading,0));
    PrizeTeam.SetVisible(true);
    PrizeTeam.Update(P.x,P.y,Heading,State.ticks,Moving?1+State.ticks%438:0);
    int32 Count=0;
    if(!Haul && rev::spoils::loaded(State.loot))for(int Id:State.party.ids) {
        const auto* Scout=State.find(Id);
        if(!Scout || !rev::skirmish::fit(*Scout))continue;
        if(Count>=rev::spoils::used(State.loot))break;
        if(Count==RaidPacks.Num())RaidPacks.Add(Piece(TEXT("Cube"),{},1.,{.32,.40,.43},0x986439));
        auto* Pack=RaidPacks[Count++].Get();
        Pack->SetVisibility(Id!=State.officer || bScoutMap);
        Pack->SetWorldLocation(FVector(Scout->pos.x*100.-16.,Scout->pos.y*100.,111.));
    }
    for(;Count<RaidPacks.Num();++Count)RaidPacks[Count]->SetVisibility(false);
}
