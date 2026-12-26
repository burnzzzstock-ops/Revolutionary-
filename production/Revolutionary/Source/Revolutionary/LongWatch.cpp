#include "RevolutionaryMode.h"
#include "Characters/RoadCast.h"
#include "Characters/FieldArt.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "InputCoreTypes.h"

void ARevolutionaryController::FocusWatch()
{
    FollowTeam(false);
    bWatchRidge=bFollowFreight=bFollowCompany=bFollowBuilders=bFollowWorker=bPatrolCamera=false;
    WatchedCivilian=0;
    bReviewSawyer=false;
    bSelectParty=bScoutMap=false;
    RaidSound=-1;RaidChatter=0;
    bWatchAim=bSurveyWatch=false;
    WatchSpeaker=0;
    WatchUntil=0;
    HeardTick=LastView=-1;
    WatchLine.clear();
    Focus=State.onWatch?rev::Point{24.,0.}:rev::Point{-3,0};
    Height=State.onWatch?21.:59.;
    Orbit=0.; Obliquity=.65;
    HomeViewZ=0.;
}

rev::Point ARevolutionaryController::WatchAim() const
{
    const auto* Officer=State.find(State.officer);
    if(!Officer)return {};
    const auto Direction=FRotator(0,Yaw,0).Vector();
    return {Officer->pos.x+Direction.X*90.,Officer->pos.y+Direction.Y*90.};
}

void ARevolutionaryController::ReadWatch()
{
    const auto Key=[this](const FKey& K){return WasInputKeyJustPressed(K);};
    if(bReviewSawyer) {
        if(!State.sawyerReady() || Key(EKeys::Escape) || Key(EKeys::M))bReviewSawyer=false;
        else if(Key(EKeys::Enter)) {
            bReviewSawyer=false;
            if(State.signSawyer()) {
                WatchSpeaker=8;WatchLine=State.message;WatchUntil=State.ticks+8*rev::Hz;
            }
        }
        return;
    }
    if(!bSurveyWatch && !bSelectParty && Key(EKeys::M) && State.sawyerReady()) {
        bReviewSawyer=true;
        return;
    }
    if(State.party.active || bSelectParty) {ReadRaid();return;}
    if(!State.officer && !bSurveyWatch && State.loot.delivered && State.scoutReady() &&
       (Key(EKeys::Seven) || Key(EKeys::Eight) || Key(EKeys::Nine))) {
        const int Id=rev::homefront::speaker(State,State.sorties);
        if(Id) {
            rev::homefront::answer(State,State.sorties,Key(EKeys::Seven)?1:Key(EKeys::Eight)?2:3);
            WatchSpeaker=Id;WatchLine=State.message;WatchUntil=State.ticks+7*rev::Hz;
            return;
        }
    }
    if(Key(EKeys::B) && !bSurveyWatch && State.scoutReady()) {OpenScoutRoll();return;}
    if(Key(EKeys::L) && State.scoutReady() && State.raided) {
        WatchUntil=0;
        if(rev::spoils::construct(State.loot,State)) {
            State.control(0); Focus={-11.,-4.};Height=7.;Obliquity=1.22;Orbit=-10.;HomeViewZ=1.;
        }
        return;
    }
    auto& Fight=State.patrol;
    bWatchAim=State.officer && IsInputKeyDown(EKeys::RightMouseButton);
    if(Key(EKeys::SpaceBar)) { State.paused=!State.paused; return; }
    if(Key(EKeys::T)) { State.slow=!State.slow; return; }
    if(Key(EKeys::Escape) && bSurveyWatch) { bSurveyWatch=false; return; }
    if(Key(EKeys::Escape)) { State.paused=!State.paused; return; }
    const bool Tab=Key(EKeys::Tab);
    if(Tab || Key(EKeys::Z) || Key(EKeys::X)) {
        bSurveyWatch=false;
        if(Tab && State.officer) {
            Focus={FMath::Clamp(State.find(State.officer)->pos.x,18.,42.),0.};
            State.control(0);
            Height=21.;
        } else {
            const bool Sgt=Key(EKeys::X);
            if(!State.watchOfficer(Sgt?rev::Role::Sergeant:rev::Role::Lieutenant) &&
               !(Tab && State.watchOfficer(rev::Role::Sergeant)))
                State.message="Officer unfit. Try the other officer or command the line from above.";
        }
        return;
    }
    if(!Fight.active() && (Key(EKeys::One)||Key(EKeys::Two)||Key(EKeys::Three))) {
        if(State.officer)State.control(0);
        Focus={23,0}; Height=20.; Orbit=0.; Obliquity=.6;
        WatchPlan=Key(EKeys::Two)?rev::frontier::Site{rev::frontier::Kind::Lookout,{26,-6},0}:
            Key(EKeys::Three)?rev::frontier::Site{rev::frontier::Kind::Workshop,{26,6},0}:rev::frontier::Site{};
        bSurveyWatch=true;
        GetMousePosition(WatchMouseX,WatchMouseY);
        return;
    }
    if(bSurveyWatch || (!State.officer && Key(EKeys::RightMouseButton))) {
        if(bSurveyWatch && Key(EKeys::RightMouseButton)) { bSurveyWatch=false; return; }
        if(Key(EKeys::R))WatchPlan.turn=(WatchPlan.turn+1)%4;
        FVector Origin,Ray;
        float MX=0,MY=0;
        const bool Click=Key(EKeys::LeftMouseButton);
        bool Ground=false;
        if(GetMousePosition(MX,MY) && (Click || !bSurveyWatch || MX!=WatchMouseX || MY!=WatchMouseY) &&
           DeprojectMousePositionToWorld(Origin,Ray) && Ray.Z<-.001) {
            const auto Hit=(Origin-Ray*(Origin.Z/Ray.Z))*.01;
            if(!bSurveyWatch) {
                if(Hit.X< -20 || Hit.X>72 || FMath::Abs(Hit.Y)>26)State.message="Keep the company near the crossing.";
                else State.order({Hit.X,Hit.Y});
                return;
            }
            WatchMouseX=MX; WatchMouseY=MY;
            WatchPlan.pos={std::round(Hit.X),std::round(Hit.Y)};
            Ground=true;
        }
        if(bSurveyWatch && !State.paused && (Key(EKeys::Enter)||(Click && Ground)) &&
           rev::frontier::build(State.works,State,WatchPlan))bSurveyWatch=false;
        return;
    }
    if(State.paused)return;
    if(Key(EKeys::G) && !Fight.active()) {
        WatchUntil=0;
        if(rev::skirmish::start(Fight,State)) {
            if(State.officer)State.order({30,0});
            Focus={40.,0.}; Height=24.; Orbit=0;
            State.message="Redcoats on Mill Road. The company is moving to the rail line.";
        }
        return;
    }
    if(Key(EKeys::C)) { State.order({30,0}); return; }
    if(Key(EKeys::E)||Key(EKeys::Q)) {
        WatchLine=rev::trail::interact(State.scouts,State,State.watchPhase(),Key(EKeys::Q));
        WatchSpeaker=State.scouts.guide;
        WatchUntil=State.ticks+6*rev::Hz;
        return;
    }
    if(!Fight.active())return;
    if(Key(EKeys::V))rev::skirmish::volley(Fight,State);
    if(State.officer && Key(EKeys::R))rev::skirmish::reload(Fight,State);
    if(State.officer && Key(EKeys::LeftMouseButton))rev::skirmish::fire(Fight,State,WatchAim(),Pitch);
}

void ARevolutionaryController::DrawWatch()
{
    Desk->ClearPowder();
    const auto Clear=[](auto& Pieces) {
        for(auto& Part:Pieces)if(Part)Part->DestroyComponent();
        Pieces.Reset();
    };
    if(!State.onWatch) {
        Clear(WatchFire);Clear(WatchWeapon);Clear(WatchRanks);Clear(TrailProps);
        bSurveyWatch=false;
    }
    if(!State.watchStarted) { Clear(WatchWorks); WatchStamp.clear(); return; }
    if(State.onWatch && TrailProps.IsEmpty()) {
#include "TrailScene.inl"
    }
    const auto& Works=State.works;
    const auto* Preview=bSurveyWatch?&WatchPlan:nullptr;
    const bool Placeable=Preview && rev::frontier::problem(Works,State,*Preview).empty();
    std::string Stamp=Works.remaining?"work":"done";
    const auto Record=[&](const rev::frontier::Site& Plot) {
        Stamp+=":"+std::to_string(int(Plot.kind))+":"+std::to_string(Plot.turn)+":"+
            std::to_string(Plot.pos.x)+":"+std::to_string(Plot.pos.y);
    };
    for(const auto& Plot:Works.sites)Record(Plot);
    if(Preview) { Stamp+=Placeable?"green":"red"; Record(*Preview); }
    if(Stamp!=WatchStamp) {
        WatchStamp=Stamp;
        Clear(WatchWorks);
#include "FrontierScene.inl"
    }
    if(State.onWatch)PoseWatch();
}

// Metric dimensions. A breech-local rig keeps the brass bands, rammer,
// cock and forearm together as the officer shoulders or reloads the musket.
void ARevolutionaryController::PoseWatch()
{
    const auto& Fight=State.fieldFight();
#include "WatchRanks.inl"
    if(!State.officer || (bScoutMap && State.party.active) || bSelectParty || bRangerView || bHomeView) {
        for(auto& Part:WatchWeapon)Part->SetVisibility(false);
        for(auto& Part:WatchFire)Part->SetVisibility(false);
        return;
    }
    if(WatchWeapon.IsEmpty()) {
        const auto Make=[&](const TCHAR* Shape,double X,double Y,double Z,FVector Size,
                            uint32 Dye,double Tilt=0.,double Turn=0.) {
            auto* Part=Piece(Shape,{X,Y},Z,Size,Dye);
            Part->SetCastShadow(false);
            Part->SetRelativeRotation(FRotator(Tilt,Turn,0));
            WatchWeapon.Add(Part);
        };
        constexpr uint32 Walnut=0x643922,Maple=0x855235,Iron=0x383836,Steel=0x686962,Brass=0xb28a48;
        const auto Rod=[&](double X,double Z,double R,double Length,uint32 Dye) {
            Make(TEXT("Cylinder"),X,0,Z,{R,R,Length},Dye,90.);
        };
        Make(TEXT("Cube"),.44,0,-.028,{1.13,.044,.041},Walnut);
        Make(TEXT("Cube"),.45,0,-.011,{1.12,.047,.019},Maple);
        Make(TEXT("Cube"),-.145,0,-.056,{.32,.064,.098},Walnut,13.);
        Rod(.5,0,.033,1.125,Steel);
        Rod(.118,.0005,.038,.334,Iron);
        Rod(.60,-.05,.011,.878,Steel);
        Rod(.073,0,.039,.015,Brass);
        for(double X:{.235,.695,.982}) {
            Make(TEXT("Cube"),X,0,-.025,{.018,.05,.065},Brass);
            Rod(X,0,.036,.019,Brass);
        }
        Make(TEXT("Cube"),.993,0,.021,{.022,.006,.011},Iron);
        Make(TEXT("Cube"),.12,.027,-.011,{.135,.015,.048},Brass);
        Make(TEXT("Cube"),.135,.036,.018,{.018,.013,.078},Iron,26.);
        Make(TEXT("Cube"),.127,.034,.051,{.049,.026,.013},Steel,-12.);
        Make(TEXT("Cube"),.17,.039,.012,{.01,.03,.054},Iron,10.);
        Make(TEXT("Sphere"),.054,.034,-.013,{.028,.018,.025},Steel);
        // A linen cuff and curled fingers supporting the forestock.
        Make(TEXT("Cylinder"),.289,-.099,-.159,{.098,.098,.32},0x365063,-40.,-148.);
        Make(TEXT("Sphere"),.387,-.032,-.075,{.126,.10,.101},0xddd1b2);
        Make(TEXT("Sphere"),.423,-.012,-.055,{.111,.085,.068},0xaa6d48);
        for(int32 N=0;N<4;++N)Make(TEXT("Sphere"),.39+.022*N,.023,-.04,{.027,.035,.067},0xb57751,8.);
        Make(TEXT("Sphere"),.401,-.028,-.016,{.074,.028,.034},0xc4865c,14.);
        rev::cast::field::powder([&](const auto& P,bool) {
            auto* Part=Piece(P.shape==rev::cast::field::Form::Cone?TEXT("Cone"):TEXT("Sphere"),
                {},0,{.1,.1,.1},P.tint);
            Part->SetCastShadow(false);
            WatchFire.Add(Part);
        },0,5,0);
        // Store initial construction poses under the first part before moving
        // it. Later updates move one root, preserving every local grip.
        for(int32 N=1;N<WatchWeapon.Num();++N)
            WatchWeapon[N]->AttachToComponent(WatchWeapon[0],FAttachmentTransformRules::KeepWorldTransform);
    }
    const double T=State.ticks*.05;
    const double Recoil=Fight.active()?Fight.flash/5.:0.;
    const double Loading=Fight.active() && Fight.reload?std::sin(PI*Fight.reload/rev::skirmish::Reload):0.;
    const double OnSight=bWatchAim?1.:0.;
    WatchShoulder=bVillageFrame?float(OnSight):FMath::FInterpTo(WatchShoulder,float(OnSight),GetWorld()->GetDeltaSeconds(),13.f);
    const double Low=1.-WatchShoulder;
    const FVector Rest(.262-Recoil*.086,.155*Low+.015+.076*Loading,-.057-.115*Low-.054*Loading+.002*std::sin(2.1*T));
    const FRotator Pose(-1.+Low*1.9+Recoil*8.+Loading*23.,-4.9*Low-1.5-Loading*21.,Loading*22.);
    const auto Cam=ViewCamera->GetActorTransform();
    const FTransform Grip=FTransform(Pose,Rest*100.)*Cam;
    WatchWeapon[0]->SetWorldLocationAndRotation(Grip.TransformPosition({44,0,-2.8}),Grip.GetRotation());
    for(auto& Part:WatchWeapon)Part->SetVisibility(true);
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const rev::desk::Fit Fit{float(W),float(H)};
    int32 Index=0;
    rev::cast::field::powder([&](const auto& P,bool Show) {
        auto* Puff=WatchFire[Index++].Get();
        const bool Smoke=Index>3;
        Puff->SetVisibility(Show && !Smoke);
        if(!Show)return;
        if(Smoke) {
            const auto Location=Grip.TransformPosition(FVector(106.25+P.x*100.,P.y*100.,P.z*100.));
            FVector2D Screen;
            if(Fit.scale>0 && ProjectWorldLocationToScreen(Location,Screen)) {
                const float Age=1.f-Fight.flash/5.f;
                const float Size=(188.f+285.f*Age)*(bWatchAim?1.8f:1.f);
                Desk->DrawPowder((float(Screen.X)-Fit.left)/Fit.scale,(float(Screen.Y)-Fit.top)/Fit.scale,
                    Size*(Index==4?1.f:.81f),(.60f-.47f*Age)*(Index==4?1.f:.75f));
            }
            return;
        }
        const auto Axis=Grip.GetRotation()*FRotator(P.pitch,0.,0.).Quaternion();
        Puff->SetWorldTransform(FTransform(Axis,Grip.TransformPosition(
            FVector(106.25+P.x*100.,P.y*100.,P.z*100.)),FVector(P.w,P.d,P.h)));
    },Fight.active()?Fight.flash:0,5,State.officer);
}
