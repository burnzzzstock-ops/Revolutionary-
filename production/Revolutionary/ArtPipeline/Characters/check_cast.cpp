#include "Characters/CastFrame.h"
#include "Domain/Company.h"
#include <cstdio>
#include <set>
#include <map>
using namespace rev;
using namespace rev::cast;
static int checks = 0;
#define REQUIRE(x)                                                                                             \
    do {                                                                                                       \
        ++checks;                                                                                              \
        if (!(x)) {                                                                                            \
            std::fprintf(stderr, "FAIL %d %s\n", __LINE__, #x);                                                \
            return 1;                                                                                          \
        }                                                                                                      \
    } while (false)
int main() {
    Village v;
    std::vector<Figure> frame;
    auto count = [&](Look k) {
        return std::count_if(frame.begin(), frame.end(), [k](auto &r) { return r.look == k; });
    };
    auto has = [&](int id) {
        return std::any_of(frame.begin(), frame.end(), [id](auto &r) { return r.key == id; });
    };
    const auto record = v.save();
    project(v, frame);
    REQUIRE(record == v.save());
    REQUIRE(count(Look::Officer) == 2 && count(Look::Militia) == 22 && count(Look::British) == 0);
    REQUIRE(count(Look::Civilian) == 14 && has(CivilBase+1) && !has(CivilBase+15));
    REQUIRE(v.setStaffing(2,3) && v.setStaffing(0,2) && v.setStaffing(2,4));
    project(v,frame);
    REQUIRE(v.workerAt(2,3)==3 && !has(CivilBase+10) && has(CivilBase+3));
    for(const auto& f:frame) if(f.key==CivilBase+3) REQUIRE(f.lot==2);
    REQUIRE(v.load(record));
    project(v,frame,true);
    REQUIRE(count(Look::Civilian)==0 && count(Look::Militia)==22 && count(Look::Officer)==2);
    REQUIRE(record==v.save());
    REQUIRE(v.control(2));
    project(v, frame);
    REQUIRE(!has(2) && count(Look::Officer) == 1);
    REQUIRE(v.appoint(3, Role::Sergeant));
    REQUIRE(v.officer == 0 && company::setHealth(v, 4, 0));
    project(v, frame);
    REQUIRE(has(2) && has(3) && !has(4));
    REQUIRE(v.load(record) && v.commission(2));
    project(v, frame);
    REQUIRE(count(Look::Militia) + count(Look::Officer) == 17);
    for (const auto &m : v.people)
        REQUIRE(has(m.id) == (m.force == 0));
    REQUIRE(v.load(record) && v.defend());
    project(v, frame);
    REQUIRE(count(Look::British) == 18);
    v.step(45 * Hz);
    project(v, frame);
    REQUIRE(count(Look::British) == 0);
    REQUIRE(v.load(record) && v.build(Kind::Farm));
    project(v, frame);
    REQUIRE(count(Look::Civilian) == 17);
    v.town.funds = 0;
    v.carry.funds = 0;
    project(v, frame);
    for (auto &p : frame)
        if (p.lot==3)
            REQUIRE(!p.working);
    v.town.funds = 9;
    v.town.timber = 0;
    v.carry.timber = 0;
    v.buildings = {{Kind::Workshop, {0, 10}}, {Kind::Lumber, {8, 10}}, {Kind::Workshop, {17, 10}}};
    project(v, frame);
    for (auto &p : frame)
        if (p.key >= CivilBase)
            REQUIRE(p.working == (p.lot>0));
    REQUIRE(v.load(record));
    // Compare the display with the next-second economic report over varying job orders, budgets and labor.
    for (int n = 0; n < 96; ++n) {
        Village test;
        test.town.timber = n % 4 ? 0 : 30;
        test.town.funds = n % 7 ? 1 : 0;
        test.carry.timber = (n * 73) % 1000;
        test.carry.funds = n % 20;
        for (int i = 0; i < n % 73; ++i) {
            Member m;
            m.id = int(test.people.size()) + 1;
            test.people.push_back(m);
        }
        for (int i = 0; i < 10; ++i)
            test.buildings.push_back({Kind((i + n) % 4), {0, 15}});
        std::reverse(test.buildings.begin(), test.buildings.end());
        project(test, frame);
        std::set<int> seen;
        int paid = 0;
        for (auto &f : frame) {
            REQUIRE(seen.insert(f.key).second);
            if (f.key >= CivilBase) {
                const size_t lot = size_t(f.lot);
                REQUIRE(lot < test.buildings.size() && test.buildings[lot].kind != Kind::House);
                if (test.buildings[lot].kind == Kind::Workshop && f.working)
                    ++paid;
            }
        }
        economy::Report report;
        REQUIRE(economy::second(test.town, test.pack, test.carry, {test.workers(), 0}, test.count(),
                                test.buildings, false, report));
        REQUIRE(report.crew.employed() == count(Look::Civilian));
        REQUIRE(report.workshopSeconds == paid);
    }
    Motion m;
    Figure p{2, Look::Officer, {0, 0}, 180};
    m.update(p, 0);
    const double initial = m.stridePhase;
    for (int i = 1; i <= Hz; ++i) {
        p.at.x += Stride / Hz;
        m.update(p, i);
        REQUIRE(m.walk && std::abs(m.yaw) < 1e-6);
        const double before = m.seconds;
        m.update(p, i);
        REQUIRE(m.seconds == before && m.walk);
    }
    REQUIRE(std::abs(m.stridePhase - initial) < 1e-6);
    m.update(p, Hz + 1);
    REQUIRE(!m.walk);
    m.update(p, 2);
    REQUIRE(!m.walk && m.yaw == 180);
    std::map<int, Motion> tracks;
    std::set<int> moved, rested;
    for (int i = 0; i <= 260; ++i) {
        project(v, frame);
        for (auto &f : frame)
            if (f.key >= CivilBase) {
                auto &motion = tracks[f.key];
                motion.update(f, v.ticks);
                if (i > 0)
                    (motion.walk ? moved : rested).insert(f.key);
            }
        v.step();
    }
    REQUIRE(moved.size() == 14 && rested.size() == 14);
    auto saved = v.save();
    Village restored;
    REQUIRE(restored.load(saved));
    std::vector<Figure> again;
    project(v, frame);
    project(restored, again);
    REQUIRE(again.size() == frame.size());
    for (size_t i = 0; i < again.size(); ++i)
        REQUIRE(frame[i].key == again[i].key && frame[i].at.x == again[i].at.x &&
                frame[i].at.y == again[i].at.y);
    std::printf("PASS %d checks, 96 staffing comparisons, 14 starting jobs, 18 British proxies, 96 cm walk "
                "cycle, pause, death, commission and restore\n",
                checks);
}
