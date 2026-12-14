#include "../bridge/Bridge.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace game;
// The two paths differ only in the decision at month 20.
void play(int deliveries, bool keepHome, w::Outcome expected, int control) {
    Bridge b;
    assert(b.begin(completed()));
    for (int i = 0; i < 4; ++i)
        assert(b.war.setPolicy(i, w::Policy::Relief));
    for (int month = 0; month < 96; ++month) {
        auto &c = b.war;
        assert(c.outcome == w::Outcome::Ongoing);
        if (month % 4 == 0 && month / 4 < deliveries)
            assert(b.send(0, {40, 0, 20}, c.lastShipment + 1));
        if (keepHome) {
            auto &general = c.companies.front();
            c.petition(general.commander, 0, general.requestSerial + 1);
        }
        assert(c.advance(w::MonthSeconds));
        if (month == 0 && !keepHome) {
            assert(c.companies.front().region == 1);
            assert(c.report.aid == 3 && c.regions[1].control == 48);
        }
        Bridge restored;
        assert(restored.resume(b.save()) && restored.save() == b.save());
        b = std::move(restored);
    }
    assert(b.war.outcome == expected && b.war.regions[0].control == control);
    assert(b.story.town.food == 276 - 40 * deliveries && b.story.town.funds == 143 - 20 * deliveries);
    std::printf("Shipments %d, petition home %d, control %d, %s\n", deliveries, int(keepHome), control,
                expected == w::Outcome::Independence ? "Independence" : "Crown victory");
}
} // namespace
int main() {
    play(5, false, w::Outcome::CrownVictory, 49);
    play(6, false, w::Outcome::Independence, 64);
    play(6, true, w::Outcome::CrownVictory, 46);
    std::puts("PASS CouncilBalance");
}
