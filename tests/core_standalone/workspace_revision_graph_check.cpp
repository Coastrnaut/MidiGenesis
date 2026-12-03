// Qt-free revision graph check (MG-377): links only mg_core and runs in every preset including core-only.
// Fixture A is built through the workspace service (edits, undo, redo, restore, a draft branch and a merge); its graph
// must be intact with hand-computed counts and ancestor answers. Damaged record sets (one per finding code) are handed
// to the pure check; content damage uses the in-memory store's blob-corruption hook. History rewriting through a raw
// store transaction (head moved backwards or sideways, duplicate identity or sequence) is refused, and a failed final
// commit step leaves heads and the version count unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int pitchOffset) {
    mg::Composition c;
    c.title = "Graph";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + pitchOffset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind = ChangeKind::ManualEdit) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = "edit";
    return r;
}

// Fixture A: v1 root; v2..v4 edits; v5 undo (= v3); v6 redo (= v4); v7 restore (= v2); branch alt from v2 with v8, v9;
// v10 merge of v9 into main. Oracle: 10 nodes, 10 parent links, 2 branches.
struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::vector<RevisionId> v;  // v[1]..v[10]; v[0] unused
};

int build(Fixture& f, bool merge = true) {
    auto svc = WorkspaceService::create(f.store, "Graph");
    CHECK(svc.ok());
    f.svc.emplace(std::move(svc).take());
    auto& s = *f.svc;
    f.v.assign(1, RevisionId{});
    f.v.push_back(s.snapshot("main")->revision.id);
    for (int i = 0; i < 3; ++i) {
        auto r = s.commit(change(s.snapshot("main").value(), scoreWith(i)), Actor::user());
        CHECK(r.ok());
        f.v.push_back(r->revision);
    }
    auto u = s.restore("main", s.snapshot("main")->token.str(), f.v[3].str(), ChangeKind::Undo, "undo", Actor::user());
    CHECK(u.ok());
    f.v.push_back(u->revision);
    auto rd = s.restore("main", s.snapshot("main")->token.str(), f.v[4].str(), ChangeKind::Redo, "redo", Actor::user());
    CHECK(rd.ok());
    f.v.push_back(rd->revision);
    auto rs = s.restore("main", s.snapshot("main")->token.str(), f.v[2].str(), ChangeKind::Restore, "restore", Actor::user());
    CHECK(rs.ok());
    f.v.push_back(rs->revision);
    CHECK(s.createBranch("alt", BranchKind::Draft, f.v[2].str(), Actor::user()).ok());
    for (int i = 5; i < 7; ++i) {
        auto r = s.commit(change(s.snapshot("alt").value(), scoreWith(i)), Actor::user());
        CHECK(r.ok());
        f.v.push_back(r->revision);
    }
    if (merge) {
        auto req = change(s.snapshot("main").value(), scoreWith(7), ChangeKind::Merge);
        req.mergeParents = {f.v[9]};
        auto m = s.commit(req, Actor::user());
        CHECK(m.ok());
        f.v.push_back(m->revision);
    }
    return 0;
}

int checkIntactFixture() {
    Fixture f;
    CHECK(build(f) == 0);
    auto rep = f.svc->verifyGraph(true);
    CHECK(rep.ok());
    for (const auto& x : rep->findings) std::fprintf(stderr, "unexpected %s %s %s\n", x.code.c_str(), x.subject.c_str(), x.detail.c_str());
    CHECK(rep->ok() && rep->contentChecked);
    CHECK(rep->nodes == 10 && rep->edges == 10 && rep->branches == 2);
    auto g = f.svc->graph();
    CHECK(g.ok() && g->size() == 10 && g->maxSequence() == 10);
    // Parents precede children; topological order is ascending sequence.
    auto order = g->topologicalOrder();
    CHECK(order.size() == 10);
    for (std::size_t i = 0; i < order.size(); ++i) CHECK(order[i] == f.v[i + 1]);
    CHECK(g->node(f.v[10])->parents.size() == 2 && g->node(f.v[10])->parents[0] == f.v[7] && g->node(f.v[10])->parents[1] == f.v[9]);
    auto kids = g->children(f.v[2]);
    CHECK(kids.size() == 2 && kids[0] == f.v[3] && kids[1] == f.v[8]);
    CHECK(g->children(f.v[10]).empty());
    // Structure-only verification and a read-only store work too and change nothing.
    f.store.setReadOnly(true);
    auto ro = f.svc->verifyGraph(false);
    CHECK(ro.ok() && ro->ok() && !ro->contentChecked);
    f.store.setReadOnly(false);
    // A fresh workspace: one node, no parent links.
    MemoryWorkspaceStore fresh;
    auto s2 = WorkspaceService::create(fresh, "Fresh");
    CHECK(s2.ok());
    auto r2 = s2->verifyGraph(true);
    CHECK(r2.ok() && r2->ok() && r2->nodes == 1 && r2->edges == 0 && r2->branches == 1);
    return 0;
}

int checkNavigation() {
    Fixture f;
    CHECK(build(f, false) == 0);
    auto g = f.svc->graph();
    CHECK(g.ok());
    const auto& v = f.v;
    // Before the merge: the heads v7 (main) and v9 (alt) meet at the fork version v2.
    CHECK(g->nearestCommonAncestor(v[7], v[9]) == v[2]);
    CHECK(g->nearestCommonAncestor(v[9], v[7]) == v[2]);
    CHECK(g->nearestCommonAncestor(v[7], v[7]) == v[7]);
    CHECK(g->nearestCommonAncestor(v[4], v[6]) == v[4]);
    CHECK(g->nearestCommonAncestor(v[1], v[9]) == v[1]);
    CHECK(g->isAncestor(v[1], v[9]) && g->isAncestor(v[2], v[8]) && g->isAncestor(v[9], v[9]));
    CHECK(!g->isAncestor(v[9], v[7]) && !g->isAncestor(v[3], v[8]) && !g->isAncestor(v[7], v[2]));
    auto unknown = processIdGenerator().next<IdKind::Revision>().value();
    CHECK(!g->isAncestor(unknown, v[7]) && !g->nearestCommonAncestor(unknown, v[7]));
    // After the merge: the alt head is an ancestor of the main head.
    auto req = change(f.svc->snapshot("main").value(), scoreWith(7), ChangeKind::Merge);
    req.mergeParents = {v[9]};
    auto m = f.svc->commit(req, Actor::user());
    CHECK(m.ok());
    auto g2 = f.svc->graph();
    CHECK(g2.ok());
    CHECK(g2->nearestCommonAncestor(m->revision, v[9]) == v[9]);
    CHECK(g2->isAncestor(v[8], m->revision) && g2->isAncestor(v[5], m->revision));
    return 0;
}

// One damaged record set per finding code.
int checkDamagedRecordSets() {
    Fixture f;
    CHECK(build(f) == 0);
    auto g = f.svc->graph();
    CHECK(g.ok());
    const auto base = g->records();
    const auto branches = g->branches();
    const auto& v = f.v;
    auto at = [&](std::vector<RevisionRecord>& rs, const RevisionId& id) -> RevisionRecord& {
        for (auto& r : rs)
            if (r.id == id) return r;
        return rs.front();
    };
    auto run = [&](std::vector<RevisionRecord> rs, std::vector<BranchRecord> bs, std::uint64_t max) {
        return RevisionGraph::fromRecords(std::move(rs), std::move(bs), max).check();
    };
    CHECK(run(base, branches, 10).ok());
    auto& ids = processIdGenerator();
    const auto ghost = ids.next<IdKind::Revision>().value();
    {  // head pointing at a version that does not exist
        auto bs = branches;
        bs[1].head = ghost;
        auto rep = run(base, bs, 10);
        CHECK(rep.has("ws.graph.head_missing", bs[1].id.str()));
    }
    {  // a parent that does not exist
        auto rs = base;
        at(rs, v[4]).parents = {ghost};
        CHECK(run(rs, branches, 10).has("ws.graph.parent_missing", v[4].str()));
    }
    {  // a parent saved after its child (no cycle: v9 does not descend from v3)
        auto rs = base;
        at(rs, v[3]).parents = {v[9]};
        auto rep = run(rs, branches, 10);
        CHECK(rep.has("ws.graph.parent_order", v[3].str()) && !rep.has("ws.graph.cycle"));
    }
    {  // a cycle v2 -> v4 -> v3 -> v2
        auto rs = base;
        at(rs, v[2]).parents = {v[4]};
        CHECK(run(rs, branches, 10).has("ws.graph.cycle"));
    }
    {  // the same parent twice
        auto rs = base;
        at(rs, v[4]).parents = {v[3], v[3]};
        CHECK(run(rs, branches, 10).has("ws.graph.parent_duplicate", v[4].str()));
    }
    {  // more than eight parents
        auto rs = base;
        at(rs, v[10]).parents = {v[7], v[9], v[1], v[2], v[3], v[4], v[5], v[6], v[8]};
        CHECK(run(rs, branches, 10).has("ws.graph.parents", v[10].str()));
    }
    {  // duplicate sequence and a gap
        auto rs = base;
        at(rs, v[5]).sequence = 4;
        CHECK(run(rs, branches, 10).has("ws.graph.sequence"));
        CHECK(run(base, branches, 11).has("ws.graph.sequence"));  // reachable count below the highest sequence
    }
    {  // a second root
        auto rs = base;
        at(rs, v[8]).parents.clear();
        CHECK(run(rs, branches, 10).has("ws.graph.root"));
    }
    {  // a version naming an unknown branch
        auto rs = base;
        at(rs, v[8]).branch = ids.next<IdKind::Branch>().value();
        CHECK(run(rs, branches, 10).has("ws.graph.branch_missing", v[8].str()));
    }
    {  // an orphaned main version (not on main's first-parent chain)
        auto rs = base;
        RevisionRecord o = at(rs, v[3]);
        o.id = ids.next<IdKind::Revision>().value();
        o.sequence = 11;
        o.parents = {v[2]};
        rs.push_back(o);
        auto rep = run(rs, branches, 11);
        CHECK(rep.has("ws.graph.orphan", o.id.str()));
    }
    {  // a fork point that does not match the branch chain
        auto bs = branches;
        bs[1].forkedFrom = v[3];
        CHECK(run(base, bs, 10).has("ws.graph.fork", bs[1].id.str()));
    }
    // The check changed nothing in the store.
    auto again = f.svc->verifyGraph(true);
    CHECK(again.ok() && again->ok());
    // Content damage: corrupt the stored score of v3 (shared by the undo version v5).
    const std::string h = g->node(v[3])->scoreHash;
    CHECK(f.store.corruptBlobForTest(h, "{\"tampered\":true}"));
    auto structural = f.svc->verifyGraph(false);
    CHECK(structural.ok() && structural->ok());  // structure is still intact
    auto content = f.svc->verifyGraph(true);
    CHECK(content.ok() && content->has("ws.graph.content", v[3].str()) && content->has("ws.graph.content", v[5].str()));
    CHECK(!content->has("ws.graph.content", v[4].str()));
    return 0;
}

int checkNoRewrite() {
    Fixture f;
    CHECK(build(f) == 0);
    const auto& v = f.v;
    auto mainBefore = f.svc->snapshot("main").value();
    auto altBefore = f.svc->snapshot("alt").value();
    {
        auto tx = f.store.write();
        CHECK(tx.ok());
        auto& w = *tx.value();
        CHECK(CODE(w.setBranchHead(mainBefore.branch.id, v[2]), "ws.store.constraint"));   // backwards
        CHECK(CODE(w.setBranchHead(mainBefore.branch.id, v[9]), "ws.store.constraint"));   // an ancestor via the merge
        CHECK(CODE(w.setBranchHead(altBefore.branch.id, v[7]), "ws.store.constraint"));    // sideways
        CHECK(w.setBranchHead(altBefore.branch.id, v[9]).ok());                             // unchanged head is allowed
        RevisionRecord dup = mainBefore.revision;
        CHECK(CODE(w.insertRevision(dup), "ws.store.constraint"));                          // existing identity
        dup.id = processIdGenerator().next<IdKind::Revision>().value();
        CHECK(CODE(w.insertRevision(dup), "ws.store.constraint"));                          // used sequence
        // dropped without commit
    }
    CHECK(f.svc->snapshot("main")->token == mainBefore.token);
    CHECK(f.svc->snapshot("alt")->token == altBefore.token);
    // A fast-forward to a further descendant is allowed; afterwards a sideways move is still refused.
    CHECK(f.svc->createBranch("ff", BranchKind::Draft, v[2].str(), Actor::user()).ok());
    {
        auto bs = f.svc->branches().value();
        BranchId ff;
        for (const auto& b : bs)
            if (b.name == "ff") ff = b.id;
        auto tx = f.store.write();
        CHECK(tx.ok());
        CHECK(tx.value()->setBranchHead(ff, v[4]).ok());  // v2 -> v4 is a descendant
        CHECK(CODE(tx.value()->setBranchHead(ff, v[8]), "ws.store.constraint"));  // v4 -> v8 is not
    }
    // Undo and restore append a new version whose first parent is the previous head.
    auto before = f.svc->snapshot("main").value();
    auto u = f.svc->restore("main", before.token.str(), v[2].str(), ChangeKind::Restore, "restore", Actor::user());
    CHECK(u.ok());
    auto after = f.svc->snapshot("main").value();
    CHECK(after.revision.parents.size() == 1 && after.revision.parents[0] == before.revision.id);
    CHECK(after.revision.envelopeHash == f.svc->snapshotAt(v[2].str())->revision.envelopeHash);
    auto rep = f.svc->verifyGraph(true);
    CHECK(rep.ok() && rep->ok());
    return 0;
}

int checkAtomicHead() {
    Fixture f;
    CHECK(build(f) == 0);
    auto before = f.svc->snapshot("main").value();
    f.store.failNextCommitForTest();
    CHECK(!f.svc->commit(change(before, scoreWith(20)), Actor::user()).ok());
    CHECK(f.svc->snapshot("main")->token == before.token);
    f.store.failNextCommitForTest();
    CHECK(!f.svc->restore("main", before.token.str(), f.v[3].str(), ChangeKind::Restore, "restore", Actor::user()).ok());
    CHECK(f.svc->snapshot("main")->token == before.token);
    auto g = f.svc->graph();
    CHECK(g.ok() && g->size() == 10 && g->maxSequence() == 10);
    auto rep = f.svc->verifyGraph(true);
    CHECK(rep.ok() && rep->ok());
    // The next commit uses the next sequence (no gap left by the failures).
    auto ok = f.svc->commit(change(before, scoreWith(20)), Actor::user());
    CHECK(ok.ok() && ok->sequence == 11);
    CHECK(f.svc->verifyGraph(false)->ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_revision_graph_core_check) {
    if (checkIntactFixture()) return 1;
    if (checkNavigation()) return 1;
    if (checkDamagedRecordSets()) return 1;
    if (checkNoRewrite()) return 1;
    if (checkAtomicHead()) return 1;
    std::printf("workspace_revision_graph_check: OK\n");
    return 0;
}
