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
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/write_wait.h"

namespace mg::ws {

enum class BranchKind { Main, Draft, Alternative };
std::string_view branchKindName(BranchKind k);  // main | draft | alternative (MG-319 branches.kind)
std::optional<BranchKind> branchKindFromName(std::string_view name);

enum class CheckpointReason { Timer, Stage, Close, Manual };
std::string_view checkpointReasonName(CheckpointReason r);  // timer | stage | close | manual
std::optional<CheckpointReason> checkpointReasonFromName(std::string_view name);

// Engine identity recorded with every revision this build writes (research mismatch item 8, C19-R1): the generator and
// evaluation engine of mg_core, the same identity the bundle reproducibility manifest names as engineVersion.
// WorkspaceRecord::appVersion names only the program that created the workspace; revisions written before schema 9
// have no engine version (unknown).
inline constexpr std::string_view kEngineVersion = "midigenesis " MIDIGENESIS_VERSION;
inline constexpr std::size_t kMaxEngineVersionBytes = 64;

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
    // Engine that produced the revision (kEngineVersion of the writing build), 1..64 bytes; nullopt = unknown (a
    // revision written before schema 9, migration 0009_revision_engine_version).
    std::optional<std::string> engineVersion;
    // MG-645 (R6-003): build that produced the revision (revision_provenance.h), each 1..64 bytes; "unknown" for a
    // revision written before schema 10 (migration 0010_revision_build_provenance).
    std::string buildCompiler = "unknown";  // "<compiler id> <full version>"
    std::string buildFpMode = "unknown";    // precise | fast | strict | unknown
    std::string buildType = "unknown";      // Debug | Release | RelWithDebInfo | MinSizeRel | unknown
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
    // Migration 0006: the MG-485 provider ledger attempt that holds this request's money reservation (at most one
    // journal entry per provider attempt). When set, the ledger row is the single accounting truth for the charge.
    std::optional<ProviderAttemptId> providerAttempt;
};

// One row of `sessions` (schema 0001). The single session record type of the storage port: the MG-338..341 request
// journal and the MG-359 session service both read and write it.
struct WorkspaceSessionRecord {
    SessionId id;
    BranchId branch;  // target branch
    SessionMode mode = SessionMode::Guided;
    std::optional<std::string> briefHash;  // blob of kind brief
    std::string policy;                    // JSON, <= 16 KiB
    SessionStatus status = SessionStatus::Active;
    UtcTime createdAt, updatedAt;
};

// One row of `tasks` (schema 0001). The single task record type of the storage port; `status` is the MG-319
// vocabulary that the MG-357 lifecycle projects onto.
struct TaskRecord {
    TaskId id;
    SessionId session;
    std::string role;             // 1..32 bytes
    std::string scope;            // <= 4000 bytes
    RevisionId baseRevision;
    std::string readSet = "[]", writeSet = "[]";  // JSON, <= 16 KiB each
    std::string providerProfile = "offline";      // opaque profile id or "offline", 1..64 bytes (never a credential)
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

// ---------------- MG-485 provider budget ledger records (migration 0002) ----------------

enum class BudgetKind { Session, Role };
std::string_view budgetKindName(BudgetKind k);  // session | role
std::optional<BudgetKind> budgetKindFromName(std::string_view name);

enum class AttemptState { Reserved, Dispatched, Completed, FailedUnsent, FailedSent, Uncertain, Cancelled };
// reserved | dispatched | completed | failed_unsent | failed_sent | uncertain | cancelled
std::string_view attemptStateName(AttemptState s);
std::optional<AttemptState> attemptStateFromName(std::string_view name);
bool attemptStateOpen(AttemptState s);  // reserved or dispatched

struct BudgetLimitValues {
    std::int64_t maxRequests = 0;  // 0 = unlimited (every dimension)
    std::int64_t maxInputTokens = 0;
    std::int64_t maxOutputTokens = 0;
    std::int64_t maxCostMicros = 0;  // integer micro-units of `currency`
    std::string currency = "USD";    // label only, 1..8 bytes
};

struct ProviderBudgetRecord {
    BudgetId id;
    BudgetKind kind = BudgetKind::Session;
    std::optional<BudgetId> parent;  // role budgets only
    std::string sessionLabel;        // 1..64 bytes
    std::string role;                // role budgets only, 1..32
    BudgetLimitValues limits;
    UtcTime createdAt;
    // MG-2529 (migration 0012, session budgets): the per-call cost ceiling (0..kMaxCostMicros) and the call breaker K
    // (0..1000); nullopt or 0 = no policy (the MG-485 route).
    std::optional<std::int64_t> maxCallCostMicros;
    std::optional<int> breakerThreshold;
};

struct ProviderAttemptRecord {
    ProviderAttemptId id;
    BudgetId sessionBudget;
    std::optional<BudgetId> roleBudget;
    std::string role;             // 1..32
    std::string providerProfile;  // opaque MG-483 profile id, 1..64
    std::string model;            // label, <= 128 bytes
    AttemptState state = AttemptState::Reserved;
    bool dispatched = false;
    std::int64_t reservedInputTokens = 0;
    std::int64_t reservedOutputTokens = 0;
    std::optional<std::int64_t> reservedCostMicros;  // nullopt = unknown
    bool usageKnown = false;
    std::optional<std::int64_t> inputTokens, outputTokens;  // set only when usageKnown
    std::optional<std::int64_t> costMicros;                 // reported-usage cost; nullopt = unknown
    bool overrun = false;
    std::string failureCode;  // <= 64 bytes, empty on success
    UtcTime createdAt, updatedAt;
    std::int64_t retainedContextTokens = 0;  // MG-2529: context tokens carried into its input-token checks (NULL reads 0)
};

// ---------------- MG-490 provider audit records (migration 0003) ----------------

enum class AuditOutcome { Completed, Failed, Refused };

// One append-only, transcript-free audit row per provider exchange.
struct ProviderAuditRecord {
    std::int64_t seq = 0;  // assigned by the store
    std::optional<ProviderAttemptId> attempt;
    std::string sessionLabel, role, providerProfile;
    std::string providerName, providerKind;
    bool mock = false;
    std::string model;
    std::string requestId;  // redacted
    std::string schemaHash, requestHash;
    std::optional<std::string> responseHash;  // completed only
    std::vector<std::string> tools;           // names only
    std::string stopReason;
    AuditOutcome outcome = AuditOutcome::Failed;
    std::string failureKind, failureCode;
    int httpStatus = 0;
    bool usageKnown = false;
    std::optional<std::int64_t> inputTokens, outputTokens;
    // One-time link to the exact musical result.
    std::optional<std::string> resultHash;
    std::optional<CandidateId> candidate;
    std::optional<RevisionId> revision;
    UtcTime createdAt;
    std::optional<UtcTime> linkedAt;
    // MG-1718 (migration 0011): set by the store. chainHash covers the append-time fields and the previous chained
    // row's chainHash; linkHash covers chainHash and the link. Absent on rows written before 0011 (unchained).
    std::optional<std::string> chainHash, linkHash;
};

struct ResultLink {
    std::string resultHash;  // content-addressed blob that must be stored
    std::optional<CandidateId> candidate;
    std::optional<RevisionId> revision;
};

// ---------------- MG-359 orchestration sessions (MG-319 sessions, tasks, task_dependencies) ----------------
// Sessions and tasks use WorkspaceSessionRecord and TaskRecord above (one record type per table).

// One row of `task_dependencies`: `task` waits for `dependsOn` (same session).
struct TaskDependencyRow {
    TaskId task;
    TaskId dependsOn;
};

// ---------------- MG-491 encrypted transcript records (migration 0004) ----------------

struct TranscriptSettingsRecord {
    bool enabled = false;
    int retentionDays = 1;  // 1..365
    UtcTime updatedAt;
};

// Metadata of one stored transcript (never the text).
struct TranscriptInfo {
    std::int64_t seq = 0;  // assigned by the store
    std::int64_t auditSeq = 0;
    std::string scheme;
    std::int64_t cipherBytes = 0;
    std::int64_t plaintextBytes = 0;
    std::string cipherSha256;
    UtcTime createdAt, expiresAt;
};

struct ProviderTranscriptRecord {
    TranscriptInfo info;
    std::string ciphertext;  // protected bytes only
};

// ---------------- MG-450 prompt history (migration 0008) ----------------
// One request the person started from a brief: source plan | quick_start | reuse, the branch and its head version at
// that moment, the brief description and its canonical text. An erased entry keeps the row with empty texts and the
// erase time (secure_delete overwrites the old bytes); nothing else references or depends on it.
struct PromptRecord {
    std::int64_t seq = 0;  // assigned by the store
    BranchId branch;
    RevisionId revision;
    std::string source;
    std::string promptText;  // <= 16384 bytes
    std::string briefJson;   // <= 65536 bytes
    UtcTime createdAt;
    std::optional<UtcTime> erasedAt;
};

// ---------------- MG-347 backup inventory ----------------
struct SnapshotInventory {
    int schemaVersion = 0;
    std::vector<RevisionId> revisions;    // sequence order
    std::vector<std::string> blobHashes;  // sorted
    std::size_t events = 0, candidates = 0, proposals = 0, decisions = 0, sessions = 0, tasks = 0;
};

inline constexpr const char* kPartReadCode = "ws.store.part_read";  // MG-5313: see StoreReader::whole

// MG-1641: what a damaged song still tells about its versions, for the salvage only. A field that can't be read stays empty; it takes
// nothing else out of the list.
struct ReadableHistory {
    struct VersionRow {
        std::string id;
        std::uint64_t sequence = 0;
        std::string branch;
        UtcTime createdAt;
    };
    struct Record {  // an event
        std::string kind, subject, payload;
        UtcTime createdAt;
    };
    std::vector<VersionRow> versions;
    std::vector<BranchRecord> branches;  // as StoreReader::branches; one without a readable id is left out
    std::vector<Record> records;         // oldest first
    std::vector<RevisionId> mentions;    // versions that tasks, candidates, decisions and checkpoints name
    bool whole = true;                   // no: something could not be read
    bool recordsToEnd = true;            // no: the list of records broke off, so more kinds of them may be missing
};

class StoreReader {
public:
    virtual ~StoreReader() = default;
    virtual Result<std::optional<WorkspaceRecord>> workspace() = 0;
    virtual Result<std::vector<BranchRecord>> branches() = 0;  // ordered by creation time, then id
    virtual Result<std::optional<RevisionRecord>> revision(const RevisionId& id) = 0;
    virtual Result<std::optional<CheckpointRecord>> latestCheckpoint(const BranchId& branch) = 0;
    // MG-4387: the branch's checkpoints that hold a draft, newest first, at most `limit`.
    virtual Result<std::vector<CheckpointRecord>> draftCheckpoints(const BranchId& branch, std::size_t limit) = 0;
    virtual Result<std::uint64_t> maxSequence() = 0;  // 0 when no revision exists
    virtual Result<std::vector<EventRecord>> events(std::size_t limit) = 0;  // newest first
    virtual const BlobStore& blobs() = 0;  // verified reads of this snapshot
    // MG-338
    virtual Result<std::optional<WorkspaceSessionRecord>> session(const SessionId& id) = 0;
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
    // MG-2529: the journal entry linked to a provider ledger attempt (migration 0006), if any.
    virtual Result<std::optional<JournalEntry>> journalEntryForProviderAttempt(const ProviderAttemptId& id) {
        (void)id;
        return Result<std::optional<JournalEntry>>::fail("ws.store.unsupported", "this store cannot look up journal entries by provider attempt");
    }
    virtual Result<std::vector<AttemptRecord>> attemptsForSession(const SessionId& session) = 0;  // oldest first

    // MG-485 provider budget ledger.
    virtual Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) = 0;
    virtual Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view sessionLabel) = 0;
    virtual Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& session) = 0;  // creation order
    // MG-466: every session budget (budget period), creation order, so read models can list periods without labels.
    virtual Result<std::vector<ProviderBudgetRecord>> sessionBudgets() = 0;
    virtual Result<std::optional<ProviderAttemptRecord>> providerAttempt(const ProviderAttemptId& id) = 0;
    virtual Result<std::vector<ProviderAttemptRecord>> providerAttempts(const BudgetId& session) = 0;  // creation order
    virtual Result<std::vector<ProviderAttemptRecord>> openProviderAttempts() = 0;  // reserved or dispatched

    // MG-490 provider audit (oldest first).
    virtual Result<std::optional<ProviderAuditRecord>> providerAudit(std::int64_t seq) = 0;
    virtual Result<std::vector<ProviderAuditRecord>> providerAuditEntries(std::size_t limit) = 0;
    virtual Result<std::vector<ProviderAuditRecord>> providerAuditForSession(std::string_view sessionLabel) = 0;
    virtual Result<std::vector<ProviderAuditRecord>> providerAuditForResult(std::string_view resultHash) = 0;
    virtual Result<bool> candidateExists(const CandidateId& id) = 0;

    // MG-491 encrypted transcripts. Lists return metadata only.
    virtual Result<std::optional<TranscriptSettingsRecord>> transcriptSettings() = 0;
    virtual Result<std::optional<ProviderTranscriptRecord>> transcript(std::int64_t seq) = 0;
    virtual Result<std::optional<TranscriptInfo>> transcriptForAudit(std::int64_t auditSeq) = 0;
    virtual Result<std::vector<TranscriptInfo>> transcriptList() = 0;  // seq order
    virtual Result<std::vector<std::int64_t>> expiredTranscripts(UtcTime now) = 0;  // expires_at <= now

    // MG-359 orchestration sessions (single lookups are session(id) and task(id) above). Lists are in insertion order;
    // eventsFor is oldest first.
    virtual Result<std::vector<WorkspaceSessionRecord>> sessions() = 0;
    virtual Result<std::vector<TaskRecord>> tasks(const SessionId& session) = 0;
    virtual Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& session) = 0;
    virtual Result<std::vector<EventRecord>> eventsFor(std::string_view subject) = 0;

    // MG-5313: was every list of this read or write so far read to its last row? No: kPartReadCode with the first reason (branches,
    // sessions, tasks and their order, attempts, events; a list of budgets or booked requests that breaks off is an error itself). It reads
    // and writes nothing. Whatever lets something go on (a request to a model, a start, a Resume) asks after its last read and before it
    // decides; views and stops don't. No default, so that no kind of store forgets it.
    virtual Status whole() = 0;
    // MG-4303: the same for the lists of branches alone, because a song whose events break off can still have all its branches read.
    virtual Status branchesWhole() { return whole(); }

    // MG-404 view preferences (table view_preferences): a person's view of a song (never music). Default: unsupported,
    // so wrapping stores in tests keep compiling; the memory and SQLite stores implement it.
    virtual Result<std::optional<std::string>> viewPreference(std::string_view scope, std::string_view key) {
        (void)scope;
        (void)key;
        return Error{"ws.store.unsupported", "this store keeps no view preferences"};
    }

    // MG-1624: every draft that a checkpoint names, once, by its hash: the newest checkpoint that names it. The draft itself is not read.
    virtual Result<std::vector<CheckpointRecord>> checkpointDrafts() {
        return Result<std::vector<CheckpointRecord>>::fail("ws.store.not_supported", "this store cannot list its contents");
    }

    // MG-347: what a backup manifest describes (version ids, sorted blob hashes, record counts, schema version).
    // Stores without an inventory report ws.store.not_supported.
    virtual Result<SnapshotInventory> inventory() {
        return Result<SnapshotInventory>::fail("ws.store.not_supported", "this store cannot list its contents");
    }

    // MG-1641: for the salvage only (see ReadableHistory). Errors: only when the branches or the versions can't be listed at all.
    // The defaults read as every other caller does and leave out a list that fails.
    virtual Result<ReadableHistory> readableHistory();
    // As revision(id); a parent, a time or a plan state that can't be read is left out, and `whole` is then set to false.
    virtual Result<std::optional<RevisionRecord>> readableRevision(const RevisionId& id, bool& whole) {
        (void)whole;
        return revision(id);
    }

    // MG-450 prompt history (seq order). Stores without it report ws.store.not_supported.
    virtual Result<std::vector<PromptRecord>> promptHistory() {
        return Result<std::vector<PromptRecord>>::fail("ws.store.not_supported", "this store has no prompt history");
    }
    virtual Result<std::optional<PromptRecord>> promptEntry(std::int64_t seq) {
        (void)seq;
        return Result<std::optional<PromptRecord>>::fail("ws.store.not_supported", "this store has no prompt history");
    }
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
    virtual Status insertSession(const WorkspaceSessionRecord& s) = 0;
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
    // MG-485. Updates replace every mutable attempt field (state, dispatched, usage, cost, overrun, failure, updatedAt).
    virtual Status insertProviderBudget(const ProviderBudgetRecord& b) = 0;
    // MG-2529: rewrites only the guard fields (maxCallCostMicros, breakerThreshold) of an existing budget.
    virtual Status updateProviderBudgetGuards(const ProviderBudgetRecord& b) {
        (void)b;
        return Status::fail("ws.store.unsupported", "this store cannot change budget guards");
    }
    virtual Status insertProviderAttempt(const ProviderAttemptRecord& a) = 0;
    virtual Status updateProviderAttempt(const ProviderAttemptRecord& a) = 0;
    // MG-490. Append returns the assigned sequence; link sets the result columns once (linkedAt = `at`).
    virtual Result<std::int64_t> appendProviderAudit(const ProviderAuditRecord& e) = 0;
    virtual Status linkProviderAudit(std::int64_t seq, const ResultLink& link, UtcTime at) = 0;
    // MG-4207: deletes every audit row and what was stored with it (the kAuditBuildEvent events). All of them, because the
    // rows are chained by hash; the next row starts a new chain. A number that was given once is never given again, so a
    // change that still waits cannot be linked to a later exchange. ws.store.constraint while a transcript refers to a row.
    virtual Status eraseProviderAudit(UtcTime at) {
        (void)at;
        return Status::fail("ws.store.not_supported", "this store cannot delete the records of AI exchanges");
    }
    // MG-491. eraseTranscript overwrites the ciphertext with zeros, then deletes the row.
    virtual Status putTranscriptSettings(const TranscriptSettingsRecord& s) = 0;
    virtual Result<std::int64_t> insertTranscript(const ProviderTranscriptRecord& t) = 0;
    virtual Status eraseTranscript(std::int64_t seq) = 0;
    // MG-359 (inserts are insertSession and insertTask above). updateSession replaces mode, brief, policy, status and
    // updatedAt; updateTask replaces every column but id, session and createdAt. Unknown rows, broken references and
    // out-of-range values fail with ws.store.constraint.
    virtual Status updateSession(const WorkspaceSessionRecord& s) = 0;
    virtual Status updateTask(const TaskRecord& t) = 0;
    virtual Status insertTaskDependency(const TaskDependencyRow& d) = 0;
    // MG-389 explicit cleanup (called only by WorkspaceService::cleanupCandidates, which checks eligibility first and
    // records the cleanup). Each refuses with ws.store.constraint while anything still references the row: a branch used
    // by sessions or checkpoints; a revision that is another revision's parent, another branch's head or fork point, or
    // named by a decision, task, candidate row or checkpoint (its parent links are removed and its own branch's pointers
    // cleared with it, so the caller removes that branch next); a blob referenced by any
    // row. Stores without these operations report ws.store.not_supported (default).
    virtual Status deleteBranch(const BranchId& id) {
        (void)id;
        return Status::fail("ws.store.not_supported", "this store cannot remove branches");
    }
    virtual Status deleteRevision(const RevisionId& id) {
        (void)id;
        return Status::fail("ws.store.not_supported", "this store cannot remove versions");
    }
    virtual Status deleteBlob(const std::string& hash) {
        (void)hash;
        return Status::fail("ws.store.not_supported", "this store cannot remove content");
    }
    // MG-404: inserts or replaces one view preference row (scope 1..64 bytes, key 1..128, value <= 4096 bytes).
    virtual Status putViewPreference(std::string_view scope, std::string_view key, std::string_view value, UtcTime at) {
        (void)scope;
        (void)key;
        (void)value;
        (void)at;
        return Status::fail("ws.store.unsupported", "this store keeps no view preferences");
    }
    // MG-450. insertPrompt checks the source, sizes and references (ws.store.constraint) and returns the new seq;
    // erasePrompt overwrites and clears the texts of a live entry and sets erasedAt (unknown or already erased:
    // ws.store.constraint). Stores without a prompt history report ws.store.not_supported.
    virtual Result<std::int64_t> insertPrompt(const PromptRecord& r) {
        (void)r;
        return Result<std::int64_t>::fail("ws.store.not_supported", "this store has no prompt history");
    }
    virtual Status erasePrompt(std::int64_t seq, UtcTime at) {
        (void)seq;
        (void)at;
        return Status::fail("ws.store.not_supported", "this store has no prompt history");
    }
    // Makes every write visible atomically. After a failed commit nothing is visible. Errors: ws.store.*.
    virtual Status commit() = 0;
};

// ---------------- MG-344 journal maintenance (write-ahead journal folding; no rows are ever deleted) ----------------

enum class JournalCheckpointMode { Passive, Truncate };

struct JournalStatus {
    bool supported = false;              // false: no write-ahead journal to maintain (memory store, read-only, fallback)
    std::string journalMode;             // engine journal mode, lowercase
    std::int64_t walBytes = 0;           // size of the journal file now
    std::int64_t journalSizeLimit = -1;  // bytes kept after a reset (-1 = no limit)
    int autoCheckpointPages = 0;         // the engine's own passive fold threshold
};

struct JournalCheckpointResult {
    bool supported = false;
    JournalCheckpointMode mode = JournalCheckpointMode::Passive;
    bool busy = false;      // a reset fold could not finish because readers or a writer were active
    int logFrames = -1;     // pages in the journal (-1 unknown)
    int foldedFrames = -1;  // pages copied back so far (-1 unknown)
    std::int64_t walBytesBefore = 0, walBytesAfter = 0;
};

// MG-883: the pinned run ordinal: the number of stored events created at `clock` (to the millisecond), among all events of
// the song however many there are (MG-5341). A pinned studio run on a project derives its identifier stream from it
// (pinnedRunSeed in ids.h).
Result<std::uint64_t> pinnedRunOrdinal(StoreReader& reader, UtcTime clock);

class WorkspaceStore {
public:
    virtual ~WorkspaceStore() = default;
    // A consistent snapshot. Errors: ws.store.*.
    virtual Result<std::unique_ptr<StoreReader>> read() = 0;
    // The single write transaction. Errors: ws.store.read_only, ws.store.busy (another writer held it past the busy
    // timeout), ws.store.*.
    virtual Result<std::unique_ptr<StoreTransaction>> write() = 0;
    virtual bool readOnly() const = 0;
    // MG-344: journal status and a fold of the write-ahead journal back into the database (outside any transaction on
    // this connection). Never deletes or rewrites rows. Stores without a journal report supported = false (default).
    virtual Result<JournalStatus> journalStatus() { return JournalStatus{}; }
    virtual Result<JournalCheckpointResult> checkpointJournal(JournalCheckpointMode mode) {
        JournalCheckpointResult r;
        r.mode = mode;
        return r;
    }
    // MG-347: writes a consistent snapshot of the committed state into the new file `path` (never by copying the live
    // file), then removes the rows of `scrubTables` (only names from workspaceExportExclusions(), plus the MG-624
    // kLocalOnlyDraftsExclusion "local_only_drafts" and the MG-4207 kExchangeRecordsExclusion) from the copy alone.
    // Outside any transaction on this store. Stores without a file format report ws.store.not_supported (default).
    virtual Status snapshotInto(const std::string& path, const std::vector<std::string>& scrubTables) {
        (void)path;
        (void)scrubTables;
        return Status::fail("ws.store.not_supported", "this store cannot write a snapshot file");
    }
    // MG-347: the engine's integrity report (integrity check, foreign keys, blob re-hash); empty when clean.
    virtual Result<std::vector<std::string>> integrityProblems() {
        return Result<std::vector<std::string>>::fail("ws.store.not_supported", "this store has no integrity report");
    }
    // MG-4338: opens the same song for reading once more, on whatever thread asks, also after this store is gone. Empty: this store
    // can't do that (default).
    using ReadingOpener = std::function<Result<std::unique_ptr<WorkspaceStore>>()>;
    virtual ReadingOpener readingOpener() const { return {}; }
    // MG-5402: write() waits no longer than `wait` has left (null: as long as usual) and still tries once when nothing is left.
    // `wait` must outlive its use here. Returns the one before; SharedWriteWait puts it back.
    virtual WriteWait* shareWriteWait(WriteWait* wait) { return std::exchange(writeWait_, wait); }

protected:
    WriteWait* writeWait_ = nullptr;
};

// MG-5402: the writes of one block share a waiting time. Without a store it does nothing.
class SharedWriteWait {
public:
    SharedWriteWait(WorkspaceStore* store, WriteWait* wait) : store_(store), before_(store ? store->shareWriteWait(wait) : nullptr) {}
    SharedWriteWait(WorkspaceStore* store, int totalMs) : own_(totalMs, {}, 0, 0), store_(store), before_(store ? store->shareWriteWait(&own_) : nullptr) {}
    ~SharedWriteWait() {
        if (store_) (void)store_->shareWriteWait(before_);
    }
    SharedWriteWait(const SharedWriteWait&) = delete;
    SharedWriteWait& operator=(const SharedWriteWait&) = delete;

private:
    WriteWait own_;
    WorkspaceStore* store_;
    WriteWait* before_;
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
    ReadingOpener readingOpener() const override;

    // Test hooks: make the next commit() fail (ws.store.io) after all writes were staged; overwrite a stored blob's
    // bytes to simulate on-disk corruption (returns false if absent).
    void failNextCommitForTest();
    // MG-4109: let `letThrough` commits succeed, then make the next one fail (ws.store.io) as failNextCommitForTest does; and the
    // number of commits that were published, so a test can tell one write step from two.
    void failCommitAfterForTest(int letThrough);
    std::size_t publishedCommitsForTest() const;
    // MG-563: the next commit() publishes the transaction and then reports ws.store.io (an uncertain outcome: the change
    // is stored although the caller sees a failure).
    void reportNextCommitFailedForTest();
    // MG-4169: from now on every eventsFor() (readers and transactions) returns ws.store.io; other reads are unchanged.
    void failSubjectReadsForTest();
    bool corruptBlobForTest(std::string_view hash, std::string bytes);
    std::optional<std::string> storedBlobBytesForTest(std::string_view hash) const;  // as they are stored, unchecked (MG-4387)
    // MG-4930: the record of a version is lost, so the versions before it are unknown (returns false if absent).
    bool loseRevisionForTest(const RevisionId& id);

    struct State;

private:
    friend class MemoryTransaction;
    std::shared_ptr<const State> current() const;
    struct Published {  // shared with the stores of readingOpener()
        std::shared_ptr<const State> state;
        std::mutex mutex;
    };
    std::shared_ptr<Published> published_;
    std::timed_mutex writer_;
    std::chrono::milliseconds busyTimeout_;
    std::atomic<bool> readOnly_{false};
    std::atomic<bool> failNextCommit_{false};
    std::atomic<int> failCommitAfter_{-1};
    std::atomic<std::size_t> publishedCommits_{0};
    std::atomic<bool> reportNextCommitFailed_{false};
};

}  // namespace mg::ws
