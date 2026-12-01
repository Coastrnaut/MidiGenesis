// Qt-free manual edit autosave check (MG-342): links only mg_core and runs in every preset including core-only.
// Simulated milliseconds throughout (no real waiting). Oracles are read back from the store through a fresh service
// snapshot, independent of the autosave object: number of versions, head sequence and head score.
// Covers: debounce (one edit -> one version at 500 ms, none before), bursts (10 edits -> 1 version, bounded label),
// the maximum delay under continuous editing, option bounds, debounce 0 (MG-327 per-gesture behaviour), previews
// (500 updates over 10 minutes -> 0 writes, tracker untouched, cancel restores, completion stores once), the badge
// oracle at every step ("saved" names the stored head), sticky storage failure (pending kept, critical persistence
// unavailable, no timer retry, explicit retry stores), refusals (locked material, read-only store) that discard the
// pending copy without a failure, no-change edits, and flush before undo.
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

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    bool init() {
        auto s = WorkspaceService::create(store, "song");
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
    CHECK(a->tick(1400).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == before + 1 && f.headScore() == finalScore && a->writesAttempted() == 1);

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
    CHECK(job && job->ticket == 1 && job->label == "drag 1" && job->baseToken == f.bridge->token());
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
    CHECK(job2 && job2->label == "drag 2");
    auto fin2 = a->finishAsync(job2->ticket, storeEdit(*f.svc, *job2));
    CHECK(fin2.outcome == FlushOutcome::Committed && f.versions() == before + 2 && f.headScore() == canonical(second));
    CHECK(!a->hasPending() && &a->shown() == secondObject);  // the stored copy stays the shown object
    CHECK(saveBadge(f.tracker.view()).state == BadgeState::Saved);
    if (badgeTruthful(f, a.value())) return 1;
    CHECK(a->writesAttempted() == 2);

    // Stale: another writer committed while the copy was in flight -> refused, the copy and edits on it are dropped.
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
    CHECK(fin3.outcome == FlushOutcome::Refused && fin3.shownReplaced && !a->hasPending());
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
    CHECK(job6 && job6->label == "drag 5");
    CHECK(a->finishAsync(job6->ticket, storeEdit(*f.svc, *job6)).outcome == FlushOutcome::Committed);
    CHECK(f.versions() == afterOther + 1 && saveBadge(f.tracker.view()).state == BadgeState::Saved);

    // A copy equal to the head: no change, no version.
    a->completed(a->working(), "same", 5000);
    auto job7 = a->takeDue(0, true);
    CHECK(job7);
    CHECK(a->finishAsync(job7->ticket, storeEdit(*f.svc, *job7)).outcome == FlushOutcome::NoChange && !a->hasPending());
    CHECK(f.versions() == afterOther + 1);
    return 0;
}

}  // namespace

int main() {
    if (checkAsyncStore()) return 1;
    if (checkOptions()) return 1;
    if (checkSingleEditDebounce()) return 1;
    if (checkBurstAndMaxDelay()) return 1;
    if (checkDebounceZero()) return 1;
    if (checkPreviewTransient()) return 1;
    if (checkStorageFailure()) return 1;
    if (checkRefusals()) return 1;
    if (checkFlushBeforeUndo()) return 1;
    std::puts("workspace_autosave_check: OK");
    return 0;
}
