#pragma once
// Checkpoint compaction / journal maintenance (MG-344). Contract:
// specs/344-mg-344-checkpoint-compaction/contracts/journal-maintenance.md; decision: autocreator.md section 5 item 5
// ("keep WAL maintenance off UI thread; do not promise hardware-level zero loss").
// - The write-ahead log is moved into the database file by checkpoints only (engine checkpoint, never VACUUM, never a
//   DELETE of history): versions, checkpoints, events, candidates and every other row stay untouched.
// - decideMaintenance() is a pure policy over the measured journal size: nothing below `passiveAtBytes`, a PASSIVE
//   checkpoint (never waits for readers or writers) from there, a TRUNCATE checkpoint (resets the log file to zero
//   bytes, may wait up to the busy timeout) only at or above `truncateAtBytes`, at most once per `minIntervalMs`, and a
//   "journal_large" warning at or above `warnAtBytes` (readers keep it from shrinking).
// - JournalMaintainer runs maintenance on its own thread with its own store connection (StoreFactory), so the studio
//   thread never waits for it; run() returns a future at once. A busy result (readers still use old pages) is reported
//   as deferred, not as a failure; maintenance never touches the SaveTracker, so it can never produce or hide "saved".
// Part of mg_core: no Qt, no network.
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/writer_queue.h"

namespace mg::ws {

inline constexpr std::int64_t kDefaultPassiveAtBytes = 4LL * 1024 * 1024;
inline constexpr std::int64_t kDefaultTruncateAtBytes = 64LL * 1024 * 1024;
inline constexpr std::int64_t kDefaultWarnAtBytes = 256LL * 1024 * 1024;
inline constexpr std::int64_t kDefaultMaintenanceIntervalMs = 30000;
inline constexpr std::int64_t kJournalSizeLimitBytes = 64LL * 1024 * 1024;  // PRAGMA journal_size_limit set at open

struct JournalPolicy {
    std::int64_t passiveAtBytes = kDefaultPassiveAtBytes;
    std::int64_t truncateAtBytes = kDefaultTruncateAtBytes;
    std::int64_t warnAtBytes = kDefaultWarnAtBytes;
    std::int64_t minIntervalMs = kDefaultMaintenanceIntervalMs;
};
// ws.journal_policy.options unless 0 < passive <= truncate <= warn and 1000 <= interval <= 3600000.
Status validateJournalPolicy(const JournalPolicy& p);

std::string_view journalCheckpointModeName(JournalCheckpointMode m);  // passive | truncate

enum class MaintenanceAction { None, Passive, Truncate };
std::string_view maintenanceActionName(MaintenanceAction a);  // none | passive | truncate
MaintenanceAction decideMaintenance(const JournalPolicy& policy, const JournalStatus& status, std::optional<std::int64_t> lastRunMs,
                                    std::int64_t nowMs);

struct MaintenanceReport {
    JournalStatus before;
    MaintenanceAction action = MaintenanceAction::None;
    std::optional<JournalCheckpointResult> result;
    bool deferred = false;       // the checkpoint could not finish because readers or a writer were active
    bool journalLarge = false;   // the log is at or above warnAtBytes after maintenance
    std::int64_t walBytesAfter = 0;
};

class JournalMaintainer {
public:
    // Opens the maintenance connection on its own thread. Errors: ws.journal_policy.options, the factory's error.
    static Result<std::unique_ptr<JournalMaintainer>> start(StoreFactory factory, JournalPolicy policy = {});
    ~JournalMaintainer();
    JournalMaintainer(const JournalMaintainer&) = delete;
    JournalMaintainer& operator=(const JournalMaintainer&) = delete;

    // Measures, decides and (when needed) checkpoints on the maintenance thread. Never blocks the caller. At most one
    // run is queued at a time: a run requested while another is queued returns the queued run's report.
    std::shared_future<Result<MaintenanceReport>> run(std::int64_t nowMs);
    // The last finished report (empty before the first).
    std::optional<MaintenanceReport> lastReport() const;
    void stop();  // idempotent; waits for the running maintenance to finish
    std::thread::id thread() const { return threadId_; }

private:
    JournalMaintainer() = default;
    void loop(StoreFactory factory, std::promise<Status> opened);

    JournalPolicy policy_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::pair<std::int64_t, std::shared_ptr<std::promise<Result<MaintenanceReport>>>>> queue_;
    std::optional<std::shared_future<Result<MaintenanceReport>>> queued_;
    std::optional<std::int64_t> lastRunMs_;
    std::optional<MaintenanceReport> last_;
    bool stopping_ = false;
    std::thread thread_;
    std::thread::id threadId_;
};

}  // namespace mg::ws
