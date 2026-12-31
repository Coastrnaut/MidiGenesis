#pragma once
// Workspace health and write guard (MG-335). Contract: specs/335-mg-335-workspace-health/contracts/health.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Disk full, permission errors, busy timeouts and corruption are typed errors; save
// failures are sticky"). assessHealth turns host-supplied facts (integrity, free space, read-only cause) and the
// service's newest version into a report whose every issue says what is safe and what to do. HealthGuardedStore wraps
// the single workspace store and refuses a write transaction before anything is written when integrity is not ok, the
// free space is below the margin, or an earlier write failed with a sticky store error (disk full, I/O, corruption,
// permission) and no recheck has passed since; a failed or refused write never changes committed history. Part of
// mg_core: no Qt, no network, no filesystem (free space and integrity come from the host's probes).
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::uint64_t kDefaultMinFreeBytes = 64ull * 1024ull * 1024ull;

enum class IntegrityState { Ok, Problems, Unknown };
// MG-4909: the last sentence of the advice for a damaged song of an older format (". Without a backup, ..."): the export
// through a temporary copy (MG-4961). Empty when the recorded upgrade steps were altered, because that export is refused.
std::string olderExportAdvice(const std::vector<std::string>& problems);

std::string_view integrityStateName(IntegrityState s);  // ok | problems | unknown
enum class ReadOnlyCause { None, HeldByOtherSession, OpenedReadOnly, FileNotWritable };
std::string_view readOnlyCauseName(ReadOnlyCause c);  // none | held_by_other_session | opened_read_only | file_not_writable

struct HealthIssue {
    std::string code;     // ws.health.*
    std::string message;  // what is wrong
    std::string action;   // what is safe and what to do
};

struct HealthFacts {
    IntegrityState integrity = IntegrityState::Unknown;
    std::vector<std::string> problems;
    std::optional<std::uint64_t> freeBytes;  // nullopt = could not be determined
    std::uint64_t minFreeBytes = kDefaultMinFreeBytes;
    ReadOnlyCause readOnly = ReadOnlyCause::None;
    std::string readOnlyDetail;           // e.g. the holder ("MidiGenesis 1.2, started ...")
    std::optional<Error> lastSaveFailure;  // sticky failure from a write guard
    int olderSchema = 0;                   // MG-4909: the file's own format when it is older than this program's; not a fault
};

struct LastCommit {
    std::uint64_t sequence = 0;
    RevisionId id;
    UtcTime at;
    std::string author;
    std::string branch;
};

struct HealthReport {
    IntegrityState integrity = IntegrityState::Unknown;
    std::vector<std::string> problems;
    std::optional<LastCommit> lastCommit;
    std::optional<std::uint64_t> freeBytes;
    std::uint64_t minFreeBytes = kDefaultMinFreeBytes;
    ReadOnlyCause readOnly = ReadOnlyCause::None;
    bool writesAllowed = false;
    int olderSchema = 0;  // MG-4909: as in HealthFacts; the issue ws.health.older_format says what happens next
    std::vector<HealthIssue> issues;
};

// `svc` may be null when the workspace could not be opened (no last commit then). Never writes.
HealthReport assessHealth(WorkspaceService* svc, const HealthFacts& facts);
Json healthToJson(const HealthReport& r);
// disk_full, io, corrupt, permission (ws.store.*): failures that must stop further writes until a recheck.
bool isStickyStoreError(std::string_view code);

// MG-2808: the studio's storage status (contract: specs/2808-mg-2808-additions-mg-335-eng/contracts/storage-status.md).
// Free space against the write guard's margin and the newest saved version. Low = free space known and below the
// margin (the guard refuses below it, not at it). Pure: the caller supplies the figures and formats the time.
struct SavedAt {
    std::uint64_t version = 0;
    std::string when;  // e.g. "14:03" or "2026-12-20 14:03"
};
struct StorageStatus {
    bool low = false;
    std::string text;        // "Space: 12.4 GB free, last saved 14:03 (version 7)"
    std::string accessible;  // "Storage: " + text
};
StorageStatus describeStorage(std::optional<std::uint64_t> freeBytes, std::uint64_t minFreeBytes, const std::optional<SavedAt>& last);

// MG-4113: the check made before a write (built with MG-4049: one rule for the studio and the command line). For every
// branch with a head it reads the head's version record, its envelope and each stored object the envelope names, each
// checked against its fingerprint, so its cost grows with the number of branches, not with the history. Objects a write
// uses beyond the heads are checked when the write reads or reuses them (verified blob reads and puts); the whole-history
// report (WorkspaceStore::integrityProblems) stays at opening, health and backup. Never writes.
struct WriteScopeReport {
    std::vector<std::string> problems;  // "branch <name>: version <id>: <code>: <message>"; empty = clean
    std::size_t objectsRead = 0;        // version records + stored objects read (database pages are not counted)
    std::size_t branchesChecked = 0;    // branches with a head
};
// Errors: the store's read error when no reader can be opened or the branches cannot be listed.
Result<WriteScopeReport> checkWriteScope(WorkspaceStore& store);

class HealthGuardedStore final : public WorkspaceStore {
public:
    using SpaceProbe = std::function<std::optional<std::uint64_t>()>;  // free bytes available to the caller
    HealthGuardedStore(WorkspaceStore& inner, SpaceProbe space, std::uint64_t minFreeBytes = kDefaultMinFreeBytes);

    // Integrity as measured by the host (Unknown refuses writes, like Problems).
    void setIntegrity(IntegrityState s, std::vector<std::string> problems = {});
    // Clears a sticky failure when free space is at or above the margin (or unknown) and integrity is ok.
    // Errors: the refusal that still applies (ws.health.*).
    Status recheck(IntegrityState integrity);
    const std::optional<Error>& stickyFailure() const { return sticky_; }

    // Passes through.
    Result<std::unique_ptr<StoreReader>> read() override;
    // Refuses with ws.health.corrupt | ws.health.integrity_unknown | ws.health.low_space | ws.health.save_failed before
    // the inner write transaction is opened; otherwise returns the inner transaction. An inner write() error with a
    // sticky code is remembered.
    Result<std::unique_ptr<StoreTransaction>> write() override;
    bool readOnly() const override { return inner_->readOnly(); }
    ReadingOpener readingOpener() const override { return inner_->readingOpener(); }
    WriteWait* shareWriteWait(WriteWait* wait) override { return inner_->shareWriteWait(wait); }
    // MG-347: a backup snapshot only reads the live store; passes through (no write gate).
    Status snapshotInto(const std::string& path, const std::vector<std::string>& scrubTables) override {
        return inner_->snapshotInto(path, scrubTables);
    }
    Result<std::vector<std::string>> integrityProblems() override { return inner_->integrityProblems(); }
    Result<JournalStatus> journalStatus() override { return inner_->journalStatus(); }

    // Hosts report the outcome of every write they make through this store (a commit failure surfaces as the store's
    // error code from the service); a sticky code is remembered until a recheck passes. The transaction itself is not
    // wrapped, so the storage port can grow without changing the guard.
    void observe(const Error& e);
    template <class T>
    Result<T> watch(Result<T> r) {
        if (!r.ok()) observe(r.error());
        return r;
    }

private:
    std::optional<Error> gate() const;
    WorkspaceStore* inner_;
    SpaceProbe space_;
    std::uint64_t minFree_;
    IntegrityState integrity_ = IntegrityState::Ok;
    std::vector<std::string> problems_;
    std::optional<Error> sticky_;
};

}  // namespace mg::ws
