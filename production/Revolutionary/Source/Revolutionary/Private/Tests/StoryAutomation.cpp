#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Interface/UnrealStorySlots.h"
#include "StorySmoke.h"
#include "WarSmoke.h"
#include "ShiftSmoke.h"
#include "HomesteadSmoke.h"
#include "ResidentsSmoke.h"
#include "FareSmoke.h"
#include "BrookSmoke.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryWarTest,"Revolutionary.Campaign.WarCouncil",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRevolutionaryWarTest::RunTest(const FString &)
{
    using namespace rev::disk;
    rev::Story Live,Restored;
    rev::desk::StoryDesk Desk,After;
    UnrealStorySlots Slots(FString(TEXT("RevWar_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT("_"));
    if(Slots.read(0).status!=Status::Missing || Slots.read(1).status!=Status::Missing)return false;
    StoryJournal<UnrealStorySlots> Journal(Slots);
    TestTrue(TEXT("Two real saves on either side of the sixth wagon"),rev::desk::writeWar(Journal,Live,Desk));
    TestTrue(TEXT("Saved choices lead to different winners"),rev::desk::readWar(Journal,Restored,After));
    for(int I=0;I<2;++I)
        if(UGameplayStatics::DoesSaveGameExist(Slots.slot(I),0))
            TestTrue(TEXT("Remove disposable council slot"),UGameplayStatics::DeleteGameInSlot(Slots.slot(I),0));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryResidentsTest,"Revolutionary.Campaign.Residents",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRevolutionaryResidentsTest::RunTest(const FString &)
{
    using namespace rev::disk;
    rev::Story Live,Restored;
    rev::desk::StoryDesk Desk;
    UnrealStorySlots Slots(FString(TEXT("RevResidents_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT("_"));
    if(Slots.read(0).status!=Status::Missing || Slots.read(1).status!=Status::Missing)return false;
    StoryJournal<UnrealStorySlots> Journal(Slots);
    TestTrue(TEXT("A neighbor walks to a shift, then joins the company"),rev::desk::writeResidents(Journal,Live,Desk));
    TestTrue(TEXT("Both futures survive the rotating save"),rev::desk::readResidents(Journal,Restored));
    for(int I=0;I<2;++I)
        if(UGameplayStatics::DoesSaveGameExist(Slots.slot(I),0))
            TestTrue(TEXT("Remove disposable test slot"),UGameplayStatics::DeleteGameInSlot(Slots.slot(I),0));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryHomesteadTest,"Revolutionary.Campaign.Homestead",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRevolutionaryHomesteadTest::RunTest(const FString &)
{
    using namespace rev::disk;
    rev::Story Live,Restored;
    rev::desk::StoryDesk Desk;
    UnrealStorySlots Slots(FString(TEXT("RevHomestead_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT("_"));
    if(Slots.read(0).status!=Status::Missing || Slots.read(1).status!=Status::Missing)return false;
    StoryJournal<UnrealStorySlots> Journal(Slots);
    TestTrue(TEXT("Decline a blocked plot, then pay once and dispatch the crew"),rev::desk::homeSnapshot(Live,Desk));
    TestTrue(TEXT("Save a moving construction crew"),Journal.save(Live)==Result::Saved);
    TestTrue(TEXT("Recover both builders and timber"),Journal.restore(Restored)==Result::Loaded && Live.save()==Restored.save());
    TestTrue(TEXT("Resume and check both phases and the completed house"),
        rev::desk::finishHome(Live) && rev::desk::finishHome(Restored) && Live.save()==Restored.save());
    TestTrue(TEXT("Finished home survives another write"),Journal.save(Live)==Result::Saved &&
        Journal.restore(Restored)==Result::Loaded && Restored.save()==Live.save());
    for(int I=0;I<2;++I)
        if(UGameplayStatics::DoesSaveGameExist(Slots.slot(I),0))
            TestTrue(TEXT("Remove disposable test slot"),UGameplayStatics::DeleteGameInSlot(Slots.slot(I),0));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryBrookTest,"Revolutionary.Campaign.BrookWatch",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRevolutionaryBrookTest::RunTest(const FString &)
{
    using namespace rev::disk;
    for(int Path=0;Path<2;++Path) {
        rev::Story Live,Restored;
        rev::desk::StoryDesk Book;
        UnrealStorySlots Bank(FString(TEXT("RevWatch_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT("_"));
        if(Bank.read(0).status!=Status::Missing || Bank.read(1).status!=Status::Missing)return false;
        StoryJournal<UnrealStorySlots> Ledger(Bank);
        for(int Step=0;Step<(Path?5:4);++Step) {
            const auto Stage=FString::Printf(TEXT("Household %d stage %d"),Path,Step);
            if(!TestTrue(Stage+TEXT(" interaction"),rev::desk::shiftScene(Live,Book,Path!=0,Step,true)))break;
            const auto Written=Ledger.save(Live);
            if(!TestTrue(Stage+FString::Printf(TEXT(" write result %d"),int32(Written)),Written==Result::Saved))break;
            const auto ReadBack=Ledger.restore(Restored);
            if(!TestTrue(Stage+FString::Printf(TEXT(" read result %d"),int32(ReadBack)),ReadBack==Result::Loaded))break;
            if(!TestTrue(Stage+TEXT(" restored bytes"),Live.save()==Restored.save()))break;
            Live=Restored;
        }
        for(int Index=0;Index<2;++Index)
            if(UGameplayStatics::DoesSaveGameExist(Bank.slot(Index),0))
                TestTrue(TEXT("Remove temporary watch slot"),UGameplayStatics::DeleteGameInSlot(Bank.slot(Index),0));
    }
    return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryFamilyBookTest, "Revolutionary.Campaign.SawyerHousehold",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRevolutionaryFamilyBookTest::RunTest(const FString &) {
    for (int Route=0;Route<3;++Route) {
        rev::Story Live;
        rev::desk::StoryDesk Desk;
        for (int View=0;View<4;++View) {
            const bool Ok=Route==2?rev::desk::haulFrame(Live,Desk,View):
                rev::desk::fareFrame(Live,Desk,Route==1,View);
            if(!TestTrue(FString::Printf(TEXT("Route %d, step %d"),Route,View),Ok))return false;
        }
    }
    return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryWorkforceTest, "Revolutionary.Campaign.Workforce",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRevolutionaryWorkforceTest::RunTest(const FString &) {
    using namespace rev::disk;
    rev::Story Live,Restored;
    rev::desk::StoryDesk Desk,Replay;
    UnrealStorySlots Slots(FString(TEXT("RevCrew_")) + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT("_"));
    if(Slots.read(0).status!=Status::Missing || Slots.read(1).status!=Status::Missing) return false;
    StoryJournal<UnrealStorySlots> Journal(Slots);
    TestTrue(TEXT("Roster and work book through the input dispatcher"), rev::desk::shiftSnapshot(Live, Desk));
    TestTrue(TEXT("Persist a moving load, courier and new recruit"), Journal.save(Live)==Result::Saved);
    TestTrue(TEXT("Recover named roster and shift"), Journal.restore(Restored)==Result::Loaded && Restored.save()==Live.save());
    Replay.reset();
    TestTrue(TEXT("Resume and match the live chapter in officer view"),
        rev::desk::completeDelivery(Live,Desk) && rev::desk::completeDelivery(Restored,Replay) &&
        Live.save()==Restored.save() && Restored.workerAt(2,3)==3);
    for(int I=0;I<2;++I)
        if(UGameplayStatics::DoesSaveGameExist(Slots.slot(I),0))
            TestTrue(TEXT("Remove temporary crew slot"),UGameplayStatics::DeleteGameInSlot(Slots.slot(I),0));
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryReturnFareTest, "Revolutionary.Campaign.ReturnFare",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRevolutionaryReturnFareTest::RunTest(const FString &) {
    using namespace rev::disk;
    rev::Story Live;
    rev::desk::StoryDesk Desk;
    UnrealStorySlots Slots(FString(TEXT("RevTest_")) + FGuid::NewGuid().ToString(EGuidFormats::Digits) +
                           TEXT("_"));
    for (int I = 0; I < 2; ++I)
        if (UGameplayStatics::DoesSaveGameExist(Slots.slot(I), 0))
            return false;
    StoryJournal<UnrealStorySlots> Log(Slots);
    const auto Initial = Live.save();
    TestTrue(TEXT("Fresh chapter in generation one"), Log.save(Live) == Result::Saved);
    TestTrue(TEXT("All six petitions and autonomous reply"), rev::desk::runStorySmoke(Live, Desk));
    const auto End = Live.save();
    TestTrue(TEXT("Complete chapter in generation two"), Log.save(Live) == Result::Saved);
    TestTrue(TEXT("Previous chapter"), Log.restore(Live, true) == Result::Previous && Live.save() == Initial);
    TestTrue(TEXT("Latest chapter"),
             Log.restore(Live) == Result::Loaded && Live.save() == End && !Live.answer.empty());
    for (int I = 0; I < 2; ++I)
        if (UGameplayStatics::DoesSaveGameExist(Slots.slot(I), 0))
            TestTrue(TEXT("Remove disposable test slot"), UGameplayStatics::DeleteGameInSlot(Slots.slot(I), 0));
    return !HasAnyErrors();
}
#endif
