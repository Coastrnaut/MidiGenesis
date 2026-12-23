// MG-2447 (extends MG-338): Qt-free check of the lost save resolution on the memory reference store. A save that was
// committed but whose caller was told it failed (the lost acknowledgement) resolves to persisted: the status is saved
// with the stored head token, marked as confirmed by read-back, critical persistence is available again, one commit is
// counted and the failure count is unchanged; a second resolution has nothing to resolve. A save that never reached
// the store resolves to not persisted and stays failed. A head moved by another commit, or the same content committed
// from another base, is diverged. A status that is not failed has nothing to resolve; an unknown branch is an error
// with the status unchanged; the next ordinary commit clears the read-back mark. Planted failure: with MG-338/MG-337
// behaviour only, nothing moves the failed status to saved. Prints "mg2447_lost_save_check: OK".
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <string>

#include "midigenesis/workspace/save_resolution.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition score(int offset) {
    mg::Composition c;
    c.title = "Lost save";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest edit(const Snapshot& s, int offset) {
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = s.token.str();
    r.proposed = envelopeFromScore(score(offset)).value();
    r.reason = "edit";
    return r;
}

LostSaveQuery query(const Snapshot& base, const ChangeRequest& r) { return {"main", base.token, envelopeHash(r.proposed)}; }

const mg::Error kLost{"ws.store.io", "simulated lost acknowledgement"};

int checkPersisted() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "lost");
    CHECK(svc.ok());
    SaveTracker tracker;
    tracker.committed();  // an earlier save
    const auto base = svc->snapshot("main").value();
    const auto r = edit(base, 1);
    tracker.markPending();
    tracker.beginSave();
    CHECK(svc->commit(r, Actor::user()).ok());  // stored ...
    tracker.failed(kLost);                       // ... but the caller was told it failed
    CHECK(!tracker.criticalPersistenceAvailable());
    const auto before = tracker.view();
    auto res = resolveLostSave(svc.value(), query(base, r), tracker);
    CHECK(res.ok() && res->outcome == LostSaveOutcome::Persisted && res->statusChanged);
    const auto head = svc->snapshot("main").value();
    CHECK(res->head && *res->head == head.token);
    const auto v = tracker.view();
    CHECK(v.state == SaveState::Saved && v.confirmedByReadBack && v.token && *v.token == head.token && !v.error);
    CHECK(v.commits == before.commits + 1 && v.failures == before.failures);
    CHECK(tracker.criticalPersistenceAvailable());
    CHECK(lostSaveOutcomeName(res->outcome) == "persisted");
    // Resolved twice: nothing to resolve, nothing changes.
    auto again = resolveLostSave(svc.value(), query(base, r), tracker);
    CHECK(again.ok() && again->outcome == LostSaveOutcome::NothingToResolve && !again->statusChanged && !again->head);
    CHECK(tracker.view().commits == v.commits);
    // The next ordinary commit clears the read-back mark.
    tracker.committed(svc->commit(edit(head, 2), Actor::user()).value().token);
    CHECK(tracker.view().state == SaveState::Saved && !tracker.view().confirmedByReadBack);
    return 0;
}

int checkNotPersisted() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "lost");
    SaveTracker tracker;
    const auto base = svc->snapshot("main").value();
    const auto r = edit(base, 1);
    tracker.failed(kLost);  // nothing was stored
    auto res = resolveLostSave(svc.value(), query(base, r), tracker);
    CHECK(res.ok() && res->outcome == LostSaveOutcome::NotPersisted && !res->statusChanged);
    CHECK(res->head && *res->head == base.token);
    const auto v = tracker.view();
    CHECK(v.state == SaveState::Failed && v.error && v.error->code == "ws.store.io" && !v.confirmedByReadBack);
    CHECK(!tracker.criticalPersistenceAvailable());
    CHECK(svc->snapshot("main").value().token == base.token);  // nothing was resent or written
    return 0;
}

int checkDiverged() {
    {  // another writer moved the head after the lost acknowledgement
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "lost");
        SaveTracker tracker;
        const auto base = svc->snapshot("main").value();
        const auto r = edit(base, 1);
        CHECK(svc->commit(r, Actor::user()).ok());
        tracker.failed(kLost);
        CHECK(svc->commit(edit(svc->snapshot("main").value(), 3), Actor::user()).ok());
        auto res = resolveLostSave(svc.value(), query(base, r), tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::Diverged && !res->statusChanged);
        CHECK(tracker.view().state == SaveState::Failed);
    }
    {  // the intended content is the head, but committed from another base
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "lost");
        SaveTracker tracker;
        const auto base = svc->snapshot("main").value();
        const auto r = edit(base, 1);
        CHECK(svc->commit(edit(base, 5), Actor::user()).ok());
        auto other = edit(svc->snapshot("main").value(), 1);  // same envelope as r, other parent
        CHECK(envelopeHash(other.proposed) == envelopeHash(r.proposed));
        CHECK(svc->commit(other, Actor::user()).ok());
        tracker.failed(kLost);
        auto res = resolveLostSave(svc.value(), query(base, r), tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::Diverged);
        CHECK(tracker.view().state == SaveState::Failed);
    }
    return 0;
}

int checkNothingAndErrors() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "lost");
    SaveTracker tracker;
    const auto base = svc->snapshot("main").value();
    const auto r = edit(base, 1);
    CHECK(svc->commit(r, Actor::user()).ok());
    for (int state = 0; state < 3; ++state) {  // clean, pending, saved
        if (state == 1) tracker.markPending();
        if (state == 2) tracker.committed();
        const auto before = tracker.view();
        auto res = resolveLostSave(svc.value(), query(base, r), tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::NothingToResolve && !res->statusChanged);
        CHECK(tracker.view().state == before.state && tracker.view().commits == before.commits);
    }
    tracker.failed(kLost);
    LostSaveQuery bad = query(base, r);
    bad.branch = "no-such-branch";
    auto res = resolveLostSave(svc.value(), bad, tracker);
    CHECK(!res.ok());
    CHECK(tracker.view().state == SaveState::Failed && tracker.view().error->code == "ws.store.io");
    // Planted MG-338/MG-337 behaviour: without resolution the failure is sticky, the version is lost to the person.
    CHECK(tracker.view().state == SaveState::Failed && !tracker.criticalPersistenceAvailable());
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg2447_lost_save_check) {
    try {
        if (checkPersisted()) return 1;
        if (checkNotPersisted()) return 1;
        if (checkDiverged()) return 1;
        if (checkNothingAndErrors()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mg2447_lost_save_check: exception: %s\n", e.what());
        return 1;
    }
    std::printf("mg2447_lost_save_check: OK\n");
    return 0;
}
