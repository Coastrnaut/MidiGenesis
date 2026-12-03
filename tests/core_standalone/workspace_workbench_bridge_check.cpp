// Qt-free workbench bridge check (MG-329): links only mg_core and runs in every preset including core-only.
// Every successful preview is persisted as an agent candidate on its own draft branch with hash == preview hash; the
// accepted head's envelope hash equals the preview hash for every offline proposal of a fixture; stale previews,
// tampered stored candidates and read-only workspaces are refused with nothing written; an agent can never commit a
// candidate to main.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;
namespace wb = mg::orch::wb;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Workbench bridge\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "wb").take());
        bridge.emplace(DocumentBridge::attach(*svc).take());
        auto c = compilePlan(*bridge, {kPlan, 11, bridge->token(), "compile"});
        if (!c.ok()) std::fprintf(stderr, "fixture compile failed: %s\n", c.error().message.c_str());
    }
};

std::size_t branchCount(WorkspaceService& s) {
    auto b = s.branches();
    return b.ok() ? b->size() : 0;
}

int checkEveryProposalAcceptsExactlyThePreview() {
    Fixture probe;
    const auto set = wb::offlineProposals(probe.bridge->score(), 1);
    CHECK(!set.proposals.empty());
    for (std::size_t i = 0; i < set.proposals.size(); ++i) {
        Fixture f;  // fresh song per proposal (approval changes the head)
        auto& b = *f.bridge;
        const auto proposals = wb::offlineProposals(b.score(), 1);
        CHECK(proposals.proposals.size() == set.proposals.size());
        const auto& p = proposals.proposals[i];
        const std::size_t before = branchCount(*f.svc);
        auto pv = previewOnWorkspace(*f.svc, b.head(), p);
        if (!pv.ok()) {
            CHECK(pv.error().code == "ws.workbench.refused");  // refused previews persist nothing
            CHECK(branchCount(*f.svc) == before);
            continue;
        }
        CHECK(pv->saved && pv->candidateRevision && pv->saveError.empty());
        CHECK(pv->candidateBranch.rfind(kWorkbenchBranchPrefix, 0) == 0);
        CHECK(branchCount(*f.svc) == before + 1);
        CHECK(pv->previewHash == envelopeHash(pv->candidate));
        CHECK(pv->baseToken == b.token());
        // The stored candidate is exactly the preview, authored by the workbench agent.
        auto stored = f.svc->snapshotAt(pv->candidateRevision->str());
        CHECK(stored.ok() && stored->revision.envelopeHash == pv->previewHash && stored->revision.author == "agent:workbench");
        CHECK(stored->branch.kind == BranchKind::Draft);
        // Main is unchanged by the preview.
        CHECK(f.svc->snapshot("main")->token.str() == pv->baseToken);
        // Accept: head hash == preview hash, author is the person, kind approval.
        auto acc = acceptPreview(b, pv.value(), "approve " + p.id);
        CHECK(acc.ok());
        CHECK(b.head().revision.envelopeHash == pv->previewHash);
        CHECK(b.head().revision.author == "user");
        CHECK(acc->token.contentHash == pv->previewHash);
    }
    return 0;
}

int checkRefusals() {
    Fixture f;
    auto& b = *f.bridge;
    const auto set = wb::offlineProposals(b.score(), 1);
    CHECK(!set.proposals.empty());
    std::optional<WorkbenchPreview> pv;
    for (const auto& p : set.proposals) {
        auto r = previewOnWorkspace(*f.svc, b.head(), p);
        if (r.ok()) {
            pv = std::move(r).take();
            break;
        }
    }
    CHECK(pv.has_value());
    // Duplicate preview of the same proposal and base: a second branch with a suffix.
    auto again = previewOnWorkspace(*f.svc, b.head(), [&] {
        for (const auto& p : set.proposals)
            if (p.id == pv->proposalId) return p;
        return set.proposals.front();
    }());
    CHECK(again.ok() && again->saved && again->candidateBranch == pv->candidateBranch + "-2");
    CHECK(again->previewHash == pv->previewHash);  // same content, distinct revision
    // An agent cannot put the candidate on main.
    ChangeRequest sneak;
    sneak.branch = "main";
    sneak.baseToken = b.token();
    sneak.proposed = pv->candidate;
    sneak.kind = ChangeKind::AgentPatch;
    CHECK(CODE(f.svc->commit(sneak, Actor::agent(kWorkbenchAgentRole)), "ws.service.not_permitted"));
    // Stale: the person edits after the preview.
    mg::Composition edited = b.score();
    auto& vel = edited.tracks.back().notes.back().velocity;
    vel = vel == 90 ? 91 : 90;
    CHECK(b.edit(edited, "hand").ok());
    const std::string head = b.token();
    CHECK(CODE(acceptPreview(b, *pv, "stale"), "ws.service.stale"));
    CHECK(b.token() == head);
    // Tampered record (hash no longer matches the stored candidate).
    WorkbenchPreview forged = again.value();
    forged.previewHash = std::string(64, '0');
    CHECK(CODE(loadCandidate(*f.svc, forged), "ws.workbench.hash"));
    // Not saved.
    WorkbenchPreview unsaved = again.value();
    unsaved.saved = false;
    unsaved.candidateRevision.reset();
    CHECK(CODE(acceptPreview(b, unsaved, "unsaved"), "ws.workbench.not_saved"));
    // Tampered storage: corrupt the candidate's score blob.
    auto enc = encodeEnvelope(again->candidate);
    CHECK(enc.ok() && f.store.corruptBlobForTest(enc->envelope.hash, "{}"));
    CHECK(!loadCandidate(*f.svc, again.value()).ok());
    CHECK(b.token() == head);
    return 0;
}

int checkReadOnly() {
    Fixture f;
    auto& b = *f.bridge;
    const auto set = wb::offlineProposals(b.score(), 1);
    CHECK(!set.proposals.empty());
    f.store.setReadOnly(true);
    const std::size_t before = branchCount(*f.svc);
    std::optional<WorkbenchPreview> pv;
    for (const auto& p : set.proposals) {
        auto r = previewOnWorkspace(*f.svc, b.head(), p);
        if (r.ok()) {
            pv = std::move(r).take();
            break;
        }
    }
    CHECK(pv.has_value() && !pv->saved && !pv->saveError.empty() && !pv->previewHash.empty());
    CHECK(branchCount(*f.svc) == before);
    CHECK(CODE(acceptPreview(b, *pv, "ro"), "ws.workbench.not_saved"));
    // persist=false: computed only.
    f.store.setReadOnly(false);
    PreviewOptions o;
    o.persist = false;
    auto mem = previewOnWorkspace(*f.svc, b.head(), set.proposals.front(), o);
    CHECK(!mem.ok() || (!mem->saved && branchCount(*f.svc) == before));
    return 0;
}

// MG-560 regression (finding F3): a process that died between creating a candidate's draft branch and committing the
// candidate leaves an empty draft branch forked at the base. Saving the candidate again reuses that branch: no second
// draft branch, one candidate version on it.
int checkEmptyDraftLeftByCrashIsReused() {
    Fixture f;
    const Snapshot head = f.bridge->head();
    const std::string stem = "candidate-melody";
    // The crashed attempt: only the branch creation committed (same name the save would choose).
    auto left = f.svc->createBranch(stem + "-" + std::to_string(head.revision.sequence), BranchKind::Draft, head.revision.id.str(),
                                    Actor::agent("melody"));
    CHECK(left.ok());
    const std::size_t before = branchCount(*f.svc);
    mg::Composition changed = head.envelope.score;
    CHECK(!changed.tracks.empty() && !changed.tracks.front().notes.empty());
    changed.tracks.front().notes.front().velocity = changed.tracks.front().notes.front().velocity == 90 ? 91 : 90;
    auto env = envelopeWithScore(head.envelope, changed, "candidate");
    CHECK(env.ok());
    auto saved = saveCandidate(*f.svc, head, stem, env.value(), "melody", "candidate again");
    CHECK(saved.ok());
    CHECK(branchCount(*f.svc) == before);    // the empty branch was reused
    CHECK(saved->branch == left->name);
    auto snap = f.svc->snapshotAt(saved->revision.str());
    CHECK(snap.ok() && snap->revision.parents.size() == 1 && snap->revision.parents.front() == head.revision.id);
    // A branch that already holds a version is never reused: the next save gets its own branch.
    auto other = saveCandidate(*f.svc, head, stem, env.value(), "melody", "a second candidate");
    CHECK(other.ok() && other->branch != left->name && branchCount(*f.svc) == before + 1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_workbench_bridge_core_check) {
    int fails = 0;
    fails += checkEveryProposalAcceptsExactlyThePreview();
    fails += checkRefusals();
    fails += checkReadOnly();
    fails += checkEmptyDraftLeftByCrashIsReused();
    if (fails) {
        std::fprintf(stderr, "workspace_workbench_bridge_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("workspace_workbench_bridge_check: OK\n");
    return 0;
}
