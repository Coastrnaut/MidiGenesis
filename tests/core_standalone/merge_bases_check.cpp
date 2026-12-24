// MG-1642 AC-3 (backlog.cap_0230.ac03_merge_reports_both_bases): a merge reports its base; a criss-cross merge reports
// both candidate bases, each with both sides' changes since it. Qt-free; links only mg_core; memory workspace.
// 1. simple fork: main and draft F both change after the fork -> 1 base, equal to nearestCommonAncestor, both diffs
//    non-empty; 2. criss-cross: X and Y fork from main, each merges the other's first change -> 2 bases in ascending
//    sequence (x1, y1), each with non-empty current and incoming diffs; 3. two unrelated roots (graph records) -> no base;
//    4. nothing is written. Planted faults (e) mergeBases returns only nearestCommonAncestor and (f) the incoming side's
//    diff dropped each fail this check.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/merge_bases.h"
#include "midigenesis/workspace/revision_graph.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

constexpr mg::Tick kBar = 1920;

void addNote(mg::Composition& c, int bar, int pitch) {
    if (c.tracks.empty()) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = "Keys";
        c.tracks.push_back(t);
    }
    mg::Note n;
    // One id per bar on every branch: notes added on two branches never share an id, so a merge that brings one in
    // never clashes with the other.
    n.id = static_cast<mg::StableId>(1000 + bar);
    if (c.nextId <= n.id) c.nextId = n.id + 1;
    n.start = bar * kBar;
    n.duration = 240;
    n.pitch = pitch;
    c.tracks[0].notes.push_back(n);
    c.tracks[0].sortEvents();
}

mg::Result<CommitResult> commit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& change,
                                std::vector<RevisionId> mergeParents = {}) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition score = snap->envelope.score;
    change(score);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    auto env = envelopeFromScore(score, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = mergeParents.empty() ? ChangeKind::ManualEdit : ChangeKind::Merge;
    r.reason = mergeParents.empty() ? "edit" : "merge";
    if (!mergeParents.empty()) r.decision = DecisionInput{DecisionKind::Merge, std::nullopt, "merge"};
    r.mergeParents = std::move(mergeParents);
    return s.commit(r, Actor::user());
}

// A note copied from another version's score (same id, so the merge brings in exactly that change).
std::function<void(mg::Composition&)> bringIn(WorkspaceService& s, const RevisionId& from, int bar) {
    return [&s, from, bar](mg::Composition& c) {
        auto snap = s.snapshotAt(from.str());
        if (!snap.ok()) return;
        for (const auto& n : snap->envelope.score.tracks[0].notes)
            if (n.start == bar * kBar) {
                c.tracks[0].notes.push_back(n);
                c.tracks[0].sortEvents();
                if (c.nextId <= n.id) c.nextId = n.id + 1;
            }
    };
}

int run() {
    MemoryWorkspaceStore store;
    std::int64_t now = 1'800'000'000'000;
    auto svc = WorkspaceService::create(store, "Bases", processIdGenerator(), [&] { return UtcTime{now += 1000}; });
    CHECK(svc.ok());
    auto& s = svc.value();
    auto v1 = commit(s, "main", [](mg::Composition& c) { addNote(c, 0, 60); });
    CHECK(v1.ok());

    // 1. Simple fork.
    CHECK(s.createBranch("F", BranchKind::Draft, "main", Actor::user()).ok());
    auto f1 = commit(s, "F", [](mg::Composition& c) { addNote(c, 1, 62); });
    auto m1 = commit(s, "main", [](mg::Composition& c) { addNote(c, 2, 64); });
    CHECK(f1.ok() && m1.ok());
    const auto seqBefore = store.read().value()->maxSequence().value();
    const auto eventsBefore = store.read().value()->events(100000).value().size();
    auto simple = mergeBaseReport(s, "main", "F");
    CHECK(simple.ok());
    CHECK(store.read().value()->maxSequence().value() == seqBefore);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);
    CHECK(simple->bases.size() == 1);
    auto graph = s.graph();
    CHECK(graph.ok());
    CHECK(simple->bases[0].base == graph->nearestCommonAncestor(m1->revision, f1->revision).value());
    CHECK(simple->bases[0].base == v1->revision);
    CHECK(!simple->bases[0].current.empty() && !simple->bases[0].incoming.empty());

    // 2. Criss-cross.
    CHECK(s.createBranch("X", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(s.createBranch("Y", BranchKind::Draft, "main", Actor::user()).ok());
    auto x1 = commit(s, "X", [](mg::Composition& c) { addNote(c, 4, 65); });
    auto y1 = commit(s, "Y", [](mg::Composition& c) { addNote(c, 5, 67); });
    CHECK(x1.ok() && y1.ok());
    auto mx = commit(s, "X", bringIn(s, y1->revision, 5), {y1->revision});
    auto my = commit(s, "Y", bringIn(s, x1->revision, 4), {x1->revision});
    CHECK(mx.ok() && my.ok());
    auto x2 = commit(s, "X", [](mg::Composition& c) { addNote(c, 6, 69); });
    auto y2 = commit(s, "Y", [](mg::Composition& c) { addNote(c, 7, 71); });
    CHECK(x2.ok() && y2.ok());
    auto crisscross = mergeBaseReport(s, "X", "Y");
    CHECK(crisscross.ok());
    CHECK(crisscross->bases.size() == 2);
    CHECK(crisscross->bases[0].base == x1->revision);  // ascending sequence
    CHECK(crisscross->bases[1].base == y1->revision);
    for (const auto& b : crisscross->bases) {
        CHECK(!b.current.empty());
        CHECK(!b.incoming.empty());
    }
    auto g2 = s.graph();
    CHECK(g2.ok());
    CHECK((g2->mergeBases(x2->revision, y2->revision) == std::vector<RevisionId>{x1->revision, y1->revision}));
    // By revision id the same report.
    auto byId = mergeBaseReport(s, x2->revision.str(), y2->revision.str());
    CHECK(byId.ok() && byId->bases.size() == 2);
    CHECK(CODE(mergeBaseReport(s, "X", "no such branch"), "ws.diff.unknown"));

    // 3. Unrelated roots: no base.
    IdGenerator& ids = processIdGenerator();
    RevisionRecord ra, rb;
    ra.id = ids.next<IdKind::Revision>().take();
    ra.sequence = 1;
    rb.id = ids.next<IdKind::Revision>().take();
    rb.sequence = 2;
    const auto loose = RevisionGraph::fromRecords({ra, rb}, {}, 2);
    CHECK(loose.mergeBases(ra.id, rb.id).empty());

    // 4. Reading wrote nothing.
    const auto seqAfter = store.read().value()->maxSequence().value();
    const auto eventsAfter = store.read().value()->events(100000).value().size();
    CHECK(mergeBaseReport(s, "X", "Y").ok());
    CHECK(store.read().value()->maxSequence().value() == seqAfter);
    CHECK(store.read().value()->events(100000).value().size() == eventsAfter);
    return 0;
}

}  // namespace

MG_TEST_MAIN(merge_bases_check) {
    if (run() != 0) return 1;
    std::printf("merge_bases_check: OK\n");
    return 0;
}
