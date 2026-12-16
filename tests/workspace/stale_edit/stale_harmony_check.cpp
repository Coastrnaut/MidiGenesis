// MG-1623 Qt-free check backlog.cap_0225.ac05_stale_harmony_warning: a part prepared against chords or a key that changed
// since is refused with a warning that names exactly the changed bars of the part, and nothing is stored. No warning for
// a chord outside the part, a chord changed and changed back, a title edit, or a result that changes no note.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/scoped_accept.h"
#include "midigenesis/workspace/stale_edit.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Tick;
using Bars = std::vector<int>;

mg::ChordEvent chord(const Composition& c, int bar, const std::string& symbol, int root) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = symbol;
    e.root = root;
    e.pitchClasses = {root % 12, (root + 4) % 12, (root + 7) % 12};
    return e;
}

// Eight 4/4 bars, one chord and one bass note per bar.
Composition song() {
    Composition c;
    c.title = "Harmony";
    c.timeMap = mg::TimeMap(480);
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "bass";
    for (int b = 0; b < 8; ++b) {
        c.chords.push_back(chord(c, b, "C", 0));
        bass.notes.push_back(mg::Note{c.allocateId(), c.timeMap.barToTick(b), 960, 36, 90});
    }
    c.tracks = {bass};
    return c;
}

// The part: the bass of bars 3-6 an octave higher.
Composition prepared() {
    Composition c = song();
    for (int b = 2; b < 6; ++b) c.tracks[0].notes[static_cast<std::size_t>(b)].pitch += 12;
    return c;
}

int warnings() {
    const Composition base = song(), part = prepared();
    const auto range = changedRange(base, part);
    CHECK(range && range->first == base.timeMap.barToTick(2) && range->second == base.timeMap.barToTick(5) + 960);

    Composition head = base;  // one chord inside the part
    head.chords[4] = chord(head, 4, "F", 5);
    auto f = harmonyFindings(base, head, range->first, range->second);
    CHECK(f.size() == 1 && f[0].kind == ContextKind::Chords && f[0].bars == (Bars{5}));
    CHECK(harmonyWarning(base, head, part) == "The harmony under this part changed after it was prepared: chords bars 5.");

    head.chords[2] = chord(head, 2, "G", 7);  // first bar of the part, and bar 8 outside it
    head.chords[7] = chord(head, 7, "G", 7);
    f = harmonyFindings(base, head, range->first, range->second);
    CHECK(f.size() == 1 && f[0].bars == (Bars{3, 5}));

    head = base;  // the key alone, from bar 5 on
    head.keyChanges.push_back(mg::KeyChange{4, mg::KeySignature{9, base.key.scale}});
    f = harmonyFindings(base, head, range->first, range->second);
    CHECK(f.size() == 1 && f[0].kind == ContextKind::Key && f[0].bars == (Bars{5, 6}));
    CHECK(harmonyWarning(base, head, part).find("key bars 5-6") != std::string::npos);

    head = base;  // the song's key: bars before the part are not named
    head.key.tonic = (head.key.tonic + 2) % 12;
    f = harmonyFindings(base, head, range->first, range->second);
    CHECK(f.size() == 1 && f[0].bars == (Bars{3, 4, 5, 6}));
    return 0;
}

int noWarnings() {
    const Composition base = song(), part = prepared();
    Composition head = base;
    head.chords[0] = chord(head, 0, "F", 5);  // outside the part
    head.chords[7] = chord(head, 7, "F", 5);
    CHECK(harmonyWarning(base, head, part).empty());
    head = base;  // changed and changed back, then a title edit
    head.chords[3] = chord(head, 3, "F", 5);
    head.chords[3] = base.chords[3];
    head.title = "Other";
    CHECK(harmonyWarning(base, head, part).empty());
    head.chords[3] = chord(head, 3, "F", 5);  // a result that changes no note has no bars
    Composition renamed = base;
    renamed.tracks[0].name = "low";
    CHECK(!changedRange(base, renamed) && harmonyWarning(base, head, renamed).empty());
    // a whole new track counts as changed notes
    Composition added = base;
    mg::Track pad;
    pad.id = added.allocateId();
    pad.notes.push_back(mg::Note{added.allocateId(), added.timeMap.barToTick(3), 480, 60, 80});
    added.tracks.push_back(pad);
    CHECK(changedRange(base, added)->first == base.timeMap.barToTick(3));
    CHECK(harmonyWarning(base, head, added).find("chords bars 4") != std::string::npos);
    return 0;
}

// The refusal comes from the workspace service as before; the warning only reads and nothing is stored.
int refusalStoresNothing() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "harmony").take();
    auto put = [&](const Composition& score) {
        auto head = svc.snapshot("main");
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.value().token.str();
        r.proposed = head.value().envelope;
        r.proposed.score = score;
        r.proposed.locks = mg::orch::lockSummaryOf(score);
        r.kind = ChangeKind::ManualEdit;
        r.reason = "edit";
        return svc.commit(r, Actor::user()).ok();
    };
    CHECK(put(song()));
    const auto base = svc.snapshot("main").value();
    const Composition& score = base.envelope.score;
    auto p = mg::edit::makeScopedProposal(score, base.token.str(), prepared(),
                                          mg::edit::RegenScope{{score.tracks[0].id}, score.timeMap.barToTick(2), score.timeMap.barToTick(6)});
    CHECK(p.ok());
    Composition next = score;
    next.chords[2] = chord(next, 2, "Bb", 10);
    CHECK(put(next));
    const std::size_t versions = svc.history("main", 100).value().size();
    auto res = acceptScopedProposal(svc, p.value(), "main", Actor::user());
    CHECK(!res.ok() && res.error().code == "ws.service.stale");
    const auto head = svc.snapshot("main").value();
    CHECK(harmonyWarning(p->base, head.envelope.score, p->scope.begin, p->scope.end).find("chords bars 3.") != std::string::npos);
    CHECK(svc.history("main", 100).value().size() == versions);
    return 0;
}
}  // namespace

MG_TEST_MAIN(stale_harmony_check) {
    if (warnings() || noWarnings() || refusalStoresNothing()) return 1;
    std::puts("stale_harmony_check: OK");
    return 0;
}
