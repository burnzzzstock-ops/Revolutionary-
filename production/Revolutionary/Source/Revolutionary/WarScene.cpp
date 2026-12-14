#include "RevolutionaryMode.h"
#include "Private/Tests/WarSmoke.h"
#include "Interface/UnrealStorySlots.h"
#include "Interface/RevolutionaryDeskWidget.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"

bool ARevolutionaryController::TestWar()
{
    FString TestId;
    const bool Writing=FParse::Value(FCommandLine::Get(),TEXT("WarSave="),TestId);
    if (!Writing && !FParse::Value(FCommandLine::Get(),TEXT("WarRestore="),TestId)) return false;
    FGuid Parsed;
    bool Ok=FGuid::ParseExact(TestId,EGuidFormats::Digits,Parsed) && Parsed.IsValid();
    if (Ok)
    {
        using namespace rev::disk;
        UnrealStorySlots Slots(FString(TEXT("RevWar_"))+Parsed.ToString(EGuidFormats::Digits)+TEXT("_"));
        StoryJournal<UnrealStorySlots> Journal(Slots);
        auto& UI=Desk->SmokeDesk();
        Ok=Writing?(Slots.read(0).status==Status::Missing && Slots.read(1).status==Status::Missing &&
            rev::desk::writeWar(Journal,State,UI)):rev::desk::readWar(Journal,State,UI);
    }
    UE_LOG(LogTemp,Display,TEXT("REVOLUTIONARY_WAR_%s_%s month=%d outcome=%d food=%d funds=%d"),
        Writing?TEXT("SAVE"):TEXT("RESTORE"),Ok?TEXT("PASS"):TEXT("FAIL"),State.war.month,
        int32(State.war.outcome),State.town.food,State.town.funds);
    FPlatformMisc::RequestExitWithStatus(false,Ok?0:1,TEXT("Council journal"));
    return true;
}

// Two futures from one campaign. Only keyboard events move the book forward.
bool ARevolutionaryController::SetupWar(int32 Index)
{
    auto& UI=Desk->SmokeDesk();
    if (Index==0)
    {
        if (!rev::desk::openWar(State,UI))return false;
    }
    else if (Index==1)
    {
        if (!rev::desk::warFork(State,UI))return false;
        WarChoice=State.save();
        if (WarChoice.empty() || !rev::desk::lastWagon(State,UI))return false;
    }
    else
    {
        if (!State.load(WarChoice))return false;
        UI.reset();
        if (!UI.key(State,"7") || (Index==3 && !rev::desk::lastWagon(State,UI)) ||
            !rev::desk::closeWar(State,UI,Index==3))return false;
    }
    Desk->UpdateDesk(*this,State,false);
    return true;
}

bool ARevolutionaryController::CheckWar(int32 Index)
{
    const auto& C=State.war;
    const bool Ok=Desk->HoldsClock() && Desk->SmokeDesk().page()==rev::desk::StoryDesk::Page::War &&
        State.validWar() && C.month==(Index==0?0:Index==1?20:96) &&
        int32(C.outcome)==(Index<2?0:Index==2?2:1) && C.companies.size()==1 &&
        C.personalIds.size()==18 && C.shipments.size()==size_t(Index==1);
    UE_LOG(LogTemp,Display,TEXT("RV_WAR view=%d tick=%d month=%d outcome=%d control=%d food=%d funds=%d cargo=%d commander=%d ok=%d"),
           Index,State.ticks,C.month,int32(C.outcome),C.regions[0].control,State.town.food,State.town.funds,
           int32(C.shipments.size()),C.companies.empty()?0:C.companies.front().commander,int32(Ok));
    return Ok;
}
