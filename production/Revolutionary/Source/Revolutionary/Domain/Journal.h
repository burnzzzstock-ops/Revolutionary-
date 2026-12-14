#pragma once
#include "Record.h"
#include <utility>
#include <type_traits>

namespace rev::disk {
// Store has read(int) -> Record and write(int, const std::string&) -> bool.
// One owner serializes all calls. A write never targets the latest valid copy.
// Codec owns encode(const State&) and decode(bytes, State&) -> Status.
enum class Result {
    Saved, Loaded, Recovered, Previous, Empty, NoPrevious, Corrupt, Conflict,
    Unsupported, InvalidState, IoError, SequenceFull
};

template<class State, class Store, class Codec>
class Journal {
    Store& storage;
    Codec codec;
    struct Pair {
        Record slots[2];
        int best = -1;
        int target = 0;
        Result status = Result::Empty;
    };
    Pair inspect() {
        Pair pair;
        for (int i = 0; i < 2; ++i) {
            auto& r = pair.slots[i];
            r = storage.read(i);
            if (r.status == Status::Valid) {
                State scratch;
                r.status = codec.decode(r.body, scratch);
            }
            if (r.status == Status::Valid &&
                (pair.best < 0 || pair.slots[pair.best].generation < r.generation)) pair.best = i;
        }
        const auto& a = pair.slots[0];
        const auto& b = pair.slots[1];
        if (pair.best >= 0) {
            pair.target = 1 - pair.best;
            const auto other = pair.slots[pair.target].status;
            pair.status = (other == Status::Invalid || other == Status::Unreadable)
                ? Result::Recovered : Result::Loaded;
            if (other == Status::Valid && a.generation == b.generation && a.body != b.body)
                pair.status = Result::Conflict;
        } else if (a.status != Status::Missing && b.status != Status::Missing) {
            pair.status = Result::Corrupt;
        } else if (a.status != Status::Missing || b.status != Status::Missing) {
            pair.target = a.status == Status::Missing ? 0 : 1;
            pair.status = Result::Corrupt;
        }
        // Never silently roll a newer format back or overwrite it.
        if (a.status == Status::Unsupported || b.status == Status::Unsupported)
            pair.status = Result::Unsupported;
        return pair;
    }
public:
    explicit Journal(Store& store) : storage(store) {}
    Result restore(State& live, bool previous = false) {
        static_assert(std::is_nothrow_move_assignable_v<State>);
        const auto pair = inspect();
        if (pair.status != Result::Loaded && pair.status != Result::Recovered) {
            if (pair.status == Result::Corrupt &&
                (pair.slots[0].status == Status::Unreadable || pair.slots[1].status == Status::Unreadable))
                return Result::IoError;
            return pair.status;
        }
        const auto& record = pair.slots[previous ? pair.target : pair.best];
        if (previous && (record.status != Status::Valid ||
                         record.generation == pair.slots[pair.best].generation)) return Result::NoPrevious;
        State candidate;
        if (codec.decode(record.body, candidate) != Status::Valid) return Result::Corrupt;
        live = std::move(candidate);
        return previous ? Result::Previous : pair.status;
    }
    Result save(const State& live) {
        const auto body = codec.encode(live);
        State probe;
        if (body.empty() || body.size() > MaxBody || codec.decode(body, probe) != Status::Valid)
            return Result::InvalidState;
        const auto pair = inspect();
        if (pair.status == Result::Unsupported || pair.status == Result::Conflict) return pair.status;
        for (const auto& r : pair.slots)
            if (r.status == Status::Unreadable) return Result::IoError;
        if (pair.best < 0 && pair.slots[pair.target].status != Status::Missing) return Result::Corrupt;
        const auto next = pair.best < 0 ? uint64_t{1} : pair.slots[pair.best].generation + 1;
        if (!next) return Result::SequenceFull;
        if (!storage.write(pair.target, pack(next, body))) return Result::IoError;
        const auto check = storage.read(pair.target);
        if (check.status != Status::Valid || check.generation != next || check.body != body ||
            codec.decode(check.body, probe) != Status::Valid) return Result::IoError;
        return Result::Saved;
    }
};
}
