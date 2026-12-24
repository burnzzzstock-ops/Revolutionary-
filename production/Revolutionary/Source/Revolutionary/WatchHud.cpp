#include "RevolutionaryMode.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"

// A single sight line drives the reticle, the officer's shot and each world label.
// Compass positions use this frame's camera even during a paused order.
void ARevolutionaryController::WatchHud()
{
    if(State.party.active || bSelectParty) { RaidHud();return; }
    using namespace rev;
    using namespace rev::desk;
    constexpr unsigned Pine=0x142824,Deep=0x0e1c1c,Ink=0xf5efdb,Gold=0xf3c779;
    constexpr unsigned Teal=0x9ae8cc,Soft=0xbfcec1,Red=0xff936c;
    const auto& Fight=State.patrol;
    const auto* Officer=State.find(State.officer);
    const auto Here=Officer?Officer->pos:State.band;
    const bool Battle=Fight.active();
    const bool Held=Fight.outcome==skirmish::Outcome::Held;
    const bool Done=Held || Fight.outcome==skirmish::Outcome::Breached;
    Frame Page;
    const auto Box=[&](float X,float Y,float W,float H,unsigned Color) {
        Page.items.push_back({{X,Y,W,H},Color,{},0,false});
    };
    const auto Line=[&](float X,float Y,float W,const std::string& Text,int Size,unsigned Color,bool Bold=false) {
        if(Text.empty())return;
        Page.items.push_back({{X,Y,W,float(Size+11)},Color,Text,Size,Bold});
    };
    const auto N=[](int Value){return std::to_string(Value);};
    const auto Seconds=[&](int Value){return N((Value+Hz-1)/Hz)+"s";};
    const auto Portrait=[&](int Id,float X,float Y,float Size) {
        if(Id>0 && Id<=24)Page.items.push_back({{X,Y,Size,Size},Ink,{},0,false,Id});
    };
    int32 ScreenW=0,ScreenH=0;
    GetViewportSize(ScreenW,ScreenH);
    const Fit CanvasFit{float(ScreenW),float(ScreenH)};
    const auto Locate=[&](Point Where,double Lift,float& X,float& Y) {
        FVector2D XY;
        if(CanvasFit.scale<=0 || !ProjectWorldLocationToScreen(
            FVector(Where.x,Where.y,Lift+ridge::height(Where))*100.,XY))return false;
        X=(float(XY.X)-CanvasFit.left)/CanvasFit.scale;
        Y=(float(XY.Y)-CanvasFit.top)/CanvasFit.scale;
        return X>24 && X<1576 && Y>117 && Y<740;
    };
    if(Battle) {
        int32 TargetClock=0;
        for(const auto& Foe:Fight.enemies)if(Foe.alive()) {
            if(Foe.windup && Officer && Foe.target==Officer->id &&
               (!TargetClock || Foe.windup<TargetClock))TargetClock=Foe.windup;
            float X=0,Y=0;
            if(!Locate(Foe.pos,2.12,X,Y))continue;
            const bool Warn=Foe.windup>0;
            const float Span=Warn?26.f:12.f;
            Box(X-Span*.5f-1,Y-1,Span+2,6,0x602b21);
            Box(X-Span*.5f,Y,Span,4,Warn?0xffbc4e:0xf27657);
            if(Warn)Box(X-Span*.5f,Y,Span*Foe.windup/(frontier::lookout(State.works)?45.f:30.f),4,0xff4329);
        }
        if(TargetClock) {
            Box(649,142,302,43,0x66251e);
            Line(672,151,265,"IN THEIR SIGHTS   /   Sidestep",18,Ink,true);
            Box(649,182,302.f*TargetClock/(frontier::lookout(State.works)?45.f:30.f),3,Gold);
        }
        if(Fight.hurtFlash) {
            const float W=3+Fight.hurtFlash*1.5f;
            Box(0,0,W,900,0x922b1a);Box(1600-W,0,W,900,0x922b1a);
        }
    }
    if(!Battle && !State.scouts.ending && !bSurveyWatch) {
        const int Goal=trail::detail::next(State.scouts);
        if(Goal>=0 && Goal<4 && (Goal!=3 || Done)) {
            const auto& Stop=trail::Sites[Goal];
            float X=0,Y=0;
            const double DX=Stop.pos.x-Here.x,DY=Stop.pos.y-Here.y;
            const int Meters=int(std::round(std::hypot(DX,DY)));
            const std::string Label=std::string(Stop.name)+"   "+N(Meters)+" m";
            if(Locate(Stop.pos,2.2,X,Y)) {
                X=FMath::Clamp(X,122.f,1478.f);
                Box(X-101,Y-29,202,28,Pine);Box(X-2,Y,4,12,Gold);
                Line(X-91,Y-25,187,Label,15,Gold,true);
            } else if(Officer) {
                const auto Turn=FRotator::NormalizeAxis(FMath::RadiansToDegrees(std::atan2(DY,DX))-Yaw);
                const float Start=Turn<0?30.f:1336.f;
                Box(Start,257,234,36,Pine);
                Line(Start+12,264,215,Turn<0?"<   "+Label:Label+"   >",17,Gold,true);
            }
        }
    }
    if(!Officer || State.scouts.guide) {
        const auto* Friend=State.find(State.scouts.guide);
        float X=0,Y=0;
        if(Friend && Friend!=Officer && company::personal(*Friend) && Locate(Friend->pos,2.08,X,Y)) {
            Box(X-78,Y-21,156,25,Pine);
            Line(X-70,Y-18,144,Friend->name,15,Teal,true);
        }
    }
    if(Officer) {
        const bool Mark=Battle && skirmish::sight(Fight,Here,WatchAim(),Pitch);
        const auto Color=Mark?0xff924f:Ink;
        const float Radius=bWatchAim?5.f:9.f;
        for(float Dir:{-1.f,1.f}) {
            Box(799+Dir*(Radius+3)-4,448,10,4,Deep);Box(799+Dir*(Radius+3)-3,449,8,2,Color);
            Box(798,445+Dir*(Radius+3),4,10,Deep);Box(799,446+Dir*(Radius+3),2,8,Color);
        }
        if(Mark)Box(798,448,4,4,Color);
        if(Battle && Fight.hitFlash)Line(762,482,88,"HIT",22,Gold,true);
        if(Battle && Fight.reload) {
            Box(733,524,134,6,Deep);
            Box(733,524,134.f*(1.f-float(Fight.reload)/skirmish::Reload),6,Teal);
        }
    }
    // Quiet side panels leave the road and approaching ranks unobstructed.
    Box(26,24,388,88,Pine);Box(26,24,4,88,Gold);
    if(Officer)Portrait(Officer->id,41,35,64);
    const float StartX=Officer?119.f:44.f;
    Line(StartX,36,282,Officer?Officer->name:"THE LONG WATCH",22,Ink,true);
    const bool Cover=frontier::cover(State.works,Here);
    Line(StartX,70,290,(Officer?N(Officer->health)+" health    "+N(Officer->issuedAmmo)+" rounds":
        N(State.count())+" Patriots    "+N(State.pack.ammunition)+" rounds")+(Cover?"    COVER":""),16,Cover?Teal:Soft,true);
    Box(1168,24,406,88,Pine);Box(1570,24,4,88,Battle?Red:Gold);
    if(Battle) {
        Line(1187,35,375,"PATROL  "+N(Fight.round)+"     /     "+N(skirmish::left(Fight))+" approaching",21,Ink,true);
        Line(1188,70,365,N(Fight.breaches)+" / 3 through    "+N(Fight.hits)+" hits    "+N(Fight.losses)+" down",17,Red,true);
    } else {
        Line(1187,36,371,N(State.town.timber)+" timber    "+N(State.town.funds)+" funds    "+N(State.support)+" support",17,Ink,true);
        Line(1187,69,365,frontier::status(State.works,State),16,Teal,true);
    }
    Box(471,24,658,65,Deep);
    if(State.paused)Line(515,43,585,"PAUSED    /    Give orders or press Space to resume",20,Gold,true);
    else if(Battle) {
        Line(491,34,607,(Fight.loaded?std::string("MUSKET   Ready"):Fight.reload?"LOADING   "+Seconds(Fight.reload):"R   Reload")+
            "       /       "+(Fight.volleyReload?"Volley in "+Seconds(Fight.volleyReload):"V   Company volley")+
            (State.slow?"     SLOW":""),19,Gold,true);
        Line(491,61,612,"Hold the west bank. Close volleys within 22 m hit twice as hard.",16,Ink);
    } else {
        Line(491,33,617,bSurveyWatch?frontier::label(WatchPlan.kind):Done?(Held?"CROSSING HELD    /    +12 funds, +4 support":"PATROL BROKE THROUGH    /    -6 support"):
            "THE LONG WATCH    /    Alder Brook, May 1775",19,Gold,true);
        Line(491,60,625,bSurveyWatch?frontier::details(WatchPlan.kind):Done?"Visit the bell or press G for another patrol. Your wounds carry over.":
            "Scout the blue markers, prepare the west bank or press G to fight.",15,Ink);
    }
    const int Visitor=State.loot.delivered && !Battle && !bSurveyWatch &&
        !Officer?homefront::speaker(State,State.sorties):0;
    if(Visitor) {
        Box(150,605,1300,125,Deep);
        Box(150,605,4,125,Teal);
        if(Visitor<=24)Portrait(Visitor,172,621,92);
        Line(284,619,1134,"AT THE DEPOT     /     A word before we part",16,Teal,true);
        Line(284,648,1134,homefront::request(State,State.sorties),20,Ink,true);
        Line(284,688,1134,homefront::options(State,State.sorties),18,Gold,true);
    }
    if(!bSurveyWatch && State.sawyerReady()) {
        if(bReviewSawyer) {
            Box(294,258,1012,331,Deep);Box(294,258,1012,4,Gold);
            Portrait(8,327,293,102);
            Line(455,293,812,"AN INDEPENDENT COMMAND",17,Gold,true);
            Line(455,325,812,"Daniel Sawyer",29,Ink,true);
            Line(455,368,812,"You trusted me with their bread. Trust me with their road.",19,Ink);
            std::string Names;
            for(int Id:company::preview(State,8).ids)if(Id!=8) {
                if(!Names.empty())Names+=", ";
                Names+=State.find(Id)->name;
            }
            Line(329,414,950,Names,16,Soft);
            Line(329,457,950,"These seven leave your control. They take their cartridges, 28 food, 42 rounds and 57 funds.",17,Ink,true);
            Line(329,525,950,"Enter    Sign the commission                     Esc    Keep Daniel with you",20,Teal,true);
        } else {
            Box(299,668,1002,57,Deep);Box(299,668,4,57,Gold);
            Line(325,684,950,"M    Daniel Sawyer asks to raise his own company. Review the seven volunteers.",18,Teal,true);
        }
    }
    const bool Speaking=WatchUntil>State.ticks && !WatchLine.empty() && !bSurveyWatch;
    const bool Home=State.loot.delivered && !State.loot.lodge && economy::affordable(spoils::delivered(State.loot),spoils::LodgeCost) && !Battle && !bSurveyWatch;
    const std::string Prompt=Home?"L   Build a scouts' lodge with 18 timber and 10 funds from the haul.     B   Lead another outing.":bSurveyWatch?frontier::problem(State.works,State,WatchPlan):
        Officer?trail::hint(State.scouts,State,State.watchPhase()):"Right-click to order the company. C rallies them at the bank. Tab takes the field.";
    Box(150,748,1300,78,Pine);Box(150,748,4,78,Speaking?Teal:Gold);
    const bool Face=Speaking && WatchSpeaker>0 && WatchSpeaker<=24;
    if(Face)Portrait(WatchSpeaker,163,756,62);
    const float Left=Face?240.f:174.f;
    Line(Left,758,1424-Left,Prompt.empty()?"Site clear. Click or press Enter to commit.":Prompt,19,Gold,true);
    Line(Left,790,1424-Left,Speaking?WatchLine:bSurveyWatch?"Move the mouse to choose a site. Press R to rotate. Esc cancels.":State.message,17,Ink);
    Box(0,842,1600,58,Deep);
    const std::string Keys=bSurveyWatch?"1   Rails      2   Lookout      3   Cartridge shop      R   Rotate      Enter   Place      Esc   Cancel":
        Battle?(Officer?"LMB   Fire      RMB   Aim      R   Reload      V   Volley      E   Help      Tab   Command":"Right-click   Move      V   Volley      Z / X   Officers      Tab   Enter ranks"):
        "B   Scout      E   Inspect     Q   Talk     1 / 2 / 3   Build     G   Fight     Tab   View     F6   Village";
    Line(32,859,1012,Keys,18,Ink,true);
    Line(1050,860,536,"WASD   Move     Space   Pause     T   Slow     F5 / F9   Save / Load",16,Soft);
    Desk->ShowWatch(std::move(Page));
}
