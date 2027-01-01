// Backup scheduling (MG-348). See include/midigenesis/workspace/backup_schedule.h and
// specs/348-mg-348-backup-scheduling/contracts/backup-schedule.md.
#include "midigenesis/workspace/backup_schedule.h"

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/disk_fault.h"

namespace mg::ws {

namespace fs = std::filesystem;

namespace {

constexpr std::int64_t kHourMs = 3600LL * 1000LL;

// Floor division for interval numbers (creation times before 1970 stay well defined).
std::int64_t floorDiv(std::int64_t a, std::int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0)) ? 1 : 0); }

bool isScheduled(const BackupListing& l) { return l.manifest && l.manifest->reason == BackupReason::Scheduled; }

// MG-4084: a date ahead of the clock was written while the clock was wrong, so it counts as older than any other date.
bool isAhead(UtcTime t, UtcTime now) { return t.ms > now.ms; }
bool isNewer(UtcTime a, UtcTime b, UtcTime now) {
    if (isAhead(a, now) != isAhead(b, now)) return isAhead(b, now);
    return a.ms > b.ms;
}

std::uint64_t folderSize(const fs::path& dir) {
    std::uint64_t n = 0;
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec)) {
        std::error_code ec2;
        if (e.is_regular_file(ec2)) n += e.file_size(ec2);
    }
    return n;
}

// Short UTC text for status sentences: 2026-12-01 12:34 UTC.
std::string shortTime(UtcTime t) {
    const std::string s = formatUtc(t);  // 2026-12-01T12:34:56.789Z
    return s.substr(0, 10) + " " + s.substr(11, 5) + " UTC";
}

std::string megabytes(std::uint64_t b) { return std::to_string((b + (1u << 19)) >> 20) + " MB"; }

// MG-4084: the creation time in a backup folder name (yyyymmddThhmmssmmmZ-xxxxxxxx, backupFolderName), if it is one.
std::optional<UtcTime> timeFromFolderName(const std::string& name) {
    if (name.size() != 28 || name[8] != 'T' || name[18] != 'Z' || name[19] != '-') return std::nullopt;
    for (std::size_t i : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 16u, 17u})
        if (name[i] < '0' || name[i] > '9') return std::nullopt;
    const std::string iso = name.substr(0, 4) + "-" + name.substr(4, 2) + "-" + name.substr(6, 2) + "T" + name.substr(9, 2) +
                            ":" + name.substr(11, 2) + ":" + name.substr(13, 2) + "." + name.substr(15, 3) + "Z";
    auto t = parseUtc(iso);
    if (!t.ok()) return std::nullopt;
    return t.value();
}

}  // namespace

Status validateBackupPolicy(const BackupPolicy& p) {
    if (p.intervalHours < kMinBackupIntervalHours || p.intervalHours > kMaxBackupIntervalHours)
        return Status::fail("ws.backup.policy", "the backup interval must be 1..168 hours");
    if (p.keepScheduled < kMinBackupKeep || p.keepScheduled > kMaxBackupKeep)
        return Status::fail("ws.backup.policy", "the number of kept scheduled backups must be 1..365");
    if (p.quotaBytes < kMinBackupQuotaBytes || p.quotaBytes > kMaxBackupQuotaBytes)
        return Status::fail("ws.backup.policy", "the backup space limit must be 16 MiB..1 TiB");
    if (p.root.empty()) return Status::fail("ws.backup.policy", "no backup folder was chosen");
    // MG-2180: retention tiers.
    if (p.tiers.size() > kMaxBackupTiers) return Status::fail("ws.backup.policy", "at most 8 backup retention tiers");
    int lastWindow = 0;
    for (const auto& t : p.tiers) {
        if (t.windowHours < 1 || t.windowHours > kMaxBackupTierWindowHours)
            return Status::fail("ws.backup.policy", "a retention tier must reach back 1..87600 hours");
        if (t.windowHours <= lastWindow)
            return Status::fail("ws.backup.policy", "retention tiers must reach further back one after another");
        if (t.spacingHours < 1 || t.spacingHours > t.windowHours)
            return Status::fail("ws.backup.policy", "a retention tier's spacing must be 1 hour up to its window");
        lastWindow = t.windowHours;
    }
    return okStatus();
}

RotationPlan planRotation(const RotationInput& in) {
    RotationPlan plan;
    const auto bytesOf = [&](const BackupListing& l) {
        auto it = in.folderBytes.find(l.directory);
        return it == in.folderBytes.end() ? std::uint64_t{0} : it->second;
    };
    // Scheduled backups with readable manifests, newest first; dates ahead of the clock last, so that the backup just made
    // is never the one that goes for them (it would be made and removed again at every check).
    std::vector<const BackupListing*> scheduled;
    for (const auto& l : in.backups)
        if (isScheduled(l)) scheduled.push_back(&l);
    std::sort(scheduled.begin(), scheduled.end(), [&](const BackupListing* a, const BackupListing* b) {
        if (a->manifest->createdAt.ms != b->manifest->createdAt.ms) return isNewer(a->manifest->createdAt, b->manifest->createdAt, in.now);
        return a->directory > b->directory;
    });
    std::set<std::string> removed;
    std::set<std::string> counted;  // keptUnique counted once per backup
    // A backup may go only when every version it holds is in the live song or in a backup that stays.
    const auto removable = [&](const BackupListing& c) {
        for (const auto& rev : c.manifest->snapshot.revisions) {
            if (in.liveRevisions.count(rev)) continue;
            bool elsewhere = false;
            for (const auto& o : in.backups) {
                if (&o == &c || removed.count(o.directory) || !o.manifest) continue;
                const auto& rs = o.manifest->snapshot.revisions;
                if (std::find(rs.begin(), rs.end(), rev) != rs.end()) {
                    elsewhere = true;
                    break;
                }
            }
            if (!elsewhere) return false;
        }
        return true;
    };
    const auto tryRemove = [&](const BackupListing& c) {
        if (removed.count(c.directory)) return true;
        if (removable(c)) {
            removed.insert(c.directory);
            plan.remove.push_back(c.directory);
            return true;
        }
        if (counted.insert(c.directory).second) ++plan.keptUnique;
        return false;
    };
    if (in.policy.deleteNothing) {
        for (const auto& l : in.backups) plan.bytesAfter += bytesOf(l);
        plan.overQuota = plan.bytesAfter > in.policy.quotaBytes;
        return plan;
    }
    if (in.policy.tiers.empty()) {
        const std::size_t keep = static_cast<std::size_t>(std::max(1, in.policy.keepScheduled));
        // 1. Beyond the keep count, oldest first.
        for (std::size_t i = scheduled.size(); i > keep; --i) (void)tryRemove(*scheduled[i - 1]);
    } else {
        // 1'. MG-2180 tier thinning: the newest scheduled backup always stays; then, newest first, the first backup of
        // each (tier, spacing interval) stays and the rest (and everything past the last window) are candidates,
        // tried oldest first through the same uniqueness guard.
        std::vector<const BackupListing*> candidates;
        std::set<std::pair<std::size_t, std::int64_t>> filled;
        for (std::size_t i = 0; i < scheduled.size(); ++i) {
            const std::int64_t created = scheduled[i]->manifest->createdAt.ms;
            const std::int64_t age = std::max<std::int64_t>(0, in.now.ms - created);
            std::size_t tier = in.policy.tiers.size();
            for (std::size_t t = 0; t < in.policy.tiers.size(); ++t)
                if (age < static_cast<std::int64_t>(in.policy.tiers[t].windowHours) * kHourMs) {
                    tier = t;
                    break;
                }
            if (i == 0) {  // newest: always kept, and it fills its bucket
                if (tier < in.policy.tiers.size()) {
                    const std::int64_t spacing = static_cast<std::int64_t>(in.policy.tiers[tier].spacingHours) * kHourMs;
                    filled.insert({tier, floorDiv(created, spacing)});
                }
                continue;
            }
            if (tier == in.policy.tiers.size()) {
                candidates.push_back(scheduled[i]);
                continue;
            }
            const std::int64_t spacing = static_cast<std::int64_t>(in.policy.tiers[tier].spacingHours) * kHourMs;
            if (!filled.insert({tier, floorDiv(created, spacing)}).second) candidates.push_back(scheduled[i]);
        }
        for (auto it = candidates.rbegin(); it != candidates.rend(); ++it) (void)tryRemove(**it);
    }
    // 2. Over the quota: oldest staying scheduled backups first, never the newest one. MG-4084: only readable backups'
    // bytes count here; an unreadable folder's bytes never make a readable backup go.
    std::uint64_t total = 0;
    for (const auto& l : in.backups)
        if (l.manifest && !removed.count(l.directory)) total += bytesOf(l);
    for (std::size_t i = scheduled.size(); i > 1 && total > in.policy.quotaBytes; --i) {
        const BackupListing& c = *scheduled[i - 1];
        if (removed.count(c.directory)) continue;
        if (tryRemove(c)) total -= std::min(total, bytesOf(c));
    }
    plan.bytesAfter = total;
    plan.overQuota = total > in.policy.quotaBytes;
    return plan;
}

std::string describeBackupStatus(const BackupStatus& s, UtcTime now) {
    (void)now;
    std::string out;
    if (s.lastFailure) {
        out += "The last backup failed" + (s.lastFailureAt ? " at " + shortTime(*s.lastFailureAt) : std::string()) + ": " +
               s.lastFailure->message + " (" + s.lastFailure->code + "). ";
        // MG-350: store-level causes in plain words with what to do.
        if (s.lastFailure->code.rfind("ws.store.", 0) == 0) {
            const DiskFault f = classifyStoreFailure(*s.lastFailure);
            if (f.kind != DiskFaultKind::Other) out += f.action + " ";
        }
    }
    if (s.lastSuccessAt)
        out += "Last backup " + shortTime(*s.lastSuccessAt) + (s.lastHistoryLeftOut ? std::string(" (") + kHistoryLeftOutNote + ")" : std::string()) + ". ";
    else out += "No backup yet. ";
    out += std::to_string(s.backups) + " backup(s), " + megabytes(s.bytesUsed) + " of " + megabytes(s.quotaBytes) + ". ";
    if (s.invalid)
        out += std::to_string(s.invalid) + " unreadable backup folder(s) (" + megabytes(s.invalidBytes) + ") are kept untouched. ";
    if (s.nextDue) out += "Next scheduled backup " + shortTime(*s.nextDue) + ".";
    else out += "Scheduled backups are off.";
    if (s.deletesNothing) out += " The backup settings cannot be read, so no backup is deleted.";
    else if (s.overQuota)
        out += " Over the space limit: the remaining backups hold versions found nowhere else or are named, so nothing more was deleted.";
    return out;
}

BackupScheduler::BackupScheduler(WorkspaceStore& live, StoreOpener open, BackupPolicy policy)
    : live_(&live), open_(std::move(open)), policy_(std::move(policy)) {
    status_.quotaBytes = policy_.quotaBytes;
    status_.deletesNothing = policy_.deleteNothing;
}

Result<BackupScheduler> BackupScheduler::create(WorkspaceStore& live, StoreOpener open, BackupPolicy policy) {
    if (auto s = validateBackupPolicy(policy); !s.ok()) return s.error();
    if (!open) return Result<BackupScheduler>::fail("ws.backup.policy", "no store opener");
    return BackupScheduler(live, std::move(open), std::move(policy));
}

Status BackupScheduler::setPolicy(BackupPolicy policy) {
    if (auto s = validateBackupPolicy(policy); !s.ok()) return s;
    policy_ = std::move(policy);
    status_.quotaBytes = policy_.quotaBytes;
    status_.deletesNothing = policy_.deleteNothing;
    return okStatus();
}

void BackupScheduler::recordFailure(const Error& e, UtcTime now) {
    status_.lastFailure = e;
    status_.lastFailureAt = now;
}

Status BackupScheduler::refresh(UtcTime now) {
    auto list = listBackups(policy_.root);
    if (!list.ok()) return list.error();
    status_.backups = 0;
    status_.invalid = 0;
    status_.bytesUsed = 0;
    status_.invalidBytes = 0;
    newestScheduled_.reset();
    std::optional<UtcTime> newestAny;
    std::string newestAnyId;
    std::optional<UtcTime> newestUnreadable;  // MG-4084: from the folder name
    for (const auto& l : list.value()) {
        ++status_.backups;
        const std::uint64_t bytes = folderSize(pathFromUtf8(l.directory));
        status_.bytesUsed += bytes;
        if (!l.manifest) {
            ++status_.invalid;
            status_.invalidBytes += bytes;
            if (auto t = timeFromFolderName(pathToUtf8(pathFromUtf8(l.directory).filename())); t && !isAhead(*t, now) && (!newestUnreadable || t->ms > newestUnreadable->ms))
                newestUnreadable = t;
            continue;
        }
        if (!newestAny || isNewer(l.manifest->createdAt, *newestAny, now)) {
            newestAny = l.manifest->createdAt;
            newestAnyId = l.manifest->backupId;
        }
        if (l.manifest->reason == BackupReason::Scheduled && !isAhead(l.manifest->createdAt, now) &&
            (!newestScheduled_ || l.manifest->createdAt.ms > newestScheduled_->ms))
            newestScheduled_ = l.manifest->createdAt;
    }
    if (!status_.lastSuccessAt && newestAny) {
        status_.lastSuccessAt = newestAny;
        status_.lastSuccessId = newestAnyId;
    }
    status_.quotaBytes = policy_.quotaBytes;
    status_.overQuota = status_.bytesUsed > policy_.quotaBytes;
    if (!policy_.enabled) status_.nextDue.reset();
    else {
        UtcTime due = newestScheduled_ ? UtcTime{newestScheduled_->ms + policy_.intervalHours * kHourMs} : now;
        // MG-4084: a failed attempt, or an unreadable folder newer than the newest readable scheduled backup, holds the
        // next attempt for kBackupRetryHours (not the next 60-second check). A wait longer than that: the clock was set back.
        if (retryNotBefore_ && retryNotBefore_->ms > now.ms + kBackupRetryHours * kHourMs) retryNotBefore_.reset();
        if (retryNotBefore_ && retryNotBefore_->ms > due.ms) due = *retryNotBefore_;
        if (newestUnreadable && (!newestScheduled_ || newestUnreadable->ms > newestScheduled_->ms)) {
            const UtcTime held{newestUnreadable->ms + kBackupRetryHours * kHourMs};
            if (held.ms > due.ms) due = held;
        }
        status_.nextDue = due;
    }
    return okStatus();
}

Status BackupScheduler::rotate(UtcTime now) {
    auto list = listBackups(policy_.root);
    if (!list.ok()) return list.error();
    RotationInput in;
    in.policy = policy_;
    in.now = now;  // MG-2180: tier ages from this tick
    for (const auto& l : list.value()) in.folderBytes[l.directory] = folderSize(pathFromUtf8(l.directory));
    in.backups = std::move(list).take();
    {
        auto rd = live_->read();
        if (!rd.ok()) return rd.error();
        auto inv = rd.value()->inventory();
        if (!inv.ok()) return inv.error();
        for (const auto& r : inv->revisions) in.liveRevisions.insert(r.str());
    }
    const RotationPlan plan = planRotation(in);
    status_.prunedLastRun.clear();
    status_.keptUnique = plan.keptUnique;
    fs::path root = pathFromUtf8(policy_.root).lexically_normal();
    if (!root.has_filename()) root = root.parent_path();
    {  // leftovers of earlier removals (already hidden, never listed)
        std::error_code lec;
        for (const auto& e : fs::directory_iterator(root, lec)) {
            const std::string n = pathToUtf8(e.path().filename());
            std::error_code rec;
            if (n.rfind(".removing-", 0) == 0) fs::remove_all(e.path(), rec);
        }
    }
    for (const auto& dir : plan.remove) {
        const fs::path p = pathFromUtf8(dir).lexically_normal();
        const std::string name = pathToUtf8(p.filename());
        std::error_code ec;
        // Only a published backup folder directly under the policy root.
        if (p.parent_path() != root || name.empty() || name.front() == '.' || !fs::is_directory(p, ec))
            return Status::fail("ws.backup.prune", "a backup folder outside the backup location was not removed");
        // Hide it first with one rename (fails as a whole while a file inside is in use), then delete the hidden copy:
        // a half-deleted backup is never left looking like a backup with a missing manifest.
        const fs::path hidden = root / pathFromUtf8(".removing-" + name);
        if (!platform::renameFolder(p, hidden).ok())  // MG-4859
            return Status::fail("ws.backup.prune", "an old backup could not be removed (a file in it is in use); it is kept and listed again");
        fs::remove_all(hidden, ec);  // leftovers are hidden and retried at the next rotation
        status_.prunedLastRun.push_back(name);
    }
    return refresh(now);
}

Result<std::optional<BackupInfo>> BackupScheduler::tick(UtcTime now) {
    using R = Result<std::optional<BackupInfo>>;
    if (!policy_.enabled) {
        status_.nextDue.reset();
        return std::optional<BackupInfo>{};
    }
    if (auto s = refresh(now); !s.ok()) {
        recordFailure(s.error(), now);
        return s.error();
    }
    if (status_.nextDue && now.ms < status_.nextDue->ms) return std::optional<BackupInfo>{};
    BackupRequest req;
    req.root = policy_.root;
    req.reason = BackupReason::Scheduled;
    req.now = now;
    auto info = createBackup(*live_, req, open_);
    if (!info.ok()) {
        recordFailure(info.error(), now);
        retryNotBefore_ = UtcTime{now.ms + kBackupRetryHours * kHourMs};  // MG-4084
        if (!status_.nextDue || status_.nextDue->ms < retryNotBefore_->ms) status_.nextDue = retryNotBefore_;
        return info.error();
    }
    status_.lastFailure.reset();
    status_.lastFailureAt.reset();
    status_.lastSuccessAt = now;
    status_.lastSuccessId = info->manifest.backupId;
    status_.lastHistoryLeftOut = info->historyLeftOut;
    retryNotBefore_.reset();
    if (auto s = rotate(now); !s.ok()) {
        recordFailure(s.error(), now);
        return R(std::optional<BackupInfo>(std::move(info).take()));  // the backup itself exists
    }
    return R(std::optional<BackupInfo>(std::move(info).take()));
}

Result<BackupInfo> BackupScheduler::backupNow(UtcTime now, BackupReason reason, std::string label) {
    using R = Result<BackupInfo>;
    if (reason == BackupReason::Scheduled) return R::fail("ws.backup.reason", "scheduled backups are created by the schedule");
    if (reason == BackupReason::Named && label.empty()) return R::fail("ws.backup.label", "a named backup needs a name");
    BackupRequest req;
    req.root = policy_.root;
    req.reason = reason;
    req.label = std::move(label);
    req.now = now;
    auto info = createBackup(*live_, req, open_);
    if (!info.ok()) {
        recordFailure(info.error(), now);
        return info.error();
    }
    status_.lastFailure.reset();
    status_.lastFailureAt.reset();
    status_.lastSuccessAt = now;
    status_.lastSuccessId = info->manifest.backupId;
    status_.lastHistoryLeftOut = info->historyLeftOut;
    retryNotBefore_.reset();
    if (auto s = rotate(now); !s.ok()) recordFailure(s.error(), now);
    return info;
}

}  // namespace mg::ws
