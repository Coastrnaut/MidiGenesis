// Qt-free backup scheduling check (MG-348): links only mg_core and runs in every preset including core-only.
// Simulated clock (no wall-clock waiting) and a scripted snapshot store over a memory workspace (the real engine
// snapshot is MG-347's test_workspace_backup). Covers: policy bounds; planRotation (keep count, quota oldest first,
// backups holding a version found nowhere else kept and counted, named / manual / unreadable never removed, newest
// scheduled never removed) checked against an independent oracle (every removed backup's version ids are in the live
// song or a kept backup); the scheduler over 10 simulated days (one scheduled backup per day, catch-up after a missed
// day, clock going backwards adds one (MG-4084), keep = 3), a named backup surviving every rotation, a manual backup, a named
// backup without a name refused, an injected write failure sticky across ticks until a later success, over-quota
// reported with nothing deleted, and status sentences without paths.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <string>
#ifndef _WIN32
#include <unistd.h>
#endif

#include "midigenesis/workspace/backup_schedule.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
namespace fs = std::filesystem;

constexpr std::int64_t kDay = 24LL * 3600LL * 1000LL;
constexpr std::int64_t kStart = 1764590400000;  // 2025-12-01T12:00:00Z

mg::Composition seed(int offset) {
    mg::Composition c;
    c.title = "Schedule";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

class ScriptedStore final : public WorkspaceStore {
public:
    explicit ScriptedStore(MemoryWorkspaceStore& inner) : inner_(&inner) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return inner_->read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override { return inner_->write(); }
    bool readOnly() const override { return inner_->readOnly(); }
    mg::Status snapshotInto(const std::string& path, const std::vector<std::string>&) override {
        if (failSnapshot) return mg::Status::fail("ws.store.disk_full", "no space left on the backup drive");
        std::ofstream(fs::path(path), std::ios::binary) << "placeholder copy";
        return mg::okStatus();
    }
    mg::Result<std::vector<std::string>> integrityProblems() override { return std::vector<std::string>{}; }
    MemoryWorkspaceStore* inner_;
    bool failSnapshot = false;
};

BackupListing listing(const std::string& dir, BackupReason reason, std::int64_t at, std::vector<std::string> revs) {
    BackupListing l;
    l.directory = dir;
    BackupManifest m;
    m.backupId = dir;
    m.createdAt = UtcTime{at};
    m.reason = reason;
    m.snapshot.revisions = std::move(revs);
    l.manifest = m;
    return l;
}

// Independent oracle: every version of every removed backup is in the live song or in a backup that stays.
bool noVersionLost(const RotationInput& in, const RotationPlan& p) {
    std::set<std::string> available = in.liveRevisions;
    for (const auto& l : in.backups)
        if (l.manifest && std::find(p.remove.begin(), p.remove.end(), l.directory) == p.remove.end())
            for (const auto& r : l.manifest->snapshot.revisions) available.insert(r);
    for (const auto& l : in.backups)
        if (std::find(p.remove.begin(), p.remove.end(), l.directory) != p.remove.end())
            for (const auto& r : l.manifest->snapshot.revisions)
                if (!available.count(r)) return false;
    return true;
}

int checkPolicyAndPlan() {
    BackupPolicy p;
    p.root = "x";
    CHECK(validateBackupPolicy(p).ok());
    for (int h : {0, 169}) {
        BackupPolicy q = p;
        q.intervalHours = h;
        CHECK(!validateBackupPolicy(q).ok() && validateBackupPolicy(q).error().code == "ws.backup.policy");
    }
    BackupPolicy q = p;
    q.keepScheduled = 0;
    CHECK(!validateBackupPolicy(q).ok());
    q = p;
    q.quotaBytes = 1024;
    CHECK(!validateBackupPolicy(q).ok());
    q = p;
    q.root.clear();
    CHECK(!validateBackupPolicy(q).ok());

    // Keep count 2: s1..s5 scheduled (s5 newest), a named and a manual backup, an unreadable folder.
    RotationInput in;
    in.policy = p;
    in.policy.keepScheduled = 2;
    in.liveRevisions = {"r1", "r2", "r3"};
    in.backups = {listing("s1", BackupReason::Scheduled, 1, {"r1", "gone"}),  // holds a version found nowhere else
                  listing("s2", BackupReason::Scheduled, 2, {"r1", "r2"}),
                  listing("s3", BackupReason::Scheduled, 3, {"r1", "r2"}),
                  listing("s4", BackupReason::Scheduled, 4, {"r1", "r2", "r3"}),
                  listing("s5", BackupReason::Scheduled, 5, {"r1", "r2", "r3"}),
                  listing("n1", BackupReason::Named, 0, {"r1"}),
                  listing("m1", BackupReason::Manual, 0, {"r1"})};
    BackupListing bad;
    bad.directory = "bad";
    bad.problem = mg::Error{"ws.backup.manifest", "unreadable"};
    in.backups.push_back(bad);
    auto plan = planRotation(in);
    CHECK((plan.remove == std::vector<std::string>{"s2", "s3"}));  // oldest first; s1 kept for its unique version
    CHECK(plan.keptUnique == 1);
    CHECK(noVersionLost(in, plan));
    // The unique version also exists in the named backup: s1 may now go.
    in.backups[5].manifest->snapshot.revisions.push_back("gone");
    plan = planRotation(in);
    CHECK((plan.remove == std::vector<std::string>{"s1", "s2", "s3"}) && plan.keptUnique == 0 && noVersionLost(in, plan));
    in.backups[5].manifest->snapshot.revisions.pop_back();

    // Quota: keep 10 (nothing beyond count); 30 MiB per backup, quota 64 MiB.
    in.policy.keepScheduled = 10;
    in.policy.quotaBytes = 64ull << 20;
    for (const auto& l : in.backups) in.folderBytes[l.directory] = 30ull << 20;
    plan = planRotation(in);
    // 7 readable x 30 MiB (MG-4084: the unreadable folder's bytes never count); removable oldest first: s2, s3, s4 (s1 unique,
    // s5 newest, named/manual/bad never), leaving s1, s5, n1 and m1.
    CHECK((plan.remove == std::vector<std::string>{"s2", "s3", "s4"}));
    CHECK(plan.overQuota && plan.bytesAfter == (4ull * 30) << 20 && plan.keptUnique == 1 && noVersionLost(in, plan));
    return 0;
}

struct Fixture {
    MemoryWorkspaceStore mem;
    std::optional<WorkspaceService> svc;
    std::optional<ScriptedStore> live;
    fs::path root;
    bool init(const char* tag) {
        auto s = WorkspaceService::create(mem, "song");
        if (!s.ok()) return false;
        svc.emplace(std::move(s).take());
        auto b = DocumentBridge::attach(*svc);
        if (!b.ok() || !b->edit(seed(1), "edit").ok()) return false;
        live.emplace(mem);
        root = fs::temp_directory_path() / (std::string("mg_backup_schedule_") + tag);
        std::error_code ec;
        fs::remove_all(root, ec);
        return true;
    }
    StoreOpener opener() {
        return [this](const std::string&, bool) -> mg::Result<std::unique_ptr<WorkspaceStore>> {
            return std::unique_ptr<WorkspaceStore>(std::make_unique<ScriptedStore>(mem));
        };
    }
    BackupPolicy policy(int keep) {
        BackupPolicy p;
        p.root = root.string();
        p.keepScheduled = keep;
        return p;
    }
    std::size_t scheduledCount() {
        auto l = listBackups(root.string());
        std::size_t n = 0;
        if (l.ok())
            for (const auto& b : l.value())
                if (b.manifest && b.manifest->reason == BackupReason::Scheduled) ++n;
        return n;
    }
};

bool noPath(const std::string& s) { return s.find(":\\") == std::string::npos && s.find("mg_backup_schedule") == std::string::npos; }

int checkSchedulerOverDays() {
    Fixture f;
    CHECK(f.init("days"));
    auto sched = BackupScheduler::create(*f.live, f.opener(), f.policy(3));
    CHECK(sched.ok());
    // Day 0: first tick creates a backup; later ticks the same day do nothing.
    auto t0 = sched->tick(UtcTime{kStart});
    CHECK(t0.ok() && t0.value());
    for (int m = 1; m <= 5; ++m) {
        auto t = sched->tick(UtcTime{kStart + m * 60000});
        CHECK(t.ok() && !t.value());
    }
    CHECK(f.scheduledCount() == 1);
    // Days 1..9, one tick per hour.
    int created = 1;
    for (int d = 1; d < 10; ++d) {
        if (d == 4) continue;  // a missed day (studio closed)
        for (int h = 0; h < 24; ++h) {
            auto t = sched->tick(UtcTime{kStart + d * kDay + h * 3600000LL});
            CHECK(t.ok());
            if (t.value()) ++created;
        }
    }
    CHECK(created == 9);                // one per day the studio was open, catch-up included
    CHECK(f.scheduledCount() == 3);     // rotated to keep = 3
    CHECK(sched->status().backups == 3 && !sched->status().lastFailure && !sched->status().prunedLastRun.empty());
    // Clock going backwards: the backups dated ahead of it don't count (MG-4084), so one is made, and only one.
    auto back = sched->tick(UtcTime{kStart + 2 * kDay});
    CHECK(back.ok() && back.value() && f.scheduledCount() == 3);
    back = sched->tick(UtcTime{kStart + 2 * kDay + 60000});
    CHECK(back.ok() && !back.value() && f.scheduledCount() == 3);
    // A named backup survives many rotations; a manual one too; a named backup needs a name.
    auto named = sched->backupNow(UtcTime{kStart + 10 * kDay}, BackupReason::Named, "before rewrite");
    CHECK(named.ok() && named->manifest.label == "before rewrite");
    auto manual = sched->backupNow(UtcTime{kStart + 10 * kDay + 1000}, BackupReason::Manual, "");
    CHECK(manual.ok());
    auto unnamed = sched->backupNow(UtcTime{kStart + 10 * kDay + 2000}, BackupReason::Named, "");
    CHECK(!unnamed.ok() && unnamed.error().code == "ws.backup.label");
    CHECK(!sched->backupNow(UtcTime{kStart + 10 * kDay}, BackupReason::Scheduled, "").ok());
    for (int d = 11; d < 20; ++d) CHECK(sched->tick(UtcTime{kStart + d * kDay}).ok());
    auto list = listBackups(f.root.string());
    CHECK(list.ok());
    bool namedThere = false, manualThere = false;
    for (const auto& b : list.value()) {
        if (b.manifest && b.manifest->backupId == named->manifest.backupId) namedThere = true;
        if (b.manifest && b.manifest->backupId == manual->manifest.backupId) manualThere = true;
    }
    CHECK(namedThere && manualThere && f.scheduledCount() == 3);
    CHECK(noPath(describeBackupStatus(sched->status(), UtcTime{kStart + 20 * kDay})));
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

int checkUniqueHistoryKept() {
    Fixture f;
    CHECK(f.init("unique"));
    auto sched = BackupScheduler::create(*f.live, f.opener(), f.policy(1));
    CHECK(sched.ok());
    auto first = sched->tick(UtcTime{kStart});
    CHECK(first.ok() && first.value());
    // The first backup's history holds a version that the live song no longer has (as a restored or pruned history
    // would): rewrite its manifest to list one more version id.
    {
        BackupManifest m = first.value()->manifest;
        m.snapshot.revisions.push_back("rev_only_in_this_backup");
        const fs::path mp = fs::path(first.value()->directory) / kBackupManifestFile;
        fs::remove(mp);
        std::ofstream(mp, std::ios::binary) << manifestToJson(m);
    }
    for (int d = 1; d <= 3; ++d) CHECK(sched->tick(UtcTime{kStart + d * kDay}).ok());
    auto list = listBackups(f.root.string());
    CHECK(list.ok());
    bool kept = false;
    for (const auto& b : list.value())
        if (b.manifest && b.manifest->backupId == first.value()->manifest.backupId) kept = true;
    CHECK(kept);                               // never removed: it holds a version found nowhere else
    CHECK(f.scheduledCount() == 2);            // the unique one and the newest; the others were rotated away
    CHECK(sched->status().keptUnique == 1);
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

#ifndef _WIN32
// POSIX renames a folder that holds an open file (chore C46a-3), so there the rotation's rename is blocked another way:
// a leftover hidden copy ".removing-<name>" that cannot be emptied (a read-only subfolder with a file) stays in place,
// and a rename onto a non-empty folder fails. The destructor unlocks it so the next rotation removes it.
struct RenameBlocker {
    fs::path locked;
    explicit RenameBlocker(const fs::path& hidden) : locked(hidden / "locked") {
        fs::create_directories(locked);
        std::ofstream(locked / "file") << "x";
        fs::permissions(locked, fs::perms::owner_read | fs::perms::owner_exec);
    }
    ~RenameBlocker() {
        std::error_code ec;
        fs::permissions(locked, fs::perms::owner_all, ec);
    }
};
#endif

// FR-010: a backup that cannot be removed (a file in it is in use) is kept whole and listed again; the status shows it.
int checkRemovalFailureKeepsBackup() {
    Fixture f;
    CHECK(f.init("prune"));
    auto sched = BackupScheduler::create(*f.live, f.opener(), f.policy(1));
    CHECK(sched.ok());
    auto first = sched->tick(UtcTime{kStart});
    CHECK(first.ok() && first.value());
    const fs::path held = fs::path(first.value()->directory) / kBackupDatabaseFile;
    {
#ifdef _WIN32
        std::ifstream open(held, std::ios::binary);  // in use: Windows refuses to rename or delete the folder
        CHECK(open.good());
#else
        if (geteuid() == 0) {  // root ignores the permission bits the blocker relies on
            std::printf("checkRemovalFailureKeepsBackup: skipped (permissions not enforced for root)\n");
            std::error_code ec;
            fs::remove_all(f.root, ec);
            return 0;
        }
        RenameBlocker blocker(f.root / (".removing-" + fs::path(first.value()->directory).filename().string()));
#endif
        auto second = sched->tick(UtcTime{kStart + kDay});
        CHECK(second.ok() && second.value());  // the new backup exists; only the rotation failed
        CHECK(sched->status().lastFailure && sched->status().lastFailure->code == "ws.backup.prune");
        CHECK(fs::exists(held) && fs::exists(fs::path(first.value()->directory) / kBackupManifestFile));  // whole
        CHECK(f.scheduledCount() == 2);
    }
    auto third = sched->tick(UtcTime{kStart + 2 * kDay});  // released: the next rotation removes it
    CHECK(third.ok() && third.value());
    CHECK(!fs::exists(fs::path(first.value()->directory)) && f.scheduledCount() == 1);
    CHECK(!sched->status().lastFailure);
    for (const auto& e : fs::directory_iterator(f.root)) CHECK(e.path().filename().string().rfind(".removing-", 0) != 0);
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

// MG-4379: while the person's backup settings cannot be read, backups are made and none is deleted.
int checkDeleteNothing() {
    Fixture f;
    CHECK(f.init("nothing"));
    BackupPolicy p = f.policy(1);
    p.deleteNothing = true;
    auto sched = BackupScheduler::create(*f.live, f.opener(), p);
    CHECK(sched.ok());
    for (int day = 0; day < 3; ++day) CHECK(sched->tick(UtcTime{kStart + day * kDay}).ok());
    CHECK(f.scheduledCount() == 3);
    CHECK(sched->status().deletesNothing && sched->status().prunedLastRun.empty());
    const std::string said = describeBackupStatus(sched->status(), UtcTime{kStart});
    CHECK(said.find("no backup is deleted") != std::string::npos && noPath(said));
    CHECK(sched->setPolicy(f.policy(1)).ok());  // the settings are known again: the number to keep counts
    CHECK(sched->tick(UtcTime{kStart + 3 * kDay}).ok());
    CHECK(f.scheduledCount() == 1 && !sched->status().deletesNothing);
    CHECK(describeBackupStatus(sched->status(), UtcTime{kStart}).find("no backup is deleted") == std::string::npos);
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

int checkFailureVisibleAndQuota() {
    Fixture f;
    CHECK(f.init("fail"));
    auto sched = BackupScheduler::create(*f.live, f.opener(), f.policy(7));
    CHECK(sched.ok());
    f.live->failSnapshot = true;
    auto bad = sched->tick(UtcTime{kStart});
    CHECK(!bad.ok() && bad.error().code == "ws.store.disk_full");
    CHECK(sched->status().lastFailure && sched->status().lastFailure->code == "ws.store.disk_full");
    // Sticky: further ticks that are not due, and refreshes, keep it.
    CHECK(sched->refresh(UtcTime{kStart + 1000}).ok());
    CHECK(sched->status().lastFailure);
    const std::string text = describeBackupStatus(sched->status(), UtcTime{kStart + 2000});
    CHECK(text.find("failed") != std::string::npos && text.find("disk_full") != std::string::npos && noPath(text));
    CHECK(text.find("Free space on the drive") != std::string::npos);  // MG-350 classified action
    f.live->failSnapshot = false;
    // MG-4084: a failed attempt holds the next one for kBackupRetryHours, not the next 60-second check.
    CHECK(sched->tick(UtcTime{kStart + 60000}).ok() && sched->status().lastFailure);
    const std::int64_t retry = kStart + std::int64_t{kBackupRetryHours} * 3600000;
    auto ok = sched->tick(UtcTime{retry});
    CHECK(ok.ok() && ok.value() && !sched->status().lastFailure);  // cleared only by a later success

    // Over quota with nothing deletable: an unreadable 17 MiB folder (never removed) exceeds the 16 MiB quota.
    BackupPolicy p = f.policy(7);
    p.quotaBytes = kMinBackupQuotaBytes;
    CHECK(sched->setPolicy(p).ok());
    fs::create_directories(f.root / "unknown-folder");
    {
        std::ofstream big(f.root / "unknown-folder" / "data.bin", std::ios::binary);
        std::string mib(1 << 20, 'x');
        for (int i = 0; i < 17; ++i) big << mib;
    }
    auto again = sched->backupNow(UtcTime{retry + 60000}, BackupReason::Manual, "");
    CHECK(again.ok());
    CHECK(sched->status().overQuota && sched->status().invalid == 1);
    CHECK(fs::exists(f.root / "unknown-folder" / "data.bin"));  // nothing unknown is deleted
    const std::string over = describeBackupStatus(sched->status(), UtcTime{kStart});
    CHECK(over.find("Over the space limit") != std::string::npos);
    // Disabled: no next due, ticks do nothing.
    p.enabled = false;
    CHECK(sched->setPolicy(p).ok());
    auto off = sched->tick(UtcTime{kStart + 30 * kDay});
    CHECK(off.ok() && !off.value() && !sched->status().nextDue);
    std::error_code ec;
    fs::remove_all(f.root, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_backup_schedule_core_check) {
    if (checkPolicyAndPlan()) return 1;
    if (checkSchedulerOverDays()) return 1;
    if (checkUniqueHistoryKept()) return 1;
    if (checkRemovalFailureKeepsBackup()) return 1;
    if (checkDeleteNothing()) return 1;
    if (checkFailureVisibleAndQuota()) return 1;
    std::puts("workspace_backup_schedule_check: OK");
    return 0;
}
