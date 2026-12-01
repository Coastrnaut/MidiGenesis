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
