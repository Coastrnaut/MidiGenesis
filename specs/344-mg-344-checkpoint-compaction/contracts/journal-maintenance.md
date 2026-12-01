# Contract: journal maintenance (MG-344)

## Store port additions (include/midigenesis/workspace/store.h, WorkspaceStore)

```cpp
enum class JournalCheckpointMode { Passive, Truncate };
struct JournalStatus { bool supported = false; std::string journalMode; std::int64_t walBytes = 0;
                       std::int64_t journalSizeLimit = -1; int autoCheckpointPages = 0; };
struct JournalCheckpointResult { bool supported = false; JournalCheckpointMode mode = JournalCheckpointMode::Passive;
                                 bool busy = false; int logFrames = -1; int foldedFrames = -1;
                                 std::int64_t walBytesBefore = 0, walBytesAfter = 0; };
virtual Result<JournalStatus> journalStatus();                                   // default: supported = false
virtual Result<JournalCheckpointResult> checkpointJournal(JournalCheckpointMode); // default: supported = false
```
SQLite: errors ws.store.busy (transaction open on this connection), mapped engine errors; never inside a transaction.

## Policy and worker (include/midigenesis/workspace/journal_maintenance.h)

```cpp
inline constexpr std::int64_t kDefaultPassiveAtBytes = 4 MiB, kDefaultTruncateAtBytes = 64 MiB,
                              kDefaultWarnAtBytes = 256 MiB, kDefaultMaintenanceIntervalMs = 30000,
                              kJournalSizeLimitBytes = 64 MiB;
struct JournalPolicy { passiveAtBytes; truncateAtBytes; warnAtBytes; minIntervalMs; };
Status validateJournalPolicy(const JournalPolicy&);   // ws.journal_policy.options
enum class MaintenanceAction { None, Passive, Truncate };
MaintenanceAction decideMaintenance(const JournalPolicy&, const JournalStatus&, std::optional<std::int64_t> lastRunMs, std::int64_t nowMs);
struct MaintenanceReport { JournalStatus before; MaintenanceAction action; std::optional<JournalCheckpointResult> result;
                           bool deferred; bool journalLarge; std::int64_t walBytesAfter; };
class JournalMaintainer {
    static Result<std::unique_ptr<JournalMaintainer>> start(StoreFactory, JournalPolicy = {});
    std::shared_future<Result<MaintenanceReport>> run(std::int64_t nowMs);  // returns at once; one queued request
    std::optional<MaintenanceReport> lastReport() const;
    void stop();
};
```
`run()` after stop: ws.queue.stopped. The maintainer never holds a SaveTracker.

## Studio

`StudioDocument` (attached, writable): maintainer on a second SqliteWorkspaceStore (busy timeout 50 ms) opened on the
maintainer thread; `requestJournalMaintenance()` (returns at once), `journalReport()`; MainWindow requests every 30 s and
shows "The workspace journal is large ..." when journalLarge.
