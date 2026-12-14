#include "../bridge/Bridge.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {
using namespace rev;
int checks = 0;
void check(bool passed, const char *expression, int line) {
    ++checks;
    if (!passed) {
        std::fprintf(stderr, "WarRecovery line %d: %s\n", line, expression);
        std::exit(1);
    }
}
#define VERIFY(expr) check((expr), #expr, __LINE__)

std::string native(const Story &story) {
    const auto bytes = story.save();
    Story replay;
    VERIFY(!bytes.empty() && replay.load(bytes) && replay.save() == bytes);
    return bytes;
}

Story recover(bool occupation) {
    Story s;
    s.enableRecovery();
    VERIFY(s.build(Kind::Farm) && s.choose(0, 0) && s.recruit(false));
    VERIFY(s.choose(1, 0) && s.choose(2, 0));
    s.step(haul::Leg);
    VERIFY(s.choose(3, 0));
    s.step(s.hold);
    s.step(haul::Leg + 56);
    VERIFY(s.defend() && s.retreat(occupation));
    VERIFY(s.occupied() == occupation);
    for (int event = 0; event < (occupation ? 4 : 2); ++event)
        VERIFY(s.chooseRecovery(event, 0));
    VERIFY(s.startReturn());
    // Use the return order placed by the chapter. Let the band walk and hold.
    for (int n = 0; n < 60 * Hz && !s.recovery.recovered; ++n)
        s.step();
    VERIFY(s.recovery.recovered && !s.occupied());
    VERIFY(s.chooseRecovery(4, 0) && s.chooseRecovery(5, 0));
    s.step(s.recovery.repairHold);
    VERIFY(s.choose(5, 1) && s.page == 6 && s.defense == Defense::Won);
    return s;
}

void rematch(Story s) {
    game::Bridge won;
    VERIFY(won.begin(native(s)));
    VERIFY(won.war.lastEncounter == 1 && won.war.regions[0].control == 76);
    VERIFY(s.order(Depot));
    s.step(20 * Hz);
    VERIFY(s.defend());
    s.step(Hz);
    VERIFY(s.defense == Defense::Approaching);
    game::Bridge pending;
    VERIFY(!pending.begin(native(s)));
    s.step(44 * Hz);
    VERIFY(s.defense == Defense::Lost);
    game::Bridge settled, loaded;
    VERIFY(settled.begin(native(s)));
    VERIFY(settled.war.lastEncounter == 1 && settled.war.regions[0].control == 34);
    VERIFY(loaded.resume(settled.save()) && loaded.save() == settled.save());
}

void shipment() {
    Story s;
    VERIFY(s.load(game::completed()));
    s.town.food = 1000001;
    game::Bridge live, loaded;
    VERIFY(live.begin(native(s)));
    VERIFY(live.send(1, {1, 0, 0}, 1));
    VERIFY(live.story.town.food == 1000000);
    const auto bytes = live.save();
    VERIFY(loaded.resume(bytes) && loaded.save() == bytes);
    VERIFY(loaded.story.town.food == 1000000 && loaded.war.shipments.size() == 1);
    VERIFY(loaded.war.shipments.front().cargo.food == 1);
    VERIFY(!loaded.send(1, {1, 0, 0}, 1) && loaded.save() == bytes);

    // Recompute the outer checksum. Each bad record changes exactly one
    // shipment field, so its rejection must come from the route invariant.
    const auto body = disk::unpack(bytes).body;
    const std::string expected = "1 0 1 1 1 0 0\n";
    const auto offset = body.rfind(expected);
    VERIFY(offset != std::string::npos && offset + expected.size() == body.size());
    for (const char *invalid : {"1 5 1 1 1 0 0\n", "1 0 1 2 1 0 0\n"}) {
        auto changed = body;
        changed.replace(offset, expected.size(), invalid);
        const auto bad = disk::pack(1, changed);
        VERIFY(disk::unpack(bad).status == disk::Status::Valid);
        VERIFY(!loaded.resume(bad) && loaded.save() == bytes);
    }
}
} // namespace

int main() {
    rematch(recover(false));
    rematch(recover(true));
    rev::Story direct;
    VERIFY(direct.load(game::completed()));
    rematch(direct);
    shipment();
    std::printf("PASS WarRecovery %d checks\n", checks);
}
