#include "CampaignRules.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
int checks = 0;
void expect(bool cond, const char* what) {
    ++checks;
    if (!cond) {
        std::fprintf(stderr, "FAIL [%d]: %s\n", checks, what);
        std::exit(1);
    }
}
} // namespace

int main() {
    using namespace rev;
    using namespace rev::rules;

    // 1. Engine & baseline hierarchy
    expect(PrimaryUnrealMajor == 5 && PrimaryUnrealMinor == 9, "Unreal 5.9 leads production");
    expect(CompatUnrealMajor == 5 && CompatUnrealMinor == 8, "Unreal 5.8 is compatibility fallback");
    expect(isSupportedUnrealVersion(5, 9), "5.9 supported");
    expect(isSupportedUnrealVersion(5, 8), "5.8 supported");
    expect(!isSupportedUnrealVersion(5, 7), "5.7 rejected");
    expect(!isSupportedUnrealVersion(4, 27), "4.27 rejected");
    expect(std::string(GodotTestingVersion) == "0.6", "Godot 0.6 stays playable for testing");
    expect(std::string(GodotPreservedVersion) == "0.2", "Godot 0.2 preserved");

    // 2. May 1775 Alder Brook, 1:1 local / 10:1 inter-settlement scale, 12x campaign / 1x battle clock
    expect(std::string(StartVillage) == "Alder Brook", "Start village is Alder Brook");
    expect(std::string(StartColony) == "Massachusetts", "Start colony is Massachusetts");
    expect(std::string(StartRegionId) == "massachusetts", "Start region_id is massachusetts");
    expect(std::abs(localMetersToWorldMeters(38.0) - 38.0) < 1e-9, "Villages and encounters stay 1:1 full scale");
    expect(std::abs(realKmToCompressedWorldMeters(10.0) - 1000.0) < 1e-9, "10:1 compression between settlements");
    expect(std::abs(compressedWorldMetersToRealKm(1000.0) - 10.0) < 1e-9, "Inverse 10:1 compression exact");

    CampaignClock clock{};
    expect(clock.year == 1775 && clock.month == 5 && clock.day == 1 && clock.hour == 6, "Starts May 1775");
    expect(std::abs(clock.activeTimeScale() - 12.0) < 1e-9, "Campaign clock is 1 game hour per 5 real min (12x)");

    // 5 real minutes (300 s) -> exactly 1 game hour (06:00 -> 07:00)
    expect(clock.advanceRealSeconds(300.0) == 3600, "5 real min advances 3600 game seconds");
    expect(clock.year == 1775 && clock.month == 5 && clock.day == 1 && clock.hour == 7 && clock.minute == 0,
           "Clock reads 1775-05-01 07:00");

    // Enter battle: real time (1.0x), pause (0.0x), slow motion (0.25x)
    clock.enterBattle();
    expect(std::abs(clock.activeTimeScale() - 1.0) < 1e-9, "Battle runs in real time (1x)");
    expect(clock.advanceRealSeconds(18.0) == 18, "18 real sec in battle = 18 game sec");
    expect(clock.hour == 7 && clock.minute == 0 && clock.second == 18, "Real-time battle clock exact");

    clock.paused = true;
    expect(clock.activeTimeScale() == 0.0, "Tactical pause stops clock");
    expect(clock.advanceRealSeconds(120.0) == 0, "Paused battle advances 0 seconds");
    expect(clock.second == 18, "Paused seconds unchanged");

    clock.paused = false;
    clock.slowMotion = true;
    expect(std::abs(clock.activeTimeScale() - 0.25) < 1e-9, "Battle slow motion at 0.25x");
    expect(clock.advanceRealSeconds(16.0) == 4, "16 real sec at 0.25x = 4 game sec");
    expect(clock.second == 22, "Slow-motion seconds exact");

    clock.exitBattle();
    expect(!clock.slowMotion && std::abs(clock.activeTimeScale() - 12.0) < 1e-9, "Exit battle restores 12x campaign");
    // Roll over May (31 days) -> June 1775
    clock.advanceRealSeconds(31.0 * 24.0 * 300.0);
    expect(clock.year == 1775 && clock.month == 6 && clock.day == 1, "May rolls cleanly into June 1775");

    // 3. Founder HQ default, voluntary fielding, Nathaniel-first succession
    Village v;
    FounderState founder{};
    FateRegistry fates{};
    expect(founder.atHeadquarters && !founder.voluntarilyFielded, "Elias stays at HQ by default");
    expect(!founder.applyFieldDamage(50), "Elias at HQ cannot take field battle damage");
    expect(!founder.captureInField(), "Elias at HQ cannot be captured in field");

    auto succ = resolveSuccession(v, founder, fates);
    expect(succ.hasLeader && succ.isFounder && succ.name == "Elias Mercer", "Founder leads while available");

    expect(founder.fieldVoluntarily(), "Voluntary fielding succeeds");
    expect(!founder.atHeadquarters && founder.voluntarilyFielded, "Founder now fielded");
    expect(founder.returnToHeadquarters(), "Founder can return to HQ");
    expect(founder.atHeadquarters && !founder.voluntarilyFielded, "Founder back at HQ");

    expect(founder.fieldVoluntarily(), "Re-field founder voluntarily");
    expect(founder.applyFieldDamage(100), "Fielded founder can be lost if voluntarily exposed");
    expect(!founder.isAvailableLeader(), "Lost founder unavailable");

    // Nathaniel is FIRST in succession if available
    succ = resolveSuccession(v, founder, fates);
    expect(succ.hasLeader && succ.isNathaniel && succ.memberId == 1 && succ.name == "Nathaniel Mercer",
           "Nathaniel Mercer is first in succession when available");

    // If Nathaniel is captured, succession falls to surviving field officer (Sgt. Isaac Ward)
    captureCompanion(v, fates, NathanielId);
    expect(fates.isCaptured(v, NathanielId), "Nathaniel marked Captured");
    expect(!fates.canPossessOfficer(v, NathanielId), "Captured officer cannot be possessed");
    succ = resolveSuccession(v, founder, fates);
    expect(succ.hasLeader && !succ.isNathaniel && succ.memberId == 2 && succ.name == "Isaac Ward",
           "Sgt. Isaac Ward succeeds while Nathaniel is captive");

    // Rescuing Nathaniel restores him cleanly (still alive, never resurrected from death)
    expect(rescueCompanion(v, fates, NathanielId), "Captured companion can be rescued");
    expect(fates.canPossessOfficer(v, NathanielId), "Rescued officer possessable again");
    succ = resolveSuccession(v, founder, fates);
    expect(succ.isNathaniel && succ.memberId == 1, "Rescued Nathaniel resumes first in succession");

    // 4. Companion wounds, capture, permanent death & in-battle officer takeover
    const int workersBefore = v.workers();
    expect(woundCompanion(v, fates, 2, 35), "Named companion Isaac Ward can be wounded");
    expect(v.find(2)->health == 65 && fates.get(v, 2) == CompanionFate::Wounded, "Wound recorded with health=65");
    expect(fates.canPossessOfficer(v, 2), "Wounded officer still possessable");

    // Start battle, take first-person control of Lt. Nathaniel Mercer (id=1)
    expect(v.defend(), "Battle started");
    expect(v.control(1) && v.officer == 1, "Possessing Lt. Nathaniel Mercer");

    // Permanently kill Nathaniel during battle -> surviving officer (Sgt. Isaac Ward, id=2) takes over!
    auto takeover = killCompanionPermanently(v, fates, 1);
    expect(takeover.occurred && takeover.newOfficerId == 2 && !takeover.fieldPromotedCompanion,
           "Sgt. Isaac Ward automatically takes over when Lt. Nathaniel falls in battle");
    expect(v.officer == 2, "Active battle officer switched to Isaac Ward");
    expect(v.find(1)->health == 0 && fates.isKilled(v, 1), "Nathaniel permanently killed");
    expect(!rescueCompanion(v, fates, 1), "Permanently killed companion CANNOT be rescued/revived");
    expect(!woundCompanion(v, fates, 1, 10), "Permanently killed companion cannot be wounded");
    expect(v.workers() == workersBefore, "Dead local soldier NEVER returns to civilian workforce");
    expect(company::validRoster(v), "Roster remains valid after permanent death + takeover");

    // Capture Isaac Ward during the same battle -> senior surviving companion takes over in battle!
    auto takeover2 = captureCompanion(v, fates, 2);
    expect(takeover2.occurred && takeover2.fieldPromotedCompanion && takeover2.newOfficerId > 2,
           "Senior surviving companion takes over when both Lt and Sgt are down/captured in battle");
    expect(v.officer == takeover2.newOfficerId, "Active battle officer points to field-promoted survivor");
    expect(fates.canPossessOfficer(v, v.officer), "Newly promoted acting officer is immediately possessable");
    expect(v.find(v.officer)->force == 0, "Acting officer belongs to personal company, never autonomous ally");
    expect(company::validRoster(v), "Roster remains valid after in-battle field promotion");

    // Commissioned independent generals are NEVER eligible for personal-band battle takeover or succession
    v.defense = Defense::Won;
    const int actingId = v.officer;
    expect(v.commission(actingId), "Commission acting officer as independent general");
    expect(v.find(actingId)->force == actingId, "Commissioned general now independent");
    expect(!fates.isAvailableInPersonalCompany(v, actingId), "Independent general excluded from personal band");
    succ = resolveSuccession(v, founder, fates);
    expect(succ.hasLeader && succ.memberId != actingId && succ.memberId != 1 && succ.memberId != 2,
           "Succession skips dead Nathaniel, captured Isaac, and commissioned independent general");

    std::printf("PASS LockedRules: %d checks verified (UE 5.9/5.8, Elias HQ/voluntary, Nathaniel succession, wound/capture/permadeath, battle takeover, May 1775 Alder Brook 1:1/10:1/12x).\n", checks);
    return 0;
}
