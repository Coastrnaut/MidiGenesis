#pragma once
// Workspace storage port (MG-322). Contract: specs/322-mg-322-workspace-service-api/contracts/service-api.md.
// The service (service.h) talks to storage only through this port. A StoreReader is a consistent snapshot that later
// commits never change; a StoreTransaction is the single write transaction of a workspace: nothing it writes is visible
// before commit(), and destroying it without commit() rolls everything back. The SQLite adapter (MG-323, mg_workspace_qt)
// maps these onto BEGIN / BEGIN IMMEDIATE transactions on thread-owned connections; MemoryWorkspaceStore is the Qt-free
// reference implementation used by core tests. Records hold ids, hashes, labels and bounded text only: never
// credentials, API keys, account e-mail or personal paths. Part of mg_core: no Qt, no network, no filesystem.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

enum class BranchKind { Main, Draft, Alternative };
std::string_view branchKindName(BranchKind k);  // main | draft | alternative (MG-319 branches.kind)
std::optional<BranchKind> branchKindFromName(std::string_view name);

enum class CheckpointReason { Timer, Stage, Close, Manual };
std::string_view checkpointReasonName(CheckpointReason r);  // timer | stage | close | manual
std::optional<CheckpointReason> checkpointReasonFromName(std::string_view name);

struct WorkspaceRecord {
    WorkspaceId id;
    std::string title;
    UtcTime createdAt;
    int schemaVersion = 1;
    std::string appVersion;
};

struct BranchRecord {
    BranchId id;
    std::string name;  // unique, 1..128 bytes
    BranchKind kind = BranchKind::Main;
    std::optional<RevisionId> head;
    std::optional<RevisionId> forkedFrom;
    bool archived = false;
    UtcTime createdAt;
};

struct RevisionRecord {
    RevisionId id;
    std::uint64_t sequence = 0;  // global to the workspace, strictly increasing
    BranchId branch;
    std::string envelopeHash, scoreHash;
    PlanState planState = PlanState::None;
    std::optional<std::string> planHash;
    std::string constraintHash, lockHash;
    std::string author;  // Actor label, 1..32 bytes
    std::string reason;  // <= 2000 bytes
    std::string scope;   // <= 2000 bytes
    UtcTime createdAt;
    std::vector<RevisionId> parents;  // ordinal order; [0] = first parent; at most 8
};

struct CheckpointRecord {
    CheckpointId id;
    BranchId branch;
    RevisionId revision;
    std::optional<SessionId> session;
    std::optional<std::string> draftHash;  // blob of kind draft
    CheckpointReason reason = CheckpointReason::Manual;
    UtcTime createdAt;
};

// MG-338: orchestration records the decision trail depends on (schema 0001 sessions, tasks, candidates, proposals,
// decisions). Enum names use the schema spellings.
enum class SessionMode { Guided, Collaborative, Autonomous };
enum class SessionStatus { Active, Paused, Completed, Cancelled, Interrupted };
enum class TaskStatus { Queued, Running, WaitingReview, Approved, Rejected, Failed, Interrupted, Uncertain, Cancelled, Skipped };
enum class CandidateValidation { Valid, Invalid };
enum class ProposalStatus { Pending, Approved, Rejected, Stale, Superseded };
enum class DecisionKind { Approve, Reject, Revise, Promote, Restore, Merge, Lock, DetachPlan };
std::string_view sessionModeName(SessionMode v);          // guided | collaborative | autonomous
std::string_view sessionStatusName(SessionStatus v);      // active | paused | completed | cancelled | interrupted
std::string_view taskStatusName(TaskStatus v);            // queued | running | waiting_review | approved | ... | skipped
std::string_view candidateValidationName(CandidateValidation v);  // valid | invalid
std::string_view proposalStatusName(ProposalStatus v);    // pending | approved | rejected | stale | superseded
std::string_view decisionKindName(DecisionKind v);        // approve | reject | revise | promote | restore | merge | lock | detach_plan
std::optional<SessionMode> sessionModeFromName(std::string_view n);
std::optional<SessionStatus> sessionStatusFromName(std::string_view n);
std::optional<TaskStatus> taskStatusFromName(std::string_view n);
std::optional<CandidateValidation> candidateValidationFromName(std::string_view n);
std::optional<ProposalStatus> proposalStatusFromName(std::string_view n);
std::optional<DecisionKind> decisionKindFromName(std::string_view n);

// MG-339: request attempts (schema 0001 attempts).
enum class DispatchState { Intent, Dispatched, Completed, Failed, Uncertain, Cancelled };
std::string_view dispatchStateName(DispatchState v);  // intent | dispatched | completed | failed | uncertain | cancelled
std::optional<DispatchState> dispatchStateFromName(std::string_view n);

// Reported usage. Unknown usage stays unknown (all fields empty); it is never estimated.
struct Usage {
    bool known = false;
    std::optional<std::int64_t> inputTokens, outputTokens, costMicros;  // >= 0, only when known
};

struct AttemptRecord {
    AttemptId id;
    TaskId task;
    DispatchState state = DispatchState::Intent;
    std::int64_t reservedBudgetMicros = 0;  // >= 0
    Usage usage;
    std::optional<std::string> responseHash;  // blob of kind response (raw provider response, opt-in only)
    UtcTime createdAt, updatedAt;
};

// MG-340/MG-341: request journal entry (migration 0005 request_journal), one per attempt.
enum class ResponseState { None, Incomplete, Complete };
enum class Resolution { Send, Retry, Abandon };
std::string_view responseStateName(ResponseState v);  // none | incomplete | complete
std::string_view resolutionName(Resolution v);        // send | retry | abandon
std::optional<ResponseState> responseStateFromName(std::string_view n);
std::optional<Resolution> resolutionFromName(std::string_view n);

struct JournalEntry {
    AttemptId attempt;
    bool billable = true;
    std::string requestDigest;  // SHA-256 hex (64 lowercase) of the exact request bytes; never the body
    std::optional<AttemptId> retryOf;
    std::optional<UtcTime> dispatchedAt;  // set by the committed dispatch mark
    ResponseState responseState = ResponseState::None;
    std::optional<Resolution> resolution;
    std::optional<std::string> resolvedBy;  // Actor label, 1..32 bytes
    UtcTime createdAt, updatedAt;
};

struct SessionRecord {
    SessionId id;
    BranchId branch;
    SessionMode mode = SessionMode::Guided;
    std::optional<std::string> briefHash;  // blob of kind brief
    std::string policy;                    // JSON, <= 16 KiB
    SessionStatus status = SessionStatus::Active;
    UtcTime createdAt, updatedAt;
};

struct TaskRecord {
    TaskId id;
    SessionId session;
    std::string role;             // 1..32 bytes
    std::string scope;            // <= 4000 bytes
    RevisionId baseRevision;
    std::string readSet, writeSet;  // JSON, <= 16 KiB each
    std::string providerProfile;  // opaque profile id, 1..64 bytes (never a credential)
    std::int64_t seed = 0;
    std::int64_t callBudget = 0;  // >= 0
    TaskStatus status = TaskStatus::Queued;
    std::string reason;           // <= 2000 bytes
    UtcTime createdAt, updatedAt;
};

struct CandidateRecord {
    CandidateId id;
    TaskId task;
    std::optional<AttemptId> attempt;
    RevisionId baseRevision;
    std::string resultHash;                // blob (kind candidate)
    std::optional<std::string> patchHash;  // blob (kind patch)
    CandidateValidation validation = CandidateValidation::Valid;
    std::string metrics;     // JSON, <= 64 KiB
    std::string provenance;  // JSON, <= 4000 bytes
    UtcTime createdAt;
};

struct ProposalRecord {
    ProposalId id;
    CandidateId candidate;
    ProposalStatus status = ProposalStatus::Pending;
    UtcTime createdAt, updatedAt;
};

struct DecisionRecord {
    DecisionId id;
    DecisionKind kind = DecisionKind::Approve;
    std::optional<ProposalId> proposal;
    RevisionId baseRevision;
    std::optional<RevisionId> resultRevision;
    std::string actor;      // Actor label, 1..32 bytes
    std::string rationale;  // <= 2000 bytes
    UtcTime createdAt;
};

struct EventRecord {
    EventId id;
    std::string kind;                    // 1..64 bytes, e.g. revision.committed
    std::optional<std::string> subject;  // a 40-character typed id
    std::string payload;                 // JSON, <= 16 KiB
    UtcTime createdAt;
};

class StoreReader {
public:
    virtual ~StoreReader() = default;
    virtual Result<std::optional<WorkspaceRecord>> workspace() = 0;
    virtual Result<std::vector<BranchRecord>> branches() = 0;  // ordered by creation time, then id
    virtual Result<std::optional<RevisionRecord>> revision(const RevisionId& id) = 0;
    virtual Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) = 0;
    virtual Result<std::uint64_t> maxSequence() = 0;  // 0 when no revision exists
    virtual Result<std::vector<EventRecord>> events(std::size_t limit) = 0;  // newest first
    virtual const BlobStore& blobs() = 0;  // verified reads of this snapshot
    // MG-338
    virtual Result<std::optional<SessionRecord>> session(const SessionId& id) = 0;
    virtual Result<std::optional<TaskRecord>> task(const TaskId& id) = 0;
    virtual Result<std::optional<CandidateRecord>> candidate(const CandidateId& id) = 0;
    virtual Result<std::optional<ProposalRecord>> proposal(const ProposalId& id) = 0;
    virtual Result<std::vector<DecisionRecord>> decisions(std::size_t limit) = 0;  // newest first
    // MG-339
    virtual Result<std::optional<AttemptRecord>> attempt(const AttemptId& id) = 0;
    // Oldest first; all states when `state` is empty.
    virtual Result<std::vector<AttemptRecord>> attempts(std::optional<DispatchState> state, std::size_t limit) = 0;
    virtual Result<std::optional<CandidateRecord>> candidateForAttempt(const AttemptId& id) = 0;
    // Oldest first; all statuses when `status` is empty.
    virtual Result<std::vector<ProposalRecord>> proposals(std::optional<ProposalStatus> status, std::size_t limit) = 0;
    // MG-340
    virtual Result<std::optional<JournalEntry>> journalEntry(const AttemptId& attempt) = 0;
    virtual Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) = 0;  // oldest first
};

class StoreTransaction : public StoreReader {
public:
    virtual BlobStore& writeBlobs() = 0;
    virtual Status insertWorkspace(const WorkspaceRecord& w) = 0;
    virtual Status insertBranch(const BranchRecord& b) = 0;
    virtual Status setBranchHead(const BranchId& branch, const RevisionId& head) = 0;
    virtual Status insertRevision(const RevisionRecord& r) = 0;
    virtual Status insertCheckpoint(const CheckpointRecord& c) = 0;
    virtual Status appendEvent(const EventRecord& e) = 0;
    // MG-338. Referential checks as in the schema (ws.store.constraint on violation).
    virtual Status insertSession(const SessionRecord& s) = 0;
    virtual Status insertTask(const TaskRecord& t) = 0;
    virtual Status insertCandidate(const CandidateRecord& c) = 0;
    virtual Status insertProposal(const ProposalRecord& p) = 0;
    virtual Status insertDecision(const DecisionRecord& d) = 0;
    // Compare-and-set: ws.store.constraint when the proposal is missing or its status is not `expected`.
    virtual Status setProposalStatus(const ProposalId& id, ProposalStatus expected, ProposalStatus next, UtcTime at) = 0;
    // MG-339
    virtual Status insertAttempt(const AttemptRecord& a) = 0;
    // Compare-and-set: ws.store.constraint when the attempt is missing or not in `expected`. Sets state, usage and the
    // optional response hash (an empty optional keeps the stored one).
    virtual Status transitionAttempt(const AttemptId& id, DispatchState expected, DispatchState next, const Usage& usage,
                                     const std::optional<std::string>& responseHash, UtcTime at) = 0;
    virtual Status setTaskStatus(const TaskId& id, TaskStatus status, const std::string& reason, UtcTime at) = 0;
    // MG-340: ws.store.constraint when the attempt is missing or already has an entry (insert) / has none (update).
    virtual Status insertJournalEntry(const JournalEntry& e) = 0;
    virtual Status updateJournalEntry(const JournalEntry& e) = 0;
    // Makes every write visible atomically. After a failed commit nothing is visible. Errors: ws.store.*.
    virtual Status commit() = 0;
};

class WorkspaceStore {
public:
    virtual ~WorkspaceStore() = default;
    // A consistent snapshot. Errors: ws.store.*.
    virtual Result<std::unique_ptr<StoreReader>> read() = 0;
    // The single write transaction. Errors: ws.store.read_only, ws.store.busy (another writer held it past the busy
    // timeout), ws.store.*.
    virtual Result<std::unique_ptr<StoreTransaction>> write() = 0;
    virtual bool readOnly() const = 0;
};

// Thread-safe in-memory reference store: copy-on-write state, one writer at a time (timed mutex; ws.store.busy after
// the busy timeout), readers see immutable snapshots. Not durable: it exists for core tests and as a staging double.
class MemoryWorkspaceStore final : public WorkspaceStore {
public:
    explicit MemoryWorkspaceStore(bool readOnly = false, std::chrono::milliseconds busyTimeout = std::chrono::milliseconds(5000));
    ~MemoryWorkspaceStore() override;
    MemoryWorkspaceStore(const MemoryWorkspaceStore&) = delete;
    MemoryWorkspaceStore& operator=(const MemoryWorkspaceStore&) = delete;

    Result<std::unique_ptr<StoreReader>> read() override;
    Result<std::unique_ptr<StoreTransaction>> write() override;
    bool readOnly() const override;
    void setReadOnly(bool readOnly);

    // Test hooks: make the next commit() fail (ws.store.io) after all writes were staged; overwrite a stored blob's
    // bytes to simulate on-disk corruption (returns false if absent).
    void failNextCommitForTest();
    bool corruptBlobForTest(std::string_view hash, std::string bytes);

    struct State;

private:
    friend class MemoryTransaction;
    std::shared_ptr<const State> current() const;
    std::shared_ptr<const State> state_;
    mutable std::mutex stateMutex_;
    std::timed_mutex writer_;
    std::chrono::milliseconds busyTimeout_;
    std::atomic<bool> readOnly_{false};
    std::atomic<bool> failNextCommit_{false};
};

}  // namespace mg::ws
