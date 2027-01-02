#pragma once
// SQLite workspace store (MG-323). Contract: specs/323-mg-323-sqlite-adapter/contracts/sqlite-store.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md (decision B: Qt Sql QSQLITE with the SQLite bundled in the pinned Qt distribution).
// Implements the MG-322 storage port over one workspace database file (schema MG-319). At open the connection sets
// journal_mode=WAL, synchronous=FULL and foreign_keys=ON outside any transaction and reads each back (refusing when the
// effective value differs; MG-491 adds secure_delete=ON), checks the engine is at least 3.37.0, and applies or verifies the embedded migrations.
// read() is one read transaction (a WAL snapshot); write() is BEGIN IMMEDIATE; every value is a bound parameter.
// Thread affinity: a store object, and its single connection, belong to the thread that opened it; calls from another
// thread fail with ws.store.thread. Open one store per thread (MG-324 owns the writer thread). At most one transaction
// per store at a time. Library mg_workspace_qt (Qt Core + Qt Sql only); this header includes no Qt headers.
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

struct SqliteOptions {
    bool readOnly = false;     // QSQLITE_OPEN_READONLY: never modifies the file, refuses every write
    int busyTimeoutMs = 5000;  // 0..600000
    // MG-337: explicit opt-in to the rollback-journal fallback (journal_mode DELETE + synchronous FULL, verified) when
    // write-ahead logging cannot be enabled. Default off: such a target is refused (ws.store.durability).
    bool allowRollbackFallback = false;
    // Test only: behave as if the target refused write-ahead logging (the WAL request is skipped).
    bool simulateWalUnavailableForTest = false;
    // MG-352: folder that receives the pre-migration safety copy (created when missing). Empty: the folder
    // "migration-backups" next to the database file.
    std::string migrationBackupRoot;
    // MG-352 test only: called before each migration statement (`statementIndex` counts from 1 across all pending
    // migrations of this open; `version` is the migration's version). A returned error rolls the migration back and is
    // the open's error.
    std::function<std::optional<Error>(int version, int statementIndex)> migrationHookForTest;
    // MG-2784 test only: a read-only open of a write-ahead file fails as some platform engines do when the journal
    // helper files are missing ("unable to open database file"), so the read-only fallback can be proven where the
    // engine does not fail. Read-only opens only; a writable open ignores it.
    bool simulateMissingSidecarFailureForTest = false;
    // MG-2784 test only: a read-only open's first attempt fails with this code (for example ws.store.permission, as
    // Apple's SQLite reports a write-ahead file without its helper files), whether or not the helper files exist.
    std::string simulatedReadOnlyOpenFailureForTest;
    // MG-2784 test only: called after a read-only open failed and before the helper files are checked again (a test
    // may start a writer here), and called when the unchangeable retry is about to run.
    std::function<void()> beforeReadOnlyFallbackCheckForTest;
    std::function<void()> readOnlyFallbackStartsForTest;
    std::function<void()> readOnlyFallbackReadDoneForTest;  // MG-2784: after the unchangeable read, before its re-checks
    // MG-4167 test only, the planted fault: read the song file's header with a plain file handle before the read-only
    // open, as before MG-4167 (on Linux this drops the process's record locks on the song).
    bool headerReadFirstForTest = false;
    // MG-4167 test only: called by closeCompacted() at the helper-file removal, while it holds the exclusive lock.
    std::function<void()> closeCompactionRemovalForTest;
    // MG-4049: a read-only open made only to check the file's integrity before the real open. A file that still needs a
    // schema upgrade, or holds no tables yet, is opened without the schema gate (schemaPending() is then true) and is
    // neither upgraded nor changed; such a store is for fileProblems() only. Requires readOnly.
    bool integrityCheckOnly = false;
    // MG-2278 (FR-002, lost work): a read-only open that must leave the song folder as it is. When no writer is active (neither
    // journal helper file exists and this process has the song not open), the song is opened as unchangeable at once, the
    // MG-2784 way (no locks, no helper files, the same checks before and after), since a plain read-only open of a write-ahead
    // song creates both helper files and leaves them. Requires readOnly.
    bool leaveFolderAsItIs = false;
    // MG-4961: a writable open checks a song of an older format in full (olderFormat()) before the safety copy and the
    // first upgrade step, and refuses a damaged one unchanged (ws.health.corrupt). The check runs on a read-only
    // connection of its own, so a refusal leaves the journal of a killed program (-wal) as it is too; the caller holds
    // the project lock. Off for temporary copies, and for the studio's own open, which made this check before.
    bool checkBeforeUpgrade = false;
    // MG-4961: false only for a temporary copy that is deleted afterwards. Its upgrade makes no safety copy, which a
    // destroyed page or a broken link would make fail although the wanted version can be read.
    bool safetyCopy = true;
    // MG-4909 test only: called by olderFormat() after its first read (a test upgrades the song here).
    std::function<void()> duringOlderCheckForTest;
};

// MG-4167: true while a connection of this process (any SqliteWorkspaceStore that is not closed, except an
// unchangeable read-only fallback) has the song file at `path` open; false for a missing file. Nothing may open such a
// file with plain file functions: on Linux closing that handle drops the process's locks on the song.
bool songOpenInThisProcess(const std::string& path);

// MG-2784 (extends MG-344): the explicit close compaction. Contract:
// specs/2784-mg-2784-extends-mg-344-checkpoint-compaction/contracts/close-compaction.md.
enum class CloseCompactionOutcome { Done, Deferred, NotApplicable };
std::string_view closeCompactionOutcomeName(CloseCompactionOutcome o);  // done | deferred | not_applicable
struct CloseCompaction {
    CloseCompactionOutcome outcome = CloseCompactionOutcome::NotApplicable;
    bool sidecarsRemoved = false;       // done: neither journal helper file exists after the close
    std::int64_t journalBytesBefore = 0;  // size of the write-ahead journal before the close (0 when none)
    std::string message;                // one plain sentence for the person, no path
};

// MG-352: the safety copy published by an open that migrated the database.
struct MigrationBackupInfo {
    std::string directory;  // UTF-8 path of the published folder
    MigrationBackupManifest manifest;
};

// MG-337/MG-338 test-only statement hook: called for each statement executed inside a write transaction (BEGIN
// IMMEDIATE excluded; the final COMMIT included; ROLLBACK never), once before it runs (phase Before: a returned error
// is reported instead of executing it) and once after it ran successfully (phase After: a returned error is reported
// although the statement's effect is already in the transaction). `index` counts from 1 per write transaction and is
// the same for both calls of one statement. nullopt lets the statement proceed.
enum class StatementPhase { Before, After };  // MG-338: After = the statement ran; an error is still reported
struct StatementInfo {
    int index = 0;
    std::string sql;
    StatementPhase phase = StatementPhase::Before;
};
using StatementHook = std::function<std::optional<Error>(const StatementInfo&)>;

struct SqliteDiagnostics {
    std::string sqliteVersion;  // effective engine version, e.g. "3.53.0"
    std::string journalMode;    // "wal"
    int synchronous = 0;        // 2 = FULL
    bool foreignKeys = false;
    std::int32_t applicationId = 0;
    int userVersion = 0;
    bool secureDelete = false;  // MG-491: deleted content is zeroed in the file
    // MG-2784: the store was opened read-only through the fallback that needs no journal helper files.
    bool readOnlyFallback = false;
    std::string fallbackNotice;  // one plain sentence, no path; empty without the fallback
};

class SqliteWorkspaceStore final : public WorkspaceStore {
public:
    // `path` is the UTF-8 path of the database file. Errors: ws.store.open, ws.store.engine, ws.store.pragma,
    // ws.store.not_workspace, ws.schema.newer, ws.schema.pin, and mapped engine errors (ws.store.*).
    // MG-352: a newer schema is refused (both modes) before anything is changed; an older one is refused read-only
    // (ws.store.read_only) and, writable, first gets a verified pre-migration safety copy (ws.migration.backup when it
    // cannot be written: the file is unchanged), then all pending migrations run in one transaction.
    static Result<std::unique_ptr<SqliteWorkspaceStore>> open(const std::string& path, SqliteOptions options = {});
    // MG-4856: true when the file at `path` is a database without a song: no tables, or no song record in them (a creation
    // that never finished). Reads the file unchangeably: no lock, no helper file, no write; journal helper files beside
    // it are ignored, so the caller must know that they hold nothing. Errors: as open().
    static Result<bool> holdsNoSong(const std::string& path);
    Result<bool> withoutSong() const;  // the same question to this open store
    ~SqliteWorkspaceStore() override;
    SqliteWorkspaceStore(const SqliteWorkspaceStore&) = delete;
    SqliteWorkspaceStore& operator=(const SqliteWorkspaceStore&) = delete;

    Result<std::unique_ptr<StoreReader>> read() override;
    Result<std::unique_ptr<StoreTransaction>> write() override;
    bool readOnly() const override;
    ReadingOpener readingOpener() const override;  // a read-only connection of its own

    Result<SqliteDiagnostics> diagnostics();
    // MG-344: journal status (wal file size, journal_size_limit = 64 MiB set at writable opens, auto-fold pages) and a
    // PASSIVE or TRUNCATE fold outside any transaction (ws.store.busy while one is open on this connection).
    Result<JournalStatus> journalStatus() override;
    Result<JournalCheckpointResult> checkpointJournal(JournalCheckpointMode mode) override;
    // MG-337: the durability report computed at open from the read-back settings (class durable, fallback or
    // read_only; refused opens never return a store). A writable open also ensured the latest durability.verified event
    // records it (appended when the modes changed or none existed).
    const DurabilityReport& durability() const;
    // MG-352: the safety copy this open published before migrating (nullopt when nothing was migrated).
    const std::optional<MigrationBackupInfo>& migrationBackup() const;
    // Test only (see StatementHook). Pass an empty function to remove.
    void setStatementHookForTest(StatementHook hook);
    // Test only (MG-5402): called after each attempt to take the write lock with how long it was allowed to wait and whether
    // the write began. Pass an empty function to remove.
    void watchWritesForTest(std::function<void(int allowedMs, bool began)> watch);
    // integrity_check, foreign_key_check and a re-hash of every blob; empty when all are clean.
    // Damage that stops a check makes it an error, also when the checks before it found something: backup, restore and
    // the check before a write refuse then. To tell the person what is damaged, use songProblems().
    Result<std::vector<std::string>> integrityProblems() override;
    // MG-5015: the same checks for a song of this program's format, but every damage is named: a check that damage stops is
    // a finding, beside those made before it. Error only when the song could not be read now (busy, I/O, permission).
    Result<std::vector<std::string>> songProblems();
    // MG-4049: true when this integrity-check-only open found a file that still needs its schema upgrade, or holds no
    // tables yet; integrityProblems() then reads tables the file may not have, and fileProblems() is the check to run.
    bool schemaPending() const;
    // MG-4049: the checks that need no particular schema: integrity_check, foreign_key_check and, when the file has a
    // blobs table of hash, kind and data, a re-hash of every blob. Empty when all are clean. A check that damage stops
    // is a finding of its own, beside those made before it (MG-4909).
    Result<std::vector<std::string>> fileProblems();
    // MG-4909: for an integrity-check-only open that found an older format (schemaPending() is true): the format, and
    // what is damaged. Checks what needs no upgrade, in one read transaction: fileProblems(), the record checks whose
    // columns the file has, the one song record and the recorded upgrade steps. The history and the log of AI exchanges
    // are not checked. Changes nothing.
    // Errors: ws.store.invalid when the file is not (or no longer) of an older format; ws.store.busy, ws.store.io,
    // ws.store.permission when it could not be read: that says nothing about damage.
    struct OlderFormat {
        int schema = 0;
        std::vector<std::string> problems;  // empty: no damage found
    };
    Result<OlderFormat> olderFormat();
    // MG-4946: what a song library shows of a song of an older format, read without the upgrade. The same kind of open and
    // the same errors as olderFormat(); a song record that cannot be read is an error.
    struct OlderSong {
        WorkspaceId id;
        std::string title;
        std::uint64_t headSequence = 0;
        std::size_t versions = 0, branches = 0;  // every stored version and branch
        UtcTime lastCommit;                      // 0: no version
    };
    Result<OlderSong> olderSong();
    // MG-347: VACUUM INTO the new file `path` (one consistent snapshot of the committed state, write-ahead journal
    // included; the live file is never copied), then on a separate connection to the copy only: delete the rows of
    // `scrubTables` (names from workspaceExportExclusions() only), switch the copy to the rollback journal and compact
    // it. Errors: ws.store.busy (a transaction is open on this store), ws.backup.exists (path exists), ws.store.invalid
    // (a table outside the export exclusions), mapped engine errors (disk full, permission, io).
    Status snapshotInto(const std::string& path, const std::vector<std::string>& scrubTables) override;
    // MG-350 test only: the engine's maximum page count for this connection (0 = the current page count, so the file
    // cannot grow and the engine itself reports "database or disk is full"). Outside transactions.
    Status limitPagesForTest(std::int64_t maxPages);
    // MG-2784: explicit close. When this is the only connection, the write-ahead journal is folded into the song file
    // and the song leaves write-ahead logging (the engine then removes both journal helper files; the next writable
    // open turns write-ahead logging on again). With another connection open nothing is changed (deferred). Never
    // deletes or rewrites rows and never runs by itself; the caller shows `message` to the person. The connection is
    // closed after every non-error return: later calls fail with ws.store.closed. Errors: ws.store.busy (an open
    // transaction; nothing changed), ws.store.thread, ws.store.closed.
    Result<CloseCompaction> closeCompacted();

    struct Impl;

private:
    explicit SqliteWorkspaceStore(std::unique_ptr<Impl> impl);
    static Result<std::unique_ptr<SqliteWorkspaceStore>> openImpl(const std::string& path, SqliteOptions options,
                                                                  bool immutable, bool simulateFailure);
    // MG-4961/MG-4947: true when the song may be opened for writing, false when only a writable open can tell.
    static Result<bool> lookBeforeUpgrade(const std::string& path, const SqliteOptions& options);
    Result<OlderFormat> olderFormatInTransaction();  // the check itself; olderFormat() opens and ends the transaction
    std::unique_ptr<Impl> impl_;
};

// MG-347: opener for backup verification and restore (SqliteWorkspaceStore::open with readOnly as given, default
// options otherwise).
StoreOpener sqliteStoreOpener();

// MG-4909: true for the error of a song file that is busy or cannot be read now. It may be healthy: never call it damaged.
bool songCouldNotBeRead(const std::string& code);

// Splits migration DDL into single statements (comments removed, quotes respected); exposed for tests.
std::vector<std::string> splitSqlStatements(const std::string& sql);

}  // namespace mg::ws
