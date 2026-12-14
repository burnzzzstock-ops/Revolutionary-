// Link the portable Village, StoryDesk and FieldDesk objects using the
// production Source/Revolutionary include directory. All journal slots live in memory.
#include "Domain/Haul.h"
#include "Interface/StoryDesk.h"
#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
using namespace rev;
struct Slots {
    std::string slots[2];
    disk::Record read(int i) const { return slots[i].empty() ? disk::Record{} : disk::unpack(slots[i]); }
    bool write(int i, const std::string &value) {
        slots[i] = value;
        return true;
    }
};
int checks = 0, reopens = 0;
#define CHECK(a)                                                                                           \
    do {                                                                                                   \
        ++checks;                                                                                          \
        if (!(a)) {                                                                                        \
            printf("FAIL line%d site%d %s page%d tick%d pack%d food%d status=%s why=%s\n", __LINE__, site, \
                   #a, s.page, s.ticks, s.pack.food, s.millBook.food, s.message.c_str(),                   \
                   s.objective().c_str());                                                                 \
            return 1;                                                                                      \
        }                                                                                                  \
    } while (0)
int main() {
    enum class Plan { Outbound, Return, Both, Short, VisitCamp };
    for (auto plan : {Plan::Outbound, Plan::Return, Plan::Both, Plan::Short, Plan::VisitCamp})
        for (int site = 215; site <= 219; ++site) {
            const bool load = plan == Plan::Outbound || plan == Plan::Both;
            const bool refill = plan == Plan::Return || plan == Plan::Both;
            Story s;
            desk::StoryDesk ui;
            Slots slots;
            disk::StoryJournal<Slots> j(slots);
            auto key = [&](const char *k) { return ui.key(s, k); };
            auto restore = [&]() {
                const auto old = s.save();
                Story restored;
                if (old.empty() || j.save(s) != disk::Result::Saved ||
                    j.restore(restored) != disk::Result::Loaded || restored.save() != old)
                    return false;
                ui.reset();
                s = std::move(restored);
                ++reopens;
                return true;
            };
            CHECK(key("Enter") && key("9"));
            for (int n = 0; n < 5 && ui.farmSite != site - 215; ++n)
                CHECK(key("E"));
            CHECK(key("Enter") && s.farm.site == site && s.town.timber == 145 && s.town.funds == 240);
            CHECK(restore());
            CHECK(key("8"));
            if (load)
                CHECK(key("Enter") && s.millBook.active() && s.pack.food == 52);
            CHECK(key("E") && !ui.holdsClock());
            s.step(700);
            CHECK(restore());
            s.step(700);
            CHECK(key("8") && key("Enter") && s.millBook.carrying());
            CHECK(key("9") && key("Enter") && s.farm.stage == 1 && key("F") && !ui.holdsClock());
            s.step(230);
            CHECK(restore());
            s.step(regionalfarm::duration(s.farm) - s.farm.elapsed);
            CHECK(!s.farm.crew && s.farm.stage == 2 && key("9") && key("3") && key("Enter") &&
                  s.farm.seeds == 2);
            auto paid = s.save();
            CHECK(key("Space") && s.save() == paid && !s.warActive() && s.page == 0);
            CHECK(restore() && key("9") && key("8") && key("H"));
            CHECK(restore());
            s.step(1600);
            CHECK(!s.away() && key("8") && key("Enter") && s.millBook.returns == 1);
            if (refill)
                CHECK(key("Enter") && s.millBook.returns == 1 && s.pack.food == 52);
            CHECK(key("Esc"));
            CHECK(restore());
            CHECK(key("1") && s.hasFarm() && key("N") && key("1") && s.page == 1);
            CHECK(restore());
            printf("site%d plan%d opening OK pack%d Mill%d village%d nativeTick%d\n", site, int(plan),
                   s.pack.food, s.millBook.food, s.town.food, s.ticks);
            CHECK(key("R") && key("N") && key("1") && s.page == 2 && key("N") && key("1") && s.page == 3);
            s.step(haul::Leg);
            CHECK(key("N") && key("1") && s.page == 4);
            s.step(12 * Hz);
            if (plan == Plan::VisitCamp) {
                CHECK(key("M"));
                s.step(18 * Hz);
                CHECK(s.band.x == Camp.x);
            }
            CHECK(key("C") && key("B"));
            s.step(45 * Hz);
            if (!load && !refill) {
                CHECK(s.defense == Defense::Lost && s.occupied() && s.farm.seeds == 2);
                CHECK(restore());
                printf("  insufficient provisions, pressure%d\n", s.pressure);
                continue;
            }
            CHECK(s.defense == Defense::Won && s.farm.stage == 2);
            CHECK(key("N") && key("1") && s.page == 5 && key("N") && key("1") && s.page == 6);
            CHECK(key("Esc") && key("7") && s.warActive() && key("Esc") && key("9"));
            CHECK(restore());
            CHECK(key("9"));
            for (int n = 0; n < 4; ++n)
                CHECK(key("Space") && s.war.month == n + 1);
            CHECK(s.farm.bin == 36 && s.farm.produced == 36 && s.page == 6);
            printf("  post-Council harvest%d Mill%d page%d\n", s.farm.bin, s.millBook.food, s.page);
            CHECK(restore());
        }
    printf("PASS %d checks, %d reopens\n", checks, reopens);
}
