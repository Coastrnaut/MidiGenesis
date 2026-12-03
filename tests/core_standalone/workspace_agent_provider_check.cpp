// Qt-free agent provider labels check (MG-378 follow-up): links only mg_core and runs in every preset including core-only.
// The agent paths pass the provider profile and model they acted through into the change request, so the MG-378
// metadata of agent versions and of the person's approvals of them names them instead of reading unknown: the offline
// workbench (offline / native-workbench), stored orchestration candidates (the task provenance), and saved candidates
// with explicit labels; labels are sanitized, an empty model reads "unreported" and key-shaped labels are never recorded.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Providers\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

int checkLabels() {
    auto a = makeProviderRef("claude@api example", "");
    CHECK(a && a->profile == "claude-api-example" && a->model == "unreported");
    auto b = makeProviderRef("local-compatible", "qwen/qwen3.8-27b");
    CHECK(b && b->profile == "local-compatible" && b->model == "qwen/qwen3.8-27b");
    CHECK(!makeProviderRef("sk-ant-fake-key", "m"));  // key-shaped labels are never recorded
    CHECK(!makeProviderRef("", "m"));
    return 0;
}

int checkWorkbench() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "wb").take();
    auto b = DocumentBridge::attach(svc).take();
    CHECK(compilePlan(b, {kPlan, 11, b.token(), "compile"}).ok());
    std::optional<WorkbenchPreview> preview;
    for (const auto& p : mg::orch::wb::offlineProposals(b.score(), 1).proposals) {
        auto pv = previewOnWorkspace(svc, b.head(), p);
        if (pv.ok() && pv->saved) {
            preview = std::move(pv).take();
            break;
        }
    }
    CHECK(preview && preview->candidateRevision);
    auto cand = svc.revisionMetadata(preview->candidateRevision->str());
    CHECK(cand.ok() && cand->provider && cand->provider->profile == kOfflineProviderProfile && cand->provider->model == kWorkbenchModelLabel);
    CHECK(cand->authorType == ActorKind::Agent && cand->role == kWorkbenchAgentRole);
    auto accepted = acceptPreview(b, *preview, "accept");
    CHECK(accepted.ok());
    auto appr = svc.revisionMetadata(accepted->revision.str());
    CHECK(appr.ok() && appr->operation == "approval" && appr->provider && appr->provider->model == kWorkbenchModelLabel);
    return 0;
}

int checkStoredCandidate() {
    namespace orch = mg::orch;
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "orch").take();
    auto b = DocumentBridge::attach(svc).take();
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 1920;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    CHECK(b.edit(c, "seed").ok());
    const auto head = b.head();
    const TaskId task = processIdGenerator().next<IdKind::Task>().take();
    orch::NotePatch p;
    p.modify = {orch::NoteModify{head.envelope.score.tracks[0].notes[2].id, 45, std::nullopt, std::nullopt, std::nullopt}};
    auto stored = orch::storeIngestedCandidate(svc, processIdGenerator(), task,
                                               orch::CandidateProvenance{"bass_specialist", "lmstudio-qwen", "qwen/qwen3.8-27b", false}, head,
                                               orch::checkNotePatch(head.envelope.score, orch::IngestScope::bars("bass_specialist", 1, 8, {"Bass"}), p),
                                               UtcTime{1700000000000});
    CHECK(stored.ok());
    auto meta = svc.revisionMetadata(stored->record.candidateRevision.str());
    CHECK(meta.ok() && meta->provider && meta->provider->profile == "lmstudio-qwen" && meta->provider->model == "qwen/qwen3.8-27b");
    auto approved = orch::approveCandidate(b, stored->record, "approve");
    CHECK(approved.ok());
    auto appr = svc.revisionMetadata(approved->revision.str());
    CHECK(appr.ok() && appr->provider && appr->provider->profile == "lmstudio-qwen");
    // A saved candidate without labels keeps the earlier behaviour (no provider recorded).
    auto plain = saveCandidate(svc, b.head(), "plain", envelopeWithScore(b.head().envelope, c, "x").take(), "composer", "plain");
    CHECK(plain.ok());
    auto pm = svc.revisionMetadata(plain->revision.str());
    CHECK(pm.ok() && !pm->provider);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_agent_provider_core_check) {
    if (checkLabels()) return 1;
    if (checkWorkbench()) return 1;
    if (checkStoredCandidate()) return 1;
    std::puts("workspace_agent_provider_check: OK");
    return 0;
}
