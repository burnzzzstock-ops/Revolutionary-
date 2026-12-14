#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Interface/UnrealStorySlots.h"
#include "StorySmoke.h"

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
