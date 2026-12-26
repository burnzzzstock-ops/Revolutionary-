#include "RevolutionaryMode.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"

bool ARevolutionaryController::ReadRiders()
{
    const auto Key=[this](const FKey& K){return WasInputKeyJustPressed(K);};
    if(!State.hasRangers() || bReviewSawyer || bSelectParty || bSurveyWatch || Desk->HoldsClock()) {
        bRangerView=false;
        return false;
    }
    if(Key(EKeys::F7) || (bRangerView && (Key(EKeys::Escape) || Key(EKeys::Home)))) {
        bRangerView=!bRangerView;
        bStayWithSawyer=false;RangerNoteUntil=0;RangerScale=1.;RangerOrbit=0.;
        bWatchAim=false;
        if(!bRangerView && !State.onWatch)Desk->UpdateDesk(*this,State,false);
        return true;
    }
    if(!bRangerView)return false;
    if(Key(EKeys::SpaceBar))State.paused=!State.paused;
    if(Key(EKeys::T))State.slow=!State.slow;
    if(Key(EKeys::C))bStayWithSawyer=!bStayWithSawyer;
    if(State.courier.phase==rev::relief::Phase::Waiting &&
       (Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three))) {
        using Order=rev::relief::Choice;
        const auto Chosen=Key(EKeys::One)?Order::Send:Key(EKeys::Two)?Order::Lead:Order::Decline;
        if(!State.answerRider(Chosen)) {
            RangerNote=State.message;RangerNoteUntil=State.ticks+5*rev::Hz;
        } else {
            RangerNoteUntil=0;bStayWithSawyer=false;
            if(Chosen==Order::Lead) {
                bRangerView=false;
                FocusWatch();
                WatchSpeaker=State.officer;WatchLine=State.message;WatchUntil=State.ticks+6*rev::Hz;
            }
        }
    }
    return true;
}

// Follow a physical body without detaching an officer, giving the patrol an
// order or overwriting the player's previous camera and zoom.
void ARevolutionaryController::RangerCamera(float Seconds)
{
    const auto& Line=State.rangingPatrol;
    const auto& Post=State.courier;
    if(!bVillageFrame) {
        RangerOrbit=FRotator::NormalizeAxis(RangerOrbit+Seconds*75.*(int(IsInputKeyDown(EKeys::Right))-int(IsInputKeyDown(EKeys::Left))));
        const int Zoom=int(WasInputKeyJustPressed(EKeys::MouseScrollDown))-int(WasInputKeyJustPressed(EKeys::MouseScrollUp));
        RangerScale=FMath::Clamp(RangerScale+.11*Zoom,.6,2.5);
    }
    const bool Horse=!bStayWithSawyer && rev::relief::away(Post,Post.rider);
    const bool Fighting=!Horse && Line.fight.active();
    auto At=Horse?rev::relief::position(Post,Post.rider):rev::ranging::centre(Line);
    if(Fighting) {
        const auto Dir=rev::ranging::heading(Line);
        At.x+=Dir.x*4.15;
    } else if(!Horse) {
        const auto Dir=rev::ranging::heading(Line);
        At.x-=Dir.x*1.65;At.y-=Dir.y*1.65;
    }
    const double Lift=Horse?1.44:1.08;
    const FVector Aim=FVector(At.x,At.y,Lift+rev::ridge::height(At))*100.;
    const double H=Horse?3.25:Fighting?9.2:5.45;
    // Look along the clear aisle between the depot and smithy. Let the
    // player orbit through that view without passing through either roof.
    const double Angle=Horse?-27.:Fighting?-4.:-17.;
    auto Boom=FRotator(0,RangerOrbit+Angle,0).RotateVector(FVector(0,H*(Horse?2.08:Fighting?1.1:1.52),H))*RangerScale;
    const auto Roof=[&](double X,double Y,double A,double B) {
        double Enter=0.,Exit=1.;
        const auto Slab=[&](double Dist,double Delta,double Extent) {
            if(FMath::Abs(Delta)<.001)return FMath::Abs(Dist)<=Extent;
            const double Near=(Dist-Extent)/Delta,Far=(Dist+Extent)/Delta;
            Enter=FMath::Max(Enter,FMath::Min(Near,Far));
            Exit=FMath::Min(Exit,FMath::Max(Near,Far));
            return Enter<=Exit;
        };
        if(!Slab(X-At.x,Boom.X,A+.38) || !Slab(Y-At.y,Boom.Y,B+.38))return;
        const double Safe=FMath::Clamp(Enter*Boom.Z/6.,.05,1.);
        Boom.X*=Safe;Boom.Y*=Safe;
        Boom.Z=FMath::Max(Boom.Z,5.5*(1.-Safe));
    };
    Roof(0.,-6.,4.9,3.8);
    Roof(15.,-12.,4.1,4.1);
    Boom*=100.;
    ViewCamera->GetCameraComponent()->SetFieldOfView(Horse?55.f:63.f);
    ViewCamera->SetActorLocationAndRotation(Aim+Boom,(-Boom).Rotation());
}

void ARevolutionaryController::RiderHud()
{
    using namespace rev;
    using StageOfRide=relief::Phase;
    using Outcome=relief::Result;
    desk::Frame Page;
    if(!State.hasRangers() || Desk->HoldsClock() || bReviewSawyer || bSelectParty || bSurveyWatch) {
        Desk->ShowRider(std::move(Page));
        return;
    }
    constexpr unsigned Ink=0x102126,Pine=0x1c3b3b,Paper=0xf8f0d9,Gold=0xeec17c,Sea=0xa0e0c8,Red=0xffad83;
    const auto Box=[&](float X,float Y,float W,float H,unsigned Dye) {
        Page.items.push_back({{X,Y,W,H},Dye,{},0,false});
    };
    const auto Text=[&](float X,float Y,float Width,const std::string& Words,int Size,unsigned Dye,bool Bold=false) {
        Page.items.push_back({{X,Y,Width,float(Size+11)},Dye,Words,Size,Bold});
    };
    const auto N=[](int Value){return std::to_string(Value);};
    const auto Time=[&](int Count){return N((Count+Hz-1)/Hz)+"s";};
    const auto Name=[&](int Id)->std::string{const auto* M=State.find(Id);return M?M->name:"Volunteer";};
    const auto& Line=State.rangingPatrol;
    const auto& Post=State.courier;
    const auto Phase=Post.phase;
    const bool Waiting=Phase==StageOfRide::Waiting;
    const bool InSaddle=relief::away(Post,Post.rider);
    const bool Dispatch=Phase==StageOfRide::Dispatch;
    const bool Contact=Line.fight.active();
    const std::string Place=ranging::site(Line);
    const auto Limit=ranging::remaining(Line);
    const auto Travel=relief::eta(Post);
    const auto Remaining=Time(Limit);
    const std::string Report=Waiting?"Rider at Alder Brook":Phase==StageOfRide::Riding?"Riding for help":
        Post.result==Outcome::Declined?"Request declined":Post.result==Outcome::Unanswered?"No answer":
        Post.result==Outcome::Late?"Too late":Dispatch?"Reinforcements on foot":
        Post.result==Outcome::Relieved?"Reinforcements arrived":Post.result==Outcome::Led?"Scouts arrived":
        Contact?"Under fire":Line.phase==ranging::Phase::March?"Patrolling":
        Line.phase==ranging::Phase::Return?"Returning home":"Regrouping";
    if(!bRangerView) {
        const float Y=State.onWatch?142.f:198.f;
        Box(1142,Y,424,Waiting?92:62,Ink);Box(1142,Y,5,Waiting?92:62,Waiting?Gold:Sea);
        Text(1163,Y+6,389,"F7    SAWYER    /    "+Place,17,Waiting?Gold:Sea,true);
        Text(1163,Y+31,389,Report+(Contact?"     "+Remaining:""),17,Paper);
        if(State.homeReady()) {
            const float Base=Y+(Waiting?98.f:68.f);
            const bool Calling=State.sickroom.phase==aftercare::Phase::Request;
            const std::string Note=State.needsAid()?"Patrol needs aid":Calling?Name(State.sickroom.patient)+"     "+Time(State.sickroom.remaining):
                State.depotChests()?N(State.depotChests())+" intact at depot":State.clinicBuilt?"Hospital ready":"Household";
            Box(1142,Base,424,39,Ink);Box(1142,Base,5,39,Calling?Gold:Sea);
            Text(1163,Base+8,386,"F8    CARE    /    "+Note,16,Calling?Gold:Sea,true);
        }
        if(Waiting)Text(1163,Y+57,389,"F7    Hear "+Name(Post.rider)+" at the depot",16,Gold,true);
        Desk->ShowRider(std::move(Page));
        return;
    }
    Desk->ShowRider({});
    Box(38,32,490,109,Ink);Box(38,32,5,109,Gold);
    Text(61,45,445,"DANIEL SAWYER     /     PATROL  "+N(Line.sortie),15,Gold,true);
    Text(60,70,456,Place+"     "+Report,Place.size()+Report.size()>28?19:23,Paper,true);
    int Rounds=0;
    for(const auto& Force:State.forces)if(Force.leader==8)Rounds=Force.stores.ammunition;
    Text(61,107,460,N(int(Line.ids.size()))+" on patrol     "+N(Rounds)+" rounds     "+
        (Contact?N(skirmish::left(Line.fight))+" British standing":N(Line.wounds)+" wounds"),16,Sea);
    Box(1170,32,392,71,Ink);
    Text(1191,43,359,State.paused?"PAUSED     /     Space to resume":State.slow?"SLOW     /     T for normal speed":"Space   Pause       T   Slow time",18,Gold,true);
    Text(1191,73,347,"F7   Return     Arrows   Orbit     Wheel   Zoom",15,Paper);
    if(Contact) {
        Box(625,32,350,58,Ink);
        Text(645,46,315,"HOLD THE LINE      /      "+Remaining,21,Limit<=Travel?Red:Paper,true);
        Box(625,86,350.f*Limit/ranging::Last,4,Limit<=Travel?Red:Gold);
    }
    const int Speaker=InSaddle?Post.rider:8;
    const float Top=Waiting?649.f:738.f;
    Box(148,Top,1304,873-Top,Ink);Box(148,Top,1304,3,Gold);
    if(Speaker>0 && Speaker<=24)Page.items.push_back({{168,Top+20,96,96},Paper,{},0,false,Speaker});
    const std::string Voice=Name(Speaker);
    Text(286,Top+17,802,Voice+"     /     "+(InSaddle?"Mounted messenger":"Independent command"),19,Gold,true);
    if(InSaddle)Text(1100,Top+19,330,bStayWithSawyer?"C    Follow the rider":"C    Follow Sawyer",17,Sea,true);
    if(Waiting) {
        const auto Men=relief::reserves(State,State.party);
        const auto Issue=relief::problem(State,State.party);
        const std::string Hurt=Line.hurt?Name(Line.hurt)+" was hit. ":"They have us pinned. ";
        Text(286,Top+52,1140,Hurt+"Sawyer needs two men and cartridges at "+Place+".",21,Paper,true);
        Text(286,Top+91,1140,Issue.empty()?Name(Men[0])+" and "+Name(Men[1])+" will join Sawyer permanently.   4 food  /  24 rounds   /   "+Time(Travel)+" on foot":Issue,17,Issue.empty()?Paper:Red);
        const bool Late=Travel>=Limit;
        Text(286,Top+122,1140,Late?"They will arrive too late to save the line. The supplies can still reach the survivors.":
            "Send help within "+N((Limit-Travel-1)/Hz)+"s to reach the fight. Or take your own scouts and join him.",17,Late?Red:Sea,true);
        Box(166,Top+165,440,43,Issue.empty()?Pine:0x442f29);
        Text(185,Top+174,405,Issue.empty()?"1    Send both men and supplies":"1    Reinforcements unavailable",18,Issue.empty()?Gold:Red,true);
        Box(616,Top+165,411,43,Pine);
        Text(637,Top+174,380,"2    Lead the scouts yourself",18,Paper,true);
        Box(1037,Top+165,397,43,Pine);
        Text(1059,Top+174,356,"3    Decline the request",18,Paper,true);
    } else {
        const auto Say=Phase==StageOfRide::Riding?"I'm riding to Alder Brook for men and cartridges.":
            Dispatch?Name(Post.guards[0])+" and "+Name(Post.guards[1])+" are with me. We're headed for "+Place+".":
            Phase==StageOfRide::Returning?"We're heading back to the depot. The firing has stopped.":State.rangerWord();
        Text(286,Top+51,1140,Say,20,Paper,true);
        const auto Note=InSaddle && relief::moving(Post)?"On the road     /     "+Time(Travel)+" to arrival":
            Contact?"Our hits   "+N(Line.kills)+"        Your hits   "+N(Line.helped)+"        Wounds   "+N(Line.wounds):
            "F7 returns to your command. Sawyer chooses his own route and fights while you are away.";
        Text(286,Top+92,1140,Note,17,Sea);
    }
    if(RangerNoteUntil>State.ticks) {
        Box(148,Top-54,1304,43,Pine);Text(174,Top-45,1250,RangerNote,18,Paper,true);
    }
    Desk->ShowWatch(std::move(Page));
}
