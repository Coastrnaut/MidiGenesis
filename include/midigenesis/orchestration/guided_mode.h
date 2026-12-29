#pragma once
// Guided mode (MG-367). Contract: specs/367-mg-367-guided-mode/contracts/guided-mode.md.
// autocreator.md section 6: "Guided: every plan and proposed change requires explicit approval." In a guided MG-359
// session no task becomes ready or running before the person has approved the current plan (identified by the
// SHA-256 of its canonical task-graph JSON), and a task with a stored MG-363 candidate is never completed without the
// person's patch decision. Only an approved patch changes the session's target branch, as the person's MG-329
// compare-and-commit against the candidate's base token. Every decision (plan or patch; approve, reject or revise) is
// stored as one MG-338 decision record plus one append-only `mode.decision` event (subject = session) in a single
// store write. Agents and the system can never decide. Nothing here sends, queues or retries provider work.
// Part of mg_core: no Qt, no network.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kModeDecisionSchema = "mg.mode.decision/1";
inline constexpr const char* kModeDecisionEvent = "mode.decision";
inline constexpr std::size_t kMaxDecisionRationaleBytes = 2000;

enum class DecisionSubject { Plan, Patch, Milestone, Promotion };  // MG-368 adds milestone and promotion
enum class DecisionChoice { Approve, Reject, Revise };
std::string_view decisionSubjectName(DecisionSubject s);  // plan | patch | milestone | promotion
std::string_view decisionChoiceName(DecisionChoice c);    // approve | reject | revise
std::optional<DecisionSubject> decisionSubjectFromName(std::string_view n);
std::optional<DecisionChoice> decisionChoiceFromName(std::string_view n);

// SHA-256 hex of graph.toJson().dump().
std::string planDigest(const TaskGraph& graph);

struct ModeDecision {
    ws::DecisionId id;
    ws::EventId event;
    DecisionSubject subject = DecisionSubject::Plan;
    DecisionChoice choice = DecisionChoice::Approve;
    std::string actor;      // always "user"
    std::string rationale;  // <= 2000 bytes, no control characters other than tab
    std::string planDigest;
    std::optional<ws::TaskId> task;  // patch only
    std::string candidate;           // patch only: MG-363 record hash
    std::string editedFrom;          // MG-2468: patch only, when `candidate` is the person's edit: the original record
    std::string milestone;           // milestone only (MG-368)
    ws::RevisionId baseRevision;
    std::optional<ws::RevisionId> resultRevision;  // patch approval only
    ws::UtcTime at;
    bool operator==(const ModeDecision&) const = default;
};
Json modeDecisionToJson(const ModeDecision& d);  // the event payload (schema mg.mode.decision/1); `at` is the event time
Result<ModeDecision> modeDecisionFromJson(const Json& j, const ws::EventId& event, ws::UtcTime at);  // orch.mode.record
// Every mode.decision event of the session, oldest first.
Result<std::vector<ModeDecision>> sessionDecisions(ws::StoreReader& reader, const ws::SessionId& session);

struct PendingPatch {
    ws::TaskId task;
    std::string key;
    std::vector<StoredCandidate> candidates;  // MG-363 storage order
};
struct GuidedStatus {
    std::string planDigest;
    bool planApproved = false;
    std::optional<DecisionChoice> planChoice;  // newest plan decision for the current digest
    std::vector<ModeDecision> decisions;       // oldest first
    std::vector<PendingPatch> pending;         // tasks waiting approval, queue order
};

class GuidedMode {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The song service and the session service must use the same store and outlive the controller.
    GuidedMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Errors: orch.session.not_found, orch.session.corrupt, orch.mode.record, cand.*, ws.store.*.
    Result<GuidedStatus> status(const ws::SessionId& session);

    // The guided gate for one move. Sessions in another mode pass (their own rules apply). Errors:
    // orch.guided.plan_pending (queued -> ready or ready -> running before the current plan is approved),
    // orch.guided.approval_required (running -> succeeded with a stored candidate), orch.session.not_found, ws.store.*.
    Status checkTransition(const ws::TaskId& task, TaskState to);
    // checkTransition, then SessionService::transition.
    Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor& actor, std::string reason);

    // The person's plan decision. Errors: orch.guided.not_permitted, orch.guided.mode, orch.guided.rationale,
    // orch.session.closed, orch.session.not_found, ws.service.read_only, ws.store.*.
    Result<ModeDecision> decidePlan(const ws::SessionId& session, DecisionChoice choice, const TaskActor& actor, std::string rationale);
    // The person's decision on a stored candidate; `person` is attached to the session's target branch. Errors:
    // orch.guided.not_permitted, orch.guided.mode, orch.guided.plan_pending, orch.guided.candidate,
    // orch.guided.rationale, orch.session.closed, orch.session.stale, cand.*, ws.service.* (stale base: nothing
    // stored), ws.bridge.*, ws.workbench.*, ws.store.*.
    Result<ModeDecision> decidePatch(const ws::SessionId& session, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                     DecisionChoice choice, const TaskActor& actor, std::string rationale);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

// Shared with MG-368/MG-369: refuses anything but the person (orch.<area>.not_permitted) and invalid rationale.
Status checkPersonDecision(const TaskActor& actor, std::string_view rationale, std::string_view area);
// Newest plan decision for `digest` among `decisions` (oldest first).
std::optional<DecisionChoice> planChoiceFor(const std::vector<ModeDecision>& decisions, const std::string& digest);
// Writes the MG-338 decision record (unless `withDecisionRecord` is false: the record was written with the version it
// produced, and d.id names it) and one mode.decision event, in one store transaction. Fills id, event and time.
Result<ModeDecision> recordModeDecision(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::SessionId& session, ModeDecision d,
                                        ws::UtcTime at, bool withDecisionRecord = true);
// Research sweep AC-1: the same writes inside a transaction that is already open (a version's ws::TransactionHook), so the
// session's record is stored with the version or not at all. Fills id (when `withDecisionRecord`), event and time.
Status writeModeDecisionIn(ws::StoreTransaction& tx, ws::IdGenerator& ids, const ws::SessionId& session, ModeDecision& d, ws::UtcTime at,
                           bool withDecisionRecord);
// The person's plan decision on `view` (closed sessions refused); base revision = the target branch head.
Result<ModeDecision> decidePlanFor(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& view,
                                   DecisionChoice choice, const TaskActor& actor, std::string rationale);
// MG-4871: the same plan decision written into a transaction the caller owns; base revision = the branch head as `tx`
// sees it. Errors: orch.session.closed, orch.session.corrupt, ws.store.*.
Result<ModeDecision> decidePlanIn(ws::StoreTransaction& tx, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& view,
                                  DecisionChoice choice, const TaskActor& actor, std::string rationale);
// The person's decision on a stored candidate of a task of `view` waiting approval; `person` must be attached to the
// session's branch; the plan must be approved. Approve = the person's compare-and-commit (idempotent after a stop),
// MG-357 approve, decision; reject / revise = MG-357 move, decision. Errors use orch.<area>.*.
Result<ModeDecision> decideCandidate(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, ws::UtcTime at,
                                     const SessionView& view, ws::DocumentBridge& person, std::string_view candidateRecordHash,
                                     DecisionChoice choice, const TaskActor& actor, std::string rationale, std::string_view area);

}  // namespace mg::orch
