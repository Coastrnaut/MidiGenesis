#pragma once
// Collaborative mode (MG-368). Contract: specs/368-mg-368-collaborative-mode/contracts/collaborative-mode.md.
// autocreator.md section 6: "Collaborative: approve plan and milestones; safe work on isolated draft branch within
// policy; review major decisions and merge explicitly." A collaborative MG-359 session always targets a draft (MG-359
// refuses main). The person approves the plan (MG-367 rule) and defines ordered milestones that partition the planned
// tasks; a task may start only when every earlier milestone is approved. Inside an open milestone every validated
// candidate whose base is still the draft head is staged on the draft automatically as the task role's agent_patch
// version (the workspace re-checks locks and never lets an agent write main); anything else is held for the person.
// Main changes only by the person's explicit merge after every milestone is approved. Milestones, stagings, holds and
// decisions are durable events (MG-338 decision records for decisions). Nothing here sends, queues or retries provider
// work. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/changed_since_draft.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kMilestonesSchema = "mg.collab.milestones/1";
inline constexpr const char* kMilestonesEvent = "collab.milestones";
inline constexpr const char* kStagedSchema = "mg.collab.staged/1";
inline constexpr const char* kStagedEvent = "collab.staged";
inline constexpr std::size_t kMaxMilestones = 32;
inline constexpr std::size_t kMaxMilestoneNameBytes = 64;

struct Milestone {
    std::string name;
    std::vector<std::string> tasks;  // plan keys
    bool operator==(const Milestone&) const = default;
};
enum class MilestoneState { Locked, Open, Review, Approved };
std::string_view milestoneStateName(MilestoneState s);  // locked | open | review | approved

struct MilestoneView {
    Milestone milestone;
    MilestoneState state = MilestoneState::Locked;
    std::optional<DecisionChoice> lastChoice;
};

struct StagingRecord {
    ws::TaskId task;
    std::string candidate;  // MG-363 record hash
    ws::RevisionId revision;
    std::string author;     // agent:<role>
    bool repeat = false;    // the draft already held the candidate content (repeat after a stop)
    ws::EventId event;
    bool operator==(const StagingRecord&) const = default;
};

enum class StagingOutcome { Staged, Held };
struct StagingResult {
    StagingOutcome outcome = StagingOutcome::Held;
    std::optional<ws::RevisionId> revision;  // staged only
    std::string cause;                       // held only: base_moved | commit_refused:<code> | policy_hold_all | records_unread (MG-5313: the
                                             // person's permission can't be read)
};

struct CollaborativeStatus {
    std::string planDigest;
    bool planApproved = false;
    std::uint32_t milestonesVersion = 0;  // 0 = none defined
    std::vector<MilestoneView> milestones;
    std::vector<ModeDecision> decisions;
    std::vector<StagingRecord> staged;
    std::vector<PendingPatch> held;  // tasks waiting approval with their candidates
};

// ---- shared by MG-368 and MG-369 ----
// Every collab.staged event of the session, oldest first.
Result<std::vector<StagingRecord>> sessionStagings(ws::StoreReader& reader, const ws::SessionId& session);
// Stages a stored candidate of a running task of `view` on the session's draft when its base is the draft head
// (agent_patch by agent:<role>, then the MG-357 complete move and a collab.staged event); otherwise holds it (MG-357
// submit_for_review with reason "held for review: <cause>"). A `holdCause` holds without trying, with that cause. Errors: orch.<area>.candidate,
// orch.session.paused|closed, cand.*, ws.store.*.
Result<StagingResult> stageOnDraft(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, ws::UtcTime at,
                                 const SessionView& view, std::string_view candidateRecordHash, std::string_view holdCause, std::string_view area);
inline constexpr std::string_view kHoldAllCause = "policy_hold_all";
inline constexpr std::string_view kRecordsUnreadCause = "records_unread";
// MG-4704 FR-011: the person's yes to musical findings. It counts only for exactly these findings in exactly this version of the draft.
struct AcceptedFindings {
    std::vector<std::string> keys;
    std::optional<ws::RevisionId> draft;
};
// MG-834 (R6-258, RP-178 F5-07): what a promotion took from the draft.
struct PromotionSummary {
    bool fastForward = false;       // main had not moved since the merge base: main now equals the draft exactly
    std::size_t taken = 0;          // items taken from the draft by the three-way merge (0 for a fast forward)
    std::size_t droppedLocked = 0;  // draft note changes not taken because the material is locked on main
    ws::RevisionId baseRevision;    // merge base (common ancestor of main and the draft head)
    // MG-4704: every part of the draft not taken, one text a reason, "<places> (<reason>)": the song-wide parts the merge leaves out and
    // the note changes kept out by a lock on main ("track 10 (Bass) bar 3, 1 change (locked)"). Not empty: the promotion is stored with one parent.
    std::vector<std::string> leftOut;
    bool partial = false;
    // MG-4704 FR-011: refused with ws.merge.semantic: every musical finding that holds the promotion, and the same in words.
    AcceptedFindings held;
    std::vector<std::string> findingTexts;
    ws::ChangedSinceDraft changed;  // MG-4737: what the person should know; advice only
};
// MG-4737: the draft and the song a person was asked about.
struct PromotionShown {
    ws::RevisionId draft, main;
};
struct DraftChanges {
    PromotionShown shown;
    ws::ChangedSinceDraft changed;  // the finding of PromotionSummary, before the person decides; empty when no merge is possible
};
// Reads only. Errors: ws.service.*, ws.store.*.
Result<DraftChanges> draftChanges(ws::WorkspaceService& song, const SessionView& view);
// The person's merge of the session's draft head into main: one merge version (first parent = the main version the
// bridge holds, second parent = draft head) with an MG-338 promote decision in the same transaction, then a
// mode.decision event of subject promotion. MG-834: the content is the MG-384 three-way merge of the draft head into
// main against their common ancestor (the merge `midigenesis_ws promote` and Edit > Merge from branch use): when main
// has not moved since the merge base it is exactly the draft head; otherwise main's later edits are kept and every
// non-conflicting draft change is taken; any conflict refuses with ws.merge.conflicts naming the count and the first
// items (kind, identity, reason) and writes nothing. Errors: orch.<area>.not_permitted, orch.<area>.candidate (bridge
// not on main), ws.merge.conflicts, ws.merge.* (nothing, no_ancestor, locked), ws.service.* (stale main, noop),
// ws.store.*.
// MG-4704 FR-011: musical findings refuse with ws.merge.semantic unless `accepted` names exactly these findings and
// exactly this draft version (PromotionSummary::held of the refusal that the person was shown).
// MG-4737: with `shown`, a draft or a main that is no longer the one shown refuses with ws.service.stale and writes nothing.
// Research sweep AC-1: the merge into main is stored, but the session's record of it could not be written.
inline constexpr const char* kPromotedUnrecordedCode = "orch.collab.promoted_unrecorded";
Result<ModeDecision> promoteDraft(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const SessionView& view,
                                  ws::DocumentBridge& mainPerson, const TaskActor& actor, std::string rationale, std::string_view area,
                                  PromotionSummary* summary = nullptr, const AcceptedFindings& accepted = {},
                                  const PromotionShown* shown = nullptr);

class CollaborativeMode {
public:
    using Clock = std::function<ws::UtcTime()>;
    CollaborativeMode(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    Result<CollaborativeStatus> status(const ws::SessionId& session);
    Result<ModeDecision> decidePlan(const ws::SessionId& session, DecisionChoice choice, const TaskActor& actor, std::string rationale);
    // Errors: orch.collab.not_permitted, orch.collab.mode, orch.collab.plan_pending, orch.collab.milestones,
    // orch.collab.milestones_locked, orch.session.closed, ws.store.*.
    Status defineMilestones(const ws::SessionId& session, const std::vector<Milestone>& milestones, const TaskActor& actor);
    // MG-4854: the same, written into a transaction the caller owns and commits; the mode is the one the transaction holds.
    Status defineMilestonesIn(ws::StoreTransaction& tx, const ws::SessionId& session, const std::vector<Milestone>& milestones,
                              const TaskActor& actor);
    // Collaborative sessions: starts need the plan approved, milestones defined and every earlier milestone approved
    // (orch.collab.plan_pending, orch.collab.milestone_pending). Other modes pass.
    Status checkTransition(const ws::TaskId& task, TaskState to);
    Result<TaskTransition> transition(const ws::TaskId& task, TaskState expectedFrom, std::uint32_t expectedCount, TaskState to,
                                      const TaskActor& actor, std::string reason);
    Result<StagingResult> stage(const ws::SessionId& session, std::string_view candidateRecordHash);
    // A held candidate, decided by the person on the draft (`draftPerson` attached to the session's draft).
    Result<ModeDecision> decidePatch(const ws::SessionId& session, ws::DocumentBridge& draftPerson, std::string_view candidateRecordHash,
                                     DecisionChoice choice, const TaskActor& actor, std::string rationale);
    // Errors: orch.collab.not_permitted, orch.collab.milestones (unknown name), orch.collab.not_ready (a task not final, or
    // an earlier milestone not approved), orch.session.closed.
    Result<ModeDecision> decideMilestone(const ws::SessionId& session, std::string_view name, DecisionChoice choice, const TaskActor& actor,
                                         std::string rationale);
    // Errors: orch.collab.not_ready (a milestone not approved), promoteDraft errors.
    Result<ModeDecision> promote(const ws::SessionId& session, ws::DocumentBridge& mainPerson, const TaskActor& actor, std::string rationale,
                                 PromotionSummary* summary = nullptr, const AcceptedFindings& accepted = {}, const PromotionShown* shown = nullptr);

private:
    ws::UtcTime now() const;
    Result<SessionView> collaborative(const ws::SessionId& session);
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
