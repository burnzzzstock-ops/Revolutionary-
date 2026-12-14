#pragma once
#include "Domain/Story.h"
#include "Domain/VillageCodec.h"

namespace rev::disk {
// Only the outer ALDER record gets a rotating generation. Its nested Village
// record stays byte-identical to the chapter runtime and preview.
struct StoryCodec {
    std::string encode(const Story &story) const {
        if (story.page < 0 || story.page > 6 || story.trail.size() != size_t(story.page) ||
            !validVillage(story) || !recovery::valid(story))
            return {};
        auto r = unpack(story.save());
        if (r.status != Status::Valid || r.generation != 1)
            return {};
        return std::move(r.body);
    }
    Status decode(const std::string &body, Story &target) const {
        if (body.empty() || body.size() > MaxBody)
            return Status::Invalid;
        if (body.compare(0, 5, "ALDER") == 0 && body.compare(0, 7, "ALDER1 ") != 0 &&
            body.compare(0, 7, "ALDER2 ") != 0)
            return Status::Unsupported;
        // A different authored pack may be valid in another build. Protect
        // both slots from an accidental downgrade, just as for a future tag.
        if (body.compare(0, 7, "ALDER2 ") == 0) {
            const auto newline = body.find('\n');
            if (newline == std::string::npos)
                return Status::Invalid;
            if (body.compare(7, newline - 7, recovery::ContentHash) != 0)
                return Status::Unsupported;
        }
        Story fresh;
        if (!fresh.load(pack(1, body)) || !validVillage(fresh))
            return Status::Invalid;
        target = std::move(fresh);
        return Status::Valid;
    }
};
template <class Store> using StoryJournal = Journal<Story, Store, StoryCodec>;
} // namespace rev::disk
