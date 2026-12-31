#include "midigenesis/core/jobs.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <exception>

// Bounded asynchronous jobs and thread roles (MG-547). Contract: specs/547-mg-547-async-jobs/contracts/job-scheduler.md.
namespace mg::jobs {

static_assert(kMaxWorkers == 16 && kMaxQueued == 4096 && kDefaultQueued == 64 && kDefaultMaxWorkers == 4);

std::string_view priorityName(Priority p) {
    switch (p) {
        case Priority::Interactive: return "interactive";
        case Priority::Normal: return "normal";
        case Priority::Background: return "background";
    }
    return "normal";
}

std::string_view jobStateName(JobState s) {
    switch (s) {
        case JobState::Queued: return "queued";
        case JobState::Running: return "running";
        case JobState::Done: return "done";
        case JobState::Failed: return "failed";
        case JobState::Cancelled: return "cancelled";
    }
    return "failed";
}

std::size_t defaultWorkerCount() {
    const unsigned hc = std::thread::hardware_concurrency();
    const std::size_t spare = hc > 1 ? std::size_t(hc) - 1 : 1;
    return std::clamp<std::size_t>(spare, 1, kDefaultMaxWorkers);
}

Status validateSchedulerOptions(const SchedulerOptions& o) {
    if (o.workers < 1 || o.workers > kMaxWorkers) return Status::fail("jobs.options", "the worker count must be between 1 and 16");
    if (o.maxQueued < 1 || o.maxQueued > kMaxQueued)
        return Status::fail("jobs.options", "the waiting-job limit must be between 1 and 4096");
    return okStatus();
}

Result<std::unique_ptr<JobScheduler>> JobScheduler::start(SchedulerOptions options) {
    if (auto st = validateSchedulerOptions(options); !st) return st.error();
    std::unique_ptr<JobScheduler> s(new JobScheduler());
    s->maxQueued_ = options.maxQueued;
    s->stats_.workers = options.workers;
    s->threads_.reserve(options.workers);
    for (std::size_t i = 0; i < options.workers; ++i) s->threads_.emplace_back(&JobScheduler::loop, s.get());
    return s;
}

JobScheduler::~JobScheduler() { shutdown(); }

void JobScheduler::remember(std::uint64_t id, JobState st) {
    finished_[id] = st;
    finishedOrder_.push_back(id);
    while (finishedOrder_.size() > kFinishedKept) {
        finished_.erase(finishedOrder_.front());
        finishedOrder_.pop_front();
    }
}

Result<std::uint64_t> JobScheduler::submit(std::string name, Priority priority, JobBody body, JobDone done) {
    if (!body) return Error{"jobs.body", "the job has nothing to run"};
    std::uint64_t id = 0;
    {
        std::lock_guard g(mutex_);
        if (stopping_) {
            ++stats_.refused;
            return Error{"jobs.stopped", "the job list is closed"};
        }
        if (stats_.queued >= maxQueued_) {
            ++stats_.refused;
            return Error{"jobs.queue.full", "too many jobs are waiting; try again when one has finished"};
        }
        id = next_++;
        Job j;
        j.id = id;
        j.name = std::move(name);
        j.priority = priority;
        j.body = std::move(body);
        j.done = std::move(done);
        queues_[static_cast<int>(priority)].push_back(std::move(j));
        ++stats_.queued;
        ++stats_.accepted;
        stats_.peakQueued = std::max(stats_.peakQueued, stats_.queued);
    }
    wake_.notify_one();
    return id;
}

bool JobScheduler::cancel(std::uint64_t id) {
    JobDone done;
    {
        std::lock_guard g(mutex_);
        if (auto it = running_.find(id); it != running_.end()) {
            it->second.cancel();
            return true;
        }
        bool found = false;
        for (auto& q : queues_) {
            auto it = std::find_if(q.begin(), q.end(), [&](const Job& j) { return j.id == id; });
            if (it == q.end()) continue;
            done = std::move(it->done);
            q.erase(it);
            found = true;
            break;
        }
        if (!found) return false;
        --stats_.queued;
        ++stats_.cancelled;
        ++stats_.cancelledBeforeStart;
        remember(id, JobState::Cancelled);
    }
    if (done) done(id, JobState::Cancelled, std::string());  // outside the lock; the body never ran
    return true;
}

std::optional<JobState> JobScheduler::state(std::uint64_t id) const {
    std::lock_guard g(mutex_);
    if (running_.count(id)) return JobState::Running;
    if (auto it = finished_.find(id); it != finished_.end()) return it->second;
    for (const auto& q : queues_)
        for (const Job& j : q)
            if (j.id == id) return JobState::Queued;
    return std::nullopt;
}

SchedulerStats JobScheduler::stats() const {
    std::lock_guard g(mutex_);
    return stats_;
}

void JobScheduler::loop() {
    for (;;) {
        Job job;
        {
            std::unique_lock lk(mutex_);
            wake_.wait(lk, [&] { return stopping_ || stats_.queued > 0; });
            if (stats_.queued == 0) return;  // stopping and nothing waiting
            for (auto& q : queues_) {
                if (q.empty()) continue;
                job = std::move(q.front());
                q.pop_front();
                break;
            }
            --stats_.queued;
            ++stats_.running;
            stats_.peakRunning = std::max(stats_.peakRunning, stats_.running);
            running_.emplace(job.id, job.token);
            if (stopping_) job.token.cancel();
        }
        std::string error;
        bool threw = false;
        try {
            job.body(job.token);
        } catch (const std::exception& e) {
            threw = true;
            error = e.what();
        } catch (...) {
            threw = true;
            error = "the job failed with an unknown exception";
        }
        const JobState final = threw ? JobState::Failed : job.token.cancelled() ? JobState::Cancelled : JobState::Done;
        {
            std::lock_guard g(mutex_);
            running_.erase(job.id);
            --stats_.running;
            if (final == JobState::Done) ++stats_.done;
            else if (final == JobState::Failed) ++stats_.failed;
            else ++stats_.cancelled;
            remember(job.id, final);
        }
        if (job.done) job.done(job.id, final, error);
    }
}

void JobScheduler::shutdown() {
    std::vector<std::pair<std::uint64_t, JobDone>> dropped;
    {
        std::lock_guard g(mutex_);
        if (stopping_ && threads_.empty()) return;
        stopping_ = true;
        for (auto& q : queues_) {
            for (Job& j : q) {
                dropped.emplace_back(j.id, std::move(j.done));
                ++stats_.cancelled;
                ++stats_.cancelledBeforeStart;
                remember(j.id, JobState::Cancelled);
            }
            q.clear();
        }
        stats_.queued = 0;
        for (auto& [id, token] : running_) token.cancel();
    }
    wake_.notify_all();
    for (auto& [id, done] : dropped)
        if (done) done(id, JobState::Cancelled, std::string());
    for (auto& t : threads_)
        if (t.joinable()) t.join();
    std::lock_guard g(mutex_);
    threads_.clear();
}

// ---------------- thread roles ----------------

namespace {
struct Roles {
    std::mutex mutex;
    std::optional<std::thread::id> ui;
    std::map<std::string, std::uint64_t, std::less<>> violations;
};
Roles& roles() {
    static Roles r;
    return r;
}
}  // namespace

void registerUiThread() {
    std::lock_guard g(roles().mutex);
    roles().ui = std::this_thread::get_id();
    platform::setHeldFileWait(std::chrono::milliseconds(250));  // MG-5245: the window must not freeze
}

void unregisterUiThread() {
    std::lock_guard g(roles().mutex);
    roles().ui.reset();
}

bool onUiThread() {
    std::lock_guard g(roles().mutex);
    return roles().ui && *roles().ui == std::this_thread::get_id();
}

void noteUiThreadEntry(std::string_view guard) {
    std::lock_guard g(roles().mutex);
    if (!roles().ui || *roles().ui != std::this_thread::get_id()) return;
    auto it = roles().violations.find(guard);
    if (it == roles().violations.end()) roles().violations.emplace(std::string(guard), 1);
    else ++it->second;
}

std::uint64_t uiThreadViolations(std::string_view guard) {
    std::lock_guard g(roles().mutex);
    if (guard.empty()) {
        std::uint64_t n = 0;
        for (const auto& [k, v] : roles().violations) n += v;
        return n;
    }
    auto it = roles().violations.find(guard);
    return it == roles().violations.end() ? 0 : it->second;
}

void resetUiThreadViolations() {
    std::lock_guard g(roles().mutex);
    roles().violations.clear();
}

}  // namespace mg::jobs
