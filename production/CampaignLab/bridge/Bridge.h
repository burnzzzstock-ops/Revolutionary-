#pragma once
// Reuse the actual six-petition path for the prepared start. A player save
// goes through StoryCodec instead, including generation and recovery checks.
#include "Private/Tests/StorySmoke.h"
#include "../war/WarCampaign.h"
namespace game {
namespace w = rev::war;
namespace disk = rev::disk;
constexpr const char *tag = "ALDER3 WAR-LAB-1\n";
struct Bridge {
    rev::Story story;
    w::Campaign war;
    static bool finished(const rev::Story &s) {
        return s.page == 6 && !s.occupied() &&
               (s.defense == rev::Defense::Won || s.defense == rev::Defense::Lost);
    }
    static bool roster(const rev::Story &s, std::vector<int> &personal, std::vector<w::Company> &outside) {
        for (const auto &p : s.people)
            if (rev::company::personal(p))
                personal.push_back(p.id);
        for (const auto &f : s.forces) {
            int lives = 0;
            for (const auto &p : s.people)
                if (p.force == f.strategy.force && p.health > 0)
                    ++lives;
            if (!lives)
                continue;
            const auto *p = s.find(f.strategy.leader);
            if (!p || p->force != f.strategy.force || p->health <= 0)
                return false;
            outside.push_back({p->id, 0, lives, p->loyalty, 70, -1, f.strategy.lastSerial, true});
        }
        return true;
    }
    bool valid() const {
        if (!finished(story) || !war.valid() || war.home != 0 || war.lastEncounter != 1 ||
            war.legacyBoundary != story.save() || war.regions[0].policy == w::Policy::Investment)
            return false;
        std::vector<int> members;
        std::vector<w::Company> independent;
        if (!roster(story, members, independent) || members != war.personalIds ||
            independent.size() != war.companies.size())
            return false;
        for (size_t i = 0; i < independent.size(); ++i) {
            const auto &a = independent[i];
            const auto &b = war.companies[i];
            if (a.commander != b.commander || a.people != b.people || a.loyalty != b.loyalty ||
                a.requestSerial > b.requestSerial)
                return false;
        }
        return true;
    }
    bool begin(const std::string &source) {
        const auto record = disk::unpack(source);
        Bridge b;
        if (record.status != disk::Status::Valid ||
            disk::StoryCodec{}.decode(record.body, b.story) != disk::Status::Valid || !finished(b.story))
            return false;
        std::vector<int> ids;
        std::vector<w::Company> generals;
        if (!roster(b.story, ids, generals) || !b.war.attachLegacy(b.story.save(), 0, ids, generals))
            return false;
        b.war.regions[0].support = b.story.support;
        if (!b.war.encounter(1, 0, b.story.defense == rev::Defense::Won) || !b.valid())
            return false;
        *this = std::move(b);
        return true;
    }
    bool send(int destination, w::Stock amount, int serial) {
        if (!valid())
            return false;
        // Stage both changes together. A cargo-only save would refund the
        // resources in the nested story on the next load.
        Bridge next = *this;
        auto &t = next.story.town;
        w::Stock stock{t.food, t.timber, t.funds};
        if (!next.war.send(stock, destination, amount, serial))
            return false;
        t.food = stock.food;
        t.timber = stock.timber;
        t.funds = stock.funds;
        auto data = next.story.save();
        rev::Story probe;
        if (data.empty() || !probe.load(data) || probe.save() != data)
            return false;
        next.war.legacyBoundary = std::move(data);
        if (!next.valid())
            return false;
        *this = std::move(next);
        return true;
    }
    std::string save() const {
        if (!valid())
            return {};
        return disk::pack(1, std::string(tag) + war.save());
    }
    bool resume(const std::string &bytes) {
        auto record = disk::unpack(bytes);
        Bridge next;
        const auto offset = std::string(tag).size();
        if (record.status != disk::Status::Valid || record.generation != 1 ||
            record.body.compare(0, offset, tag) || !next.war.load(record.body.substr(offset)) ||
            !next.story.load(next.war.legacyBoundary) || !next.valid() || next.save() != bytes)
            return false;
        *this = std::move(next);
        return true;
    }
};
inline std::string completed() {
    rev::Story s;
    rev::desk::StoryDesk desk;
    if (!rev::desk::runStorySmoke(s, desk))
        return {};
    return s.save();
}
} // namespace game
