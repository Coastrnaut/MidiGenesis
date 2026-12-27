// MG-1642 AC-1 (backlog.cap_0230.ac01_search_names_change_source): a history search result says which branch a change
// was made on and every merge, in order, that carried it into another branch. Qt-free; links only mg_core; memory
// workspace, fixed clock.
// main v1..v3; draft "B" with bass change b1, merged into main (M1); a direct main change after it; draft "C" with change
// c1 merged into alternative "Alt" (M2), then Alt merged into main (M3). Checks: b1 found by instrument "Bass" names B
// and exactly {M1 on main}; the direct change and v1..v3 have no link; c1 has {M2 on Alt, M3 on main} in order; an index
// built before M3 and extended equals a rebuild; branch labels mark archived and removed branches; the searches write
// nothing. Planted faults (a) mergedVia left empty, (b) carry rule ignoring the first parent, (c) extend not refreshing
// the links each fail this check.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/workspace/history_search.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

constexpr mg::Tick kBar = 1920;

mg::Composition baseSong() {
    mg::Composition c;
    c.title = "Source";
    const char* names[] = {"Piano", "Bass", "Strings"};
    const int programs[] = {0, 33, 48};
    for (int t = 0; t < 3; ++t) {
        mg::Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.program = programs[t];
        tr.channel = t;
        c.tracks.push_back(tr);
    }
    return c;
}

void addNote(mg::Composition& c, int t, int bar, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = bar * kBar;
    n.duration = 240;
    n.pitch = pitch;
    c.tracks[static_cast<std::size_t>(t)].notes.push_back(n);
    c.tracks[static_cast<std::size_t>(t)].sortEvents();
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
    if (!mergeParents.empty()) r.decision = DecisionInput{DecisionKind::Merge, std::nullopt, "take it"};
    r.mergeParents = std::move(mergeParents);
    return s.commit(r, Actor::user());
}

const HistoryEntry* entryOf(const HistoryIndex& index, const RevisionId& rev) {
    for (const auto& e : index.entries())
        if (e.revision == rev) return &e;
    return nullptr;
}

std::uint64_t sequenceOf(WorkspaceService& s, const RevisionId& rev) { return s.revisionMetadata(rev.str()).value().sequence; }

int run() {
    MemoryWorkspaceStore store;
    std::int64_t now = 1'800'000'000'000;
    auto svc = WorkspaceService::create(store, "Source", processIdGenerator(), [&] { return UtcTime{now += 1000}; });
    CHECK(svc.ok());
    auto& s = svc.value();
    auto v1 = commit(s, "main", [](mg::Composition& c) { c = baseSong(); });
    auto v2 = commit(s, "main", [](mg::Composition& c) { addNote(c, 0, 1, 60); });
    auto v3 = commit(s, "main", [](mg::Composition& c) { addNote(c, 2, 2, 72); });
    CHECK(v1.ok() && v2.ok() && v3.ok());
    auto B = s.createBranch("B", BranchKind::Draft, "main", Actor::user());
    CHECK(B.ok());
    auto b1 = commit(s, "B", [](mg::Composition& c) { addNote(c, 1, 3, 36); });
    CHECK(b1.ok());
    auto m1 = commit(s, "main", [](mg::Composition& c) { addNote(c, 1, 3, 36); }, {b1->revision});
    CHECK(m1.ok());
    auto direct = commit(s, "main", [](mg::Composition& c) { addNote(c, 0, 4, 64); });
    CHECK(direct.ok());
    auto Alt = s.createBranch("Alt", BranchKind::Alternative, "main", Actor::user());
    auto C = s.createBranch("C", BranchKind::Draft, "main", Actor::user());
    CHECK(Alt.ok() && C.ok());
    auto c1 = commit(s, "C", [](mg::Composition& c) { addNote(c, 1, 5, 38); });
    CHECK(c1.ok());
    auto m2 = commit(s, "Alt", [](mg::Composition& c) { addNote(c, 1, 5, 38); }, {c1->revision});
    CHECK(m2.ok());
    auto main = s.branches().value();
    BranchId mainId;
    for (const auto& b : main)
        if (b.kind == BranchKind::Main) mainId = b.id;

    const auto seqBefore = store.read().value()->maxSequence().value();
    const auto eventsBefore = store.read().value()->events(100000).value().size();
    auto early = HistoryIndex::build(s);  // before M3
    CHECK(early.ok());
    HistoryIndex extended = std::move(early).take();
    CHECK(store.read().value()->maxSequence().value() == seqBefore);
    CHECK(store.read().value()->events(100000).value().size() == eventsBefore);

    auto m3 = commit(s, "main", [](mg::Composition& c) { addNote(c, 1, 5, 38); }, {m2->revision});
    CHECK(m3.ok());
    CHECK(extended.extend(s).ok());
    auto built = HistoryIndex::build(s);
    CHECK(built.ok());
    const HistoryIndex& index = built.value();
    CHECK(extended.entries() == index.entries());  // a later merge refreshes the links of older versions

    // b1, found by instrument: made on B, merged into main at M1.
    HistoryQuery q;
    q.instrument = "Bass";
    q.limit = kMaxHistoryPage;
    auto page = index.query(q);
    CHECK(page.ok());
    const HistoryEntry* found = nullptr;
    for (const auto& e : page->entries)
        if (e.revision == b1->revision) found = &e;
    CHECK(found != nullptr);
    CHECK(found->branch == B->id);
    CHECK(found->mergedVia == (std::vector<MergeLink>{MergeLink{sequenceOf(s, m1->revision), mainId}}));
    CHECK(branchLabel(index.branches(), found->branch) == "B");
    // Changes made directly on main: no link.
    for (const auto* r : {&v1->revision, &v2->revision, &v3->revision, &direct->revision, &m1->revision, &m3->revision}) {
        const HistoryEntry* e = entryOf(index, *r);
        CHECK(e != nullptr);
        CHECK(e->mergedVia.empty());
    }
    // c1: into Alt (M2), then into main (M3), in that order.
    const HistoryEntry* ec = entryOf(index, c1->revision);
    CHECK(ec != nullptr);
    CHECK(ec->branch == C->id);
    CHECK(ec->mergedVia == (std::vector<MergeLink>{MergeLink{sequenceOf(s, m2->revision), Alt->id},
                                                   MergeLink{sequenceOf(s, m3->revision), mainId}}));
    const HistoryEntry* em2 = entryOf(index, m2->revision);
    CHECK(em2 != nullptr && em2->mergedVia == (std::vector<MergeLink>{MergeLink{sequenceOf(s, m3->revision), mainId}}));

    // Archived and removed branches are still named, and marked.
    std::vector<BranchRecord> marked = index.branches();
    for (auto& b : marked)
        if (b.id == B->id) b.archived = true;
    CHECK(branchLabel(marked, B->id) == "B (archived)");
    {
        auto tx = std::move(store.write()).take();
        CHECK(tx->deleteBranch(B->id).ok());
        CHECK(tx->commit().ok());
    }
    auto afterRemoval = HistoryIndex::build(s);
    CHECK(afterRemoval.ok());
    const HistoryEntry* gone = entryOf(afterRemoval.value(), b1->revision);
    CHECK(gone != nullptr);
    CHECK(gone->branch == B->id);
    CHECK(gone->mergedVia == found->mergedVia);
    CHECK(branchLabel(afterRemoval->branches(), B->id) == B->id.str() + " (removed)");
    return 0;
}

}  // namespace

MG_TEST_MAIN(change_source_check) {
    if (run() != 0) return 1;
    std::printf("change_source_check: OK\n");
    return 0;
}
