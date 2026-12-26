#include "RevolutionaryMode.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "InputCoreTypes.h"

void ARevolutionaryController::FrameClearing()
{
    bScoutMap=true;bWatchAim=false;
    Focus=rev::ranging::station(State.rangingPatrol);
    Height=18.;Orbit=0.;Obliquity=.75;HomeViewZ=.5;
}

bool ARevolutionaryController::ReadHome()
{
    const auto Key=[this](const FKey& K){return WasInputKeyJustPressed(K);};
    if(!State.homeReady() || bReviewSawyer || bSelectParty || bSurveyWatch || Desk->HoldsClock()) {
        if(bHomeView && !State.onWatch)Desk->UpdateDesk(*this,State,false);
        bHomeView=false;
        return false;
    }
    if(Key(EKeys::F8) || (bHomeView && (Key(EKeys::Escape) || Key(EKeys::Home)))) {
        bHomeView=!bHomeView;
        bWatchAim=bRangerView=false;
        if(!bHomeView && !State.onWatch)Desk->UpdateDesk(*this,State,false);
        return true;
    }
    if(!bHomeView)return false;
    if(Key(EKeys::F7)) {bHomeView=false;return false;}
    if(Key(EKeys::Six)) {State.depotAid();return true;}
    if(Key(EKeys::SpaceBar))State.paused=!State.paused;
    if(Key(EKeys::T))State.slow=!State.slow;
    using Decision=rev::aftercare::Choice;
    if(State.sickroom.phase==rev::aftercare::Phase::Request &&
       (Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three))) {
        const auto Answer=Key(EKeys::One)?Decision::Treat:Key(EKeys::Two)?Decision::Provide:Decision::Conserve;
        rev::aftercare::answer(State.sickroom,State,Answer);
    } else if(Key(EKeys::Four) || Key(EKeys::Five))State.spendChest(Key(EKeys::Four));
    return true;
}

void ARevolutionaryController::HomeCamera()
{
    const auto Site=State.clinicSite();
    // The camera looks past the open side of the canvas shelter. Offset
    // the subject into the right half of the frame beside the family letter.
    const FVector Aim=FVector(Site.x+1.58,Site.y-.25,1.56+rev::ridge::height(Site))*100.;
    const FVector Boom(-185.,-683.,355.);
    ViewCamera->GetCameraComponent()->SetFieldOfView(67.f);
    ViewCamera->SetActorLocationAndRotation(Aim+Boom,(-Boom).Rotation());
}

void ARevolutionaryController::HomeHud()
{
    using namespace rev;
    using Stage=aftercare::Phase;
    using Decision=aftercare::Choice;
    desk::Frame Page;
    constexpr unsigned Ink=0x102126,Pine=0x1c3b3b,Paper=0xf8f0d9,Gold=0xeec17c,Sea=0xa0e0c8,Red=0xffad83;
    const auto Box=[&](float X,float Y,float W,float H,unsigned Dye) {
        Page.items.push_back({{X,Y,W,H},Dye,{},0,false});
    };
    const auto Text=[&](float X,float Y,float Width,const std::string& Words,int Size,unsigned Dye,bool Bold=false) {
        Page.items.push_back({{X,Y,Width,float(Size+11)},Dye,Words,Size,Bold});
    };
    const auto Quote=[&](float Y,const std::string& Words) {
        size_t At=0;
        for(int Row=0;Row<3 && At<Words.size();++Row) {
            size_t Stop=std::min(At+51,Words.size());
            if(Stop<Words.size()) {
                const auto Space=Words.rfind(' ',Stop);
                if(Space!=std::string::npos && Space>At)Stop=Space;
            }
            Text(71,Y+Row*25.f,581,Words.substr(At,Stop-At),18,Paper);
            At=Stop+1;
        }
    };
    const auto N=[](int Value){return std::to_string(Value);};
    const auto Time=[&](int Count){return N((Count+Hz-1)/Hz)+"s";};
    const auto& Visit=State.sickroom;
    const auto* Soldier=State.find(Visit.patient);
    const auto& Stores=State.town;
    Desk->ShowRider({});
    Box(39,34,631,712,Ink);Box(39,34,631,5,Gold);
    Text(70,60,540,"ALDER BROOK     /     SAWYER'S COMPANY",16,Gold,true);
    if(Soldier && Visit.phase!=Stage::Idle) {
        if(Visit.patient<=24)Page.items.push_back({{69,104,91,91},Paper,{},0,false,Visit.patient});
        Text(185,104,453,Soldier->name,28,Paper,true);
        Text(185,148,453,N(Soldier->health)+" health      "+N(Soldier->loyalty)+" loyalty",18,Sea,true);
        Quote(216,aftercare::voice(Visit,State));
        Box(70,305,564,1,0x49635e);
        Text(70,327,574,State.civilianName(Visit.host)+"    /    At home",18,Gold,true);
        Quote(365,aftercare::reply(Visit,State));
        if(Visit.phase==Stage::Request) {
            Text(70,455,561,"FAMILY REQUEST      /      "+Time(Visit.remaining)+" left",16,Gold,true);
            const Decision Options[]={Decision::Treat,Decision::Provide,Decision::Conserve};
            const char* Effect[]={"+30 health    +4 loyalty","+8 health    +3 support","No food or funds spent"};
            for(int J=0;J<3;++J) {
                const float Y=492+J*73.f;
                const auto Why=aftercare::problem(Visit,State,Options[J]);
                Box(68,Y,570,65,Pine);
                Text(84,Y+8,546,N(J+1)+"     "+aftercare::option(Options[J]),18,Paper,true);
                Text(120,Y+35,501,Why.empty()?Effect[J]:Why,15,Why.empty()?Sea:Red);
            }
        } else {
            Text(70,474,571,Visit.phase==Stage::Recovering?"News in "+Time(Visit.remaining):"The household answered",22,Sea,true);
            Text(70,523,569,Visit.choice==Decision::None?"No answer before nightfall":aftercare::option(Visit.choice),18,Paper);
        }
    } else {
        Text(70,132,550,"The village stores",30,Paper,true);
        Quote(206,"No one is waiting for care. Wounded volunteers send word when Sawyer returns from patrol.");
    }
    Box(946,34,615,145,Ink);Box(946,34,5,145,Gold);
    Text(973,54,560,"FIELD HOSPITAL     /     "+std::string(State.clinicBuilt?"OPEN":State.clinicTicks?
        "BUILDING    "+Time(State.clinicTicks):"PROPOSED"),20,Gold,true);
    Text(973,98,566,"Adds 10 health when a household finishes care.",18,Paper);
    Text(973,135,566,N(Stores.food)+" food       "+N(Stores.timber)+" timber       "+N(Stores.funds)+" funds",17,Sea,true);
    if(const int Need=State.depotNeed()) {
        Box(946,455,615,95,Ink);Box(946,455,5,95,Red);
        Text(973,467,555,"SAWYER    /    Patrol grounded",17,Red,true);
        const auto Order=Need<0?"Send "+N(-Need)+" food to the company":
            "Treat "+State.find(Need)->name+"    /    2 food + 4 funds";
        Text(973,505,558,"6    "+Order,19,Paper,true);
    }
    Box(946,563,615,183,Ink);
    Text(973,581,552,"DEPOT     /     "+N(State.depotChests())+" unopened",17,Gold,true);
    Text(973,628,564,State.clinicBuilt?"Field hospital raised":State.clinicTicks?"Hospital under construction":
        "4    Build hospital    /    1 chest + 12 timber",19,State.clinicBuilt?Sea:Paper,true);
    Text(973,671,564,"5    Unpack one chest for the village",19,Paper,true);
    Text(1013,704,526,"16 food     12 timber     48 cartridges     12 funds",16,Sea);
    Box(39,770,1522,96,Ink);Box(39,770,5,96,Sea);
    const bool Returning=State.message.find("F6 returns")==0;
    Text(69,785,1454,Returning?"Choose how to use the captured chests. The village clock runs until you pause.":State.message,19,Paper,true);
    Text(69,829,1451,std::string(State.paused?"PAUSED    Space to resume":State.slow?"Slow motion    Space to pause":"Space   Pause")+
        "           T   Slow           F7   Sawyer           F8   Return           F5 / F9   Save / Load",17,Gold,true);
    Desk->ShowWatch(std::move(Page));
}
