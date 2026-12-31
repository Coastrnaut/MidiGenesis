#pragma once
// Conflict resolution (MG-365). Contract: specs/365-mg-365-conflict-resolution/contracts/conflict-resolution.md.
// Extends the MG-206 coordinator footprint merge (write cells, chord bars, whole tracks; first wins) with read
// dependencies (MG-364 read sets), lock, constraint and plan changes, and stable note ids. A stored candidate checked
// against the current version of its branch is either unchanged (no intervening change), rebased (no conflict: the same
// note patch, by stable ids and track names, re-run through every MG-362 check on the current version and stored as a
// new MG-363 candidate on the current base; the original stays as history) or a conflict staged for review (every
// reason recorded; nothing applied, rebased or deleted). Concurrent proposals on one base are merged in order with the
// same reasons (write overlap, shared stable id, read dependency on an earlier kept proposal). Records are append-only
// events (candidate.conflict / candidate.rebased, subject = the task id), idempotent per (record, checked version).
// Approval stays the person's compare-and-commit. No automatic merge of conflicting music. Part of mg_core.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/dependency_invalidation.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kConflictSchema = "mg.conflict/1";
inline constexpr const char* kCandidateConflictEvent = "candidate.conflict";
inline constexpr const char* kCandidateRebasedEvent = "candidate.rebased";

struct ConflictReason {
    std::string kind;    // write | id | read | lock | constraint | plan | section (MG-4967) | track | recheck
    std::string detail;  // e.g. "Bass@10", "note:12", "harmony bars 10", "tempo", "plan", "Tuba", "ingest.lock"
    bool operator==(const ConflictReason&) const = default;
};

// Reasons why `candidate` (prepared on `base`) cannot be replayed on `head`; empty = rebasable.
std::vector<ConflictReason> conflictsBetween(const ws::RevisionEnvelope& base, const ws::RevisionEnvelope& candidate, const ReadSet& reads,
                                             const ws::RevisionEnvelope& head);

enum class RebaseKind { Unchanged, Rebased, Conflict };
std::string_view rebaseKindName(RebaseKind k);  // unchanged | rebased | conflict

struct RebaseOutcome {
    RebaseKind kind = RebaseKind::Conflict;
    std::vector<ConflictReason> reasons;     // Conflict
    std::optional<StoredCandidate> rebased;  // Rebased: the new candidate on the checked version
    bool recorded = false;                   // the outcome record was written (false on read-only or Unchanged)
};
// Checks `stored` against `head`; rebases or records a conflict (Unchanged only when the candidate's base is `head`).
// Errors: ws.*, cand.*.
Result<RebaseOutcome> rebaseCandidate(ws::WorkspaceService& service, ws::IdGenerator& ids, const ws::TaskId& task, const ReadSet& reads,
                                      const IngestScope& scope, const StoredCandidate& stored, const ws::Snapshot& head, ws::UtcTime at);

struct ConflictRecord {
    std::string record;  // candidate record hash
    ws::RevisionId checkedRevision;
    std::vector<ConflictReason> reasons;
};
// The task's candidates staged for review (conflicts), oldest first.
Result<std::vector<ConflictRecord>> conflictRecords(ws::WorkspaceStore& store, const ws::TaskId& task);

// Candidates of the task that were rebased onto some later version (their successors carry the work forward).
Result<std::vector<std::string>> supersededRecords(ws::WorkspaceStore& store, const ws::TaskId& task);
// MG-1454: (original, replacement) record hashes of every rebased outcome of the task, oldest first.
Result<std::vector<std::pair<std::string, std::string>>> rebasedPairs(ws::WorkspaceStore& store, const ws::TaskId& task);

struct ConcurrentProposal {
    std::string id;
    NotePatch patch;  // on the shared base
    ReadSet reads;
};
struct ConcurrentDecision {
    std::string id;
    bool kept = false;
    std::string conflictsWith;  // the earlier kept proposal
    std::vector<ConflictReason> reasons;
    std::vector<IngestIssue> invalid;  // the patch itself fails MG-362 checks on the base (not kept)
};
// In order: invalid patches are not kept; a proposal conflicting with an earlier kept one is deferred (first wins).
std::vector<ConcurrentDecision> mergeWithReads(const ws::RevisionEnvelope& base, const std::vector<ConcurrentProposal>& proposals,
                                               const IngestScope& scope);

}  // namespace mg::orch
