// MG-4112 AC-2 (Qt-free, links only mg_core): a merge compares each side's plan by the plan itself, not by whether it is
// attached or detached. (a) A branch that only changed music (its plan detached) merges with no plan question and the
// merged version shows the plan detached; (b) a branch that compiled another plan, and (c) both sides that compiled
// different plans, stay one plan conflict whose only answer is keep_current, with the sentence "Plans are never merged;
// the target keeps its plan.", and nothing is written while it is open; (d) the target compiled another plan after the
// branch was made and the branch only changed music: no plan question, and the target keeps its own plan.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/selective_merge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

std::string plan(int tempo) {
    return "MGL 1\nCOMPOSITION \"Plan merge\"\nPPQ 96\nTEMPO " + std::to_string(tempo) +
           "\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";
}

std::string planHashOf(const RevisionEnvelope& e) {
    auto enc = encodeEnvelope(e);
    return enc.ok() && enc->plan ? enc->plan->hash : std::string("none");
}

int planConflicts(const StagedMerge& s) {
    int n = 0;
    for (const auto& c : s.conflicts) n += c.kind == MergeItemKind::Plan ? 1 : 0;
    return n;
}

// Changes one note of the branch by hand (the studio edit's rule detaches the plan, MG-4053).
bool editMusic(DocumentBridge& b) {
    mg::Composition c = b.score();
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch = t.notes.front().pitch > 60 ? t.notes.front().pitch - 1 : t.notes.front().pitch + 1;
            return b.edit(c, "hand edit on the branch").ok();
        }
    return false;
}

struct Song {
    MemoryWorkspaceStore store;
    WorkspaceService svc;
    DocumentBridge main;
    explicit Song(const char* name)
        : svc(WorkspaceService::create(store, name).take()), main(DocumentBridge::attach(svc).take()) {}
};

// The single plan question: reason plan_not_merged, its sentence, keep_current as the only answer; commit refused.
int checkQuestion(Song& s, const StagedMerge& staged) {
    CHECK(planConflicts(staged) == 1);
    bool seen = false;
    for (const auto& row : conflictRows(staged)) {
        if (row.kind != MergeItemKind::Plan) continue;
        seen = true;
        CHECK(row.reason == "plan_not_merged");
        CHECK(row.reasonText == "Plans are never merged; the target keeps its plan.");
        CHECK(row.options.size() == 1 && row.options.front() == ConflictChoice::KeepCurrent);
    }
    CHECK(seen);
    const std::string before = s.main.head().revision.id.str();
    auto commit = commitMerge(s.main, staged, "merge with an open plan question");
    CHECK(!commit.ok() && commit.error().code == "ws.merge.conflicts");
    CHECK(s.main.head().revision.id.str() == before);
    return 0;
}

int caseOnlyDetached() {  // (a)
    Song s("only-detached");
    CHECK(compilePlan(s.main, {plan(100), 3, s.main.token(), "plan A"}).ok());
    const std::string planA = planHashOf(s.main.head().envelope);
    CHECK(s.main.head().envelope.planState == PlanState::Attached);
    CHECK(s.svc.createBranch("part", BranchKind::Alternative, "main", Actor::user()).ok());
    auto part = DocumentBridge::attach(s.svc, "part").take();
    CHECK(editMusic(part));
    CHECK(part.head().envelope.planState == PlanState::Detached);
    CHECK(planHashOf(part.head().envelope) == planA);
    auto staged = stageMerge(s.svc, "main", "part", {});
    CHECK(staged.ok());
    CHECK(planConflicts(staged.value()) == 0);
    auto commit = commitMerge(s.main, staged.value(), "take the new part");
    CHECK(commit.ok());
    CHECK(s.main.head().envelope.planState == PlanState::Detached);
    CHECK(planHashOf(s.main.head().envelope) == planA);
    return 0;
}

int caseIncomingPlanChanged() {  // (b)
    Song s("incoming-plan");
    CHECK(compilePlan(s.main, {plan(100), 3, s.main.token(), "plan A"}).ok());
    CHECK(s.svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(s.svc, "alt").take();
    CHECK(compilePlan(alt, {plan(120), 3, alt.token(), "plan B"}).ok());
    auto staged = stageMerge(s.svc, "main", "alt", {});
    CHECK(staged.ok());
    return checkQuestion(s, staged.value());
}

int caseBothChanged() {  // (c)
    Song s("both-plans");
    CHECK(compilePlan(s.main, {plan(100), 3, s.main.token(), "plan A"}).ok());
    CHECK(s.svc.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto alt = DocumentBridge::attach(s.svc, "alt").take();
    CHECK(compilePlan(alt, {plan(120), 3, alt.token(), "plan B"}).ok());
    CHECK(compilePlan(s.main, {plan(90), 3, s.main.token(), "plan C"}).ok());
    auto staged = stageMerge(s.svc, "main", "alt", {});
    CHECK(staged.ok());
    return checkQuestion(s, staged.value());
}

int caseTargetCompiledOther() {  // (d)
    Song s("target-other");
    CHECK(compilePlan(s.main, {plan(100), 3, s.main.token(), "plan A"}).ok());
    CHECK(s.svc.createBranch("part", BranchKind::Alternative, "main", Actor::user()).ok());
    auto part = DocumentBridge::attach(s.svc, "part").take();
    CHECK(editMusic(part));
    CHECK(compilePlan(s.main, {plan(90), 3, s.main.token(), "plan C"}).ok());
    const std::string planC = planHashOf(s.main.head().envelope);
    auto staged = stageMerge(s.svc, "main", "part", {});
    CHECK(staged.ok());
    CHECK(planConflicts(staged.value()) == 0);
    CHECK(planHashOf(staged->proposed) == planC);  // the target keeps its own plan
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg4112_plan_conflict_check) {
    if (caseOnlyDetached() || caseIncomingPlanChanged() || caseBothChanged() || caseTargetCompiledOther()) return 1;
    std::puts("mg4112_plan_conflict ac02: OK");
    return 0;
}
