// Stage in Source/Revolutionary/Tests if the project has no automation coverage.
// The standalone mode exercises the same body against the portable domain code.
#if defined(REV_RELEASE_STANDALONE)
#include <cstdio>
#elif WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

#if defined(REV_RELEASE_STANDALONE) || WITH_DEV_AUTOMATION_TESTS
#include "Domain/Village.h"

namespace {
const char* RevolutionaryReleaseSmoke()
{
    rev::Village initial;
    if (initial.count() != 24 || initial.count() > rev::BandCap)
        return "Unexpected founding company";
    if (!initial.control(1) || initial.control(3) || initial.officer != 1)
        return "Officer access changed";
    initial.step(rev::Hz);
    const auto saved = initial.save();
    rev::Village restored;
    if (saved.empty() || !restored.load(saved) || restored.save() != saved)
        return "Village round trip changed state";
    if (restored.load(saved.substr(0, saved.size() / 2)) || restored.save() != saved)
        return "Rejected partial save changed state";
    if (!restored.control(0) || restored.officer != 0)
        return "Could not restore command view";
    return nullptr;
}
}

#if defined(REV_RELEASE_STANDALONE)
int main()
{
    if (const char* problem = RevolutionaryReleaseSmoke()) {
        std::fprintf(stderr, "FAIL %s\n", problem);
        return 1;
    }
    std::puts("PASS portable Revolutionary.Release.VillageRoundTrip");
    return 0;
}
#else
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRevolutionaryReleaseSmoke,
    "Revolutionary.Release.VillageRoundTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRevolutionaryReleaseSmoke::RunTest(const FString&)
{
    if (const char* problem = RevolutionaryReleaseSmoke()) {
        AddError(UTF8_TO_TCHAR(problem));
        return false;
    }
    return true;
}
#endif
#endif
