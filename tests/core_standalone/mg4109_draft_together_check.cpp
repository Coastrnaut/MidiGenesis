// MG-4109: a refused suggestion leaves no draft branch behind. saveCandidate writes a new draft branch, its branch.created event
// and the candidate's version in one transaction (WorkspaceService::commitOnNewBranch): a refused version (a lock mark the
// caller's lock list does not name, AC-1, refused by the early check as before MG-4109) or a failed store write (AC-2) leaves
// the branch and event counts as they were and reports no saved candidate. An empty draft left by the old order stays listed, readable and reused (AC-4).
// Contract: specs/4109-mg-4109-draft-and-first-version-together/contracts/draft-together.md. Qt-free: links only mg_core.
// Planted fault PF-1 ("branch before the commit"): oldOrder() runs the two old steps (createBranch, then commit) on the same
// candidate; it must leave one branch and one event more.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;
using mg::Json;
using mg::Status;
using mg::okStatus;

Composition song() {
    Composition c;
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = "Guitar";  // two tracks of one name
        t.channel = k;
        for (int i = 0; i < 4; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 50 + 5 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    c.tracks[0].locked = true;
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = "verse";  // two sections of one name
        s.type = "verse";
        s.startBar = i * 2;
        s.bars = 2;
        c.sections.push_back(s);
    }
    c.sections[0].locked = true;
    return c;
}

struct Counts {
    std::size_t branches = 0, events = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(WorkspaceService& svc, WorkspaceStore& store) {
    Counts c;
    if (auto b = svc.branches(); b.ok()) c.branches = b->size();
    if (auto rd = store.read(); rd.ok())
        if (auto e = rd.value()->events(1'000'000); e.ok()) c.events = e->size();
    return c;
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    bool built = false;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "Song 1").take());
        // The music first, then the person's locks.
        Composition open = song();
        open.tracks[0].locked = false;
        open.sections[0].locked = false;
        built = put(open, ChangeKind::ManualEdit) && put(song(), ChangeKind::LockChange);
    }
    Snapshot head() { return svc->snapshot("main").take(); }
    bool put(const Composition& c, ChangeKind kind) {
        auto head = svc->snapshot("main").take();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.token.str();
        r.proposed = envelopeFromScore(c).value();
        r.kind = kind;
        r.reason = "fixture";
        auto done = svc->commit(r, Actor::user());
        if (!done.ok()) std::fprintf(stderr, "fixture refused: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
        return done.ok();
    }
};

// A candidate that also marks the second "Guitar" (or "verse") locked, carrying the head's lock list: the early check sees no
// lock change by name, the version check sees it by identity and place.
RevisionEnvelope lockMarked(const Snapshot& head, bool section) {
    RevisionEnvelope e = head.envelope;
    if (section) e.score.sections[1].locked = true;
    else e.score.tracks[1].locked = true;
    e.score.tracks[1].notes[3].velocity = 90;  // and a real change, outside the locked section (bars 0-1)
    return e;
}
RevisionEnvelope valid(const Snapshot& head) {
    Composition c = head.envelope.score;
    c.tracks[1].notes[2].pitch += 1;
    return envelopeWithScore(head.envelope, c, "raise a note").take();
}

// PF-1: the old order, branch first and version second.
Status oldOrder(WorkspaceService& svc, const Snapshot& head, const RevisionEnvelope& cand, const std::string& name) {
    const Actor agent = Actor::agent("assistant");
    auto b = svc.createBranch(name, BranchKind::Draft, head.revision.id.str(), agent);
    if (!b.ok()) return b.error();
    ChangeRequest req;
    req.branch = name;
    req.baseToken = head.token.str();
    req.proposed = cand;
    req.kind = ChangeKind::AgentPatch;
    req.reason = "old order";
    auto c = svc.commit(req, agent);
    if (!c.ok()) return c.error();
    return okStatus();
}

int checkRefused() {
    for (const bool section : {false, true}) {
        const char* what = section ? "section" : "track";
        Fixture f;
        CHECK(f.built);
        const Snapshot head = f.head();
        const Counts before = counts(*f.svc, f.store);
        auto saved = saveCandidate(*f.svc, head, "assistant/c", lockMarked(head, section), "assistant", "lock mark");
        CHECK(!saved.ok());
        std::printf("AC-1 %s lock mark: refused %s\n", what, saved.error().code.c_str());
        // The lock list as the caller handed it no longer matches the score: saveCandidate's first check (encodeEnvelope,
        // workbench_bridge.cpp) refuses it before any branch is made, as it did before MG-4109 (found on the q-try drop).
        CHECK(saved.error().code == "ws.envelope.locks");
        CHECK(counts(*f.svc, f.store) == before);
        // The same mark with a lock list that matches it reaches the one-step write itself: refused there, and nothing is left.
        Composition marked = head.envelope.score;
        if (section) marked.sections[1].locked = true;
        else marked.tracks[1].locked = true;
        auto consistent = envelopeWithScore(head.envelope, marked, "lock mark");
        CHECK(consistent.ok());
        ChangeRequest req;
        req.branch = "assistant/c-one-step";
        req.baseToken = head.token.str();
        req.proposed = consistent.value();
        req.kind = ChangeKind::AgentPatch;
        req.reason = "lock mark";
        const auto step = f.svc->commitOnNewBranch(req.branch, BranchKind::Draft, head.revision.id.str(), req, Actor::agent("assistant"));
        CHECK(!step.ok() && step.error().code == "ws.service.not_permitted");
        CHECK(counts(*f.svc, f.store) == before);
        // PF-1: the old order leaves the branch and its event.
        const auto old = oldOrder(*f.svc, head, lockMarked(head, section), "assistant/c-old");
        CHECK(!old.ok());
        const Counts after = counts(*f.svc, f.store);
        CHECK(after.branches == before.branches + 1 && after.events == before.events + 1);
        std::printf("PF-1 old order (%s): 1 branch and 1 record more (caught)\n", what);
    }
    return 0;
}

int checkStoreFailure() {
    Fixture f;
    CHECK(f.built);
    const Snapshot head = f.head();
    const Counts before = counts(*f.svc, f.store);
    f.store.failNextCommitForTest();
    auto saved = saveCandidate(*f.svc, head, "assistant/c", valid(head), "assistant", "raise a note");
    CHECK(!saved.ok() && saved.error().code.rfind("ws.store", 0) == 0);
    CHECK(counts(*f.svc, f.store) == before);
    std::printf("AC-2: store failure %s, counts unchanged\n", saved.error().code.c_str());
    // PF-1: the old order with the failure at its second step.
    {
        Fixture g;
        CHECK(g.built);
        const Snapshot h = g.head();
        const Counts b = counts(*g.svc, g.store);
        const Actor agent = Actor::agent("assistant");
        CHECK(g.svc->createBranch("assistant/c-old", BranchKind::Draft, h.revision.id.str(), agent).ok());
        g.store.failNextCommitForTest();
        ChangeRequest req;
        req.branch = "assistant/c-old";
        req.baseToken = h.token.str();
        req.proposed = valid(h);
        req.kind = ChangeKind::AgentPatch;
        req.reason = "old order";
        CHECK(!g.svc->commit(req, agent).ok());
        const Counts a = counts(*g.svc, g.store);
        CHECK(a.branches == b.branches + 1 && a.events == b.events + 1);
        std::printf("PF-1 old order (store failure): 1 branch and 1 record more (caught)\n");
    }
    // The same candidate afterwards is stored: one branch, two records (branch.created, revision.committed).
    auto again = saveCandidate(*f.svc, head, "assistant/c", valid(head), "assistant", "raise a note");
    CHECK(again.ok());
    const Counts after = counts(*f.svc, f.store);
    CHECK(after.branches == before.branches + 1 && after.events == before.events + 2);
    auto snap = f.svc->snapshot(again->branch);
    CHECK(snap.ok() && snap->revision.id == again->revision);
    return 0;
}

int checkLeftover() {
    Fixture f;
    CHECK(f.built);
    const Snapshot head = f.head();
    // An empty draft as the old order left it: "<stem>-<sequence>" at the head, without a version of its own.
    const std::string name = "assistant/c-" + std::to_string(head.revision.sequence);
    CHECK(f.svc->createBranch(name, BranchKind::Draft, head.revision.id.str(), Actor::agent("assistant")).ok());
    auto listed = [&] {
        auto all = f.svc->branches();
        if (!all.ok()) return false;
        return std::any_of(all->begin(), all->end(), [&](const BranchRecord& b) { return b.name == name; });
    };
    // Planted removal: a store without the draft fails the listing (the check below would catch a cleanup that deletes it).
    {
        Fixture g;
        CHECK(g.built);
        auto all = g.svc->branches();
        CHECK(all.ok() && std::none_of(all->begin(), all->end(), [&](const BranchRecord& b) { return b.name == name; }));
        std::printf("PF-1 removed old draft: not listed (caught)\n");
    }
    CHECK(listed() && f.svc->snapshot(name).ok());
    const Counts before = counts(*f.svc, f.store);
    auto refused = saveCandidate(*f.svc, head, "assistant/c", lockMarked(head, false), "assistant", "lock mark");
    CHECK(!refused.ok() && counts(*f.svc, f.store) == before && listed());
    auto saved = saveCandidate(*f.svc, head, "assistant/c", valid(head), "assistant", "raise a note");
    CHECK(saved.ok() && saved->branch == name);
    const Counts after = counts(*f.svc, f.store);
    CHECK(after.branches == before.branches && after.events == before.events + 1);
    std::printf("AC-4: the old empty draft stays listed and readable, a refusal leaves it, a matching suggestion is stored on it\n");
    return 0;
}

// The reader's gap (2026-12-22): a test of saveCandidate itself that fails if it went back to two steps. (1) A save is one published
// store commit (the old order publishes two). (2) With one commit let through and the next one failing, the save is whole, never a
// draft branch without its version (the old order stores the branch and loses the version). PF-3 runs the old order under the same
// hook and must leave such a half-saved draft.
bool noHalfSavedDraft(WorkspaceService& svc, const std::vector<BranchRecord>& before, const RevisionId& fork) {
    auto all = svc.branches();
    if (!all.ok()) return false;
    for (const BranchRecord& b : all.value()) {
        const bool known = std::any_of(before.begin(), before.end(), [&](const BranchRecord& o) { return o.name == b.name; });
        if (!known && (!b.head || *b.head == fork)) return false;  // a new branch that holds no version of its own
    }
    return true;
}

int checkOneStep() {
    {
        Fixture f;
        CHECK(f.built);
        const Snapshot head = f.head();
        const std::size_t commits = f.store.publishedCommitsForTest();
        auto saved = saveCandidate(*f.svc, head, "assistant/c", valid(head), "assistant", "raise a note");
        CHECK(saved.ok());
        CHECK(f.store.publishedCommitsForTest() == commits + 1);
        std::printf("one step: the new draft and its version are one store commit\n");
    }
    {
        Fixture f;
        CHECK(f.built);
        const Snapshot head = f.head();
        const auto before = f.svc->branches().take();
        f.store.failCommitAfterForTest(1);
        auto saved = saveCandidate(*f.svc, head, "assistant/c", valid(head), "assistant", "raise a note");
        f.store.failCommitAfterForTest(-1);
        CHECK(noHalfSavedDraft(*f.svc, before, head.revision.id));
        CHECK(saved.ok() && f.svc->snapshot(saved->branch).ok() && f.svc->snapshot(saved->branch)->revision.id == saved->revision);
        std::printf("one step: with the second commit failing, the save is whole\n");
    }
    {
        Fixture g;
        CHECK(g.built);
        const Snapshot head = g.head();
        const auto before = g.svc->branches().take();
        g.store.failCommitAfterForTest(1);
        CHECK(!oldOrder(*g.svc, head, valid(head), "assistant/c-old").ok());
        g.store.failCommitAfterForTest(-1);
        CHECK(!noHalfSavedDraft(*g.svc, before, head.revision.id));
        std::printf("PF-3 old order under the same hook: a draft without its version is left (caught)\n");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4109_draft_together_check) {
    if (checkRefused()) return 1;
    if (checkStoreFailure()) return 1;
    if (checkLeftover()) return 1;
    if (checkOneStep()) return 1;
    std::printf("mg4109_draft_together_check: OK\n");
    return 0;
}
