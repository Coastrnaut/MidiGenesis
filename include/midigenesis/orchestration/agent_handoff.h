#pragma once
// Agent handoff view (MG-473). Contract: specs/473-mg-473-agent-handoff-view/contracts/agent-handoff.md.
// For every task of a durable song session (MG-359): the song version it was given (base version, its sequence and
// whether it is still the head of the session's branch), its hand-off history (every MG-360 assignment version: role,
// provider profile, base version, actor, reason, time), what it produced (MG-363 candidates with the person's newest
// patch decision and the approved version, MG-362 task.result outcomes with issue codes), the stored dependency edges
// (prerequisites with their state and approved results, dependents) and the recorded MG-364 stale labels of the task
// and its candidates, plus a "behind the branch" flag when its base is not the current head. Hand-offs are structured
// records only (section 6: a provider handoff reads durable structured musical state, never a prior conversation): a
// recorded MG-455 summary is shown under its heading and disclaimer, transcripts and raw responses are never read, and
// no text presents anything as reasoning. Traces walk the stored edges, never a re-planned graph. Read only: building the
// view stores nothing and contacts no provider. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class OutputDecision { Undecided, Approved, Rejected, ReviseRequested };
std::string_view outputDecisionName(OutputDecision d);  // undecided | approved | rejected | revise requested

struct HandoffAssignment {
    std::uint32_t version = 0;
    std::string role, providerProfile;
    ws::RevisionId baseRevision;
    std::string actor, reason;
    ws::UtcTime at;
};

struct HandoffCandidate {
    std::string record;  // MG-363 record hash
    ws::RevisionId candidateRevision;
    std::string candidateBranch, providerProfile, model;
    bool mock = false;
    OutputDecision decision = OutputDecision::Undecided;
    std::optional<ws::RevisionId> resultRevision;  // approved only
    std::string decisionRationale;
    bool stale = false;  // carries a recorded stale label
    std::optional<std::string> summary;  // MG-455 recorded summary
    ws::UtcTime createdAt;
};

struct HandoffOutcome {
    std::string outcome;  // accepted | summarized | quarantined
    std::vector<std::string> issueCodes;
    std::string resultHash;
    ws::UtcTime at;
};

struct HandoffStale {
    std::string subject;  // "task" or the candidate record hash
    ws::RevisionId causingRevision;
    std::vector<StaleReason> reasons;
};

struct HandoffPrerequisite {
    std::string key;
    TaskState state = TaskState::Queued;
    std::vector<ws::RevisionId> approvedResults;
};

struct TaskHandoff {
    ws::TaskId task;
    std::string key;
    TaskKind kind = TaskKind::Form;
    std::string role;
    TaskRegion region;
    TaskState state = TaskState::Queued;
    std::string providerProfile;
    std::uint32_t assignmentVersion = 0;
    ws::RevisionId baseRevision;
    std::uint64_t baseSequence = 0;
    bool baseIsHead = false;
    std::vector<HandoffAssignment> assignments;     // version order
    std::vector<HandoffPrerequisite> prerequisites;  // stored edges, row order
    std::vector<std::string> dependents;             // queue order
    std::vector<HandoffCandidate> candidates;        // storage order
    std::vector<HandoffOutcome> outcomes;            // event order
    std::vector<HandoffStale> staleLabels;           // oldest first
    bool stale() const { return !staleLabels.empty(); }
    std::string text() const;
};

struct HandoffEdge {
    std::string task, dependsOn;  // plan keys: `task` waits for `dependsOn`
    bool operator==(const HandoffEdge&) const = default;
};

struct HandoffView {
    ws::SessionId session;
    std::string branch;
    ws::RevisionId headRevision;
    std::vector<TaskHandoff> tasks;  // queue order
    std::vector<HandoffEdge> edges;  // stored row order
    std::vector<std::string> notes;  // damaged records
    const TaskHandoff* find(std::string_view key) const;
    std::string text() const;
};

// Errors: orch.session.not_found, orch.session.corrupt, ws.*. Stores nothing.
Result<HandoffView> buildHandoffView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session);
// Every direct and indirect prerequisite (upstream) or dependent (downstream) of `key` over the stored edges, queue
// order, without `key` itself. Error orch.handoff.unknown.
Result<std::vector<std::string>> traceUpstream(const HandoffView& view, std::string_view key);
Result<std::vector<std::string>> traceDownstream(const HandoffView& view, std::string_view key);

}  // namespace mg::orch
