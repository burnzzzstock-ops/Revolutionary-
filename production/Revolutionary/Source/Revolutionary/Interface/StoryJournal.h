#pragma once
#include "Domain/Story.h"
#include "Domain/VillageCodec.h"

namespace rev::disk {
// Only the outer ALDER record gets a rotating generation. Its nested Village
// record stays byte-identical to the chapter runtime and preview.
struct StoryCodec {
    // The outer story version can stay supported while its embedded village
    // belongs to a newer build. Propagate that status before any slot rotation.
    Status nestedVillageStatus(const std::string& body) const {
        std::string chapter=body;
        if(body.compare(0,7,"ALDER2 ")==0) {
            const auto first=body.find('\n');
            if(first==std::string::npos) return Status::Invalid;
            const auto end=body.find('\n',first+1);
            if(end==std::string::npos || end-first>8) return Status::Invalid;
            const auto text=body.substr(first+1,end-first-1);
            std::istringstream length(text); size_t bytes=0;
            if(!(length>>bytes) || text!=std::to_string(bytes) || bytes>65536 ||
                bytes>body.size()-end-1) return Status::Invalid;
            const auto inner=unpack(body.substr(end+1+bytes));
            if(inner.status!=Status::Valid) return inner.status;
            if(inner.generation!=1) return Status::Invalid;
            chapter=inner.body;
        }
        if(chapter.compare(0,5,"ALDER")==0 && chapter.compare(0,7,"ALDER1 ")!=0)
            return Status::Unsupported;
        const auto end=chapter.find('\n');
        if(chapter.compare(0,7,"ALDER1 ")!=0 || end==std::string::npos || end>50)
            return Status::Invalid;
        const auto inner=unpack(chapter.substr(end+1));
        if(inner.status!=Status::Valid) return inner.status;
        if(inner.generation!=1) return Status::Invalid;
        Village scratch;
        return VillageCodec{}.decode(inner.body,scratch);
    }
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
        if(body.compare(0,8,"ALDER13 ")==0) {
            std::array<std::string,3> layers;
            std::string inner;
            const auto status=Story::splitHome(body,layers,inner);
            if(status!=Status::Valid)return status;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!next.restoreHome(layers) || next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,8,"ALDER12 ")==0) {
            std::string patrol,relief,inner;
            const auto status=Story::splitRiders(body,patrol,relief,inner);
            if(status!=Status::Valid)return status;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!next.restoreRiders(patrol,relief) || next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,8,"ALDER11 ")==0) {
            std::array<std::string,4> layers;
            std::string inner;
            const auto framing=Story::splitRaid(body,layers,inner);
            if(framing!=Status::Valid)return framing;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!next.restoreRaid(layers) || next.save()!=pack(1,body))return Status::Invalid;
            next.message="Birch Road restored.";
            target=std::move(next);
            return Status::Valid;
        }
        if (body.compare(0,8,"ALDER10 ")==0) {
            std::array<std::string,4> layers;
            std::string inner;
            const auto framing=Story::unpackWatch(body,layers,inner);
            if(framing!=Status::Valid)return framing;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!next.readWatch(layers) || next.save()!=pack(1,body))return Status::Invalid;
            next.message="Long Watch restored.";
            target=std::move(next);
            return Status::Valid;
        }
        if (body.compare(0, 7, "ALDER9 ") == 0) {
            std::string ledger, inner;
            const auto framing = Story::splitWinter(body, ledger, inner);
            if (framing != Status::Valid)
                return framing;
            Story next;
            const auto core = decode(inner, next);
            if (core != Status::Valid)
                return core;
            if (!winter::decode(ledger, next.winterShare, next) || !next.winterShare.active() ||
                next.save() != pack(1, body))
                return Status::Invalid;
            target = std::move(next);
            return Status::Valid;
        }
        if (body.compare(0, 7, "ALDER8 ") == 0) {
            std::string ledger, inner;
            const auto framing = Story::splitPromise(body, ledger, inner);
            if (framing != Status::Valid)
                return framing;
            // Restrict recursion to one older Orchard story. Future nested
            // records must protect both slots, even if their ledger looks valid.
            if (inner.compare(0, 7, "ALDER7 ") != 0)
                return Status::Invalid;
            Story next;
            const auto core = decode(inner, next);
            if (core != Status::Valid)
                return core;
            if (!ridgepromise::decode(ledger, next.promise, next) || !next.promise.active() ||
                next.savePromise() != pack(1, body))
                return Status::Invalid;
            target = std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,7,"ALDER7 ")==0) {
            std::string ledger,inner;
            const auto framing=Story::splitRidge(body,ledger,inner);
            if(framing!=Status::Valid)return framing;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!orchardeconomy::decode(ledger,next.ridgeBook,next)||!next.ridgeBook.active()||next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);return Status::Valid;
        }
        if(body.compare(0,7,"ALDER6 ")==0) {
            std::string ledger,inner;
            const auto framing=Story::splitOrders(body,ledger,inner);
            if(framing!=Status::Valid)return framing;
            // Keep a future inner format protected during two-slot rotation.
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!harvestcontract::decode(ledger,next.contracts,next) || !next.contracts.active() ||
               next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,7,"ALDER5 ")==0) {
            std::string crop,inner;
            const auto framing=Story::splitFarm(body,crop,inner);
            if(framing!=Status::Valid)return framing;
            Story next;
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!regionalfarm::decode(crop,next.farm,next.ticks) || !next.farm.active() ||
               next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,7,"ALDER4 ")==0) {
            std::string manifest,inner;
            const auto framing=Story::splitRoad(body,manifest,inner);
            if(framing!=Status::Valid)return framing;
            Story next;
            // splitRoad allows only an ordinary chapter or the Council as payload.
            const auto core=decode(inner,next);
            if(core!=Status::Valid)return core;
            if(!milltrade::decode(manifest,next.millBook,next.ticks) || !next.millBook.active() ||
               next.save()!=pack(1,body))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
        if(body.compare(0,7,"ALDER3 ")==0) {
            std::string ledger,chapter;
            int support=0, defense=0, fraction=0;
            const auto status=Story::splitWar(body,ledger,chapter,support,defense,fraction);
            if(status!=Status::Valid)return status;
            // Check nested versions before permitting rotation over either slot.
            if(chapter.compare(0,7,"ALDER2 ")==0) {
                const auto end=chapter.find('\n');
                if(end==std::string::npos)return Status::Invalid;
                if(chapter.compare(7,end-7,recovery::ContentHash))return Status::Unsupported;
            }
            const auto nested=nestedVillageStatus(chapter);
            if(nested!=Status::Valid)return nested;
            Story next;
            if(!next.load(pack(1,body)) || !validVillage(next))return Status::Invalid;
            target=std::move(next);
            return Status::Valid;
        }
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
        const auto nested=nestedVillageStatus(body);
        if(nested!=Status::Valid) return nested;
        Story fresh;
        if (!fresh.load(pack(1, body)) || !validVillage(fresh))
            return Status::Invalid;
        target = std::move(fresh);
        return Status::Valid;
    }
};
template <class Store> using StoryJournal = Journal<Story, Store, StoryCodec>;
} // namespace rev::disk
