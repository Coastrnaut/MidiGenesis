// Qt-free persistent undo check (MG-379): links only mg_core and runs in every preset including core-only.
// A scripted sequence of gestures (MGL compile with an attached plan, hand edit that detaches it, lock change, undo,
// redo, another writer, merge, restore) is compared after every step with an independent reference simulation of the
// two stacks; the session is "restarted" by destroying the service and the document bridge and reopening the same
// store, and the undo/redo state and the content of every undo/redo result (score, locks, plan state, constraints via
// the envelope hash) must be identical. Mismatching, stale, read-only and empty undo attempts are refused.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Undo\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

// Reference model written independently of the service: plain vectors of revision ids.
struct Oracle {
    std::vector<RevisionId> undo, redo;
    void change(const RevisionId& before) {
        undo.push_back(before);
        redo.clear();
    }
    void undone(const RevisionId& before) {
        undo.pop_back();
        redo.push_back(before);
    }
    void redone(const RevisionId& before) {
        redo.pop_back();
        undo.push_back(before);
    }
};

std::string hashOf(WorkspaceService& s, const RevisionId& id) { return s.snapshotAt(id.str())->revision.envelopeHash; }

int same(WorkspaceService& s, DocumentBridge& b, const Oracle& o, const char* where) {
    auto st = s.undoState("main");
    if (!st.ok()) {
        std::fprintf(stderr, "%s: undoState %s\n", where, st.error().message.c_str());
        return 1;
    }
    const std::optional<RevisionId> u = o.undo.empty() ? std::nullopt : std::optional<RevisionId>(o.undo.back());
    const std::optional<RevisionId> r = o.redo.empty() ? std::nullopt : std::optional<RevisionId>(o.redo.back());
    if (st->undoTarget != u || st->redoTarget != r || st->undoDepth != o.undo.size() || st->redoDepth != o.redo.size() ||
        b.canUndo() != !o.undo.empty() || b.canRedo() != !o.redo.empty()) {
        std::fprintf(stderr, "%s: state differs (undo depth %zu/%zu, redo depth %zu/%zu)\n", where, st->undoDepth, o.undo.size(),
                     st->redoDepth, o.redo.size());
        return 1;
    }
    return 0;
}

mg::Composition bumped(mg::Composition c, int delta, bool lockFirst = false) {
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch += delta;
            if (lockFirst) t.notes.front().locked = true;
            break;
        }
    return c;
}

int checkScriptedSequenceAndRestart() {
    MemoryWorkspaceStore store;
    Oracle o;
    std::vector<RevisionId> ids;  // head after every step, for content comparison
    auto head = [&](WorkspaceService& s) { return s.snapshot("main")->revision.id; };
    RevisionId afterCompile, afterHand, afterLock;
    {
        auto svc = WorkspaceService::create(store, "Undo");
        CHECK(svc.ok());
        auto& s = svc.value();
        auto b = DocumentBridge::attach(s);
        CHECK(b.ok());
        CHECK(same(s, b.value(), o, "fresh") == 0);
        CHECK(CODE(b->undo(), "ws.bridge.empty") && CODE(b->redo(), "ws.bridge.empty"));
        // 1. MGL compile: plan attached.
        RevisionId before = head(s);
        CHECK(compilePlan(b.value(), {kPlan, 7, b->token(), "compile"}).ok());
        CHECK(b->head().envelope.planState == PlanState::Attached);
        o.change(before);
        afterCompile = head(s);
        CHECK(same(s, b.value(), o, "compile") == 0);
        // 2. Hand edit: plan detached.
        before = head(s);
        CHECK(b->edit(bumped(b->score(), 1), "hand edit").ok());
        CHECK(b->head().envelope.planState == PlanState::Detached);
        o.change(before);
        afterHand = head(s);
        CHECK(same(s, b.value(), o, "hand") == 0);
        // 3. Lock change.
        before = head(s);
        CHECK(b->edit(bumped(b->score(), 0, true), "lock").ok());
        CHECK(b->head().envelope.locks.notes.size() == 1);
        o.change(before);
        afterLock = head(s);
        CHECK(same(s, b.value(), o, "lock") == 0);
        // 4. Undo: back to the hand edit (unlocked, detached).
        before = head(s);
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, afterHand) && b->head().envelope.locks.notes.empty());
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo 1") == 0);
        // 5. Undo: back to the compiled version (plan attached again, exactly).
        before = head(s);
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, afterCompile) && b->head().envelope.planState == PlanState::Attached);
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo 2") == 0);
        // 6. Redo once.
        before = head(s);
        CHECK(b->redo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, afterHand));
        o.redone(before);
        CHECK(same(s, b.value(), o, "redo 1") == 0);
        // Undo and redo appended versions; nothing was rewritten.
        CHECK(s.history("main", 100)->size() == 7);
        CHECK(s.verifyGraph(true)->ok());
    }
    // Restart: every in-memory object is gone; the store is reopened.
    {
        auto svc = WorkspaceService::open(store);
        CHECK(svc.ok());
        auto& s = svc.value();
        auto b = DocumentBridge::attach(s);
        CHECK(b.ok());
        CHECK(same(s, b.value(), o, "after restart") == 0);
        // 7. Redo after restart: the locked version comes back exactly.
        RevisionId before = head(s);
        CHECK(b->redo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, afterLock) && b->head().envelope.locks.notes.size() == 1);
        o.redone(before);
        CHECK(same(s, b.value(), o, "redo after restart") == 0);
        // 8. Undo after restart.
        before = head(s);
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, afterHand));
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo after restart") == 0);
        // 9. A new edit clears redo.
        before = head(s);
        CHECK(b->edit(bumped(b->score(), 2), "new idea").ok());
        o.change(before);
        CHECK(!b->canRedo());
        CHECK(same(s, b.value(), o, "new edit") == 0);
        // 10. Another writer (a second window) commits; refresh shows it as the next undo step.
        auto other = DocumentBridge::attach(s);
        CHECK(other.ok());
        before = head(s);
        CHECK(other->edit(bumped(other->score(), 3), "other window").ok());
        o.change(before);
        auto changed = b->refresh();
        CHECK(changed.ok() && changed.value());
        CHECK(same(s, b.value(), o, "other writer") == 0);
        // 11. Undo reverts the other writer's change first (never jumps over it).
        before = head(s);
        RevisionId target = o.undo.back();
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, target));
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo other") == 0);
        // 12. Merge an alternative: undo returns to the first parent's content.
        CHECK(s.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
        auto alt = DocumentBridge::attach(s, "alt");
        CHECK(alt.ok() && alt->edit(bumped(alt->score(), 5), "alt idea").ok());
        before = head(s);
        ChangeRequest m;
        m.branch = "main";
        m.baseToken = s.snapshot("main")->token.str();
        m.proposed = s.snapshot("alt")->envelope;
        m.kind = ChangeKind::Merge;
        m.reason = "merge alt";
        m.mergeParents = {alt->head().revision.id};
        CHECK(s.commit(m, Actor::user()).ok());
        o.change(before);
        CHECK(b->refresh().ok());
        CHECK(same(s, b.value(), o, "merge") == 0);
        const RevisionId preMerge = before;
        before = head(s);
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, preMerge));
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo merge") == 0);
        // 13. Restore any retained version is a normal change and itself undoable.
        before = head(s);
        CHECK(s.restore("main", s.snapshot("main")->token.str(), afterCompile.str(), ChangeKind::Restore, "restore", Actor::user()).ok());
        o.change(before);
        CHECK(b->refresh().ok());
        CHECK(same(s, b.value(), o, "restore") == 0);
        before = head(s);
        target = o.undo.back();
        CHECK(b->undo().ok());
        CHECK(b->head().revision.envelopeHash == hashOf(s, target));
        o.undone(before);
        CHECK(same(s, b.value(), o, "undo restore") == 0);
        CHECK(s.verifyGraph(true)->ok());
    }
    // A second restart keeps the final state.
    {
        auto svc = WorkspaceService::open(store);
        auto& s = svc.value();
        auto b = DocumentBridge::attach(s);
        CHECK(b.ok());
        CHECK(same(s, b.value(), o, "second restart") == 0);
    }
    return 0;
}

int checkRefusals() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Refusals");
    auto& s = svc.value();
    auto b = DocumentBridge::attach(s);
    CHECK(b.ok());
    const RevisionId root = s.snapshot("main")->revision.id;
    CHECK(compilePlan(b.value(), {kPlan, 3, b->token(), "compile"}).ok());
    const RevisionId c1 = b->head().revision.id;
    CHECK(b->edit(bumped(b->score(), 1), "e2").ok());
    const RevisionId e2 = b->head().revision.id;
    auto st = s.undoState("main");
    CHECK(st.ok() && st->undoTarget == c1 && st->undoDepth == 2 && !st->canRedo());
    const std::string tok = b->token();
    // Undo naming another target than the top is refused (service, stage and shared command), head unchanged.
    CHECK(CODE(s.restore("main", tok, root.str(), ChangeKind::Undo, "undo", Actor::user()), "ws.service.undo"));
    CHECK(CODE(s.restore("main", tok, c1.str(), ChangeKind::Redo, "redo", Actor::user()), "ws.service.undo"));  // nothing to redo
    ChangeRequest direct;
    direct.branch = "main";
    direct.baseToken = tok;
    direct.proposed = s.snapshotAt(c1.str())->envelope;
    direct.kind = ChangeKind::Undo;
    CHECK(CODE(s.stage(direct, Actor::user()), "ws.service.undo"));   // undo must name its target
    CHECK(CODE(s.commit(direct, Actor::user()), "ws.service.undo"));
    auto cmd = executeCommand(s, makeCommand("revision.restore", mg::Json(mg::JsonObject{{"branch", "main"}, {"base", tok}, {"target", root.str()},
                                                                                          {"kind", "undo"}, {"reason", "undo"}})),
                              hostActor(Host::Cli));
    CHECK(!cmd["ok"].asBool() && cmd["error"]["code"].asString() == "ws.service.undo");
    CHECK(s.snapshot("main")->revision.id == e2);
    // Stale base.
    CHECK(b->undo().ok());
    CHECK(CODE(s.restore("main", tok, c1.str(), ChangeKind::Undo, "undo", Actor::user()), "ws.service.stale"));
    // Agents cannot undo.
    CHECK(CODE(s.restore("main", b->token(), root.str(), ChangeKind::Undo, "undo", Actor::agent("helper")), "ws.service.not_permitted"));
    // Read-only: refused, state kept.
    store.setReadOnly(true);
    const std::string t = b->token();
    CHECK(CODE(b->undo(), "ws.service.read_only") && b->token() == t && b->canUndo() && b->canRedo());
    store.setReadOnly(false);
    // A failed save leaves the state unchanged.
    const auto before = s.undoState("main").value();
    store.failNextCommitForTest();
    CHECK(!b->undo().ok());
    auto after = s.undoState("main").value();
    CHECK(after.undoTarget == before.undoTarget && after.redoTarget == before.redoTarget && after.undoDepth == before.undoDepth);
    // Undo to the root, then nothing more to undo.
    CHECK(b->undo().ok());
    CHECK(!b->canUndo() && CODE(b->undo(), "ws.bridge.empty"));
    CHECK(b->head().revision.envelopeHash == s.snapshotAt(root.str())->revision.envelopeHash);
    // Each branch has its own history; a new branch starts from its fork with empty stacks.
    CHECK(s.createBranch("side", BranchKind::Draft, c1.str(), Actor::user()).ok());
    auto side = s.undoState("side");
    CHECK(side.ok() && !side->canUndo() && !side->canRedo());
    // An assistant's proposal on the draft is undoable by the person (not by the assistant).
    {
        ChangeRequest ap;
        ap.branch = "side";
        ap.baseToken = s.snapshot("side")->token.str();
        ap.proposed = envelopeFromScore(bumped(s.snapshot("side")->envelope.score, 6)).value();
        ap.kind = ChangeKind::AgentPatch;
        ap.reason = "proposal";
        CHECK(s.commit(ap, Actor::agent("arranger")).ok());
        auto st2 = s.undoState("side");
        CHECK(st2.ok() && st2->undoTarget == c1 && st2->undoDepth == 1);
        CHECK(CODE(s.restore("side", s.snapshot("side")->token.str(), c1.str(), ChangeKind::Undo, "undo", Actor::agent("arranger")),
                   "ws.service.not_permitted"));
        auto draft = DocumentBridge::attach(s, "side");
        CHECK(draft.ok() && draft->canUndo() && draft->undo().ok());
        CHECK(draft->head().revision.envelopeHash == s.snapshotAt(c1.str())->revision.envelopeHash && draft->canRedo());
    }
    CHECK(CODE(s.undoState("nope"), "ws.service.branch"));
    // A damaged undo record (a second commit record for the head) is reported; the document still opens and saves,
    // undo is unavailable until a new change starts fresh stacks.
    const RevisionId damaged = s.snapshot("main")->revision.id;
    {
        auto tx = store.write();
        CHECK(tx.ok());
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "revision.committed", damaged.str(), R"({"kind":"manual_edit"})", utcNow()};
        CHECK(tx.value()->appendEvent(e).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(s.undoState("main"), "ws.service.metadata"));
    auto reopened = DocumentBridge::attach(s);
    CHECK(reopened.ok() && !reopened->canUndo());
    CHECK(CODE(s.restore("main", reopened->token(), c1.str(), ChangeKind::Undo, "undo", Actor::user()), "ws.service.metadata"));
    CHECK(compilePlan(reopened.value(), {kPlan, 9, reopened->token(), "after damage"}).ok());
    CHECK(reopened->canUndo() && reopened->undoState().undoTarget == damaged && reopened->undoState().undoDepth == 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_persistent_undo_core_check) {
    if (checkScriptedSequenceAndRestart()) return 1;
    if (checkRefusals()) return 1;
    std::printf("workspace_persistent_undo_check: OK\n");
    return 0;
}
