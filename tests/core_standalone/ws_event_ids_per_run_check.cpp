// MG-883 per-run identifiers for pinned studio runs (Qt-free): pinnedRunSeed keeps the seed for ordinal 0 (first runs
// unchanged) and gives a distinct, repeatable seed for every other ordinal; pinnedRunOrdinal counts only the stored
// events created at the pinned millisecond; identifier generators seeded for ordinals 0 and 1 at one fixed clock mint
// no common identifier. MG-5341: every stored event counts, also in a history of more than 1,000,000 events.
#include "mg_test_main.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"
#include "pass_through_reader.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
using namespace mg;
using namespace mg::ws;

struct Mix {
    std::uint64_t state;
    std::uint64_t next() {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
};

IdGenerator pinned(std::int64_t ms, std::uint64_t seed) {
    auto rng = std::make_shared<Mix>(Mix{seed});
    return IdGenerator([ms] { return ms; },
                       [rng](std::uint8_t* buf, std::size_t n) {
                           for (std::size_t i = 0; i < n; ++i) buf[i] = static_cast<std::uint8_t>(rng->next() >> 56);
                           return true;
                       });
}

void appendAt(MemoryWorkspaceStore& store, IdGenerator& ids, std::int64_t ms) {
    auto tx = store.write();
    check(tx.ok(), "write transaction");
    if (!tx.ok()) return;
    auto id = ids.next<IdKind::Event>();
    check(id.ok(), "event id");
    check(tx.value()->appendEvent(EventRecord{id.value(), "test.event", std::nullopt, "{}", UtcTime{ms}}).ok(), "append event");
    check(tx.value()->commit().ok(), "commit");
}

std::uint64_t ordinal(MemoryWorkspaceStore& store, std::int64_t ms) {
    auto rd = store.read();
    check(rd.ok(), "read");
    if (!rd.ok()) return 999;
    auto n = pinnedRunOrdinal(*rd.value(), UtcTime{ms});
    check(n.ok(), "pinnedRunOrdinal ok");
    return n.ok() ? n.value() : 999;
}

// MG-5341: answers like a song of 1,000,002 events whose two oldest were created at `clock`. It lists the newest `limit`
// events, so it holds these two only when it is asked for enough. The million others would not count and are left out.
class LongHistory final : public PassThroughReader {
public:
    static constexpr std::size_t kStored = 1000002;
    std::vector<EventRecord> oldest;
    bool broken = false;
    Result<std::vector<EventRecord>> events(std::size_t limit) override {
        if (broken) return Error{"ws.store.planted", "the events cannot be read"};
        const std::size_t others = kStored - oldest.size();
        const std::size_t seen = limit > others ? std::min(limit - others, oldest.size()) : 0;
        return std::vector<EventRecord>(oldest.begin(), oldest.begin() + static_cast<std::ptrdiff_t>(seen));
    }
};
}  // namespace

MG_TEST_MAIN(ws_event_ids_per_run_check) {
    // Seeds: ordinal 0 keeps the seed; ordinals 1..64 give 64 distinct, repeatable seeds, none equal to the seed.
    check(pinnedRunSeed(7, 0) == 7, "ordinal 0 keeps the seed");
    check(pinnedRunSeed(0, 0) == 0, "ordinal 0 keeps seed 0");
    std::set<std::uint64_t> seeds;
    for (std::uint64_t k = 1; k <= 64; ++k) {
        check(pinnedRunSeed(7, k) == pinnedRunSeed(7, k), "repeatable seed");
        check(pinnedRunSeed(7, k) != 7, "ordinal > 0 changes the seed");
        seeds.insert(pinnedRunSeed(7, k));
    }
    check(seeds.size() == 64, "64 distinct seeds");
    check(pinnedRunSeed(7, 1) != pinnedRunSeed(8, 1), "the seed still matters");

    // Ordinal: only events created at the pinned millisecond count.
    const std::int64_t t = 1767225600000;  // 2026-01-01T00:00:00Z
    MemoryWorkspaceStore store;
    IdGenerator fresh;
    check(ordinal(store, t) == 0, "empty store: ordinal 0");
    appendAt(store, fresh, t + 1);
    check(ordinal(store, t) == 0, "an event at another ms does not count");
    appendAt(store, fresh, t);
    check(ordinal(store, t) == 1, "one event at the pinned ms");
    appendAt(store, fresh, t);
    check(ordinal(store, t) == 2, "two events at the pinned ms");
    check(ordinal(store, t + 1) == 1, "ordinal of the other ms");

    // Identifiers: the first run's stream is unchanged; the second run's stream shares no identifier with it.
    auto a = pinned(t, pinnedRunSeed(7, 0));
    auto a2 = pinned(t, 7);
    auto b = pinned(t, pinnedRunSeed(7, 1));
    std::set<std::string> first;
    bool same = true;
    for (int i = 0; i < 1000; ++i) {
        auto x = a.next<IdKind::Event>().take().str();
        same = same && x == a2.next<IdKind::Event>().take().str();
        first.insert(x);
    }
    check(same, "ordinal 0 mints exactly the unsalted stream");
    int common = 0;
    for (int i = 0; i < 1000; ++i) common += first.count(b.next<IdKind::Event>().take().str()) ? 1 : 0;
    check(common == 0, "ordinal 1 mints no identifier of ordinal 0");

    // MG-5341: a third run after more than 1,000,000 other events still counts the events of the first two.
    {
        LongHistory longSong;
        auto rd = store.read();
        check(rd.ok(), "read for the long history");
        if (rd.ok()) longSong.in = std::move(rd).take();
        for (int i = 0; i < 2; ++i) longSong.oldest.push_back(EventRecord{fresh.next<IdKind::Event>().take(), "test.event", std::nullopt, "{}", UtcTime{t}});
        auto n = pinnedRunOrdinal(longSong, UtcTime{t});
        check(n.ok() && n.value() == 2, "a long history: both events at the pinned ms count");
        auto other = pinnedRunOrdinal(longSong, UtcTime{t + 1});
        check(other.ok() && other.value() == 0, "a long history: no event at another ms");
        std::set<std::string> earlier = first;
        auto second = pinned(t, pinnedRunSeed(7, 1));
        for (int i = 0; i < 1000; ++i) earlier.insert(second.next<IdKind::Event>().take().str());
        auto third = pinned(t, pinnedRunSeed(7, n.ok() ? n.value() : 0));
        int again = 0;
        for (int i = 0; i < 1000; ++i) again += earlier.count(third.next<IdKind::Event>().take().str()) ? 1 : 0;
        check(again == 0, "a long history: the third run mints no identifier of the first two");
        longSong.broken = true;
        auto unread = pinnedRunOrdinal(longSong, UtcTime{t});
        check(!unread.ok() && unread.error().code == "ws.store.planted", "events that cannot be read: the error is passed on");
    }

    if (failures) {
        std::printf("ws_event_ids_per_run_check: FAILED (%d)\n", failures);
        return 1;
    }
    std::printf("ws_event_ids_per_run_check: OK (seeds, ordinal, 1000 identifiers per run)\n");
    return 0;
}
