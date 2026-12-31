// MG-1619 (CAP-0225 AC-1), Qt-free: the history's section filter finds every version that changed what sounds in a
// section: a note sustained into it, a tempo change in it, a key change at its first bar, a changed opening key that governs
// it, and (as before) a note that starts in it. A note that ends exactly where the section starts does not count.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <set>
#include <string>

#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
constexpr Tick kBar = 1920;  // 4/4 at 480 ticks per quarter

Result<CommitResult> apply(WorkspaceService& s, const std::function<void(Composition&)>& change) {
    auto snap = s.snapshot("main");
    if (!snap.ok()) return snap.error();
    Composition score = snap->envelope.score;
    change(score);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap->token.str();
    auto env = envelopeFromScore(score, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

void addNote(Composition& c, Tick start, Tick duration, int pitch) {
    c.tracks[0].notes.push_back({c.allocateId(), start, duration, pitch, 80});
    c.tracks[0].sortEvents();
}

std::set<std::uint64_t> found(const HistoryIndex& idx, const std::string& section, std::uint64_t after) {
    HistoryQuery q;
    q.section = section;
    q.limit = 1000;
    std::set<std::uint64_t> out;
    auto page = idx.query(q);
    if (!page.ok()) return {0};
    for (const auto& e : page->entries)
        if (e.sequence > after) out.insert(e.sequence);
    auto scan = scanHistory(idx.entries(), idx.branches(), q);  // the reference scan agrees with the index
    if (!scan.ok() || scan->entries != page->entries) return {0};
    return out;
}
}  // namespace

MG_TEST_MAIN(take_filter_check) {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Takes").take();
    auto created = apply(svc, [](Composition& c) {
        c.title = "Takes";
        c.sections = {{"Intro", "intro", 0, 8}, {"Chorus", "chorus", 8, 8}};
        Track t;
        t.id = c.allocateId();
        t.name = "Keys";
        c.tracks.push_back(t);
        addNote(c, 0, 480, 60);
    });
    CHECK(created.ok());
    const std::uint64_t base = svc.snapshot("main")->token.sequence;
    std::uint64_t seq[7] = {};
    auto step = [&](int i, const std::function<void(Composition&)>& f) {
        auto r = apply(svc, f);
        if (!r.ok()) std::fprintf(stderr, "step %d: %s\n", i, r.error().message.c_str());
        seq[i] = r.ok() ? svc.snapshot("main")->token.sequence : 0;
        return r.ok();
    };
    CHECK(step(1, [](Composition& c) { c.key = KeySignature{2, "minor"}; }));               // opening key: every section
    CHECK(step(2, [](Composition& c) { c.timeMap.setTempo(9 * kBar, 90.0); }));                // tempo change in the chorus
    CHECK(step(3, [](Composition& c) { c.keyChanges.push_back({8, KeySignature{7, "major"}}); }));  // key change at its first bar
    CHECK(step(4, [](Composition& c) { addNote(c, 6 * kBar, 4 * kBar, 48); }));                // pad from bar 6 sounding into it
    CHECK(step(5, [](Composition& c) { addNote(c, 10 * kBar, 480, 67); }));                    // a note that starts in it
    CHECK(step(6, [](Composition& c) { addNote(c, 2 * kBar, 6 * kBar, 55); }));                // control: ends exactly at bar 8
    auto idx = HistoryIndex::build(svc);
    CHECK(idx.ok());
    const auto chorus = found(idx.value(), "Chorus", base);
    for (auto s : chorus) std::printf("chorus: version %llu\n", static_cast<unsigned long long>(s));
    CHECK((chorus == std::set<std::uint64_t>{seq[1], seq[2], seq[3], seq[4], seq[5]}));
    const auto intro = found(idx.value(), "Intro", base);
    CHECK((intro == std::set<std::uint64_t>{seq[1], seq[4], seq[6]}));
    CHECK((found(idx.value(), "bar:8", base) == chorus));
    std::printf("take_filter_check: OK\n");
    return 0;
}
