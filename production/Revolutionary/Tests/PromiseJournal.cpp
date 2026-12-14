#include "Interface/StoryJournal.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace {
using namespace rev;
using disk::Result;
using disk::Status;
int checks = 0;
void check(bool ok, const char* what, int line) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "PromiseJournal line %d failed: %s\n", line, what);
        std::exit(1);
    }
}
#define CHECK(x) check((x), #x, __LINE__)

struct Memory {
    std::string slots[2];
    int writes = 0;
    disk::Record read(int n) const {
        return slots[n].empty() ? disk::Record{} : disk::unpack(slots[n]);
    }
    bool write(int n, const std::string& bytes) {
        slots[n] = bytes;
        ++writes;
        return true;
    }
};

void visit(Story& state, Point where) {
    CHECK(state.order(where));
    for (int i = 0; i < 8000; ++i) {
        state.step();
        if (!state.delay && march::distance(state.band, where) < .02) {
            state.step(4 * Hz);
            return;
        }
    }
    CHECK(false);
}

// Accept optional legacy fixtures without depending on a user's save directory.
void legacy(const char* path) {
    std::ifstream in(path, std::ios::binary);
    CHECK(in.good());
    const std::string raw(std::istreambuf_iterator<char>{in}, {});
    const auto record = disk::unpack(raw);
    CHECK(record.status == Status::Valid);
    Story s;
    CHECK(disk::StoryCodec{}.decode(record.body, s) == Status::Valid);
    CHECK(!s.promise.active());
    CHECK(disk::pack(record.generation, disk::StoryCodec{}.encode(s)) == raw);
}

std::string wrap(const std::string& ledger, const std::string& nested) {
    return "ALDER8 PROMISE-1\n" + std::to_string(ledger.size()) + "\n" + ledger + nested;
}

void reject(const Story& active, const std::string& body, Status expected) {
    Story live = active;
    const auto before = live.save();
    CHECK(disk::StoryCodec{}.decode(body, live) == expected);
    CHECK(live.save() == before);
    CHECK(!live.load(disk::pack(1, body)) && live.save() == before);

    // Recompute the outer CRC. The inner failure must still be detected.
    Memory memory;
    memory.slots[0] = disk::pack(10, disk::StoryCodec{}.encode(Story{}));
    memory.slots[1] = disk::pack(11, body);
    disk::StoryJournal<Memory> journal(memory);
    if (expected == Status::Unsupported) {
        CHECK(journal.save(active) == Result::Unsupported);
        CHECK(journal.restore(live) == Result::Unsupported);
        CHECK(live.save() == before);
    } else {
        CHECK(journal.restore(live) == Result::Recovered);
        CHECK(live.save() == Story{}.save());
    }
    CHECK(memory.writes == 0);
}

void verify() {
    Story s;
    CHECK(s.prepareRidge());
    visit(s, ridge::Gate);
    CHECK(s.chooseRidge(2));
    s.step(orchardeconomy::Duration + 1);
    visit(s, milltrade::HomeSquare);
    CHECK(s.unloadRidge());
    visit(s, ridge::Gate);
    CHECK(s.ridgeArrived());
    const auto old = s.save();
    CHECK(disk::unpack(old).body.compare(0, 7, "ALDER7 ") == 0);
    Memory memory;
    disk::StoryJournal<Memory> journal(memory);
    CHECK(journal.save(s) == Result::Saved);
    CHECK(ridgepromise::open(s.promise, s));
    CHECK(s.promise.active());
    const auto bytes = s.save();
    const auto body = disk::StoryCodec{}.encode(s);
    CHECK(body.compare(0, 7, "ALDER8 ") == 0 && disk::pack(1, body) == bytes);
    CHECK(journal.save(s) == Result::Saved);
    Story live;
    CHECK(journal.restore(live) == Result::Loaded && live.save() == bytes);
    CHECK(journal.restore(live, true) == Result::Previous && live.save() == old);
    CHECK(live.load(bytes) && live.save() == bytes);
    CHECK(live.load(old) && !live.promise.active() && live.save() == old);

    std::string ledger, inner;
    CHECK(Story::splitPromise(body, ledger, inner) == Status::Valid);
    const auto nested = disk::pack(1, inner);
    CHECK(wrap(ledger, nested) == body);
    auto damaged = nested;
    damaged.back() ^= 1;
    reject(s, wrap(ledger, damaged), Status::Invalid);
    reject(s, wrap(ledger, disk::pack(2, inner)), Status::Invalid);
    reject(s, wrap(ledger, bytes), Status::Invalid);
    reject(s, wrap(ledger + " 0", nested), Status::Invalid);
    reject(s, wrap("RIDGE-PROMISE 2 " + ledger.substr(16), nested), Status::Unsupported);
    auto impossible = ledger;
    impossible.replace(16, ledger.find(' ',16)-16, std::to_string(s.ticks + 1));
    reject(s, wrap(impossible, nested), Status::Invalid);
    reject(s, body.substr(0, body.size()-1), Status::Invalid);
    reject(s, "ALDER8 PROMISE-1\n0\n" + nested, Status::Invalid);
    reject(s, "ALDER9 " + body.substr(7), Status::Unsupported);
    reject(s, "ALDER8 PROMISE-2\n" + body.substr(body.find('\n')+1), Status::Unsupported);
    reject(s, wrap(ledger, disk::pack(1, "ALDER9 " + inner.substr(7))), Status::Unsupported);
    Story invalid = s;
    invalid.promise.opened = s.ticks + 1;
    CHECK(journal.save(invalid) == Result::InvalidState && memory.writes == 2);
    CHECK(journal.restore(live) == Result::Loaded && live.save() == bytes);
}
} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i)
        legacy(argv[i]);
    verify();
    std::printf("PASS PromiseJournal %d checks, %d legacy files\n", checks, argc - 1);
}

