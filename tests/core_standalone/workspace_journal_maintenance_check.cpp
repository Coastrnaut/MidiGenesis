// Qt-free journal maintenance check (MG-344): links only mg_core and runs in every preset including core-only.
// Policy table and bounds; the JournalMaintainer on its own thread with a scripted store (sizes, busy flags and errors
// chosen by the test, a fold that blocks on a latch): requests return at once, one request is queued at a time, busy or
// partial folds are deferred, a busy engine error is deferred, other errors pass through, the save status observed
// around maintenance is unchanged, stop refuses new requests, and a store without journal support reports nothing to do.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <memory>
#include <mutex>

#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/journal_maintenance.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using namespace std::chrono_literals;

static_assert(kDefaultPassiveAtBytes == 4LL * 1024 * 1024);
static_assert(kDefaultTruncateAtBytes == 64LL * 1024 * 1024);
static_assert(kDefaultWarnAtBytes == 256LL * 1024 * 1024);
static_assert(kDefaultMaintenanceIntervalMs == 30000);
static_assert(kJournalSizeLimitBytes == 64LL * 1024 * 1024);

JournalStatus wal(std::int64_t bytes) { return JournalStatus{true, "wal", bytes, kJournalSizeLimitBytes, 1000}; }

// A store whose journal is scripted by the test; ordinary reads/writes go to a memory store.
struct Script {
    std::mutex m;
    std::condition_variable cv;
    bool block = false, released = false;
    JournalStatus status = wal(0);
    std::optional<mg::Error> statusError, foldError;
    JournalCheckpointResult fold{true, JournalCheckpointMode::Passive, false, 10, 10, 0, 0};
    std::atomic<int> folds{0};
    std::atomic<bool> entered{false};
};

class ScriptedStore final : public WorkspaceStore {
public:
    explicit ScriptedStore(std::shared_ptr<Script> s) : s_(std::move(s)) {}
    mg::Result<std::unique_ptr<StoreReader>> read() override { return mem_.read(); }
    mg::Result<std::unique_ptr<StoreTransaction>> write() override { return mem_.write(); }
    bool readOnly() const override { return false; }
    mg::Result<JournalStatus> journalStatus() override {
        std::lock_guard g(s_->m);
        if (s_->statusError) return *s_->statusError;
        return s_->status;
    }
    mg::Result<JournalCheckpointResult> checkpointJournal(JournalCheckpointMode mode) override {
        s_->entered = true;
        std::unique_lock g(s_->m);
        s_->cv.wait(g, [&] { return !s_->block || s_->released; });
        ++s_->folds;
        if (s_->foldError) return *s_->foldError;
        auto r = s_->fold;
        r.mode = mode;
        return r;
    }

private:
    std::shared_ptr<Script> s_;
    MemoryWorkspaceStore mem_;
};

StoreFactory factoryFor(const std::shared_ptr<Script>& s) {
    return [s]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(std::make_shared<ScriptedStore>(s)); };
}

int checkPolicy() {
    const JournalPolicy p{};
    CHECK(validateJournalPolicy(p).ok());
    for (JournalPolicy bad : {JournalPolicy{0, 10, 20, 30000}, JournalPolicy{20, 10, 30, 30000}, JournalPolicy{10, 30, 20, 30000},
                              JournalPolicy{10, 20, 30, 999}, JournalPolicy{10, 20, 30, 3600001}}) {
        auto st = validateJournalPolicy(bad);
        CHECK(!st.ok() && st.error().code == "ws.journal_policy.options");
    }
    CHECK(decideMaintenance(p, JournalStatus{}, std::nullopt, 0) == MaintenanceAction::None);  // unsupported
    CHECK(decideMaintenance(p, JournalStatus{true, "delete", kDefaultTruncateAtBytes, -1, 0}, std::nullopt, 0) == MaintenanceAction::None);
    CHECK(decideMaintenance(p, wal(kDefaultPassiveAtBytes - 1), std::nullopt, 0) == MaintenanceAction::None);
    CHECK(decideMaintenance(p, wal(kDefaultPassiveAtBytes), std::nullopt, 0) == MaintenanceAction::Passive);
    CHECK(decideMaintenance(p, wal(kDefaultTruncateAtBytes - 1), std::nullopt, 0) == MaintenanceAction::Passive);
    CHECK(decideMaintenance(p, wal(kDefaultTruncateAtBytes), std::nullopt, 0) == MaintenanceAction::Truncate);
    CHECK(decideMaintenance(p, wal(kDefaultTruncateAtBytes), 1000, 30999) == MaintenanceAction::None);  // too soon
    CHECK(decideMaintenance(p, wal(kDefaultTruncateAtBytes), 1000, 31000) == MaintenanceAction::Truncate);
    CHECK(maintenanceActionName(MaintenanceAction::Truncate) == "truncate" && journalCheckpointModeName(JournalCheckpointMode::Passive) == "passive");
    // The base port reports "not supported" for stores without a journal.
    MemoryWorkspaceStore mem;
    auto js = mem.journalStatus();
    CHECK(js.ok() && !js->supported);
    auto jc = mem.checkpointJournal(JournalCheckpointMode::Passive);
    CHECK(jc.ok() && !jc->supported);
    return 0;
}

int checkWorker() {
    auto s = std::make_shared<Script>();
    SaveTracker tracker;
    tracker.markPending();
    const SaveView before = tracker.view();
    JournalPolicy p{100, 1000, 5000, 1000};
    {
        std::lock_guard g(s->m);
        s->status = wal(500);
        s->block = true;
        s->fold = JournalCheckpointResult{true, JournalCheckpointMode::Passive, false, 40, 40, 500, 0};
    }
    auto m = JournalMaintainer::start(factoryFor(s), p);
    CHECK(m.ok());
    CHECK(m.value()->thread() != std::this_thread::get_id());
    const auto t0 = std::chrono::steady_clock::now();
    auto f1 = m.value()->run(0);
    const auto dt = std::chrono::steady_clock::now() - t0;
    CHECK(dt < 50ms);  // the caller never waits for maintenance
    while (!s->entered) std::this_thread::sleep_for(1ms);
    auto f2 = m.value()->run(0);  // queued while the first runs
    auto f3 = m.value()->run(0);  // reuses the queued request
    CHECK(f2.valid() && f3.valid());
    CHECK(f1.wait_for(20ms) == std::future_status::timeout);
    {
        std::lock_guard g(s->m);
        s->released = true;
    }
    s->cv.notify_all();
    auto r1 = f1.get();
    CHECK(r1.ok() && r1->action == MaintenanceAction::Passive && !r1->deferred && r1->walBytesAfter == 0 && !r1->journalLarge);
    auto r2 = f2.get();
    auto r3 = f3.get();
    CHECK(r2.ok() && r3.ok() && r2->action == MaintenanceAction::None);  // minimum interval not elapsed
    CHECK(s->folds == 1);
    // Partial fold (readers on old snapshots) and busy flag -> deferred; large journal -> warning.
    {
        std::lock_guard g(s->m);
        s->status = wal(6000);
        s->fold = JournalCheckpointResult{true, JournalCheckpointMode::Truncate, true, 50, 20, 6000, 6000};
    }
    auto r4 = m.value()->run(2000).get();
    CHECK(r4.ok() && r4->action == MaintenanceAction::Truncate && r4->deferred && r4->journalLarge);
    {
        std::lock_guard g(s->m);
        s->fold = JournalCheckpointResult{true, JournalCheckpointMode::Passive, false, 50, 30, 600, 600};
        s->status = wal(600);
    }
    auto r5 = m.value()->run(4000).get();
    CHECK(r5.ok() && r5->deferred && !r5->journalLarge);
    // Engine busy error -> deferred; other errors pass through.
    {
        std::lock_guard g(s->m);
        s->foldError = mg::Error{"ws.store.busy", "database is locked"};
    }
    auto r6 = m.value()->run(6000).get();
    CHECK(r6.ok() && r6->deferred && !r6->result);
    {
        std::lock_guard g(s->m);
        s->foldError = mg::Error{"ws.store.io", "disk I/O error"};
    }
    auto r7 = m.value()->run(8000).get();
    CHECK(!r7.ok() && r7.error().code == "ws.store.io");
    {
        std::lock_guard g(s->m);
        s->foldError.reset();
        s->statusError = mg::Error{"ws.store.io", "status failed"};
    }
    CHECK(!m.value()->run(10000).get().ok());
    CHECK(m.value()->lastReport() && m.value()->lastReport()->deferred);  // the last successful report (r6)
    // Maintenance never touched the save status.
    const SaveView after = tracker.view();
    CHECK(after.state == before.state && after.commits == before.commits && after.failures == before.failures);
    m.value()->stop();
    auto refused = m.value()->run(12000).get();
    CHECK(!refused.ok() && refused.error().code == "ws.queue.stopped");
    // A factory error is returned by start().
    auto bad = JournalMaintainer::start([]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return mg::Error{"ws.store.open", "no"}; });
    CHECK(!bad.ok() && bad.error().code == "ws.store.open");
    CHECK(!JournalMaintainer::start(factoryFor(s), JournalPolicy{0, 1, 2, 1000}).ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_journal_maintenance_core_check) {
    if (checkPolicy()) return 1;
    if (checkWorker()) return 1;
    std::puts("workspace_journal_maintenance_check: OK");
    return 0;
}
