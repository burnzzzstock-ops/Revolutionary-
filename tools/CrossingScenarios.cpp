// Portable C++17 agency check. From the repository root, with LLVM-MinGW on PATH:
// clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -fno-exceptions -fno-rtti -I production/Revolutionary/Source/Revolutionary tools/CrossingScenarios.cpp production/Revolutionary/Source/Revolutionary/Domain/Village.cpp -static -o CrossingScenarios.exe
// Run ./CrossingScenarios.exe. No Unreal runtime, graphics or player saves are used.
// All scenario changes use game actions. No resources, people or outcomes are injected.

#include "Domain/CrossingDefense.h"
#include "Domain/Story.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace rev;

#define CHECK(expression)                                                       \
    do {                                                                        \
        if (!(expression)) {                                                    \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expression);   \
            std::exit(1);                                                       \
        }                                                                       \
    } while (false)

namespace {

constexpr int ExpectedRuns = 169;
int runs = 0;

enum class OfficerMode { Automatic, StayBehind, WalkToCrossing };

struct Result {
    int at25 = 0;
    int finalProgress = 0;
    Duty duty = Duty::Normal;
    bool won = false;
};

bool sameOutcome(const Result& a, const Result& b) {
    return a.at25 == b.at25 && a.finalProgress == b.finalProgress &&
           a.duty == b.duty && a.won == b.won;
}

Story opening() {
    Story story;
    CHECK(story.build(Kind::Farm));
    CHECK(story.choose(0, 0));
    CHECK(story.recruit(true));
    CHECK(story.choose(1, 0));
    CHECK(story.choose(2, 0));
    story.step(haul::Leg);
    CHECK(story.choose(3, 0));
    story.step(story.hold);
    CHECK(story.page == 4 && story.canPlanShift());
    CHECK(story.planShift(false));
    return story;
}

void walkLieutenant(Story& story) {
    const auto* lieutenant = story.find(1);
    CHECK(lieutenant);
    const Point position = lieutenant->pos;
    Point delta{};
    // Reach the road before approaching the bridge, at three metres per second.
    if (std::abs(position.y) > .05)
        delta.y = std::clamp(-position.y, -.15, .15);
    else
        delta.x = std::clamp(Crossing.x - position.x, -.15, .15);
    if (std::hypot(delta.x, delta.y) > .001)
        CHECK(story.walk(delta));
}

Result run(Story story, int rallyTick, OfficerMode mode, bool output = true) {
    ++runs;
    CHECK(story.defend());
    if (mode != OfficerMode::Automatic)
        CHECK(story.control(1));

    Result result;
    int allies25 = 0;
    int fit25 = 0;
    int morale25 = 0;
    for (int tick = 0; tick < 45 * Hz; ++tick) {
        if (tick == rallyTick)
            CHECK(story.order(Crossing));
        if (mode == OfficerMode::WalkToCrossing)
            walkLieutenant(story);
        story.step();

        if (story.raid == 25 * Hz) {
            result.at25 = story.pressure;
            allies25 = story.alliedReady();
            const auto status = crossing::inspect(story, allies25);
            fit25 = status.fit;
            morale25 = status.morale;
        }
    }

    result.finalProgress = story.pressure;
    result.duty = story.shift.duty;
    result.won = story.defense == Defense::Won;
    CHECK(story.defense == Defense::Won || story.defense == Defense::Lost);
    const auto saved = story.save();
    Story restored;
    CHECK(!saved.empty() && restored.load(saved) && restored.save() == saved);

    if (output) {
        std::printf("rally=%.2fs officer=%d p25=%d final=%d won=%d duty=%d "
                    "fit25=%d morale25=%d allies25=%d\n",
                    rallyTick / double(Hz), int(mode), result.at25,
                    result.finalProgress, result.won, int(result.duty),
                    fit25, morale25, allies25);
    }
    return result;
}

Story afterCommissionChoice(bool independent) {
    auto story = opening();
    CHECK(story.order(Crossing));
    CHECK(story.defend());
    story.step(45 * Hz);
    CHECK(story.defense == Defense::Won);
    CHECK(story.choose(4, 0));
    CHECK(story.choose(5, independent ? 0 : 1, Story::Sawyer));

    // Both branches visit the camp for the same duration. Only real wagon
    // deliveries can replenish carried stores, and ordinary consumption continues.
    CHECK(story.order(Camp));
    story.step(85 * Hz);
    std::printf("RESUPPLY independent=%d at %.1f food=%d army=%d wagon=%d blocked=%d\n",
                independent, story.band.x, story.pack.food, story.army.food,
                story.wagon, story.blocked);
    CHECK(story.pack.food > 0);
    CHECK(story.order(Depot));
    story.step(20 * Hz);
    return story;
}

} // namespace

int main() {
    const auto base = opening();
    CHECK(base.find(1));
    std::printf("START tick=%d band=%.2f food=%d supply=%d people=%d Nathaniel=%s\n",
                base.ticks, base.band.x, base.pack.food, base.pack.ammunition,
                base.count(), base.find(1)->name.c_str());

    // Isaac remains with the company. On this starter route Nathaniel changes
    // local headcount without changing an effective leadership or strength band.
    for (int delay = 0; delay <= 30; ++delay) {
        const auto automatic = run(base, delay * Hz, OfficerMode::Automatic);
        const auto behind = run(base, delay * Hz, OfficerMode::StayBehind);
        const auto walking = run(base, delay * Hz, OfficerMode::WalkToCrossing);
        CHECK(sameOutcome(automatic, behind));
        CHECK(sameOutcome(automatic, walking));
    }

    const auto safe = run(base, 13 * Hz, OfficerMode::Automatic, false);
    const auto hurt = run(base, 14 * Hz, OfficerMode::Automatic, false);
    CHECK(safe.at25 == 26 && safe.duty == Duty::Finished && safe.won);
    CHECK(hurt.at25 == 22 && hurt.duty == Duty::Hurt && hurt.won);
    const auto held = run(base, 25 * Hz, OfficerMode::Automatic, false);
    const auto lost = run(base, 26 * Hz, OfficerMode::Automatic, false);
    CHECK(held.won && held.finalProgress == 64);
    CHECK(!lost.won && lost.finalProgress == 59);

    // A commission is offered after the first defense. The letter changes the
    // pre-defense location, but danger also causes autonomous guarding afterward.
    std::puts("GENERAL: identical commission, 85s at camp and 20s homeward; only letter changes.");
    const auto general = afterCommissionChoice(true);
    for (int wait : {0, 10, 20}) {
        std::array<Result, 2> outcomes{};
        for (int letter = 0; letter <= 1; ++letter) {
            auto story = general;
            if (letter)
                CHECK(story.letter());
            story.step(wait * Hz);
            CHECK(!story.forces.empty());
            std::printf("letter=%d wait=%d metres=%d forcefood=%d carried=%d ",
                        letter, wait, story.forces[0].strategy.metres,
                        story.forces[0].stores.food, story.pack.food);
            outcomes[letter] = run(story, 18 * Hz, OfficerMode::Automatic);
        }
        CHECK(sameOutcome(outcomes[0], outcomes[1]));
    }

    std::puts("COMMISSION: same path, fifth repair, sixth commission vs common meal, camp resupply then home.");
    const auto together = afterCommissionChoice(false);
    int changedOutcomes = 0;
    for (int delay = 0; delay <= 30; ++delay) {
        const auto common = run(together, delay * Hz, OfficerMode::Automatic, false);
        const auto independent = run(general, delay * Hz, OfficerMode::Automatic, false);
        if (common.won != independent.won) {
            ++changedOutcomes;
            CHECK(delay == 24 || delay == 25);
            std::printf("CHANGED OUTCOME rally=%ds common meal: ", delay);
            const auto commonReplay = run(together, delay * Hz, OfficerMode::Automatic);
            std::printf("CHANGED OUTCOME rally=%ds commission: ", delay);
            const auto independentReplay = run(general, delay * Hz, OfficerMode::Automatic);
            CHECK(sameOutcome(common, commonReplay));
            CHECK(sameOutcome(independent, independentReplay));
        }
        if (delay == 24) {
            CHECK(!common.won && common.finalProgress == 55);
            CHECK(independent.won && independent.finalProgress == 69);
        }
        if (delay == 25) {
            CHECK(!common.won && common.finalProgress == 50);
            CHECK(independent.won && independent.finalProgress == 63);
        }
    }

    CHECK(changedOutcomes == 2);
    CHECK(runs == ExpectedRuns);
    std::printf("PASS %d scenario runs, cross-mode outcomes, action calls, "
                "close-call assertions and save roundtrips.\n", runs);
}
