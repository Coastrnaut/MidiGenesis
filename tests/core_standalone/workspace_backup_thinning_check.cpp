// Qt-free tiered backup thinning check (MG-2180, test backlog.cap_0542c.ac01_thin_backup_retention_tiers). Links only
// mg_core. Contract: specs/2180-mg-2180-song-workspace-system-create-part-3/contracts/tiered-thinning.md.
// Covers: tier validation; the SC-001 fixture (hourly for 24 h, three a day for days 2-7, one a day for days 8-35 and
// 36-40; tiers 24 h/1 h, 168 h/24 h, 840 h/168 h) against an independent oracle that recomputes the kept set; a backup a
// tier would drop that is the only holder of a version id stays (and is counted); two unique holders in one bucket both
// stay; a future-dated backup counts as age 0; named, manual and unreadable backups are never thinned; the plan is
// deterministic; without tiers the plan is the keep-count plan.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/workspace/backup_schedule.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

constexpr std::int64_t kHour = 3600LL * 1000LL;
constexpr std::int64_t kDay = 24 * kHour;
constexpr std::int64_t kNow = 1764547200000LL + 40 * kDay;  // 2025-12-01T00:00:00Z + 40 days (UTC midnight)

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

BackupPolicy tieredPolicy() {
    BackupPolicy p;
    p.root = "x";
    p.quotaBytes = kMaxBackupQuotaBytes;
    p.tiers = {{24, 1}, {168, 24}, {840, 168}};
    return p;
}

// Independent oracle for inputs where every version is live (no unique holder): walk the backups oldest to newest and
// remember, per (tier, interval), the newest seen; everything else scheduled goes, except the newest of all.
std::set<std::string> oracleRemoved(const RotationInput& in) {
    std::map<std::pair<int, long long>, std::pair<std::int64_t, std::string>> best;
    std::int64_t newest = -1;
    std::string newestDir;
    std::vector<const BackupListing*> sched;
    for (const auto& l : in.backups)
        if (l.manifest && l.manifest->reason == BackupReason::Scheduled) sched.push_back(&l);
    for (const auto* l : sched) {
        const std::int64_t t = l->manifest->createdAt.ms;
        if (t > newest || (t == newest && l->directory > newestDir)) {
            newest = t;
            newestDir = l->directory;
        }
        std::int64_t age = in.now.ms - t;
        if (age < 0) age = 0;
        for (int k = 0; k < static_cast<int>(in.policy.tiers.size()); ++k) {
            const auto& tier = in.policy.tiers[static_cast<std::size_t>(k)];
            if (age < tier.windowHours * kHour) {
                const long long bucket = static_cast<long long>(t / (tier.spacingHours * kHour));
                auto key = std::make_pair(k, bucket);
                auto it = best.find(key);
                if (it == best.end() || t > it->second.first || (t == it->second.first && l->directory > it->second.second))
                    best[key] = {t, l->directory};
                break;
            }
        }
    }
    std::set<std::string> kept{newestDir};
    for (const auto& [key, v] : best) kept.insert(v.second);
    std::set<std::string> removed;
    for (const auto* l : sched)
        if (!kept.count(l->directory)) removed.insert(l->directory);
    return removed;
}

bool ascendingByTime(const RotationInput& in, const std::vector<std::string>& dirs) {
    std::int64_t last = -1;
    for (const auto& d : dirs)
        for (const auto& l : in.backups)
            if (l.directory == d) {
                if (l.manifest->createdAt.ms < last) return false;
                last = l.manifest->createdAt.ms;
            }
    return true;
}

RotationInput fixture() {
    RotationInput in;
    in.policy = tieredPolicy();
    in.now = UtcTime{kNow};
    in.liveRevisions = {"r1"};
    int n = 0;
    const auto add = [&](std::int64_t at) {
        in.backups.push_back(listing("s" + std::to_string(1000 + n++), BackupReason::Scheduled, at, {"r1"}));
    };
    for (int h = 0; h < 24; ++h) add(kNow - h * kHour);                                  // tier 1
    for (int d = 2; d <= 7; ++d)
        for (int x : {1, 8, 16}) add(kNow - d * kDay + x * kHour);                      // tier 2, three a day
    for (int d = 8; d <= 40; ++d) add(kNow - d * kDay + 12 * kHour);                     // tier 3 (to 35), then beyond
    in.backups.push_back(listing("n1", BackupReason::Named, kNow - 100 * kDay, {"r1"}));
    in.backups.push_back(listing("m1", BackupReason::Manual, kNow - 100 * kDay, {"r1"}));
    BackupListing bad;
    bad.directory = "bad";
    bad.problem = mg::Error{"ws.backup.manifest", "unreadable"};
    in.backups.push_back(bad);
    return in;
}

int checkValidation() {
    BackupPolicy p = tieredPolicy();
    CHECK(validateBackupPolicy(p).ok());
    const auto refused = [](const BackupPolicy& q) {
        auto s = validateBackupPolicy(q);
        return !s.ok() && s.error().code == "ws.backup.policy";
    };
    BackupPolicy q = p;
    q.tiers = std::vector<BackupTier>(9, BackupTier{1, 1});
    CHECK(refused(q));
    q = p;
    q.tiers = {{24, 1}, {24, 1}};  // not increasing
    CHECK(refused(q));
    q = p;
    q.tiers = {{24, 0}};
    CHECK(refused(q));
    q = p;
    q.tiers = {{24, 25}};
    CHECK(refused(q));
    q = p;
    q.tiers = {{87601, 24}};
    CHECK(refused(q));
    q = p;
    q.tiers = {{87600, 24}};
    CHECK(validateBackupPolicy(q).ok());
    return 0;
}

int checkTiers() {
    RotationInput in = fixture();
    const RotationPlan plan = planRotation(in);
    const std::set<std::string> removed(plan.remove.begin(), plan.remove.end());
    CHECK(removed.size() == plan.remove.size());
    CHECK(removed == oracleRemoved(in));
    CHECK(plan.keptUnique == 0);
    CHECK(ascendingByTime(in, plan.remove));
    // Hand counts: all 24 hourly backups stay; one of three per day for days 2-7 (12 go); all of days 36-40 go.
    for (int i = 0; i < 24; ++i) CHECK(!removed.count("s" + std::to_string(1000 + i)));
    int tier2Removed = 0;
    for (int i = 24; i < 42; ++i) tier2Removed += removed.count("s" + std::to_string(1000 + i)) ? 1 : 0;
    CHECK(tier2Removed == 12);
    for (int i = 42 + 28; i < 42 + 33; ++i) CHECK(removed.count("s" + std::to_string(1000 + i)));
    int tier3Kept = 0;
    for (int i = 42; i < 42 + 28; ++i) tier3Kept += removed.count("s" + std::to_string(1000 + i)) ? 0 : 1;
    CHECK(tier3Kept >= 4 && tier3Kept <= 5);  // one per week over 28 days
    CHECK(!removed.count("n1") && !removed.count("m1") && !removed.count("bad"));
    // Deterministic.
    CHECK(planRotation(in).remove == plan.remove);
    return 0;
}

int checkUniqueHoldersKept() {
    // A backup of day 3 that a tier would drop is the only holder of version "u".
    RotationInput in = fixture();
    const RotationPlan before = planRotation(in);
    std::string victim;
    for (const auto& d : before.remove)
        for (const auto& l : in.backups)
            if (l.directory == d && l.manifest->createdAt.ms < kNow - 2 * kDay && l.manifest->createdAt.ms > kNow - 4 * kDay)
                victim = d;
    CHECK(!victim.empty());
    for (auto& l : in.backups)
        if (l.directory == victim) l.manifest->snapshot.revisions.push_back("u");
    RotationPlan plan = planRotation(in);
    CHECK(std::find(plan.remove.begin(), plan.remove.end(), victim) == plan.remove.end());
    CHECK(plan.keptUnique == 1 && plan.remove.size() + 1 == before.remove.size());
    // Two unique holders in one bucket (both thinned siblings of day 5) stay; so does one beyond the last window.
    in = fixture();
    std::vector<std::string> day5;
    for (const auto& d : before.remove)
        for (const auto& l : in.backups)
            if (l.directory == d && l.manifest->createdAt.ms < kNow - 4 * kDay && l.manifest->createdAt.ms > kNow - 5 * kDay)
                day5.push_back(d);
    CHECK(day5.size() == 2);
    int k = 0;
    for (auto& l : in.backups) {
        if (std::find(day5.begin(), day5.end(), l.directory) != day5.end())
            l.manifest->snapshot.revisions.push_back("u" + std::to_string(k++));
        if (l.directory == "s1074") l.manifest->snapshot.revisions.push_back("old");  // day 40
    }
    plan = planRotation(in);
    for (const auto& d : day5) CHECK(std::find(plan.remove.begin(), plan.remove.end(), d) == plan.remove.end());
    CHECK(std::find(plan.remove.begin(), plan.remove.end(), "s1074") == plan.remove.end());
    CHECK(plan.keptUnique == 3);
    // Independent no-version-lost oracle.
    std::set<std::string> available = in.liveRevisions;
    for (const auto& l : in.backups)
        if (l.manifest && std::find(plan.remove.begin(), plan.remove.end(), l.directory) == plan.remove.end())
            for (const auto& r : l.manifest->snapshot.revisions) available.insert(r);
    for (const auto& l : in.backups)
        if (std::find(plan.remove.begin(), plan.remove.end(), l.directory) != plan.remove.end())
            for (const auto& r : l.manifest->snapshot.revisions) CHECK(available.count(r));
    return 0;
}

int checkEdges() {
    // Future-dated backup (clock moved back) is age 0: tier 1, kept; the newest scheduled always stays, and that is
    // the newest one not dated ahead of the clock (MG-4084).
    RotationInput in;
    in.policy = tieredPolicy();
    in.policy.tiers = {{1, 1}};
    in.now = UtcTime{kNow};
    in.liveRevisions = {"r1"};
    in.backups = {listing("old", BackupReason::Scheduled, kNow - 10 * kDay, {"r1"}),
                  listing("future", BackupReason::Scheduled, kNow + 5 * kDay, {"r1"}),
                  listing("older", BackupReason::Scheduled, kNow - 20 * kDay, {"r1"})};
    RotationPlan plan = planRotation(in);
    CHECK((plan.remove == std::vector<std::string>{"older"}));
    // All backups older than the only tier: the newest still stays.
    in.backups.erase(in.backups.begin() + 1);
    plan = planRotation(in);
    CHECK((plan.remove == std::vector<std::string>{"older"}));
    // No tiers: the keep-count plan (keep 2 of 5, oldest first).
    in = RotationInput{};
    in.policy = tieredPolicy();
    in.policy.tiers.clear();
    in.policy.keepScheduled = 2;
    in.now = UtcTime{kNow};
    in.liveRevisions = {"r1"};
    for (int i = 1; i <= 5; ++i) in.backups.push_back(listing("k" + std::to_string(i), BackupReason::Scheduled, i, {"r1"}));
    plan = planRotation(in);
    CHECK((plan.remove == std::vector<std::string>{"k1", "k2", "k3"}));
    in.now = UtcTime{0};  // the planning time does not matter without tiers
    CHECK(planRotation(in).remove == plan.remove);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_backup_thinning_check) {
    if (checkValidation()) return 1;
    if (checkTiers()) return 1;
    if (checkUniqueHoldersKept()) return 1;
    if (checkEdges()) return 1;
    std::puts("workspace_backup_thinning_check: OK");
    return 0;
}
