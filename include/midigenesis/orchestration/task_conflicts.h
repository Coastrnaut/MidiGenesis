#pragma once
// Task conflict view (MG-474). Contract: specs/474-mg-474-task-conflict-view/contracts/task-conflicts.md.
// Where specialist work of one durable song session (MG-359) can collide, from stored records only: pairs of tasks that
// are independent in the stored graph (neither waits for the other) and whose scopes overlap (shared bars and tracks;
// MG-360 assignment scope), and pairs of undecided, not superseded candidates (MG-363) of different tasks whose stored
// changes overlap (coordinator footprint cells, chord bars, whole tracks, whole-song changes, and stable note ids their
// patches remove or modify), plus the conflicts MG-365 already recorded. For each pair the person may compare (MG-454,
// stores nothing), rebase one candidate onto the head of the session's branch (MG-365: carried forward only when nothing
// overlaps, otherwise the conflict is recorded and nothing else changes) or reject one (the session's own person-only
// mode decision). There is no merge action: two conflicting candidates are never combined. Viewing stores nothing and
// contacts no provider. Part of mg_core: no Qt, no network.
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

struct ScopeOverlap {
    std::string a, b;           // task keys, queue order
    bool wholeSong = false;     // both tasks cover the whole song
    int fromBar = 0, toBar = 0;  // shared bars (0 when wholeSong)
    std::vector<std::string> tracks;  // shared tracks; empty = every track
    std::string text() const;
};

struct ConflictSide {
    std::string record;  // MG-363 record hash
    ws::TaskId task;
    std::string taskKey, role;
};

struct ProposalConflict {
    ConflictSide a, b;
    std::vector<std::string> overlap;  // sorted shared change items
    std::string text() const;
};

struct RecordedConflict {
    std::string taskKey;
    std::string record;
    ws::RevisionId checkedRevision;
    std::vector<ConflictReason> reasons;
};

struct TaskConflictView {
    ws::SessionId session;
    std::string branch;
    std::vector<ScopeOverlap> overlaps;
    std::vector<ProposalConflict> conflicts;
    std::vector<RecordedConflict> recorded;
    std::vector<std::string> notes;  // damaged records
    std::string text() const;
};

// Shared change items of two candidates. Items are footprint strings ("*", "TRACK@bar", "track:TRACK", "chord@bar",
// "plan:/p") and "note:<id>". "*" overlaps everything (reported "*"); "track:X" overlaps "X@n" (reported "track:X").
std::vector<std::string> changeOverlap(const std::vector<std::string>& a, const std::vector<std::string>& b);

// Errors: orch.session.*, ws.*. Stores nothing.
Result<TaskConflictView> buildTaskConflictView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session);

enum class ConflictAction { Compare, Rebase, Reject };
std::string_view conflictActionName(ConflictAction a);  // compare | rebase | reject
// Exactly {Compare, Rebase, Reject}: no merge.
const std::vector<ConflictAction>& conflictActions();

class TaskConflictActions {
public:
    using Clock = std::function<ws::UtcTime()>;
    TaskConflictActions(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    // MG-454 comparison; stores nothing.
    Result<CandidateComparison> compare(std::string_view a, std::string_view b);
    // MG-365 rebase of a candidate of the session onto the head of its branch. Errors: orch.conflicts.unknown,
    // ws.service.read_only, cand.*, ws.*.
    Result<RebaseOutcome> rebase(const ws::SessionId& session, std::string_view record);
    // The person's rejection through the session's mode decision. Errors: orch.conflicts.not_waiting, the mode decision
    // errors (orch.<mode>.not_permitted for agents and the system), ws.service.read_only.
    Result<ModeDecision> reject(const ws::SessionId& session, std::string_view record, const TaskActor& actor, std::string rationale);

private:
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
