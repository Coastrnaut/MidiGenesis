// Qt-free manual edit autosave check (MG-342): links only mg_core and runs in every preset including core-only.
// Simulated milliseconds throughout (no real waiting). Oracles are read back from the store through a fresh service
// snapshot, independent of the autosave object: number of versions, head sequence and head score.
// Covers: debounce (one edit -> one version at 500 ms, none before), bursts (owner decision 2026-12-01, "Separate undo
// steps": 10 edits -> 10 versions in order, each its own undo step, stored by one durable write transaction after the
// pause), compose then edit within the pause (one undo reverts exactly the edit),
// the maximum delay under continuous editing, option bounds, debounce 0 (MG-327 per-gesture behaviour), previews
// (500 updates over 10 minutes -> 0 writes, tracker untouched, cancel restores, completion stores once), the badge
// oracle at every step ("saved" names the stored head), sticky storage failure (pending kept, critical persistence
// unavailable, no timer retry, explicit retry stores), refusals (locked material, read-only store) that discard the
// pending copy without a failure, no-change edits, and flush before undo.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/autosave.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

static_assert(kDefaultAutosaveDebounceMs == 500);
static_assert(kDefaultAutosaveMaxDelayMs == 2000);
static_assert(kMaxAutosaveDebounceMs == 2000 && kMaxAutosaveMaxDelayMs == 10000);

mg::Composition seed() {
    mg::Composition c;
    c.title = "Autosave";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Composition moved(mg::Composition c, int by, std::size_t note = 0) {
    c.tracks.front().notes[note].pitch += by;
    return c;
}

std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }

// Counts the write transactions the service opens (the durable-write oracle for batching).
class CountingStore final : public WorkspaceStore {
public:
    explicit CountingStore(WorkspaceStore& inner) : inner_(inner) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner_.read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override {
        ++writes;
        return inner_.write();
    }
    bool readOnly() const override { return inner_.readOnly(); }
    std::size_t writes = 0;

private:
    WorkspaceStore& inner_;
};

struct Fixture {
    MemoryWorkspaceStore store;
    CountingStore counted{store};
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    bool init() {
        auto s = WorkspaceService::create(counted, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        return bridge->edit(seed(), "seed").ok() && bridge->refresh().ok();
    }
    // Independent oracle: a fresh snapshot of the stored head.
    std::uint64_t headSequence() {
        auto s = svc->snapshot("main");
        return s.ok() ? s->token.sequence : 0;
    }
    std::string headScore() {
        auto s = svc->snapshot("main");
        return s.ok() ? canonical(s->envelope.score) : std::string();
    }
    std::size_t versions() {
        auto h = svc->history("main", kMaxHistoryLimit);
        return h.ok() ? h->size() : 0;
    }
};

// The badge must never claim "saved" for anything but the stored head.
int badgeTruthful(Fixture& f, const EditAutosave& a) {
    const SaveBadge b = saveBadge(f.tracker.view());
    if (b.state == BadgeState::Saved) {
        CHECK(b.version && *b.version == f.headSequence());
        CHECK(!a.hasPending());
        CHECK(b.text == "Saved (version " + std::to_string(f.headSequence()) + ")");
    }
    if (a.hasPending() && b.state != BadgeState::Failed && b.state != BadgeState::Saving) CHECK(b.state == BadgeState::Pending);
    return 0;
}

int checkOptions() {
    Fixture f;
    CHECK(f.init());
    CHECK(validateAutosaveOptions({}).ok());
    CHECK(validateAutosaveOptions({0, 0}).ok());
    CHECK(validateAutosaveOptions({2000, 10000}).ok());
    for (AutosaveOptions bad : {AutosaveOptions{-1, 2000}, AutosaveOptions{2001, 3000}, AutosaveOptions{500, 400},
                                AutosaveOptions{500, 10001}}) {
        auto st = validateAutosaveOptions(bad);
        CHECK(!st.ok() && st.error().code == "ws.autosave.options");
        auto c = EditAutosave::create(*f.bridge, f.tracker, bad);
        CHECK(!c.ok() && c.error().code == "ws.autosave.options");
    }
    CHECK(flushOutcomeName(FlushOutcome::NoChange) == "no_change" && badgeStateName(BadgeState::Saved) == "saved");
    return 0;
}

int checkSingleEditDebounce() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    CHECK(a.ok());
    const std::size_t before = f.versions();
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Clean && saveBadge(f.tracker.view()).text == "No changes");
    const mg::Composition edited = moved(a->working(), 2);
    CHECK(a->completed(edited, "move note", 1000).outcome == FlushOutcome::Nothing);
    CHECK(a->hasPending() && canonical(a->shown()) == canonical(edited));
    CHECK(a->deadline() && *a->deadline() == 1500);
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Pending && saveBadge(f.tracker.view()).text == "Unsaved changes");
    if (badgeTruthful(f, a.value())) return 1;
    CHECK(a->tick(1499).outcome == FlushOutcome::Nothing);  // not yet due: nothing written
    CHECK(f.versions() == before && a->writesAttempted() == 0);
    auto r = a->tick(1500);
    CHECK(r.outcome == FlushOutcome::Committed && r.commit);
    CHECK(f.versions() == before + 1 && f.headScore() == canonical(edited));
    CHECK(!a->hasPending() && !a->deadline());
    const SaveBadge b = saveBadge(f.tracker.view());
    CHECK(b.state == BadgeState::Saved && b.version && *b.version == r.commit->token.sequence);
    if (badgeTruthful(f, a.value())) return 1;
    auto h = f.svc->history("main", 1);
    CHECK(h.ok() && h->front().record.reason == "move note" && h->front().record.author == "user");
    CHECK(a->tick(100000).outcome == FlushOutcome::Nothing && f.versions() == before + 1);
    return 0;
}

int checkBurstAndMaxDelay() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::size_t before = f.versions();
    std::int64_t t = 0;
    for (int i = 0; i < 10; ++i, t += 100) {
        a->completed(moved(a->working(), 1, static_cast<std::size_t>(i) % 4), "nudge " + std::to_string(i), t);
        CHECK(a->tick(t).outcome == FlushOutcome::Nothing);
        if (badgeTruthful(f, a.value())) return 1;
    }
    const std::string finalScore = canonical(a->working());
    CHECK(a->deadline() && *a->deadline() == 900 + 500);
    CHECK(a->pendingLabel().find("nudge 0") != std::string::npos && a->pendingLabel().find("nudge 9") != std::string::npos);
    CHECK(a->pendingSteps() == 10);
    const std::size_t writesBefore = f.counted.writes;
    auto burst = a->tick(1400);
    CHECK(burst.outcome == FlushOutcome::Committed && burst.commits.size() == 10);
    // Owner decision 2026-12-01 ("Separate undo steps"): every edit is its own version, in order, with its own label;
    // the durable write is still one batch (one store attempt, one write transaction).
    CHECK(f.versions() == before + 10 && f.headScore() == finalScore && a->writesAttempted() == 1);
    CHECK(f.counted.writes == writesBefore + 1);
    {
        auto h = f.svc->history("main", 10);
        CHECK(h.ok() && h->size() == 10);
        for (std::size_t i = 0; i < 10; ++i) CHECK(h->at(i).record.reason == "nudge " + std::to_string(9 - i));  // newest first
        for (std::size_t i = 0; i + 1 < 10; ++i) CHECK(h->at(i).record.sequence == h->at(i + 1).record.sequence + 1);
    }
    CHECK(f.bridge->undoState().undoDepth >= 10);

    // Continuous edits every 300 ms never pause for 500 ms: the maximum delay stores at first + 2000.
    const std::size_t mid = f.versions();
    t = 10000;
    bool stored = false;
    for (int i = 0; i < 12; ++i, t += 300) {
        a->completed(moved(a->working(), 1), "drift", t);
        if (a->tick(t).outcome == FlushOutcome::Committed) {
            CHECK(t >= 12000 && t < 12300);
            stored = true;
        }
    }
    CHECK(stored && f.versions() >= mid + 1);

    // Many long labels stay within the service bound.
    for (int i = 0; i < 300; ++i) a->completed(moved(a->working(), i % 2 ? -1 : 1), std::string(40, 'x') + std::to_string(i), t);
    CHECK(a->pendingLabel().size() <= kMaxAutosaveLabelBytes);
    CHECK(a->pendingLabel().find("more)") != std::string::npos);
    CHECK(a->flush().outcome == FlushOutcome::Committed);
    return 0;
}

int checkDebounceZero() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker, {0, 0});
    CHECK(a.ok());
    const std::size_t before = f.versions();
    for (int i = 0; i < 5; ++i) {
        auto r = a->completed(moved(a->working(), 1), "gesture", i);
        CHECK(r.outcome == FlushOutcome::Committed && !a->hasPending());
        CHECK(f.versions() == before + static_cast<std::size_t>(i) + 1);  // one version per gesture (MG-327)
        if (badgeTruthful(f, a.value())) return 1;
    }
    return 0;
}

int checkPreviewTransient() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::size_t before = f.versions();
    const std::uint64_t seq = f.headSequence();
    const std::string stored = f.headScore();
    const SaveView v0 = f.tracker.view();
    a->beginPreview(moved(a->working(), 1));
    for (int i = 0; i < 500; ++i) {
        a->updatePreview(moved(a->working(), i % 12));
        CHECK(a->tick(static_cast<std::int64_t>(i) * 1200).outcome == FlushOutcome::Nothing);  // 10 simulated minutes
    }
    CHECK(a->previewing() && !a->hasPending() && !a->deadline());
    CHECK(a->writesAttempted() == 0 && f.versions() == before && f.headSequence() == seq);
    const SaveView v1 = f.tracker.view();
    CHECK(v1.state == v0.state && v1.commits == v0.commits && v1.failures == v0.failures);
    CHECK(canonical(a->shown()) != stored);  // the preview is what is shown...
    a->cancelPreview();
    CHECK(!a->previewing() && canonical(a->shown()) == stored && canonical(a->working()) == stored);  // ...until cancelled
    CHECK(f.versions() == before);

    // A second preview replaces the first; a pending edit keeps its schedule under a preview.
    a->completed(moved(a->working(), 3), "edit", 0);
    a->beginPreview(moved(a->working(), 1));
    a->beginPreview(moved(a->working(), 2));
    CHECK(canonical(a->shown()) == canonical(moved(a->working(), 2)));
    CHECK(a->deadline() && *a->deadline() == 500);
    CHECK(a->tick(500).outcome == FlushOutcome::Committed);
    CHECK(f.headScore() == canonical(a->working()) && a->previewing());  // stored the pending edit, not the preview

    // Releasing the drag completes the edit: stored once after the debounce.
    const std::size_t mid = f.versions();
    const mg::Composition released = moved(a->working(), 5);
    a->updatePreview(released);
    a->completed(released, "drag note", 1000);
    CHECK(!a->previewing());
    CHECK(a->tick(1500).outcome == FlushOutcome::Committed && f.versions() == mid + 1 && f.headScore() == canonical(released));
    return 0;
}

int checkStorageFailure() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::size_t before = f.versions();
    const mg::Composition edited = moved(a->working(), 4);
    a->completed(edited, "edit", 0);
    f.store.failNextCommitForTest();
    auto r = a->tick(500);
    CHECK(r.outcome == FlushOutcome::Failed && r.error && !isRefusal(*r.error));
    CHECK(a->hasPending() && canonical(a->shown()) == canonical(edited));  // the edit is still shown and pending
    CHECK(f.versions() == before);                                           // nothing partial stored
    const SaveBadge b = saveBadge(f.tracker.view());
    CHECK(b.state == BadgeState::Failed && b.retryOffered && b.text.rfind("Save failed: ", 0) == 0 && !b.version);
    CHECK(!f.tracker.criticalPersistenceAvailable());  // paid work pauses (MG-337)
    CHECK(!a->deadline());
    CHECK(a->tick(60000).outcome == FlushOutcome::Nothing && a->writesAttempted() == 1);  // no timer retry loop
    auto rr = a->retry();
    CHECK(rr.outcome == FlushOutcome::Committed && f.versions() == before + 1 && f.headScore() == canonical(edited));
    CHECK(f.tracker.criticalPersistenceAvailable() && saveBadge(f.tracker.view()).state == BadgeState::Saved);
    if (badgeTruthful(f, a.value())) return 1;

    // A new completed edit after a failure re-arms the deadline.
    a->completed(moved(a->working(), 1), "e1", 1000);
    f.store.failNextCommitForTest();
    CHECK(a->tick(1500).outcome == FlushOutcome::Failed);
    a->completed(moved(a->working(), 1), "e2", 2000);
    CHECK(a->deadline() && *a->deadline() == 2500);
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Failed);  // sticky until a store succeeds
    CHECK(a->tick(2500).outcome == FlushOutcome::Committed && saveBadge(f.tracker.view()).state == BadgeState::Saved);
    return 0;
}

int checkRefusals() {
    Fixture f;
    CHECK(f.init());
    // Lock note 1 (the person's lock change), then an autosaved edit of it is refused and discarded.
    mg::Composition locked = f.bridge->score();
    locked.tracks.front().notes[1].locked = true;
    CHECK(f.bridge->edit(locked, "lock").ok());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::size_t before = f.versions();
    const std::string stored = f.headScore();
    a->completed(moved(a->working(), 1, 1), "edit locked", 0);
    auto r = a->tick(500);
    CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.locked" && isRefusal(*r.error));
    CHECK(!a->hasPending() && canonical(a->shown()) == stored && f.versions() == before);
    CHECK(f.tracker.criticalPersistenceAvailable() && saveBadge(f.tracker.view()).state != BadgeState::Failed);

    // An edit that changes nothing: no version.
    a->completed(a->working(), "nothing", 1000);
    CHECK(a->tick(1500).outcome == FlushOutcome::NoChange && f.versions() == before && !a->hasPending());
    CHECK(saveBadge(f.tracker.view()).state != BadgeState::Pending);

    // Read-only store: refused, nothing written.
    f.store.setReadOnly(true);
    a->completed(moved(a->working(), 1, 0), "read only", 2000);
    auto ro = a->tick(2500);
    CHECK(ro.outcome == FlushOutcome::Refused && ro.error && ro.error->code == "ws.service.read_only");
    CHECK(f.versions() == before && !a->hasPending() && f.tracker.criticalPersistenceAvailable());
    return 0;
}

// Owner decision 2026-12-01 ("Separate undo steps"): with the default 500 ms pause, a compose followed by an edit 100 ms
// later are two versions and two undo steps; one undo reverts exactly the edit, the next one the compose. Both versions
// are stored by one durable write transaction.
int checkSeparateUndoSteps() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);  // default options: 500 ms pause
    CHECK(a.ok() && a->options().debounceMs == kDefaultAutosaveDebounceMs);
    const std::string seeded = f.headScore();
    const std::size_t before = f.versions();
    mg::Composition composed = seed();
    composed.title = "Composed";
    for (auto& n : composed.tracks.front().notes) n.pitch += 12;
    CHECK(a->completed(composed, "compose", 0).outcome == FlushOutcome::Nothing);
    const mg::Composition edited = moved(a->working(), 1, 2);
    CHECK(a->completed(edited, "move note", 100).outcome == FlushOutcome::Nothing);  // within the pause
    CHECK(a->pendingSteps() == 2 && canonical(a->shown()) == canonical(edited));
    CHECK(f.versions() == before);  // nothing stored inside the pause
    const std::size_t writesBefore = f.counted.writes;
    auto r = a->tick(600);
    CHECK(r.outcome == FlushOutcome::Committed && r.commits.size() == 2 && r.commit);
    CHECK(r.commit->token == r.commits.back().token && r.commits.front().sequence + 1 == r.commits.back().sequence);
    CHECK(f.counted.writes == writesBefore + 1 && a->writesAttempted() == 1);  // one durable write for both
    CHECK(f.versions() == before + 2 && f.headScore() == canonical(edited));
    const SaveBadge b = saveBadge(f.tracker.view());
    CHECK(b.state == BadgeState::Saved && b.version && *b.version == f.headSequence());
    {
        auto h = f.svc->history("main", 2);
        CHECK(h.ok() && h->size() == 2 && h->at(0).record.reason == "move note" && h->at(1).record.reason == "compose");
    }
    CHECK(f.bridge->canUndo() && f.bridge->undo().ok());
    CHECK(f.headScore() == canonical(composed));  // exactly the edit was reverted; the compose remains
    CHECK(f.bridge->canUndo() && f.bridge->undo().ok());
    CHECK(f.headScore() == seeded);  // the second undo reverts the compose
    CHECK(f.bridge->canRedo() && f.bridge->redo().ok() && f.headScore() == canonical(composed));

    // A step equal to its predecessor stores no version of its own; the others still do.
    a->completed(moved(a->working(), 2), "a", 1000);
    a->completed(a->working(), "same", 1050);
    a->completed(moved(a->working(), 3), "b", 1100);
    const std::size_t mid = f.versions();
    auto r2 = a->flush();
    CHECK(r2.outcome == FlushOutcome::Committed && r2.commits.size() == 2 && f.versions() == mid + 2);

    // A refused step refuses the whole batch (all or nothing, as one stored copy was before): nothing is stored.
    mg::Composition locked = f.bridge->score();
    locked.tracks.front().notes[1].locked = true;
    CHECK(f.bridge->edit(locked, "lock").ok());
    const std::size_t pre = f.versions();
    const std::string stored = f.headScore();
    a->completed(moved(a->working(), 1, 0), "fine", 2000);
    a->completed(moved(a->working(), 1, 1), "edit locked", 2050);
    auto rl = a->flush();
    CHECK(rl.outcome == FlushOutcome::Refused && rl.error && rl.error->code == "ws.service.locked");
    CHECK(f.versions() == pre && f.headScore() == stored && !a->hasPending());

    // A storage failure keeps every step pending, in order; the retry stores them as separate versions.
    a->completed(moved(a->working(), 1, 0), "s1", 3000);
    a->completed(moved(a->working(), 1, 2), "s2", 3050);
    f.store.failNextCommitForTest();
    CHECK(a->flush().outcome == FlushOutcome::Failed && a->pendingSteps() == 2 && f.versions() == pre);
    auto rr = a->retry();
    CHECK(rr.outcome == FlushOutcome::Committed && rr.commits.size() == 2 && f.versions() == pre + 2);
    return 0;
}

int checkFlushBeforeUndo() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::string original = f.headScore();
    const std::size_t before = f.versions();
    a->completed(moved(a->working(), 7), "edit", 0);
    CHECK(a->flush().outcome == FlushOutcome::Committed);  // the studio flushes before undo
    CHECK(f.bridge->canUndo() && f.bridge->undo().ok());
    CHECK(f.versions() == before + 2 && f.headScore() == original);
    CHECK(a->flush().outcome == FlushOutcome::Nothing);
    return 0;
}

// MG-547 (fix of the MG-545 drag-release measurement): the asynchronous store. The writer thread is simulated by calling
// storeEdit on the same service between takeDue and finishAsync (the threading itself is covered by the GUI test).
int checkAsyncStore() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    a->setAsyncStore(true);
    const std::size_t before = f.versions();
    const mg::Composition first = moved(a->working(), 2);
    CHECK(a->completed(first, "drag 1", 1000).outcome == FlushOutcome::Nothing);
    CHECK(!a->takeDue(1499) && f.versions() == before);  // not yet due
    const mg::Composition* shownObject = &a->shown();
    auto job = a->takeDue(1500);
    CHECK(job && job->ticket == 1 && job->steps.size() == 1 && job->steps[0].label == "drag 1" && job->baseToken == f.bridge->token());
    CHECK(a->storing() && a->hasPending() && &a->shown() == shownObject);  // same object shown while in flight
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Saving && saveBadge(f.tracker.view()).text == "Saving...");
    CHECK(!a->takeDue(99999, true));  // one store in flight at a time
    // A second gesture while the first is stored.
    const mg::Composition second = moved(first, 3, 1);
    a->completed(second, "drag 2", 1600);
    const mg::Composition* secondObject = &a->shown();
    auto busy = a->flush();
    CHECK(busy.outcome == FlushOutcome::Failed && busy.error && busy.error->code == "ws.autosave.busy" && f.versions() == before);
    auto stored = storeEdit(*f.svc, *job);  // writer thread
    CHECK(stored.ok() && stored->sameAsEdited);
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Saving);  // not saved before the answer is applied
    CHECK(a->finishAsync(job->ticket + 7, stored).outcome == FlushOutcome::Nothing);  // unknown ticket: ignored
    auto fin = a->finishAsync(job->ticket, std::move(stored));
    CHECK(fin.outcome == FlushOutcome::Committed && !fin.shownReplaced);
    CHECK(f.versions() == before + 1 && f.headScore() == canonical(first));      // one version for the first gesture
    CHECK(f.bridge->token() == f.svc->snapshot("main")->token.str());           // head adopted, not re-read
    CHECK(a->hasPending() && &a->shown() == secondObject);                        // the second gesture is still pending
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Pending);             // never "saved" while it waits
    if (badgeTruthful(f, a.value())) return 1;
    auto job2 = a->takeDue(1600 + 500);
    CHECK(job2 && job2->steps.size() == 1 && job2->steps[0].label == "drag 2");
    auto fin2 = a->finishAsync(job2->ticket, storeEdit(*f.svc, *job2));
    CHECK(fin2.outcome == FlushOutcome::Committed && f.versions() == before + 2 && f.headScore() == canonical(second));
    CHECK(!a->hasPending() && &a->shown() == secondObject);  // the stored copy stays the shown object
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Saved);
    if (badgeTruthful(f, a.value())) return 1;
    CHECK(a->writesAttempted() == 2);

    // Stale: another writer committed while the copy was in flight -> refused. MG-4265: the edit made meanwhile is held
    // on its own version and kept when its own store is refused as well; taken out, the other writer's head is shown.
    a->completed(moved(a->working(), 1), "drag 3", 3000);
    auto job3 = a->takeDue(0, true);
    CHECK(job3);
    a->completed(moved(a->working(), 1, 2), "drag 4", 3100);
    auto other = DocumentBridge::attach(*f.svc);
    CHECK(other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok());
    const std::size_t afterOther = f.versions();
    auto st = storeEdit(*f.svc, *job3);
    CHECK(!st.ok() && st.error().code == "ws.service.stale");
    auto fin3 = a->finishAsync(job3->ticket, std::move(st));
    CHECK(fin3.outcome == FlushOutcome::Refused && !fin3.shownReplaced && a->pendingLabel() == "drag 3; drag 4" && !a->deadline());
    CHECK(f.versions() == afterOther);
    CHECK(a->flush().outcome == FlushOutcome::Refused && a->pendingLabel() == "drag 3; drag 4" && f.versions() == afterOther);
    a->releaseKept();
    auto held = a->flush();
    CHECK(held.outcome == FlushOutcome::Refused && held.shownReplaced && !a->hasPending());
    CHECK(f.versions() == afterOther && canonical(a->shown()) == f.headScore());  // the other writer's head is shown

    // Storage failure: sticky, the newest copy stays pending (not re-armed); an explicit forced store succeeds.
    const mg::Composition fifth = moved(a->working(), 2, 0);
    a->completed(fifth, "drag 5", 4000);
    auto job5 = a->takeDue(0, true);
    CHECK(job5);
    f.store.failNextCommitForTest();
    auto fin5 = a->finishAsync(job5->ticket, storeEdit(*f.svc, *job5));
    CHECK(fin5.outcome == FlushOutcome::Failed && fin5.error && !isRefusal(*fin5.error));
    CHECK(a->hasPending() && !a->storing() && canonical(a->shown()) == canonical(fifth) && !a->deadline());
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Failed && f.versions() == afterOther);
    auto job6 = a->takeDue(0, true);
    CHECK(job6 && job6->steps.size() == 1 && job6->steps[0].label == "drag 5");
    CHECK(a->finishAsync(job6->ticket, storeEdit(*f.svc, *job6)).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == afterOther + 1 && saveBadge(f.tracker.view()).state == BadgeState::Saved);

    // A copy equal to the head: no change, no version.
    a->completed(a->working(), "same", 5000);
    auto job7 = a->takeDue(0, true);
    CHECK(job7);
    CHECK(a->finishAsync(job7->ticket, storeEdit(*f.svc, *job7)).outcome == FlushOutcome::NoChange && !a->hasPending());
    CHECK(f.versions() == afterOther + 1);

    // Owner decision 2026-12-01 ("Separate undo steps") on the writer path: a compose and an edit 100 ms later are one
    // job with two steps, stored by storeEdit as two versions in one write transaction; one undo reverts exactly the edit.
    mg::Composition composed = a->working();
    for (auto& n : composed.tracks.front().notes) n.pitch += 12;
    a->completed(composed, "compose", 6000);
    const mg::Composition edit = moved(composed, 1, 2);
    a->completed(edit, "move note", 6100);
    CHECK(a->pendingSteps() == 2 && !a->takeDue(6599));
    auto job8 = a->takeDue(6600);
    CHECK(job8 && job8->steps.size() == 2 && job8->steps[0].label == "compose" && job8->steps[1].label == "move note");
    const std::size_t pre8 = f.versions();
    const std::size_t writes8 = f.counted.writes;
    auto st8 = storeEdit(*f.svc, *job8);
    CHECK(st8.ok() && st8->commits.size() == 2 && st8->sameAsEdited && f.counted.writes == writes8 + 1);
    auto fin8 = a->finishAsync(job8->ticket, std::move(st8));
    CHECK(fin8.outcome == FlushOutcome::Committed && fin8.commits.size() == 2 && f.versions() == pre8 + 2);
    CHECK(f.bridge->undoState().canUndo() && f.bridge->undo().ok() && f.headScore() == canonical(composed));

    // A storage failure on the writer keeps both steps pending, in order; the retry stores them separately.
    a->completed(moved(a->working(), 1, 0), "s1", 7000);
    auto job9 = a->takeDue(0, true);
    a->completed(moved(a->working(), 1, 3), "s2", 7050);  // made while s1 is in flight
    f.store.failNextCommitForTest();
    const std::size_t pre9 = f.versions();
    CHECK(job9 && a->finishAsync(job9->ticket, storeEdit(*f.svc, *job9)).outcome == FlushOutcome::Failed);
    CHECK(a->pendingSteps() == 2 && f.versions() == pre9);
    auto job10 = a->takeDue(0, true);
    CHECK(job10 && job10->steps.size() == 2 && job10->steps[0].label == "s1" && job10->steps[1].label == "s2");
    CHECK(a->finishAsync(job10->ticket, storeEdit(*f.svc, *job10)).outcome == FlushOutcome::Committed && f.versions() == pre9 + 2);
    return 0;
}

// MG-4132 FR-007: the store before an action (keep mode) never throws a refused edit away and never writes it over a
// newer version. Stale (a store on this thread and one on the writer thread) and locked refusals keep every step
// pending and shown; the other writer's version stays the head however often the store runs again; the head is not
// re-read under the edit; a change that nobody else made is still confirmed (MG-563); off again, a refusal discards.
int checkKeepOnRefusal() {
    {
        Fixture f;
        CHECK(f.init());
        auto a = EditAutosave::create(*f.bridge, f.tracker);
        const std::string ownBase = f.bridge->token();
        const mg::Composition mine = moved(a->working(), 1, 0);
        a->completed(mine, "softer", 0);
        auto other = DocumentBridge::attach(*f.svc);
        CHECK(other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok());
        const std::string theirs = f.headScore();
        const std::size_t versions = f.versions();
        a->setKeepOnRefusal(true);
        for (int i = 0; i < 2; ++i) {
            auto r = a->flush();
            CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.stale");
            CHECK(a->hasPending() && a->pendingSteps() == 1 && canonical(a->shown()) == canonical(mine));
            CHECK(!r.shownReplaced && f.bridge->token() == ownBase);  // still bound to its own version
            CHECK(f.headScore() == theirs && f.versions() == versions);
            CHECK(saveBadge(f.tracker.view()).state == BadgeState::Failed && !a->deadline());  // sticky, no timer retry
        }
        a->setKeepOnRefusal(false);
        CHECK(a->keptAfterRefusal());
        const mg::Composition later = moved(a->working(), 1, 2);
        a->completed(later, "later", 1000);  // an edit on top of the kept one: the timer's save doesn't cost either of them
        auto timed = a->tick(1500);
        CHECK(timed.outcome == FlushOutcome::Refused && a->pendingSteps() == 2 && canonical(a->shown()) == canonical(later));
        CHECK(f.bridge->token() == ownBase && f.headScore() == theirs && !a->deadline());
        a->releaseKept();  // the person takes them out: discarded, the other writer's head shown, "Save failed" is gone
        auto old = a->flush();
        CHECK(old.outcome == FlushOutcome::Refused && !a->hasPending() && canonical(a->shown()) == theirs && !a->keptAfterRefusal());
        CHECK(saveBadge(f.tracker.view()).state != BadgeState::Failed && f.tracker.criticalPersistenceAvailable());
    }
    {
        Fixture f;
        CHECK(f.init());
        mg::Composition locked = f.bridge->score();
        locked.tracks.front().notes[1].locked = true;
        CHECK(f.bridge->edit(locked, "lock").ok());
        auto a = EditAutosave::create(*f.bridge, f.tracker);
        const std::string stored = f.headScore();
        const mg::Composition mine = moved(a->working(), 1, 1);
        a->completed(mine, "edit locked", 0);
        a->setKeepOnRefusal(true);
        auto r = a->flush();
        CHECK(r.outcome == FlushOutcome::Refused && r.error && r.error->code == "ws.service.locked");
        CHECK(a->hasPending() && canonical(a->shown()) == canonical(mine) && f.headScore() == stored);
        // A failure that something else reported (a checkpoint) stays when the kept edit goes.
        f.tracker.failed(mg::Error{"ws.store.io", "the checkpoint could not be written"});
        a->setKeepOnRefusal(false);
        a->releaseKept();
        CHECK(a->flush().outcome == FlushOutcome::Refused && !a->hasPending());
        CHECK(f.tracker.view().error && f.tracker.view().error->code == "ws.store.io");
        f.tracker.clearFailure();
        // The person puts the locked note back by hand: the first step still changes it, so both steps stay kept.
        a->completed(mine, "edit locked", 2000);
        a->setKeepOnRefusal(true);
        CHECK(a->flush().outcome == FlushOutcome::Refused && saveBadge(f.tracker.view()).state == BadgeState::Failed);
        a->setKeepOnRefusal(false);
        a->completed(moved(a->working(), -1, 1), "put back", 3000);
        CHECK(a->flush().outcome == FlushOutcome::Refused && a->pendingSteps() == 2 && f.headScore() == stored);
        a->releaseKept();  // taking them out is the way
        CHECK(a->flush().outcome == FlushOutcome::Refused && !a->hasPending());
        CHECK(saveBadge(f.tracker.view()).state != BadgeState::Failed);
    }
    {
        Fixture f;  // the store in flight on the writer thread, refused as stale, with a newer edit on top
        CHECK(f.init());
        auto a = EditAutosave::create(*f.bridge, f.tracker);
        a->setAsyncStore(true);
        a->completed(moved(a->working(), 1, 0), "first", 0);
        auto job = a->takeDue(0, true);
        CHECK(job);
        const mg::Composition newest = moved(a->working(), 1, 2);
        a->completed(newest, "second", 100);
        auto other = DocumentBridge::attach(*f.svc);
        CHECK(other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok());
        const std::string theirs = f.headScore();
        a->setKeepOnRefusal(true);
        auto fin = a->finishAsync(job->ticket, storeEdit(*f.svc, *job));
        CHECK(fin.outcome == FlushOutcome::Refused && fin.error && fin.error->code == "ws.service.stale" && !fin.shownReplaced);
        CHECK(a->hasPending() && a->pendingSteps() == 2 && canonical(a->shown()) == canonical(newest));
        CHECK(a->pendingLabel().find("first") != std::string::npos && a->pendingLabel().find("second") != std::string::npos);
        CHECK(f.headScore() == theirs);
    }
    {
        Fixture f;  // keep mode changes nothing when the save goes through
        CHECK(f.init());
        auto a = EditAutosave::create(*f.bridge, f.tracker);
        const mg::Composition mine = moved(a->working(), 1, 0);
        a->completed(mine, "softer", 0);
        a->setKeepOnRefusal(true);
        auto r = a->flush();
        CHECK(r.outcome == FlushOutcome::Committed && !a->hasPending() && f.headScore() == canonical(mine));
    }
    return 0;
}

// MG-4132 FR-007: a save that fails (a full disk) keeps the edits, and so does a refusal after it, whether the person
// clicked or the timer saved, on this thread and on the writer thread. Before, the timer's next save dropped them all.
int checkFailedThenRefused() {
#define CHECK_ROW(x) do { if (!(x)) { std::fprintf(stderr, "failed then refused (%s): ", row.c_str()); CHECK(x); } } while (0)
    for (const bool background : {false, true})
        for (const bool clicked : {false, true}) {
            const std::string row = std::string(background ? "writer thread" : "this thread") + (clicked ? ", a click failed" : ", the timer failed");
            Fixture f;
            CHECK(f.init());
            auto a = EditAutosave::create(*f.bridge, f.tracker);
            a->setAsyncStore(background);
            const auto save = [&](std::int64_t now) {
                if (!background) return a->tick(now);
                auto job = a->takeDue(now);
                return job ? a->finishAsync(job->ticket, storeEdit(*f.svc, *job)) : FlushResult{};
            };
            a->completed(moved(a->working(), 1, 0), "first", 0);
            f.store.failNextCommitForTest();
            a->setKeepOnRefusal(clicked);
            const auto failed = save(5000);
            a->setKeepOnRefusal(false);
            CHECK_ROW(failed.outcome == FlushOutcome::Failed && a->kept() && !a->keptAfterRefusal() && !a->deadline());

            auto other = DocumentBridge::attach(*f.svc);
            CHECK(other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok());
            const std::string theirs = f.headScore();
            const std::size_t versions = f.versions();
            const mg::Composition both = moved(a->working(), 1, 2);
            a->completed(both, "second", 6000);
            const auto refused = save(11000);
            CHECK_ROW(refused.outcome == FlushOutcome::Refused && refused.error && refused.error->code == "ws.service.stale");
            CHECK_ROW(a->pendingSteps() == 2 && a->pendingLabel() == "first; second" && canonical(a->shown()) == canonical(both));
            CHECK_ROW(a->keptAfterRefusal() && f.headScore() == theirs && f.versions() == versions);

            a->releaseKept();  // the person takes them out: nothing is written
            CHECK_ROW(a->flush().outcome == FlushOutcome::Refused && !a->hasPending() && !a->kept() && canonical(a->shown()) == theirs);
        }
    return 0;
}

// MG-4132 FR-007: Undo as the first click, another writer's version under three quick edits: only the last one goes, on this
// thread and with the first one on its way to the store. The next steps go one by one here; the studio's next Undo takes
// out all that is left. A refusal for another reason still takes everything back, and a save that goes through changes nothing.
int checkUndoTakesOnlyTheLast() {
    for (const bool background : {false, true}) {
        Fixture f;
        CHECK(f.init());
        auto a = EditAutosave::create(*f.bridge, f.tracker);
        a->setAsyncStore(background);
        const std::string ownBase = f.bridge->token();
        const mg::Composition one = moved(a->working(), 1, 0);
        const mg::Composition two = moved(one, 1, 1);
        const mg::Composition three = moved(two, 1, 2);
        a->completed(one, "first", 0);
        std::optional<AsyncStoreJob> job;
        if (background) {
            job = a->takeDue(0, true);
            CHECK(job);
        }
        a->completed(two, "second", 100);
        a->completed(three, "third", 200);
        CHECK(a->takeBackLast().outcome == FlushOutcome::Nothing && a->pendingSteps() == 3);  // nothing was refused yet
        auto other = DocumentBridge::attach(*f.svc);
        CHECK(other.ok() && other->edit(moved(other->score(), 9, 3), "other writer").ok());
        const std::string theirs = f.headScore();
        const std::size_t versions = f.versions();
        a->setKeepWhenStale(true);
        const auto refused = background ? a->finishAsync(job->ticket, storeEdit(*f.svc, *job)) : a->flush();
        a->setKeepWhenStale(false);
        CHECK(refused.outcome == FlushOutcome::Refused && refused.takenBack.empty() && a->pendingSteps() == 3 && a->keptAfterRefusal());

        const auto last = a->takeBackLast();
        CHECK(last.outcome == FlushOutcome::Refused && last.error && last.error->code == "ws.service.stale" && last.shownReplaced);
        CHECK(last.takenBack == (std::vector<std::string>{"third"}) && a->pendingLabel() == "first; second");
        CHECK(canonical(a->shown()) == canonical(two) && a->keptAfterRefusal() && !a->deadline());
        CHECK(saveBadge(f.tracker.view()).state == BadgeState::Failed && f.bridge->token() == ownBase);
        CHECK(a->flush().outcome == FlushOutcome::Refused && a->pendingSteps() == 2);  // tried again: still never over the other version
        CHECK(f.headScore() == theirs && f.versions() == versions);

        CHECK(a->takeBackLast().takenBack == (std::vector<std::string>{"second"}) && canonical(a->shown()) == canonical(one));
        CHECK(a->takeBackLast().takenBack == (std::vector<std::string>{"first"}) && !a->hasPending() && !a->kept());
        CHECK(canonical(a->shown()) == theirs && saveBadge(f.tracker.view()).state != BadgeState::Failed);
        CHECK(a->takeBackLast().outcome == FlushOutcome::Nothing && f.versions() == versions);
    }
    Fixture f;
    CHECK(f.init());
    mg::Composition locked = f.bridge->score();
    locked.tracks.front().notes[1].locked = true;
    CHECK(f.bridge->edit(locked, "lock").ok());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const std::string stored = f.headScore();
    a->setKeepWhenStale(true);
    a->completed(moved(a->working(), 1, 1), "edit locked", 0);
    a->completed(moved(a->working(), 1, 2), "next", 100);
    const auto r = a->flush();
    CHECK(r.outcome == FlushOutcome::Refused && r.takenBack.size() == 2 && !a->hasPending() && canonical(a->shown()) == stored);
    const mg::Composition fine = moved(a->working(), 1, 0);
    a->completed(fine, "fine", 200);
    CHECK(a->flush().outcome == FlushOutcome::Committed && !a->kept() && f.headScore() == canonical(fine));
    return 0;
}

// MG-3934: a refusal names every edit that it takes back, oldest first; no other outcome does.
int checkTakenBack() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    const auto otherWriter = [&](int by) {
        auto o = DocumentBridge::attach(*f.svc);
        return o.ok() && o->edit(moved(o->score(), by, 3), "other writer").ok();
    };

    // Stored by the delay: two edits wait, another writer comes first.
    a->completed(moved(a->working(), 1), "Move note", 0);
    a->completed(moved(a->working(), 1, 1), "Change chord", 100);
    CHECK(otherWriter(1));
    const std::size_t versions = f.versions();
    auto r = a->flush();
    CHECK(r.outcome == FlushOutcome::Refused && r.takenBack == (std::vector<std::string>{"Move note", "Change chord"}));
    CHECK(takenBackText(r) == "Taken back: Move note; Change chord. Reason: the song was changed elsewhere.");
    CHECK(f.versions() == versions && canonical(a->shown()) == f.headScore());

    // Stored by the writer thread: one edit is in progress, two are made meanwhile.
    a->setAsyncStore(true);
    a->completed(moved(a->working(), 1), "first", 1000);
    auto job = a->takeDue(0, true);
    a->completed(moved(a->working(), 1, 1), "second", 1100);
    a->completed(moved(a->working(), 1, 2), "third", 1200);
    CHECK(job && otherWriter(1));
    auto refused = a->finishAsync(job->ticket, storeEdit(*f.svc, *job));
    // MG-4265: the two made meanwhile are held, and what is left of the first is in them: nothing is taken back yet. When the
    // person takes them out, all three are named.
    CHECK(refused.outcome == FlushOutcome::Refused && refused.takenBack.empty() && a->pendingLabel() == "first; second; third");
    a->releaseKept();
    CHECK(a->flush().takenBack == (std::vector<std::string>{"first; second", "third"}) && !a->hasPending());

    // A failed save takes nothing back.
    a->completed(moved(a->working(), 1), "kept", 2000);
    f.store.failNextCommitForTest();
    auto failed = a->flush();
    CHECK(failed.outcome == FlushOutcome::Failed && failed.takenBack.empty() && takenBackText(failed).empty() && a->hasPending());
    auto stored = a->retry();
    CHECK(stored.outcome == FlushOutcome::Committed && stored.takenBack.empty());

    // The other reasons, and the greatest length of the names.
    FlushResult text;
    text.takenBack = {"Add note"};
    CHECK(takenBackText(text).empty());  // no refusal
    text.error = mg::Error{"ws.service.read_only", "x"};
    CHECK(takenBackText(text) == "Taken back: Add note. Reason: the song folder is open for reading only.");
    text.error = mg::Error{"ws.service.locked", "track \"Bass\" is locked."};
    CHECK(takenBackText(text) == "Taken back: Add note. Reason: track \"Bass\" is locked.");
    text.takenBack.clear();
    for (int i = 0; i < 100; ++i) text.takenBack.push_back("Edit number " + std::to_string(100 + i));
    const std::string many = takenBackText(text);
    const std::size_t names = many.find(". Reason") - std::string("Taken back: ").size();
    CHECK(names <= kMaxTakenBackNames && many.find("Edit number 100; Edit number 101") != std::string::npos);
    CHECK(many.find(" more). Reason") != std::string::npos && many.find("Edit number 199") == std::string::npos);
    return 0;
}

// MG-3934: a store that turns out to change nothing leaves the edits made meanwhile waiting, and they are stored in turn.
int checkEditBesideNoChange() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker);
    a->setAsyncStore(true);
    const std::size_t versions = f.versions();
    a->completed(a->working(), "dropped where it was", 0);
    auto same = a->takeDue(500);
    CHECK(same);
    const mg::Composition real = moved(a->working(), 4, 2);
    a->completed(real, "real edit", 510);
    auto nothing = a->finishAsync(same->ticket, storeEdit(*f.svc, *same));
    CHECK(nothing.outcome == FlushOutcome::NoChange && !nothing.shownReplaced && nothing.takenBack.empty());
    CHECK(a->hasPending() && canonical(a->shown()) == canonical(real) && a->deadline() && f.versions() == versions);
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Pending);
    auto job = a->takeDue(1010);
    CHECK(job && job->steps.size() == 1 && job->steps[0].label == "real edit");
    CHECK(a->finishAsync(job->ticket, storeEdit(*f.svc, *job)).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == versions + 1 && f.headScore() == canonical(real) && !a->hasPending());
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_autosave_core_check) {
    if (checkTakenBack()) return 1;
    if (checkEditBesideNoChange()) return 1;
    if (checkAsyncStore()) return 1;
    if (checkOptions()) return 1;
    if (checkSingleEditDebounce()) return 1;
    if (checkBurstAndMaxDelay()) return 1;
    if (checkDebounceZero()) return 1;
    if (checkPreviewTransient()) return 1;
    if (checkStorageFailure()) return 1;
    if (checkRefusals()) return 1;
    if (checkFlushBeforeUndo()) return 1;
    if (checkSeparateUndoSteps()) return 1;
    if (checkKeepOnRefusal()) return 1;
    if (checkFailedThenRefused()) return 1;
    if (checkUndoTakesOnlyTheLast()) return 1;
    std::puts("workspace_autosave_check: OK");
    return 0;
}
