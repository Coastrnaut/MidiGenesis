// MG-1835 (CAP-0330 AC-1), Qt-free: each confirmed save reports when it was confirmed and its delay from the oldest edit
// it stored, on the caller's clock, also while a candidate audition plays (the transport is untouched); failed, refused
// and in-flight saves report no new time; a read-back confirmation reports its time; without a clock nothing changes;
// the badge text is unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/core/transport.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/save_resolution.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Error;
using mg::Result;

mg::Composition song(int pitch) {
    mg::Composition c;
    c.title = "Confirm";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = pitch + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    SaveTracker tracker;
    std::int64_t now = 0;
    int pitch = 50;
    bool init() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        bridge.emplace(std::move(b).take());
        return bridge->edit(song(40), "seed").ok() && bridge->refresh().ok();
    }
    mg::Composition next() { return song(++pitch); }
};

bool same(const mg::transport::TransportSnapshot& a, const mg::transport::TransportSnapshot& b) {
    return a.owner == b.owner && a.label == b.label && a.position == b.position && a.state == b.state && a.duration == b.duration;
}

// Scenario 1 (one edit at 1000, stored at 1500) and 2 (edits at 1000/1200/1400, stored at 1900), synchronous or async.
int scenarios(bool async, bool playing) {
    Fixture f;
    CHECK(f.init());
    mg::transport::TransportState audition;
    CHECK(audition.claim(mg::transport::TransportOwner::CandidateAudition, "cand-1", "k1", 30.0).ok());
    if (playing) CHECK(audition.play().ok());
    audition.seek(7.25);
    const auto before = audition.snapshot();
    const std::size_t eventsBefore = audition.events().size();
    auto a = EditAutosave::create(*f.bridge, f.tracker, AutosaveOptions{}).take();
    a.setAsyncStore(async);
    a.setClock([&f] { return f.now; });
    auto store = [&](std::int64_t at) -> int {
        f.now = at;
        if (!async) {
            CHECK(a.tick(at).outcome == FlushOutcome::Committed);
        } else {
            auto job = a.takeDue(at);
            CHECK(job.has_value());
            CHECK(!f.tracker.view().confirmedAtMs || *f.tracker.view().confirmedAtMs != at);  // in flight: no new time
            CHECK(a.finishAsync(job->ticket, storeEdit(*f.svc, *job)).outcome == FlushOutcome::Committed);
        }
        return 0;
    };
    (void)a.completed(f.next(), "edit 1", 1000);
    if (store(1500)) return 1;
    SaveView v = f.tracker.view();
    CHECK(v.state == SaveState::Saved && v.confirmedAtMs == 1500 && v.confirmDelayMs == 500);
    const SaveBadge b = saveBadge(v);
    CHECK(b.confirmedAtMs == 1500 && b.confirmDelayMs == 500);
    CHECK(b.text.rfind("Saved (version ", 0) == 0);  // FR-006: badge text unchanged
    (void)a.completed(f.next(), "edit 2", 1000 + 10000);
    (void)a.completed(f.next(), "edit 3", 1200 + 10000);
    (void)a.completed(f.next(), "edit 4", 1400 + 10000);
    // FR-007: pending after a confirmed save keeps the confirmed time.
    v = f.tracker.view();
    CHECK(v.state == SaveState::Pending && v.confirmedAtMs == 1500 && v.confirmDelayMs == 500);
    if (store(1900 + 10000)) return 1;
    v = f.tracker.view();
    CHECK(v.confirmedAtMs == 11900 && v.confirmDelayMs == 900);
    // FR-002: the audition's state, position and events are unchanged by saving.
    CHECK(same(audition.snapshot(), before) && audition.events().size() == eventsBefore);
    std::printf("scenarios async=%d playing=%d: 1500/500, 11900/900\n", async ? 1 : 0, playing ? 1 : 0);
    return 0;
}

// FR-003: a failed or refused store keeps the previous time; MG-563: a save reported failed but stored is confirmed later.
int unconfirmed() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker, AutosaveOptions{}).take();
    a.setAsyncStore(true);
    a.setClock([&f] { return f.now; });
    (void)a.completed(f.next(), "edit", 100);
    f.now = 600;
    auto job = a.takeDue(600);
    CHECK(job && a.finishAsync(job->ticket, storeEdit(*f.svc, *job)).outcome == FlushOutcome::Committed);
    CHECK(f.tracker.view().confirmedAtMs == 600);
    // Storage failure: state failed, previous time kept.
    (void)a.completed(f.next(), "edit", 1000);
    f.now = 1500;
    job = a.takeDue(1500);
    CHECK(job.has_value());
    CHECK(f.tracker.view().confirmedAtMs == 600);  // in flight, not answered
    (void)a.finishAsync(job->ticket, Result<StoredEdit>(Error{"ws.store.io", "disk full"}));
    CHECK(f.tracker.view().state == SaveState::Failed && f.tracker.view().confirmedAtMs == 600);
    // Refusal (a locked track): no new time.
    f.now = 2000;
    job = a.takeDue(2000, true);
    CHECK(job.has_value());
    (void)a.finishAsync(job->ticket, Result<StoredEdit>(Error{"ws.service.locked", "track is locked"}));
    CHECK(f.tracker.view().confirmedAtMs == 600);
    // MG-563: the store happened but its answer was lost; the next save finds it stored (stale) and confirms it.
    (void)a.completed(f.next(), "edit", 3000);
    f.now = 3500;
    job = a.takeDue(3500);
    CHECK(job.has_value());
    (void)storeEdit(*f.svc, *job);
    (void)a.finishAsync(job->ticket, Result<StoredEdit>(Error{"ws.store.io", "answer lost"}));
    CHECK(f.tracker.view().state == SaveState::Failed && f.tracker.view().confirmedAtMs == 600);
    f.now = 4000;
    a.setAsyncStore(false);
    const FlushResult r = a.flush();
    CHECK(r.outcome == FlushOutcome::Committed && r.confirmed);
    CHECK(f.tracker.view().state == SaveState::Saved && f.tracker.view().confirmedAtMs == 4000);
    // FR-004: the product's lost-acknowledgement read-back (the stale store found the version stored) marks its source;
    // the next ordinary confirmed save clears the mark.
    CHECK(f.tracker.view().confirmedByReadBack);
    (void)a.completed(f.next(), "edit", 5000);
    f.now = 5500;
    CHECK(a.tick(5500).outcome == FlushOutcome::Committed);
    CHECK(f.tracker.view().confirmedAtMs == 5500 && !f.tracker.view().confirmedByReadBack);
    // FR-003 at the tracker itself: a save that is not in the saved state never takes a time.
    SaveTracker pendingOnly;
    pendingOnly.markPending();
    pendingOnly.confirmedAt(9000, 8000);
    CHECK(!pendingOnly.view().confirmedAtMs && !pendingOnly.view().confirmDelayMs);
    SaveTracker failedOnly;
    failedOnly.failed(Error{"ws.store.io", "disk full"});
    failedOnly.confirmedAt(9000, 8000);
    CHECK(!failedOnly.view().confirmedAtMs);
    std::printf("unconfirmed: failed, refused, in flight keep 600; stale-confirmed 4000 (read-back source); tracker guard\n");
    return 0;
}

// FR-007: an edit made while a save is in flight: the save's confirmed time is set and stays while that edit is pending.
int editDuringFlight() {
    Fixture f;
    CHECK(f.init());
    auto a = EditAutosave::create(*f.bridge, f.tracker, AutosaveOptions{}).take();
    a.setAsyncStore(true);
    a.setClock([&f] { return f.now; });
    (void)a.completed(f.next(), "edit 1", 1000);
    f.now = 1500;
    auto job = a.takeDue(1500);
    CHECK(job.has_value());
    (void)a.completed(f.next(), "edit 2 while the first is stored", 1600);
    f.now = 1700;
    CHECK(a.finishAsync(job->ticket, storeEdit(*f.svc, *job)).outcome == FlushOutcome::Committed);
    const SaveView v = f.tracker.view();
    CHECK(v.state == SaveState::Pending && v.confirmedAtMs == 1700 && v.confirmDelayMs == 700);
    std::printf("edit during flight: pending, 1700/700 kept\n");
    return 0;
}

// FR-004: read-back confirmation reports its time; FR-005: no clock, no time fields.
int readBackAndNoClock() {
    Fixture f;
    CHECK(f.init());
    const auto base = f.svc->snapshot("main")->token;
    CHECK(f.bridge->edit(f.next(), "stored, answer lost").ok());
    const auto head = f.svc->snapshot("main")->token;
    SaveTracker t;
    t.failed(Error{"ws.store.io", "answer lost"});
    LostSaveQuery q{"main", base, head.contentHash, 7777};
    auto r = resolveLostSave(*f.svc, q, t);
    CHECK(r.ok() && r->outcome == LostSaveOutcome::Persisted);
    CHECK(t.view().confirmedByReadBack && t.view().confirmedAtMs == 7777 && t.view().confirmDelayMs == 0);
    Fixture g;
    CHECK(g.init());
    auto a = EditAutosave::create(*g.bridge, g.tracker, AutosaveOptions{}).take();
    (void)a.completed(g.next(), "edit", 1000);
    CHECK(a.tick(1500).outcome == FlushOutcome::Committed);
    CHECK(g.tracker.view().state == SaveState::Saved && !g.tracker.view().confirmedAtMs && !g.tracker.view().confirmDelayMs);
    CHECK(!saveBadge(g.tracker.view()).confirmedAtMs);
    std::printf("read-back 7777/0; no clock: no time fields\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(save_confirm_time_check) {
    for (bool async : {false, true})
        for (bool playing : {true, false})
            if (scenarios(async, playing)) return 1;
    if (unconfirmed()) return 1;
    if (editDuringFlight()) return 1;
    if (readBackAndNoClock()) return 1;
    std::printf("save_confirm_time_check: OK\n");
    return 0;
}
