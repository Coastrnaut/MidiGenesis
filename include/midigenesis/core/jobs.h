#pragma once
// Bounded asynchronous jobs and thread roles (MG-547). Contract: specs/547-mg-547-async-jobs/contracts/job-scheduler.md;
// decision: autocreator.md section 4 ("UI thread only paints and processes input; no provider or generation work on it").
// - JobScheduler: a fixed number of worker threads (1..16) and a bounded waiting queue (1..4096). A submission to a full
//   queue is refused at once (jobs.queue.full), never blocks the caller. Waiting jobs start by priority (interactive,
//   normal, background), first in first out within a priority. Each job has a cancellation token: cancelling a waiting job
//   removes it (its body never runs); cancelling a running job sets the token the body polls (cooperative; threads are
//   never killed). The done callback runs exactly once per accepted job with the final state, on a worker thread (or on
//   the thread calling cancel()/shutdown() for a job that never started). shutdown() (also the destructor) refuses new
//   jobs, cancels waiting ones, sets the tokens of running ones and joins the workers.
// - Thread roles: the application registers its UI thread; guard points (the network transport, song generation) ask
//   onUiThread() and refuse or record. Without a registration every check answers false (command line, core tests).
// Part of mg_core: no Qt, no network.
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::jobs {

enum class Priority { Interactive = 0, Normal = 1, Background = 2 };
enum class JobState { Queued, Running, Done, Failed, Cancelled };
std::string_view priorityName(Priority p);  // interactive | normal | background
std::string_view jobStateName(JobState s);  // queued | running | done | failed | cancelled

inline constexpr std::size_t kMaxWorkers = 16;
inline constexpr std::size_t kMaxQueued = 4096;
inline constexpr std::size_t kDefaultQueued = 64;
inline constexpr std::size_t kDefaultMaxWorkers = 4;
inline constexpr std::size_t kFinishedKept = 1024;  // final states remembered for state()

// clamp(logical processors - 1, 1, 4): leaves the UI thread and the workspace writer a core each.
std::size_t defaultWorkerCount();

struct SchedulerOptions {
    std::size_t workers = defaultWorkerCount();
    std::size_t maxQueued = kDefaultQueued;
};
Status validateSchedulerOptions(const SchedulerOptions& o);  // jobs.options

class CancelToken {
public:
    CancelToken() : flag_(std::make_shared<std::atomic<bool>>(false)) {}
    bool cancelled() const { return flag_->load(std::memory_order_acquire); }
    void cancel() const { flag_->store(true, std::memory_order_release); }

private:
    std::shared_ptr<std::atomic<bool>> flag_;
};

using JobBody = std::function<void(const CancelToken&)>;
using JobDone = std::function<void(std::uint64_t id, JobState final, const std::string& error)>;

struct SchedulerStats {
    std::size_t workers = 0;
    std::size_t running = 0, queued = 0;
    std::size_t peakRunning = 0, peakQueued = 0;
    std::uint64_t accepted = 0, refused = 0, done = 0, failed = 0, cancelled = 0, cancelledBeforeStart = 0;
};

class JobScheduler {
public:
    // Errors: jobs.options.
    static Result<std::unique_ptr<JobScheduler>> start(SchedulerOptions options = {});
    ~JobScheduler();
    JobScheduler(const JobScheduler&) = delete;
    JobScheduler& operator=(const JobScheduler&) = delete;

    // Errors: jobs.queue.full, jobs.stopped, jobs.body (empty body).
    Result<std::uint64_t> submit(std::string name, Priority priority, JobBody body, JobDone done = {});
    bool cancel(std::uint64_t id);                          // true when the job was waiting or running
    std::optional<JobState> state(std::uint64_t id) const;  // nullopt: unknown or forgotten
    SchedulerStats stats() const;
    void shutdown();  // idempotent; must not be called from a job body

private:
    struct Job {
        std::uint64_t id = 0;
        std::string name;
        Priority priority = Priority::Normal;
        JobBody body;
        JobDone done;
        CancelToken token;
    };
    JobScheduler() = default;
    void loop();
    void remember(std::uint64_t id, JobState s);  // under mutex_

    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Job> queues_[3];
    std::map<std::uint64_t, CancelToken> running_;
    std::map<std::uint64_t, JobState> finished_;
    std::deque<std::uint64_t> finishedOrder_;
    std::vector<std::thread> threads_;
    SchedulerStats stats_;
    std::size_t maxQueued_ = kDefaultQueued;
    std::uint64_t next_ = 1;
    bool stopping_ = false;
};

// ---- thread roles ----
void registerUiThread();    // the calling thread is the UI thread (replaces an earlier registration)
void unregisterUiThread();  // tests
bool onUiThread();          // false when nothing is registered
// Records an entry of `guard` on the registered UI thread (no-op elsewhere). Guards: "transport.http",
// "generation.composeSong".
void noteUiThreadEntry(std::string_view guard);
std::uint64_t uiThreadViolations(std::string_view guard = {});  // empty: all guards
void resetUiThreadViolations();

}  // namespace mg::jobs
