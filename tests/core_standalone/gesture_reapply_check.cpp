// MG-2440 (extends MG-327): a stale gesture shows the intervening change and can be reapplied (backlog.r8_167.ac01);
// a redo version discarded by a new edit after undo stays reachable (backlog.r8_167.ac02). Qt-free, links only mg_core.
// Usage: mg_core_tests gesture_reapply_check ac01|ac02. Each part also runs its assertions against a planted fault and
// requires them to fail there.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/stale_reapply.h"

#define CHECK(x) do { if (!(x)) { if (!quiet) std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Error;
using mg::Result;
bool quiet = false;  // planted runs expect failures; keep their messages out of the log

mg::Composition seed() {
    mg::Composition c;
    c.title = "Reapply";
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

mg::Composition transposed(mg::Composition c, int by, std::size_t note) {
    c.tracks.front().notes[note].pitch += by;
    return c;
}
int pitch(const mg::Composition& c, std::size_t note) { return c.tracks.front().notes[note].pitch; }
std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }
std::size_t historyLength(WorkspaceService& s) {
    auto h = s.history("main", kMaxHistoryLimit);
    return h.ok() ? h->size() : 0;
}
bool failsWith(const Result<ReapplyOutcome>& r, const char* code) { return !r.ok() && r.error().code == code; }

// The functions under test, so the same assertions can run against a planted stand-in.
struct Reapplier {
    std::function<Result<InterveningChange>(WorkspaceService&, std::string_view, const Snapshot&)> list;
    std::function<Result<ReapplyOutcome>(DocumentBridge&, const Snapshot&, const mg::Composition&)> preview;
    std::function<Result<ReapplyOutcome>(DocumentBridge&, const Snapshot&, const mg::Composition&, std::string)> reapply;
};

Reapplier real() {
    return {interveningChange, reapplyPreview, reapplyGesture};
}

// MG-327's passed behaviour: a stale gesture is refused and dropped; nothing says what changed in between.
Reapplier mg327Behaviour() {
    Reapplier r;
    r.list = [](WorkspaceService&, std::string_view, const Snapshot&) -> Result<InterveningChange> { return InterveningChange{}; };
    r.preview = [](DocumentBridge& b, const Snapshot&, const mg::Composition&) -> Result<ReapplyOutcome> {
        (void)b.refresh();
        return ReapplyOutcome{};
    };
    r.reapply = [](DocumentBridge& b, const Snapshot&, const mg::Composition&, std::string) -> Result<ReapplyOutcome> {
        (void)b.refresh();
        return Error{"ws.service.stale", "the song changed; the gesture was dropped"};
    };
    return r;
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> me, other;
    Snapshot base;
    bool make() {
        auto s = WorkspaceService::create(store, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s.value()));
        auto a = DocumentBridge::attach(*svc);
        auto b = DocumentBridge::attach(*svc);
        if (!a.ok() || !b.ok()) return false;
        me.emplace(std::move(a.value()));
        other.emplace(std::move(b.value()));
        if (!me->edit(seed(), "seed").ok() || !other->refresh().ok()) return false;
        base = me->head();
        return true;
    }
};

int listingAndCleanReapply(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    // At the head nothing is in between.
    auto none = f.list(*x.svc, "main", x.base);
    CHECK(none.ok() && none->versions.empty() && !none->truncated);
    // Another writer commits a manual edit and an approval.
    CHECK(x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    CHECK(x.other->approve(transposed(x.other->score(), 1, 1), x.other->token(), "proposal").ok());
    // The person's gesture, computed from the base, is stale.
    const mg::Composition edited = transposed(x.base.envelope.score, 2, 3);
    CHECK(!x.me->edit(edited, "lift").ok());
    // The intervening change, oldest first.
    auto list = f.list(*x.svc, "main", x.base);
    CHECK(list.ok() && list->versions.size() == 2);
    CHECK(list->versions[0].kind == "manual_edit" && list->versions[1].kind == "approval");
    CHECK(list->versions[0].sequence < list->versions[1].sequence);
    CHECK(!list->versions[0].author.empty());
    // Reapply: one version of the person holding both changes.
    const std::size_t before = historyLength(*x.svc);
    auto r = f.reapply(*x.me, x.base, edited, "lift");
    CHECK(r.ok() && r->commit.has_value() && r->conflicts.empty() && r->intervening.versions.size() == 2);
    CHECK(historyLength(*x.svc) == before + 1);
    auto h = x.svc->history("main", 1);
    CHECK(h.ok() && h->front().record.reason == "reapply: lift");
    auto meta = x.svc->revisionMetadata(h->front().record.id.str());
    CHECK(meta.ok() && meta->operation == "manual_edit");
    CHECK(pitch(x.me->score(), 0) == 61 && pitch(x.me->score(), 1) == 62 && pitch(x.me->score(), 3) == 65);
    return 0;
}

int clashStoresNothing(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    CHECK(x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    const mg::Composition edited = transposed(x.base.envelope.score, 5, 0);  // the same note, another value
    const std::string token = x.other->token();
    const std::size_t before = historyLength(*x.svc);
    auto undoBefore = x.svc->undoState("main");
    CHECK(undoBefore.ok());
    auto p = f.preview(*x.me, x.base, edited);
    CHECK(p.ok() && p->conflicts.size() == 1 && p->conflicts[0].kind == MergeItemKind::Note);
    CHECK(p->intervening.versions.size() == 1 && !p->proposed.has_value());
    auto r = f.reapply(*x.me, x.base, edited, "clash");
    CHECK(failsWith(r, "ws.reapply.conflicts"));
    CHECK(r.error().message.find("note:") != std::string::npos);
    CHECK(historyLength(*x.svc) == before && x.me->token() == token);
    auto undoAfter = x.svc->undoState("main");
    CHECK(undoAfter.ok() && undoAfter->undoTarget == undoBefore->undoTarget && undoAfter->undoDepth == undoBefore->undoDepth);
    return 0;
}

int lockedClash(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    mg::Composition lock = x.other->score();
    lock.tracks.front().notes[2].locked = true;
    CHECK(x.other->edit(lock, "lock note").ok());
    const std::size_t before = historyLength(*x.svc);
    auto r = f.reapply(*x.me, x.base, transposed(x.base.envelope.score, 3, 2), "on locked");
    CHECK(failsWith(r, "ws.reapply.conflicts"));
    CHECK(historyLength(*x.svc) == before);
    return 0;
}

int nothingToReapply(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    CHECK(x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    const std::size_t before = historyLength(*x.svc);
    auto r = f.reapply(*x.me, x.base, transposed(x.base.envelope.score, 1, 0), "same");  // identical change
    CHECK(failsWith(r, "ws.bridge.noop"));
    CHECK(historyLength(*x.svc) == before);
    return 0;
}

int readOnlyAndForeignBase(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    CHECK(x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    const std::size_t before = historyLength(*x.svc);
    x.store.setReadOnly(true);
    auto r = f.reapply(*x.me, x.base, transposed(x.base.envelope.score, 2, 3), "ro");
    CHECK(!r.ok() && r.error().code != "ws.reapply.conflicts");
    x.store.setReadOnly(false);
    CHECK(historyLength(*x.svc) == before);
    // A base from another workspace is not on this branch.
    Fixture y;
    CHECK(y.make());
    auto foreign = f.list(*x.svc, "main", y.base);
    CHECK(!foreign.ok() && foreign.error().code == "ws.reapply.base");
    return 0;
}

int headMovesAfterPreview(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    CHECK(x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    const mg::Composition edited = transposed(x.base.envelope.score, 2, 3);
    auto p = f.preview(*x.me, x.base, edited);
    CHECK(p.ok() && p->proposed.has_value() && !p->commit.has_value());
    const std::size_t afterPreview = historyLength(*x.svc);
    CHECK(x.other->edit(transposed(x.other->score(), 1, 1), "again").ok());  // the head moves once more
    CHECK(historyLength(*x.svc) == afterPreview + 1);                        // the preview stored nothing
    auto r = f.reapply(*x.me, x.base, edited, "lift");
    CHECK(r.ok() && r->commit.has_value() && r->intervening.versions.size() == 2);
    CHECK(pitch(x.me->score(), 0) == 61 && pitch(x.me->score(), 1) == 62 && pitch(x.me->score(), 3) == 65);
    return 0;
}

int planStaysDetached(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    // The base carries an attached plan (as MGL compile writes it).
    mg::mgl::Project project;
    project.score = x.me->score();
    auto attached = attachPlan(x.me->head().envelope, project);
    CHECK(attached.ok());
    CHECK(x.me->commitEnvelope(attached.value(), ChangeKind::MglCompile, x.me->token(), "compile").ok());
    x.base = x.me->head();
    CHECK(x.other->refresh().ok() && x.other->edit(transposed(x.other->score(), 1, 0), "nudge").ok());
    auto r = f.reapply(*x.me, x.base, transposed(x.base.envelope.score, 2, 3), "lift");
    CHECK(r.ok() && r->commit.has_value());
    CHECK(x.me->head().envelope.planState == PlanState::Detached && x.me->head().envelope.plan.has_value());
    return 0;
}

int longHistoryTruncated(const Reapplier& f) {
    Fixture x;
    CHECK(x.make());
    // 1001 versions by another writer after the base: the listing stops at the history limit and says so.
    for (std::size_t i = 0; i <= kMaxHistoryLimit; ++i)
        CHECK(x.other->edit(transposed(x.other->score(), (i % 2) ? -1 : 1, 0), "step").ok());
    auto list = f.list(*x.svc, "main", x.base);
    CHECK(list.ok() && list->truncated && list->versions.size() == kMaxHistoryLimit);
    auto r = f.reapply(*x.me, x.base, transposed(x.base.envelope.score, 2, 3), "late");
    CHECK(r.ok() && r->commit.has_value() && r->intervening.truncated);
    CHECK(pitch(x.me->score(), 3) == 65);
    return 0;
}

int ac01(const Reapplier& f) {
    int fails = 0;
    for (const auto& part : {listingAndCleanReapply, clashStoresNothing, lockedClash, nothingToReapply, readOnlyAndForeignBase,
                             headMovesAfterPreview, planStaysDetached,
                             longHistoryTruncated})
        fails += part(f);
    return fails;
}

// AC-2: a version discarded from the redo stack stays readable by id, in the history and in a verified graph.
bool reachable(WorkspaceService& svc, const RevisionId& id, const std::string& score) {
    auto snap = svc.snapshotAt(id.str());
    if (!snap.ok() || canonical(snap->envelope.score) != score) return false;
    auto h = svc.history("main", kMaxHistoryLimit);
    if (!h.ok()) return false;
    bool inHistory = false;
    for (const RevisionSummary& s : h.value()) inHistory = inHistory || s.record.id == id;
    auto g = svc.verifyGraph(true);
    return inHistory && g.ok() && g->ok();
}

int ac02(int& planted) {
    Fixture x;
    CHECK(x.make());
    const mg::Composition b = transposed(x.me->score(), 2, 1);
    CHECK(x.me->edit(b, "B").ok());
    const RevisionId bId = x.me->head().revision.id;
    CHECK(x.me->undo().ok() && x.me->canRedo());
    CHECK(x.me->edit(transposed(x.me->score(), 3, 2), "C").ok());
    CHECK(!x.me->canRedo());  // the redo step was discarded by the new edit
    CHECK(reachable(*x.svc, bId, canonical(b)));
    // Planted: a version this store never held, and B with another score, must not count as reachable.
    Fixture y;
    CHECK(y.make());
    if (!reachable(*x.svc, y.base.revision.id, canonical(y.base.envelope.score))) ++planted;
    if (!reachable(*x.svc, bId, canonical(transposed(b, 1, 0)))) ++planted;
    CHECK(planted == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(gesture_reapply_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "ac01") {
        const int fails = ac01(real());
        quiet = true;
        const int plantedFails = ac01(mg327Behaviour());
        quiet = false;
        if (fails || plantedFails == 0) {
            std::fprintf(stderr, "FAIL backlog.r8_167.ac01: %d group(s) failed, planted MG-327 behaviour failed %d group(s)\n", fails,
                         plantedFails);
            return 1;
        }
        std::printf("backlog.r8_167.ac01: OK (8 groups; planted MG-327 behaviour refused in %d of 8 groups)\n", plantedFails);
        return 0;
    }
    if (part == "ac02") {
        int planted = 0;
        if (ac02(planted)) {
            std::fprintf(stderr, "FAIL backlog.r8_167.ac02\n");
            return 1;
        }
        std::printf("backlog.r8_167.ac02: OK (discarded redo version reachable by id, history and graph; %d planted refused)\n", planted);
        return 0;
    }
    std::fprintf(stderr, "usage: gesture_reapply_check ac01|ac02\n");
    return 2;
}
