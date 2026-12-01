#include "midigenesis/workspace/journal_maintenance.h"

// Checkpoint compaction / journal maintenance (MG-344). Contract:
// specs/344-mg-344-checkpoint-compaction/contracts/journal-maintenance.md.
namespace mg::ws {

Status validateJournalPolicy(const JournalPolicy& p) {
    if (p.passiveAtBytes <= 0 || p.passiveAtBytes > p.truncateAtBytes || p.truncateAtBytes > p.warnAtBytes)
        return Status::fail("ws.journal_policy.options", "journal thresholds must satisfy 0 < passive <= truncate <= warn");
    if (p.minIntervalMs < 1000 || p.minIntervalMs > 3600000)
        return Status::fail("ws.journal_policy.options", "the maintenance interval must be between 1 s and 1 h");
    return okStatus();
}

std::string_view journalCheckpointModeName(JournalCheckpointMode m) {
    return m == JournalCheckpointMode::Truncate ? "truncate" : "passive";
}

std::string_view maintenanceActionName(MaintenanceAction a) {
    switch (a) {
        case MaintenanceAction::None: return "none";
        case MaintenanceAction::Passive: return "passive";
        case MaintenanceAction::Truncate: return "truncate";
    }
    return "none";
}

MaintenanceAction decideMaintenance(const JournalPolicy& p, const JournalStatus& s, std::optional<std::int64_t> lastRunMs,
                                    std::int64_t nowMs) {
    if (!s.supported || s.journalMode != "wal") return MaintenanceAction::None;
    if (lastRunMs && nowMs - *lastRunMs < p.minIntervalMs) return MaintenanceAction::None;
    if (s.walBytes >= p.truncateAtBytes) return MaintenanceAction::Truncate;
    if (s.walBytes >= p.passiveAtBytes) return MaintenanceAction::Passive;
    return MaintenanceAction::None;
}

Result<std::unique_ptr<JournalMaintainer>> JournalMaintainer::start(StoreFactory factory, JournalPolicy policy) {
    if (auto st = validateJournalPolicy(policy); !st) return st.error();
    std::unique_ptr<JournalMaintainer> m(new JournalMaintainer());
    m->policy_ = policy;
    std::promise<Status> opened;
    auto ready = opened.get_future();
    m->thread_ = std::thread(&JournalMaintainer::loop, m.get(), std::move(factory), std::move(opened));
    m->threadId_ = m->thread_.get_id();
    Status st = ready.get();
    if (!st) {
        m->stop();
        return st.error();
    }
    return m;
}

JournalMaintainer::~JournalMaintainer() { stop(); }

void JournalMaintainer::stop() {
    {
        std::lock_guard g(mutex_);
        stopping_ = true;
    }
    wake_.notify_all();
    if (thread_.joinable() && std::this_thread::get_id() != thread_.get_id()) thread_.join();
}

std::shared_future<Result<MaintenanceReport>> JournalMaintainer::run(std::int64_t nowMs) {
    std::lock_guard g(mutex_);
    if (queued_) return *queued_;
    auto p = std::make_shared<std::promise<Result<MaintenanceReport>>>();
    std::shared_future<Result<MaintenanceReport>> f = p->get_future().share();
    if (stopping_) {
        p->set_value(Result<MaintenanceReport>::fail("ws.queue.stopped", "journal maintenance has stopped"));
        return f;
    }
    queue_.emplace_back(nowMs, std::move(p));
    queued_ = f;
    wake_.notify_one();
    return f;
}

std::optional<MaintenanceReport> JournalMaintainer::lastReport() const {
    std::lock_guard g(mutex_);
    return last_;
}

void JournalMaintainer::loop(StoreFactory factory, std::promise<Status> opened) {
    auto store = factory();
    if (!store.ok()) {
        opened.set_value(store.error());
        return;
    }
    std::shared_ptr<WorkspaceStore> s = std::move(store).take();
    opened.set_value(okStatus());
    for (;;) {
        std::pair<std::int64_t, std::shared_ptr<std::promise<Result<MaintenanceReport>>>> job;
        std::optional<std::int64_t> lastRun;
        {
            std::unique_lock g(mutex_);
            wake_.wait(g, [&] { return stopping_ || !queue_.empty(); });
            if (queue_.empty()) break;  // stopping and drained
            job = std::move(queue_.front());
            queue_.pop_front();
            queued_.reset();
            lastRun = lastRunMs_;
        }
        auto finish = [&](Result<MaintenanceReport> r) {
            std::lock_guard g(mutex_);
            if (r.ok()) last_ = r.value();
            job.second->set_value(std::move(r));
        };
        auto status = s->journalStatus();
        if (!status.ok()) {
            finish(status.error());
            continue;
        }
        MaintenanceReport rep;
        rep.before = status.value();
        rep.walBytesAfter = rep.before.walBytes;
        rep.action = decideMaintenance(policy_, rep.before, lastRun, job.first);
        if (rep.action != MaintenanceAction::None) {
            {
                std::lock_guard g(mutex_);
                lastRunMs_ = job.first;
            }
            auto r = s->checkpointJournal(rep.action == MaintenanceAction::Truncate ? JournalCheckpointMode::Truncate
                                                                                    : JournalCheckpointMode::Passive);
            if (!r.ok()) {
                // A busy engine is not a failure of saving: report it as deferred and try again later.
                if (r.error().code == "ws.store.busy") {
                    rep.deferred = true;
                } else {
                    finish(r.error());
                    continue;
                }
            } else {
                rep.result = r.value();
                rep.deferred = r->busy || (r->logFrames >= 0 && r->foldedFrames < r->logFrames);
                rep.walBytesAfter = r->walBytesAfter;
            }
        }
        rep.journalLarge = rep.walBytesAfter >= policy_.warnAtBytes;
        finish(std::move(rep));
    }
    s.reset();  // the connection is closed on its own thread
}

}  // namespace mg::ws
