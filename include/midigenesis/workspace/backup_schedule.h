#pragma once
// Backup scheduling (MG-348). Contract: specs/348-mg-348-backup-scheduling/contracts/backup-schedule.md; decision:
// autocreator.md section 5 item 5 ("User-selected rotating backups plus named versions; no silent deletion of unique
// history") and item 4 ("Save failures are sticky and actionable").
// BackupScheduler creates one scheduled MG-347 backup when the interval has passed since the newest scheduled backup,
// manual and named backups on request, and rotates scheduled backups afterwards: beyond the keep count or over the
// quota, oldest first, and only when every version id of the backup is present in the live song or in a backup that
// stays. Manual, named and unreadable backups are never removed; MG-4084: the quota rule counts readable backups' bytes
// only, and a failed or unreadable scheduled backup holds the next attempt for kBackupRetryHours. The status keeps the last success, a sticky last
// failure (until a later success), the next due time, counts, bytes, quota and what the last rotation did. The scheduler
// has no timer and no thread: the host calls tick(now). It never writes the live song. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/backup.h"

namespace mg::ws {

inline constexpr int kMinBackupIntervalHours = 1, kMaxBackupIntervalHours = 168;
inline constexpr int kMinBackupKeep = 1, kMaxBackupKeep = 365;
inline constexpr std::uint64_t kMinBackupQuotaBytes = 16ull << 20, kMaxBackupQuotaBytes = 1ull << 40;
inline constexpr std::uint64_t kDefaultBackupQuotaBytes = 1ull << 30;
// MG-4084: after a failed scheduled backup, or an unreadable folder named with time T, the next scheduled attempt is
// this many hours later at the earliest (the window checks every 60 seconds).
inline constexpr int kBackupRetryHours = 1;

// MG-2180 (specs/2180-mg-2180-song-workspace-system-create-part-3/contracts/tiered-thinning.md): optional retention
// tiers. A scheduled backup belongs to the first tier whose window (hours back from the planning time) covers its age;
// inside a tier at most one backup per spacing interval (whole intervals from the Unix epoch, UTC) stays, the newest.
// Scheduled backups older than the last window are thinning candidates. Candidates go through the same guard as the
// keep count: a backup holding a version id found nowhere else stays. With tiers set, they replace the keep count; the
// quota rule still runs afterwards. No tiers = the MG-348 plan unchanged.
inline constexpr std::size_t kMaxBackupTiers = 8;
inline constexpr int kMaxBackupTierWindowHours = 87600;  // 10 years
struct BackupTier {
    int windowHours = 0;
    int spacingHours = 0;
    bool operator==(const BackupTier&) const = default;
};

struct BackupPolicy {
    bool enabled = true;
    int intervalHours = 24;
    int keepScheduled = 7;
    std::uint64_t quotaBytes = kDefaultBackupQuotaBytes;
    std::string root;  // UTF-8 folder; the studio's default is <workspace>/backups
    std::vector<BackupTier> tiers;  // MG-2180; empty = keep-count rule
    bool deleteNothing = false;     // MG-4379: the person's settings cannot be read, so every backup stays
};
Status validateBackupPolicy(const BackupPolicy& p);  // ws.backup.policy

struct RotationInput {
    std::vector<BackupListing> backups;                // listBackups(root)
    std::map<std::string, std::uint64_t> folderBytes;  // by directory
    std::set<std::string> liveRevisions;               // version ids of the live song
    BackupPolicy policy;
    UtcTime now;  // MG-2180: planning time for tier ages (the scheduler's tick time); MG-4084: dates ahead of it count as the oldest
};
struct RotationPlan {
    std::vector<std::string> remove;  // directories, oldest first
    std::size_t keptUnique = 0;       // scheduled backups that would go but hold a version found nowhere else
    std::uint64_t bytesAfter = 0;
    bool overQuota = false;
};
// Pure: decides, never touches files.
RotationPlan planRotation(const RotationInput& in);

struct BackupStatus {
    std::optional<UtcTime> lastSuccessAt;
    std::string lastSuccessId;
    std::optional<UtcTime> lastFailureAt;
    std::optional<Error> lastFailure;  // sticky until a later backup succeeds
    std::optional<UtcTime> nextDue;    // empty when scheduling is off
    std::size_t backups = 0, invalid = 0;
    std::uint64_t bytesUsed = 0, quotaBytes = 0;
    std::uint64_t invalidBytes = 0;   // MG-4084: bytes of the unreadable folders (part of bytesUsed)
    bool lastHistoryLeftOut = false;  // MG-4084: the last successful backup was written without its history description
    bool overQuota = false;
    std::vector<std::string> prunedLastRun;  // backup ids removed by the last rotation
    std::size_t keptUnique = 0;
    bool deletesNothing = false;  // MG-4379
};
// One plain sentence (no paths): failure first, then last success, next due and space.
std::string describeBackupStatus(const BackupStatus& s, UtcTime now);

class BackupScheduler {
public:
    // Errors: ws.backup.policy. The live store must outlive the scheduler; every call runs on the store's thread.
    static Result<BackupScheduler> create(WorkspaceStore& live, StoreOpener open, BackupPolicy policy);
    Status setPolicy(BackupPolicy policy);  // ws.backup.policy
    const BackupPolicy& policy() const { return policy_; }
    // A scheduled backup when enabled and due, then rotation. nullopt when not due or disabled. A failure is returned
    // and kept in the status.
    Result<std::optional<BackupInfo>> tick(UtcTime now);
    // Manual (label optional) or named (label required) backup, then rotation. Scheduled is refused (ws.backup.reason).
    Result<BackupInfo> backupNow(UtcTime now, BackupReason reason, std::string label);
    // Re-reads the backup folder: counts, bytes, next due. Errors: ws.backup.root, ws.backup.io.
    Status refresh(UtcTime now);
    const BackupStatus& status() const { return status_; }

private:
    BackupScheduler(WorkspaceStore& live, StoreOpener open, BackupPolicy policy);
    Status rotate(UtcTime now);
    void recordFailure(const Error& e, UtcTime now);
    WorkspaceStore* live_;
    StoreOpener open_;
    BackupPolicy policy_;
    BackupStatus status_;
    std::optional<UtcTime> newestScheduled_;
    std::optional<UtcTime> retryNotBefore_;  // MG-4084: set by a failed scheduled tick, cleared by a success
};

}  // namespace mg::ws
