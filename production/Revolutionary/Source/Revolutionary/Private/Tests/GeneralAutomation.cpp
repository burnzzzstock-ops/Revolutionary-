// Stage under Source/Revolutionary/Private/Tests after the save integration.
#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Domain/GeneralSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryIndependentGeneralTest,
    "Revolutionary.Campaign.IndependentGeneral",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRevolutionaryIndependentGeneralTest::RunTest(const FString&)
{
    using namespace rev::generals;
    rev::Village Campaign;
    if (!TestTrue(TEXT("Commission through Company"), Campaign.commission(2))) return false;
    TestFalse(TEXT("Control revoked"), Campaign.control(2));
    TestTrue(TEXT("Protect crossing petition"),
        deliver(Campaign, 2, {1, Petition::ProtectRoute}) == Reply::Agreed);
    Campaign.step(19 * rev::Hz);
    TestEqual(TEXT("Travel to crossing"), Campaign.forces[0].strategy.metres, RoadLength);
    if (!TestTrue(TEXT("Record Ward's loss"), rev::company::setHealth(Campaign, 2, 0))) return false;
    Campaign.step(rev::Hz);
    const int Successor = Campaign.forces[0].strategy.leader;
    TestTrue(TEXT("Survivor takes command"), Successor > 0 && Successor != 2);
    TestFalse(TEXT("Acting commander remains independent"), Campaign.control(Successor));
    rev::Village Reloaded;
    if (!TestTrue(TEXT("Load acting command"), Reloaded.load(Campaign.save()))) return false;
    TestEqual(TEXT("Same leader"), Reloaded.forces[0].strategy.leader, Successor);
    Campaign.step(75 * rev::Hz);
    Reloaded.step(75 * rev::Hz);
    TestTrue(TEXT("Deterministic continuation"), Campaign.save() == Reloaded.save());
    return true;
}
#endif
