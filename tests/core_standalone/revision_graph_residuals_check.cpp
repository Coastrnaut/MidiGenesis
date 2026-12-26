// MG-2473 (extends MG-377): three proofs over the passed revision graph, one mode each.
//   ac01  merge base between real rivals: a criss-cross history whose two heads have two nearest common ancestors; the
//         test finds the rivals itself and the product picks the one saved later for either argument order; a
//         one-answer control fork; planted `planted-earlier-rival` (a rule picking the earlier rival) must differ.
//   ac02  an auditioned take comp (MG-1611) adds exactly one version whose first parent is the comp's start head, every
//         earlier version record stays field-equal, and the full check with content rebuilds every version and matches
//         its recorded fingerprints; planted `planted-changed-content` (a stored envelope changed) is named.
//   ac03  a composing session's plan and its restart (MG-358/359): after recovery the running task with a send intent is
//         uncertain and the other interrupted, the history is unchanged, and every task's base version is in it; planted
//         `planted-missing-base` (a task based on a version not in the history) is flagged by the same membership test.
// Qt-free, in-memory, offline. No provider object exists anywhere in this program, so no provider call can be made.
// Contract: specs/2473-mg-2473-extends-mg-377-revision-graph/contracts/residual-proofs.md.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/take_comp.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::ws;

// ---------------------------------------------------------------------------------------------------------------
// ac01: merge base between real rivals

RevisionRecord rec(const RevisionId& id, std::uint64_t seq, const BranchId& branch, std::vector<RevisionId> parents) {
    RevisionRecord r;
    r.id = id;
    r.sequence = seq;
    r.branch = branch;
    r.author = "user";
    r.parents = std::move(parents);
    return r;
}

BranchRecord branchRec(const BranchId& id, std::string name, BranchKind kind, RevisionId head, std::optional<RevisionId> fork) {
    BranchRecord b;
    b.id = id;
    b.name = std::move(name);
    b.kind = kind;
    b.head = head;
    b.forkedFrom = fork;
    return b;
}

// The test's own reading: common ancestors of a and b that are not an ancestor of another common ancestor.
std::set<RevisionId> rivals(const RevisionGraph& g, const RevisionId& a, const RevisionId& b) {
    std::vector<RevisionId> common;
    for (const auto& r : g.records())
        if (g.isAncestor(r.id, a) && g.isAncestor(r.id, b)) common.push_back(r.id);
    std::set<RevisionId> out;
    for (const auto& c : common) {
        bool below = false;
        for (const auto& d : common)
            if (d != c && g.isAncestor(c, d)) below = true;
        if (!below) out.insert(c);
    }
    return out;
}

// planted-earlier-rival: a wrong rule that picks the rival saved first.
RevisionId earlierRival(const RevisionGraph& g, const std::set<RevisionId>& rs) {
    RevisionId best = *rs.begin();
    for (const auto& r : rs)
        if (g.node(r)->sequence < g.node(best)->sequence) best = r;
    return best;
}

int ac01() {
    auto& ids = processIdGenerator();
    const BranchId mainId = ids.next<IdKind::Branch>().value(), altId = ids.next<IdKind::Branch>().value();
    std::vector<RevisionId> v(8);
    for (std::size_t i = 1; i < v.size(); ++i) v[i] = ids.next<IdKind::Revision>().value();
    const RevisionId &r1 = v[1], &r2 = v[2], &r3 = v[3], &m4 = v[4], &m5 = v[5], &h6 = v[6], &h7 = v[7];
    // r1 root on main; r2 on main and r3 on alt (forked from r1); m4 on main merges (r2, r3); m5 on alt merges (r3, r2);
    // h6 on m4 (main head), h7 on m5 (alt head).
    std::vector<RevisionRecord> rs = {rec(r1, 1, mainId, {}),       rec(r2, 2, mainId, {r1}),     rec(r3, 3, altId, {r1}),
                                      rec(m4, 4, mainId, {r2, r3}), rec(m5, 5, altId, {r3, r2}),  rec(h6, 6, mainId, {m4}),
                                      rec(h7, 7, altId, {m5})};
    std::vector<BranchRecord> bs = {branchRec(mainId, "main", BranchKind::Main, h6, std::nullopt),
                                    branchRec(altId, "alt", BranchKind::Draft, h7, r1)};
    const auto g = RevisionGraph::fromRecords(rs, bs, 7);
    const auto rep = g.check();
    if (!rep.ok()) {
        for (const auto& f : rep.findings) std::fprintf(stderr, "finding %s %s %s\n", f.code.c_str(), f.subject.c_str(), f.detail.c_str());
    }
    CHECK(rep.ok());
    const auto rv = rivals(g, h6, h7);
    CHECK(rv == (std::set<RevisionId>{r2, r3}));  // real rivals: both common, neither an ancestor of the other
    CHECK(!g.isAncestor(r2, r3) && !g.isAncestor(r3, r2));
    const auto ab = g.nearestCommonAncestor(h6, h7);
    const auto ba = g.nearestCommonAncestor(h7, h6);
    CHECK(ab && ba && *ab == r3 && *ba == r3);  // the rival saved later, for either argument order
    CHECK(rv.count(*ab) == 1);
    // planted-earlier-rival: the wrong rule's answer differs from the product's, so the test above rejects it.
    const RevisionId planted = earlierRival(g, rv);
    CHECK(planted == r2 && planted != *ab);

    // Control: a fork with exactly one nearest common ancestor.
    const RevisionId c1 = ids.next<IdKind::Revision>().value(), ca = ids.next<IdKind::Revision>().value(),
                     cb = ids.next<IdKind::Revision>().value();
    const auto gc = RevisionGraph::fromRecords({rec(c1, 1, mainId, {}), rec(ca, 2, mainId, {c1}), rec(cb, 3, altId, {c1})},
                                               {branchRec(mainId, "main", BranchKind::Main, ca, std::nullopt),
                                                branchRec(altId, "alt", BranchKind::Draft, cb, c1)},
                                               3);
    CHECK(gc.check().ok());
    CHECK(rivals(gc, ca, cb) == (std::set<RevisionId>{c1}));
    CHECK(gc.nearestCommonAncestor(ca, cb) == c1 && gc.nearestCommonAncestor(cb, ca) == c1);
    return 0;
}

// ---------------------------------------------------------------------------------------------------------------
// ac02: an auditioned comp becomes an ordinary, rebuildable version

constexpr StableId kBass = 1, kLead = 2;

Composition take(int offset) {
    Composition c;
    c.title = "Residuals";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = static_cast<StableId>(k + 1);
        t.name = k == 0 ? "Bass" : "Lead";
        t.role = k == 0 ? TrackRole::Bass : TrackRole::Lead;
        t.channel = k;
        c.tracks.push_back(t);
    }
    c.nextId = 3;
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 480;
            n.pitch = (k == 0 ? 36 : 64) + offset + i % 3;
            c.tracks[k].notes.push_back(n);
        }
    return c;
}

bool sameRecord(const RevisionRecord& a, const RevisionRecord& b) {
    return a.id == b.id && a.sequence == b.sequence && a.branch == b.branch && a.parents == b.parents &&
           a.envelopeHash == b.envelopeHash && a.scoreHash == b.scoreHash && a.constraintHash == b.constraintHash &&
           a.lockHash == b.lockHash && a.planHash == b.planHash && a.author == b.author && a.reason == b.reason;
}

int ac02() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(take(0), "first").ok());
    CHECK(main.edit(take(1), "second").ok());  // 3 versions on main (the created one and two edits)
    for (int k = 1; k <= 2; ++k) {
        const std::string name = "take " + std::to_string(k);
        CHECK(svc.createBranch(name, BranchKind::Draft, "main", Actor::user()).ok());
        auto b = DocumentBridge::attach(svc, name).take();
        CHECK(b.edit(take(k * 3), name).ok());
    }
    auto g0 = svc.graph();
    CHECK(g0.ok());
    const auto before = g0->records();
    std::size_t onMain = 0;
    const BranchId mainId = svc.snapshot("main").take().branch.id;
    for (const auto& r : before)
        if (r.branch == mainId) ++onMain;
    CHECK(onMain == 3);
    const RevisionId startHead = svc.snapshot("main").take().revision.id;

    auto comp = TakeComp::start(svc, "main", {"take 1", "take 2"});
    CHECK(comp.ok());
    CHECK(comp->pick(0, kBass, 0, 4).ok());
    CHECK(comp->pick(1, kLead, 0, 8).ok());
    CHECK(CODE(comp->accept(main, "too early"), "ws.comp.not_auditioned"));  // refused before the audition
    transport::TransportState player;
    CHECK(comp->audition(player, 16.0).ok());
    CHECK(comp->auditioned());
    auto done = comp->accept(main, "comp of two takes");
    CHECK(done.ok());

    auto g1 = svc.graph();
    CHECK(g1.ok());
    const auto after = g1->records();
    CHECK(after.size() == before.size() + 1);  // exactly one new version
    for (const auto& b : before) {
        const RevisionRecord* now = g1->node(b.id);
        CHECK(now && sameRecord(*now, b));  // every earlier version unchanged
    }
    const RevisionRecord* added = g1->node(done->revision);
    CHECK(added && added->branch == mainId && !added->parents.empty() && added->parents.front() == startHead);
    CHECK(svc.snapshot("main").take().revision.id == done->revision);

    // Every version, the comp version included, rebuilds from storage and matches its recorded fingerprints.
    auto full = svc.verifyGraph(true);
    CHECK(full.ok() && full->ok() && full->contentChecked && full->nodes == after.size());

    // planted-changed-content: change the stored envelope of the second version on main (its envelope is its own).
    std::vector<RevisionRecord> mainRecs;
    for (const auto& r : before)
        if (r.branch == mainId) mainRecs.push_back(r);
    const RevisionRecord* victim = nullptr;
    for (std::size_t i = 1; i < mainRecs.size() && !victim; ++i) {
        const auto shared = std::count_if(after.begin(), after.end(),
                                          [&](const RevisionRecord& r) { return r.envelopeHash == mainRecs[i].envelopeHash; });
        if (shared == 1) victim = &mainRecs[i];
    }
    CHECK(victim != nullptr);
    CHECK(store.corruptBlobForTest(victim->envelopeHash, "x"));
    auto damaged = svc.verifyGraph(true);
    CHECK(damaged.ok() && damaged->has("ws.graph.content", victim->id.str()));
    CHECK(!damaged->has("ws.graph.content", done->revision.str()));
    // MG-4050 T016 (judge 2026-12-26): records that can't be read right now (here every subject read refuses with
    // ws.store.io) are passed on as an error, "can't be checked now", never named as a damaged version.
    store.failSubjectReadsForTest();
    auto notNow = svc.verifyGraph(true);
    CHECK(!notNow.ok() && notNow.error().code == "ws.store.io");
    return 0;
}

// ---------------------------------------------------------------------------------------------------------------
// ac03: a session's plan and its restart agree with the history

// The membership test used for every task (and for the planted one).
bool baseInHistory(const RevisionGraph& g, const TaskRecord& t) { return g.node(t.baseRevision) != nullptr; }

int ac03() {
    using namespace mg::orch;
    MemoryWorkspaceStore store;
    auto song = WorkspaceService::create(store, "session song").take();
    auto main = DocumentBridge::attach(song).take();
    CHECK(main.edit(take(0), "first").ok());
    CHECK(main.edit(take(1), "second").ok());

    SessionService svc(store);
    DurableSessionConfig cfg;
    cfg.branch = "main";
    auto created = svc.create(cfg, planSongDag({{"a", 1, 8}}).value(), TaskActor::user());
    CHECK(created.ok() && created->tasks.size() >= 2);
    const auto sid = created->record.id;
    const auto first = created->task("form@song")->record.id;
    const auto second = created->task("bass@s01")->record.id;
    for (const auto& id : {first, second}) {
        CHECK(svc.transition(id, TaskState::Queued, 0, TaskState::Ready, TaskActor::systemActor(), "").ok());
        CHECK(svc.transition(id, TaskState::Ready, 1, TaskState::Running, TaskActor::systemActor(), "").ok());
    }
    CHECK(svc.markDispatchIntent(first, 2).ok());  // only the first may have sent a request

    auto g0 = song.graph();
    CHECK(g0.ok());
    const auto before = g0->records();

    // "Restart": a second service on the same store recovers the session.
    SessionService restarted(store);
    auto report = restarted.recoverAfterRestart(sid);
    CHECK(report.ok() && report->moved.size() == 2 && report->sessionInterrupted);
    auto loaded = restarted.load(sid);
    CHECK(loaded.ok());
    CHECK(loaded->task("form@song")->state == TaskState::Uncertain);
    CHECK(loaded->task("bass@s01")->state == TaskState::Interrupted);

    auto g1 = song.graph();
    CHECK(g1.ok());
    const auto after = g1->records();
    CHECK(after.size() == before.size());
    for (std::size_t i = 0; i < after.size(); ++i) CHECK(sameRecord(after[i], before[i]));  // the history is unchanged
    for (const auto& t : loaded->tasks) CHECK(baseInHistory(g1.value(), t.record));            // every base is a version

    // planted-missing-base: a task based on a version that is not in the history is flagged.
    TaskRecord planted = loaded->tasks.front().record;
    planted.baseRevision = processIdGenerator().next<IdKind::Revision>().value();
    CHECK(!baseInHistory(g1.value(), planted));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(revision_graph_residuals_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    int r = 1;
    if (mode == "ac01") r = ac01();
    else if (mode == "ac02") r = ac02();
    else if (mode == "ac03") r = ac03();
    else {
        std::fprintf(stderr, "usage: revision_graph_residuals_check ac01|ac02|ac03\n");
        return 2;
    }
    if (r) return r;
    std::printf("revision_graph_residuals_check: OK\n");
    return 0;
}
