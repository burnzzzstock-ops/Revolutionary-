#include "RevolutionaryMode.h"
#include "Interface/RevolutionaryDeskWidget.h"

void ARevolutionaryController::RaidHud()
{
    using namespace rev;
    constexpr unsigned Pine=0x142921,Deep=0x0e1e1d,Ink=0xf5eed9,Paper=0xece1c4;
    constexpr unsigned Gold=0xe8ba70,Soft=0xbaccc2,Teal=0x88d6b2,Red=0xff9473;
    desk::Frame Sheet;
    auto Box=[&](float X,float Y,float W,float H,unsigned Color) {
        Sheet.items.push_back({{X,Y,W,H},Color,{},0,false});
    };
    auto Line=[&](float X,float Y,float W,const std::string& Text,int Size,unsigned Color,bool Bold=false) {
        if(!Text.empty())Sheet.items.push_back({{X,Y,W,float(Size+12)},Color,Text,Size,Bold});
    };
    auto Face=[&](int Id,float X,float Y,float Width) {
        if(Id>=1 && Id<=24)Sheet.items.push_back({{X,Y,Width,Width},Ink,{},0,false,Id});
        else {
            Box(X,Y,Width,Width,Deep);
            Line(X+5,Y+5,Width-5,"#"+std::to_string(Id),15,Gold,true);
        }
    };
    const auto N=[](int Amount){return std::to_string(Amount);};
    if(bSelectParty) {
        Box(182,54,1236,793,Deep);Box(182,54,1236,5,Gold);
        Line(230,91,520,"ALDER BROOK     /     SCOUTING ROLL",18,Gold,true);
        Line(228,129,630,"Birch Road",47,Ink,true);
        Box(231,196,548,53,bWestTrail?Pine:0x355847);
        Box(811,196,548,53,bWestTrail?0x355847:Pine);
        Box(bWestTrail?811:231,196,4,53,Gold);
        Line(246,203,516,"1    Birch Bend",17,bWestTrail?Soft:Gold,true);
        Line(246,226,516,"Short walk. Long sight line. Less time to stop the team.",14,Ink);
        Line(827,203,516,"2    West Hollow",17,bWestTrail?Gold:Soft,true);
        Line(827,226,516,"Longer walk. Hide quickly. More time to stop the team.",14,Ink);
        Line(232,264,525,N(int(Muster.ids.size()))+" / 8   ON THE ROAD",17,Teal,true);
        for(int Index=0;Index<8;++Index) {
            const float X=232.f+float(Index/4)*273.f,Y=305.f+(Index%4)*88.f;
            const auto* Person=Index<int(Muster.ids.size())?State.find(Muster.ids[Index]):nullptr;
            Box(X,Y,261,75,Person && Person->id==PickScout?0x355847:Pine);
            if(Person) {
                Face(Person->id,X+6,Y+6,63);
                Line(X+80,Y+12,175,Person->name,17,Ink,true);
                Line(X+80,Y+42,175,Index==0?"Lieutenant":Index==1?"Sergeant":Person->trade,16,Soft);
            } else Line(X+16,Y+25,225,Index<6?"Scout needed":"Optional place",17,Soft);
        }
        const auto* Scout=State.find(PickScout);
        Box(818,266,541,383,Paper);
        if(Scout) {
            const bool Chosen=scouting::contains(Muster,PickScout);
            Face(Scout->id,844,293,130);
            Line(998,302,340,Scout->name,24,Deep,true);
            Line(998,347,333,Scout->trait+"   /   "+Scout->trade,17,Pine,true);
            Line(998,387,328,N(Scout->health)+" health     "+N(Scout->loyalty)+" loyalty",17,Pine);
            const auto Quote=scouting::detail::voice(*Scout,false,State.scouts.choice);
            size_t At=0;
            for(int Row=0;Row<3 && At<Quote.size();++Row) {
                size_t Stop=std::min(Quote.size(),At+43);
                if(Stop<Quote.size()) {
                    const auto Split=Quote.rfind(' ',Stop);
                    if(Split!=std::string::npos && Split>At)Stop=Split;
                }
                Line(849,448.f+Row*27.f,478,Quote.substr(At,Stop-At),19,Deep);
                At=Stop+1;
            }
            Box(848,562,478,57,0x284d40);
            Line(867,577,437,Chosen?"E    Leave with the home company":"E    Ask to come along",20,Ink,true);
        }
        if(State.plundered) {
            const bool Independent=State.find(8) && State.find(8)->force==8;
            const auto Warning="Next patrol   "+N(hunt::strength(State.plundered+1))+" hunters after the loot.";
            Line(232,655,1115,Independent?"Sawyer's company is on the road.    "+Warning:Warning,16,Red,true);
        }
        Line(232,680,1115,State.message,18,Gold,true);
        Line(232,718,1110,"Pack    "+N(State.pack.food)+" food   /   Departure costs "+N(State.scoutCost())+
            (State.loot.lodge?" food thanks to the lodge.":" food.   A captured wagon can pay for a scouts' lodge."),18,Ink);
        Box(228,771,1127,1,0x527363);
        Line(232,792,1109,"Left / Right    Browse             E    Change roll             Enter    Set out with 6 to 8             Esc    Return",19,Teal,true);
        Desk->ShowWatch(std::move(Sheet));return;
    }
    const auto& Op=State.op;
    const auto& Fight=State.fieldFight();
    const bool Stand=State.counterattack.active(),Choosing=State.cacheWindow>0;
    const bool Chase=State.pursuit.active(),Aid=State.aiding(),Contact=Chase || Aid || Stand;
    const auto& Friends=State.detachment;
    const auto& Crew=State.party;
    const auto* Officer=State.find(State.officer);
    const auto Here=State.scoutPosition();
    const bool Captured=Op.captured(),Combat=Op.active(),Hidden=Crew.hidden;
    const bool Loaded=spoils::loaded(State.loot);
    const bool Home=inventory::nearby(Here,Depot,3.);
    const int Hands=State.scoutsHere(Op.wagon,10.);
    const auto Distance=[&](Point Target){return N(int(std::ceil(march::distance(Here,Target))))+" m";};
    int32 W=0,H=0;GetViewportSize(W,H);
    const desk::Fit Fit{float(W),float(H)};
    const auto Project=[&](Point Pos,double Lift,float& X,float& Y) {
        FVector2D Screen;
        if(Fit.scale<=0 || !ProjectWorldLocationToScreen(FVector(Pos.x,Pos.y,Lift)*100.,Screen))return false;
        X=(float(Screen.X)-Fit.left)/Fit.scale;Y=(float(Screen.Y)-Fit.top)/Fit.scale;
        return X>33 && X<1567 && Y>142 && Y<721;
    };
    bool Targeted=false;
    if(Combat || Contact)for(const auto& Guard:Fight.enemies)if(Guard.alive()) {
        if(!Aid && Guard.target==State.officer && Guard.windup)Targeted=true;
        float X=0,Y=0;
        if(!Project(Guard.pos,2.1,X,Y))continue;
        const float Size=Guard.windup?28.f:13.f;
        Box(X-Size*.5f-1,Y-1,Size+2,6,Deep);Box(X-Size*.5f,Y,Size,4,Guard.windup?Gold:Red);
    }
    if(sawyer::visible(Friends))for(int Id:Friends.ids) {
        float X=0,Y=0;
        const auto At=sawyer::position(Friends,Id);
        if(!Project(At,2.14,X,Y))continue;
        if(Id==8 || Id==Friends.hurt) {
            const auto Text=Id==8?"Sawyer   "+Distance(At):State.find(Id)->name;
            Box(X-78,Y-25,156,22,Deep);
            Line(X-71,Y-23,147,Text,14,Id==8?Teal:Gold,true);
        } else Box(X-5,Y,10,4,Teal);
    }
    const bool AtDrop=Captured && inventory::nearby(Here,Op.wagon);
    const bool Seeking=!State.reliefTrip && Op.phase==ambush::Phase::Idle;
    const bool Returning=State.reliefTrip || Loaded || Op.phase==ambush::Phase::Escaped || Op.phase==ambush::Phase::Defeated;
    const bool EnRoute=Seeking || (Combat && !Op.revealed && !Hidden && State.leg>0 && State.leg<=4);
    const bool Drill=Combat && ambush::drilled(Op,State,Crew);
    const Point Goal=Returning?Depot:EnRoute?State.lookout():Op.wagon;
    const std::string Name=Returning?"Depot":EnRoute?(State.westTrail?"West Hollow":"Birch Bend"):"Wagon";
    float LabelX=0,LabelY=0;
    if(!Contact && !Choosing && Project(Goal,3.3,LabelX,LabelY)) {
        LabelX=FMath::Clamp(LabelX,114.f,1486.f);
        Box(LabelX-91,LabelY-20,182,27,Deep);
        Line(LabelX-79,LabelY-16,165,Name+"   "+Distance(Goal),15,Gold,true);
    }
    if(!bScoutMap && Officer && (!Returning || Contact)) {
        const bool Mark=(Combat || Contact) && skirmish::sight(Fight,Here,WatchAim(),Pitch);
        const auto Tint=Mark?Red:Ink;
        Box(798,448,4,4,Tint);
        for(int Side:{-1,1}) {
            Box(796+Side*11,449,8,2,Tint);Box(799,446+Side*11,2,8,Tint);
        }
        if(Fight.hitFlash)Line(780,478,80,"HIT",20,Gold,true);
        if(Fight.reload) {
            Box(738,518,124,6,Pine);
            Box(738,518,124.f*(1.f-float(Fight.reload)/skirmish::Reload),6,Teal);
        }
    }
    if(Targeted) {
        Box(648,163,304,44,0x7d3223);Line(671,174,268,"Sidestep! They have a bead.",18,Ink,true);
    }
    if((Combat || Chase || Stand) && Fight.hurtFlash){Box(0,0,9,900,0xa74b30);Box(1591,0,9,900,0xa74b30);}
    Box(25,24,390,93,Pine);Box(25,24,4,93,Gold);
    if(Officer) {
        Face(Officer->id,42,36,67);
        Line(125,39,279,Officer->name,21,Ink,true);
        Line(125,76,283,N(Officer->health)+" health    "+N(Officer->issuedAmmo)+" rounds"+
            (ambush::cover(Here)?"    COVER":""),16,Teal,true);
    } else Line(48,52,350,"Wounded officers   /   Retreat",18,Red,true);
    Box(445,24,710,93,Deep);
    const std::string StageName=State.paused?"PAUSED   /   Space to continue":
        Stand?"HOLD THE CLEARING    /    British counterattack":
        Choosing?"THE CLEARING    /    Sawyer is pulling back":
        Chase?State.pursuit.lost?"LOSING THEM    /    Hold fire":"PURSUIT    /    The British are on your trail":
        State.onRangerLine()?"GUNFIRE    /    Sawyer on patrol":Aid?"GUNFIRE    /    Sawyer at the fork":EnRoute?(State.westTrail?"WEST HOLLOW    /    Amber markers":"BIRCH BEND    /    North trail"):
        Captured?Loaded?"THE RETURN    /    Bring the cargo home":"WAGON CAPTURED    /    Gather the scouts":
        Combat?Op.revealed?"THE ESCORT IS ALERTED":Drill?"IN RANGE    /    Surprise volley ready":Hidden?"HIDDEN    /    Wait for the wagon":"KEEP OUT OF SIGHT":"RETURN TO ALDER BROOK";
    Line(469,38,661,StageName+(State.slow?"     1/4 speed":""),20,Chase || Stand || (Combat && Op.revealed)?Red:Gold,true);
    std::string Detail=Name+"   "+Distance(Goal)+"     /     ";
    if(Contact) {
        const auto* Nearest=State.roadTarget();
        Detail=Nearest?"Nearest   "+Distance(Nearest->pos)+"     /     ":"";
    }
    if(Contact || (Combat && !EnRoute))Detail+=N(skirmish::left(Fight))+
        (Chase?" hunters    ":(Stand || Aid)?" British    ":" guards    ")+(Fight.loaded?"Musket ready":Fight.reload?"Loading":"R to reload")+
        "     "+(Fight.volleyReload?"Volley in "+N((Fight.volleyReload+19)/20)+"s":"V volley ready");
    else if(Choosing)Detail="Intact British stores can fund a field hospital.";
    else if(State.chests)Detail+=N(State.chests)+(State.chests==1?" chest":" chests")+" aboard   /   F to head home";
    else if(Loaded)Detail=spoils::status(State.loot,Hands);
    else if(Captured)Detail+=N(Hands)+" hands nearby. Four needed for the entire cart.";
    else Detail+="F follows the trail. WASD takes over.";
    Line(469,77,669,Detail,17,Ink);
    Box(1185,24,390,93,Pine);
    Line(1203,35,345,N(int(Crew.ids.size()))+" SCOUTS    /    "+(Hidden?"Holding position":"Following"),15,Soft,true);
    int Index=0;
    for(int Id:Crew.ids)if(const auto* Scout=State.find(Id)) {
        const float X=1203+44.f*Index++;
        Face(Id,X,60,38);Box(X,100,38,5,Deep);
        Box(X,100,38.f*Scout->health/100.f,5,Scout->health<40?Red:Teal);
        if(bScoutMap || Id==WatchSpeaker) {
            float SX=0,SY=0;
            if(Project(Scout->pos,2.1,SX,SY) && (bScoutMap || (State.ticks<WatchUntil && Id!=State.officer))) {
                if(Id==WatchSpeaker || Id==State.officer || Scout->health<40) {
                    Box(SX-72,SY-21,144,22,Deep);Line(SX-66,SY-19,135,Scout->name,14,Scout->health<40?Red:Teal,true);
                } else Box(SX-5,SY-5,10,5,Teal);
            }
        }
    }
    std::string Hint;
    if(!Officer)Hint="The scouts are bringing the wounded home.";
    else if(Choosing)Hint="1    Take one chest now.      2    Fight for both.      F    Leave everything and withdraw.";
    else if(Stand)Hint="C    Face nearest     V    Volley within 16 m     R    Reload     F    Abandon the stores";
    else if(State.chests)Hint=Home?"E    Hand over the chests. Then F8 to visit the household and the village stores.":
        "F    Take the scouts home.    E    Deliver at the depot.    F8    Visit the field hospital.";
    else if(Chase)Hint=State.pursuit.lost?"Stay out of sight. Fire only if they find you again.":
        spoils::hauling(State.loot)?"C    Face the pursuit.    V    Fire back.    F    Run the wagon south to the village pickets.":
        "H    Hide beyond 9 m.    V    Turn and fight.    F    Run for the village.";
    else if(State.reliefTrip && Home && !State.leg)Hint="E    Report to the quartermaster once all scouts have returned.";
    else if(State.reliefTrip && State.leg>=12)Hint="Following the rider.    C    Face British.    V    Cover Sawyer.    WASD    Take over.";
    else if(State.reliefTrip && State.leg>0 && State.leg<=8)Hint="Heading home. Wait for everyone at the depot and press E.";
    else if(State.onRangerLine())Hint=State.reliefTrip?
        "V    Cover Sawyer.    C    Face British.    H    Hold here.    Q    Call out.    F    Return home.":
        "V    Cover Sawyer.    C    Face British.    H    Hold here.    Q    Call out.    F    Continue to the wagon.";
    else if(Aid)Hint="V    Cover Sawyer.    C    Face the patrol.    H    Hold here.    Q    Call out.    F    Press on.";
    else if(EnRoute)Hint=State.leg?"Follow the trail to the log pile. Press H as soon as your officer reaches cover.":
        "F    Take the trail to the ambush.    Q    Talk to your people.";
    else if(Home && (Returning || State.leg==0))Hint="E    Report to the quartermaster once the party is here.";
    else if(Captured && AtDrop && !spoils::hauling(State.loot))
        Hint="1   Timber     2   Food     3   Rounds     4   Trade goods     5   Hitch the wagon     F   Head home with a load";
    else if(Returning)Hint="F    Follow the trail home. Bring every scout close to the depot, then press E.";
    else if(Captured)Hint="F    Walk to the wagon. Pick your cargo within three metres.";
    else if(Drill)Hint="V    Give the signal or fire your musket. Both officers are ready. First reload in six seconds.";
    else if(!Op.revealed)Hint=Hidden?"Hold fire. Stay behind the log until the wagon is within 18 metres.":
        "H    Hide the party at a fallen log. Watch the road to the west.";
    else Hint=Fight.volleyReload?"Stay behind the log. R reloads your musket. Fire again before the wagon escapes.":
        "V    Order another volley. Stop the escort before the wagon gets away.";
    if(Combat && Op.revealed) {
        const double Seconds=std::max(0.,(ambush::Exit.x-Op.wagon.x)/2.);
        Box(487,119,626,6,Deep);Box(487,119,float(std::min(1.,Seconds/36.)*626.),6,Seconds<8.?Red:Gold);
        Box(669,125,262,25,Deep);
        Line(691,129,235,"ESCAPE IN   "+N(int(std::ceil(Seconds)))+" s",15,Seconds<8.?Red:Gold,true);
    }
    if(Choosing) {
        Box(324,561,952,164,Deep);Box(324,561,5,164,Gold);
        Line(352,580,750,"BRITISH STORES    /    Two chests left behind",23,Ink,true);
        Line(1125,582,128,N((State.cacheWindow+Hz-1)/Hz)+" sec",20,Gold,true);
        Box(353,626,431,76,0x21453c);Box(802,626,445,76,0x4d3129);
        Line(373,636,389,"1     Take one and go",20,Teal,true);
        Line(373,669,389,"Enough to raise a field hospital",16,Ink);
        Line(822,636,410,"2     Hold for both",20,Gold,true);
        Line(822,669,410,"Five redcoats coming from two sides",16,Ink);
        Box(329,721,947.f*State.cacheWindow/(20*Hz),4,Gold);
    } else if(Stand) {
        const auto& Action=State.counterattack;
        int West=0,East=0;
        for(const auto& Enemy:Fight.enemies)if(Enemy.alive()) {
            if(Enemy.pos.x<Action.centre.x)++West;else ++East;
        }
        const bool Safe=counter::cover(Action,Here);
        Box(25,127,390,104,Deep);Box(25,127,4,104,Safe?Teal:Red);
        Line(44,140,356,"WEST   "+N(West)+"     /     EAST   "+N(East)+"        "+N((counter::remaining(Action)+Hz-1)/Hz)+" s",18,Gold,true);
        Line(44,170,356,Safe?"In cover at the stores":"Exposed! Get back to the stores.",16,Safe?Teal:Red,true);
        Line(44,198,356,Action.alliedHits?"Sawyer covered our flank.":"Fire close for a stronger volley.",16,Ink);
        Box(29,228,386.f*counter::remaining(Action)/counter::Last,3,Gold);
    } else if(Chase) {
        Box(25,127,390,76,Deep);Box(25,127,4,76,Red);
        const auto DistanceToSafety=N(int(std::ceil(std::max(0.,-10.-Here.y))))+" m south to the pickets";
        Line(43,138,360,"RAID "+N(State.plundered)+"    /    "+DistanceToSafety,16,Gold,true);
        const std::string Trail=State.pursuit.lost?
            "Lose the trail in "+N((hunt::ShakeTicks-State.pursuit.lost+Hz-1)/Hz)+" s":
            spoils::hauling(State.loot)?"Wheel ruts give you away":"Packs only. You can hide.";
        Line(43,168,360,Trail,16,Ink);
    } else if(sawyer::visible(Friends)) {
        Box(25,127,390,93,Deep);Box(25,127,4,93,Teal);Face(8,42,140,64);
        const std::string Result=Friends.fight.active()?sawyer::preparing(Friends)?"Taking aim":"Engaged":
            Friends.fight.outcome==skirmish::Outcome::Held?"Road held":"Withdrawing";
        Line(122,142,281,"SAWYER    /    "+Result,16,Teal,true);
        Line(122,172,280,"Their hits "+N(Friends.kills)+"    Your hits "+N(Friends.helped),16,Ink);
    }
    Box(120,750,1360,72,Pine);Box(120,750,4,72,Gold);
    const bool Talking=!Choosing && !Stand && State.ticks<WatchUntil && !WatchLine.empty() && (!Contact || WatchSpeaker==8);
    const bool Dispatch=Aid && !Talking && !(State.onRangerLine()?State.rangingPatrol.helped:Friends.helped);
    const bool Shown=Talking && WatchSpeaker>0;
    if(Shown)Face(WatchSpeaker,135,757,57);
    Line(Shown?207:144,757,1249,Hint,18,Gold,true);
    Line(Shown?207:144,787,1249,Talking?WatchLine:Dispatch?"Sawyer    "+State.sawyerWord():State.message,17,Ink);
    Box(0,842,1600,58,Deep);
    Line(28,860,1150,bScoutMap?"Right-click   Move      V   Volley      F   Trail      H   Hide      Q   Talk      Tab   Officer      Z / X   Switch":
        "F   Trail     H   Hide     Q   Talk     RMB   Aim     LMB   Fire     R   Reload     V   Volley     Tab   Map     Z / X   Officer",16,Ink,true);
    Line(1155,860,430,"Space   Pause      T   Slow      F5 / F9   Save / Load",16,Soft);
    Desk->ShowWatch(std::move(Sheet));
}
