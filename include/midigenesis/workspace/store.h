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
};

struct ResultLink {
    std::string resultHash;  // content-addressed blob that must be stored
    std::optional<CandidateId> candidate;
    std::optional<RevisionId> revision;
};

// ---------------- MG-359 orchestration sessions (MG-319 sessions, tasks, task_dependencies) ----------------

enum class SessionMode { Guided, Collaborative, Autonomous };
std::string_view sessionModeName(SessionMode m);  // guided | collaborative | autonomous
std::optional<SessionMode> sessionModeFromName(std::string_view name);
enum class SessionStatus { Active, Paused, Completed, Cancelled, Interrupted };
std::string_view sessionStatusName(SessionStatus s);  // active | paused | completed | cancelled | interrupted
std::optional<SessionStatus> sessionStatusFromName(std::string_view name);

// One row of `sessions`.
struct SessionRow {
    SessionId id;
    BranchId branch;  // target branch
    SessionMode mode = SessionMode::Guided;
    std::optional<std::string> briefHash;  // blob of kind brief
    std::string policy;                     // JSON, <= 16384 bytes
    SessionStatus status = SessionStatus::Active;
    UtcTime createdAt, updatedAt;
};

// One row of `tasks`.
struct TaskRow {
    TaskId id;
    SessionId session;
    std::string role;   // 1..32 bytes
    std::string scope;  // JSON, <= 4000 bytes
    RevisionId baseRevision;
    std::string readSet = "[]", writeSet = "[]";  // JSON, <= 16384 bytes each
    std::string providerProfile = "offline";      // 1..64 bytes, opaque profile id or "offline"
    std::int64_t seed = 0;
    std::int64_t callBudget = 0;  // >= 0
    std::string status = "queued";  // MG-319 vocabulary (MG-357 projection)
    std::string reason;             // <= 2000 bytes
    UtcTime createdAt, updatedAt;
};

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

    // MG-485 provider budget ledger.
    virtual Result<std::optional<ProviderBudgetRecord>> providerBudget(const BudgetId& id) = 0;
    virtual Result<std::optional<ProviderBudgetRecord>> sessionBudget(std::string_view sessionLabel) = 0;
    virtual Result<std::vector<ProviderBudgetRecord>> roleBudgets(const BudgetId& session) = 0;  // creation order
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

    // MG-359 orchestration sessions. Lists are in insertion order; eventsFor is oldest first.
    virtual Result<std::vector<SessionRow>> sessions() = 0;
    virtual Result<std::optional<SessionRow>> session(const SessionId& id) = 0;
    virtual Result<std::vector<TaskRow>> tasks(const SessionId& session) = 0;
    virtual Result<std::optional<TaskRow>> task(const TaskId& id) = 0;
    virtual Result<std::vector<TaskDependencyRow>> taskDependencies(const SessionId& session) = 0;
    virtual Result<std::vector<EventRecord>> eventsFor(std::string_view subject) = 0;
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
    // MG-485. Updates replace every mutable attempt field (state, dispatched, usage, cost, overrun, failure, updatedAt).
    virtual Status insertProviderBudget(const ProviderBudgetRecord& b) = 0;
    virtual Status insertProviderAttempt(const ProviderAttemptRecord& a) = 0;
    virtual Status updateProviderAttempt(const ProviderAttemptRecord& a) = 0;
    // MG-490. Append returns the assigned sequence; link sets the result columns once (linkedAt = `at`).
    virtual Result<std::int64_t> appendProviderAudit(const ProviderAuditRecord& e) = 0;
    virtual Status linkProviderAudit(std::int64_t seq, const ResultLink& link, UtcTime at) = 0;
    // MG-491. eraseTranscript overwrites the ciphertext with zeros, then deletes the row.
    virtual Status putTranscriptSettings(const TranscriptSettingsRecord& s) = 0;
    virtual Result<std::int64_t> insertTranscript(const ProviderTranscriptRecord& t) = 0;
    virtual Status eraseTranscript(std::int64_t seq) = 0;
    // MG-359. updateSession replaces mode, brief, policy, status and updatedAt; updateTask replaces every column but id,
    // session and createdAt. Unknown rows, broken references and out-of-range values fail with ws.store.constraint.
    virtual Status insertSession(const SessionRow& s) = 0;
    virtual Status updateSession(const SessionRow& s) = 0;
    virtual Status insertTask(const TaskRow& t) = 0;
    virtual Status updateTask(const TaskRow& t) = 0;
    virtual Status insertTaskDependency(const TaskDependencyRow& d) = 0;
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
