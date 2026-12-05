// Qt-free document bridge check (MG-327): links only mg_core and runs in every preset including core-only.
// One version per gesture, reattach reproduces the exact score, manual edits and approvals share the stale check and the
// lock check (one table), lock changes as kind lock_change, undo/redo as appended versions, refresh after another
// writer, no-op and malformed-token refusals, read-only storage and plan detachment without recompilation.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition seed() {
    mg::Composition c;
    c.title = "Bridge";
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

mg::Composition transposed(mg::Composition c, int by, std::size_t note = 0) {
    c.tracks.front().notes[note].pitch += by;
    return c;
}

std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }

std::size_t historyLength(WorkspaceService& s) {
    auto h = s.history("main", kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}

int checkVersionsAndReattach() {
    for (int n : {1, 10, 50}) {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "song");
        CHECK(svc.ok());
        auto bridge = DocumentBridge::attach(svc.value());
        CHECK(bridge.ok() && bridge->score().tracks.empty());
        CHECK(bridge->edit(seed(), "seed").ok());
        const std::size_t before = historyLength(svc.value());
        for (int i = 0; i < n; ++i) {
            const std::string tokenBefore = bridge->token();
            auto r = bridge->edit(transposed(bridge->score(), 1, static_cast<std::size_t>(i) % 4), "edit " + std::to_string(i));
            CHECK(r.ok() && bridge->token() == r->token.str() && bridge->token() != tokenBefore);
        }
        CHECK(historyLength(svc.value()) == before + static_cast<std::size_t>(n));  // exactly one version per gesture
        auto again = DocumentBridge::attach(svc.value());
        CHECK(again.ok() && canonical(again->score()) == canonical(bridge->score()) && again->token() == bridge->token());
        auto h = svc->history("main", 1);
        CHECK(h.ok() && h->front().record.author == "user");
    }
    return 0;
}

int checkNoopAndValidation() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    auto bridge = DocumentBridge::attach(svc.value());
    CHECK(bridge->edit(seed(), "seed").ok());
    const std::string t = bridge->token();
    CHECK(CODE(bridge->edit(bridge->score(), "nothing"), "ws.bridge.noop"));
    CHECK(bridge->lastError() && bridge->lastError()->code == "ws.bridge.noop" && bridge->token() == t);
    mg::Composition bad = bridge->score();
    bad.tracks.front().notes[1].id = bad.tracks.front().notes[0].id;  // duplicate note id: invalid envelope
    CHECK(!bridge->edit(bad, "bad").ok() && bridge->token() == t);
    CHECK(bridge->edit(transposed(bridge->score(), 2), "ok").ok() && !bridge->lastError());
    CHECK(CODE(bridge->approve(transposed(bridge->score(), 1), "", "x"), "ws.bridge.token"));
    CHECK(CODE(bridge->approve(transposed(bridge->score(), 1), "not-a-token", "x"), "ws.bridge.token"));
    return 0;
}

// The acceptance table: a manual edit and an approval, each against the current head and against a stale base, and
// each touching locked material. Both paths must give the same codes from the same service check.
int checkSharedStaleAndLockTable() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    auto me = DocumentBridge::attach(svc.value());
    CHECK(me->edit(seed(), "seed").ok());
    auto other = DocumentBridge::attach(svc.value());  // a second writer on the same branch
    CHECK(other.ok());

    // Proposal prepared against T0.
    const std::string t0 = me->token();
    const mg::Composition proposal = transposed(me->score(), 5, 3);
    // Another writer commits T1.
    CHECK(other->edit(transposed(other->score(), 1, 0), "other").ok());
    const std::string t1 = other->token();

    // Stale manual edit (computed from T0) and stale approval (prepared against T0): both ws.service.stale.
    CHECK(CODE(me->edit(transposed(me->score(), 2, 1), "stale edit"), "ws.service.stale"));
    CHECK(CODE(me->approve(proposal, t0, "stale approval"), "ws.service.stale"));
    auto head = svc->snapshot("main");
    CHECK(head.ok() && head->token.str() == t1);  // head unchanged by both refusals
    CHECK(me->token() == t0);                     // the bridge keeps its observed head until refresh

    // Refresh observes T1; the old proposal remains stale (its base token is never replaced).
    auto changed = me->refresh();
    CHECK(changed.ok() && changed.value() && me->token() == t1);
    CHECK(CODE(me->approve(proposal, t0, "still stale"), "ws.service.stale"));
    auto unchanged = me->refresh();
    CHECK(unchanged.ok() && !unchanged.value());

    // Lock the second note (lock_change by the person).
    mg::Composition locked = me->score();
    locked.tracks.front().notes[1].locked = true;
    CHECK(gestureKind(me->head().envelope, locked) == ChangeKind::LockChange);
    CHECK(me->edit(locked, "lock note").ok());
    auto h = svc->history("main", 1);
    CHECK(h.ok() && h->front().record.reason == "lock note");
    const std::string tl = me->token();

    // Manual edit and current approval touching the locked note: both ws.service.locked; head unchanged.
    CHECK(CODE(me->edit(transposed(me->score(), 1, 1), "edit locked"), "ws.service.locked"));
    CHECK(CODE(me->approve(transposed(me->score(), 1, 1), tl, "approve locked"), "ws.service.locked"));
    CHECK(me->token() == tl && svc->snapshot("main")->token.str() == tl);

    // Same shape on unlocked material succeeds on both paths.
    auto a = me->approve(transposed(me->score(), 1, 2), tl, "approve free");
    CHECK(a.ok());
    auto last = svc->history("main", 1);
    CHECK(last.ok() && last->front().record.reason == "approve free");
    CHECK(me->edit(transposed(me->score(), 1, 0), "edit free").ok());

    // RP-179 C07 #6: an edit that unlocks and changes the note in one gesture is a lock_change that also edits content:
    // refused (ws.service.lock_change_content), head unchanged. Unlocking, then editing, are two versions and succeed.
    const std::string beforeUnlock = me->token();
    mg::Composition unlockEdit = transposed(me->score(), 3, 1);
    unlockEdit.tracks.front().notes[1].locked = false;
    CHECK(CODE(me->edit(unlockEdit, "unlock and edit"), "ws.service.lock_change_content"));
    CHECK(me->token() == beforeUnlock);
    mg::Composition unlock = me->score();
    unlock.tracks.front().notes[1].locked = false;
    CHECK(me->edit(unlock, "unlock").ok());
    CHECK(me->edit(transposed(me->score(), 3, 1), "edit unlocked").ok());
    return 0;
}

int checkUndoRedo() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    auto b = DocumentBridge::attach(svc.value());
    CHECK(!b->canUndo() && CODE(b->undo(), "ws.bridge.empty") && CODE(b->redo(), "ws.bridge.empty"));
    CHECK(b->edit(seed(), "seed").ok());
    const std::string s0 = canonical(b->score());
    CHECK(b->edit(transposed(b->score(), 1), "e1").ok());
    const std::string s1 = canonical(b->score());
    CHECK(b->edit(transposed(b->score(), 1), "e2").ok());
    const std::string s2 = canonical(b->score());
    const std::size_t len = historyLength(svc.value());
    CHECK(b->undo().ok() && canonical(b->score()) == s1 && b->canRedo());
    CHECK(b->undo().ok() && canonical(b->score()) == s0);
    CHECK(historyLength(svc.value()) == len + 2);  // history appended, never rewritten
    CHECK(b->redo().ok() && canonical(b->score()) == s1);
    CHECK(b->redo().ok() && canonical(b->score()) == s2 && !b->canRedo());
    CHECK(b->undo().ok() && b->canRedo());
    CHECK(b->edit(transposed(b->score(), 7, 2), "new").ok() && !b->canRedo());  // a new edit clears redo
    // Undo that would alter material locked since: refused by the same lock check.
    mg::Composition locked = b->score();
    locked.tracks.front().notes[2].locked = true;
    CHECK(b->edit(locked, "lock").ok());
    // The first undo after a lock change reverts exactly the lock (restore kinds are the person's and may change locks).
    CHECK(b->undo().ok() && !b->score().tracks.front().notes[2].locked);
    CHECK(b->redo().ok() && b->score().tracks.front().notes[2].locked);
    CHECK(b->head().envelope.locks.notes.size() == 1);
    // Another writer commits: refresh observes it. MG-379: the undo state is the branch's durable state, so the other
    // writer's change is the next undo step - undo cannot jump over that change - and redo is cleared by it.
    auto other = DocumentBridge::attach(svc.value());
    const RevisionId beforeOther = other->head().revision.id;
    CHECK(other->edit(transposed(other->score(), 1, 0), "other").ok());
    CHECK(b->canUndo());
    auto changed = b->refresh();
    CHECK(changed.ok() && changed.value() && b->canUndo() && !b->canRedo());
    CHECK(b->undoState().undoTarget == beforeOther);
    CHECK(b->undo().ok() && b->head().revision.envelopeHash == svc->snapshotAt(beforeOther.str())->revision.envelopeHash);
    return 0;
}

int checkReadOnlyAndFailures() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    auto b = DocumentBridge::attach(svc.value());
    CHECK(b->edit(seed(), "seed").ok());
    const std::string t = b->token();
    store.setReadOnly(true);
    CHECK(b->readOnly());
    CHECK(CODE(b->edit(transposed(b->score(), 1), "ro"), "ws.service.read_only"));
    CHECK(CODE(b->undo(), "ws.service.read_only"));
    CHECK(b->token() == t && b->canUndo());
    store.setReadOnly(false);
    store.failNextCommitForTest();
    CHECK(CODE(b->edit(transposed(b->score(), 1), "io"), "ws.store.io"));
    CHECK(b->token() == t && b->lastError()->code == "ws.store.io");
    CHECK(svc->snapshot("main")->token.str() == t);
    CHECK(b->edit(transposed(b->score(), 1), "after").ok() && !b->lastError());
    CHECK(CODE(DocumentBridge::attach(svc.value(), "nope"), "ws.service.branch"));
    return 0;
}

int checkPlanDetachedNotRecompiled() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song");
    auto b = DocumentBridge::attach(svc.value());
    CHECK(b->edit(seed(), "seed").ok());
    // Attach a plan explicitly through commitEnvelope (as MGL compile will), then edit manually.
    mg::mgl::Project project;
    project.score = b->score();
    auto attached = attachPlan(b->head().envelope, project);
    CHECK(attached.ok());
    CHECK(b->commitEnvelope(attached.value(), ChangeKind::MglCompile, b->token(), "compile").ok());
    CHECK(b->head().envelope.planState == PlanState::Attached);
    const mg::Composition edited = transposed(b->score(), 4, 2);
    CHECK(b->edit(edited, "hand edit").ok());
    CHECK(b->head().envelope.planState == PlanState::Detached);
    CHECK(b->head().envelope.detachReason == "manual edit: hand edit");
    CHECK(canonical(b->score()) == canonical(edited));  // the edited score is kept exactly
    CHECK(b->head().envelope.plan.has_value());           // the plan stays as a reference
    // A very long label is accepted (reason bounded) and still detaches.
    auto env = envelopeWithScore(attached.value(), transposed(attached->score, 1), std::string(3000, 'x'));
    CHECK(env.ok() && env->planState == PlanState::Detached && env->detachReason.size() <= kMaxDetachReasonBytes);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_document_bridge_core_check) {
    int fails = 0;
    fails += checkVersionsAndReattach();
    fails += checkNoopAndValidation();
    fails += checkSharedStaleAndLockTable();
    fails += checkUndoRedo();
    fails += checkReadOnlyAndFailures();
    fails += checkPlanDetachedNotRecompiled();
    if (fails) {
        std::fprintf(stderr, "workspace_document_bridge_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("workspace_document_bridge_check: OK\n");
    return 0;
}
