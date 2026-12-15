#pragma once
// Single writer queue (MG-324). Contract: specs/324-mg-324-single-writer-queue/contracts/writer-queue.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Commit path": single serialized writer on a thread-owned connection).
// Thread and transaction rules:
// - One writer thread per workspace. It calls the storage factory and WorkspaceService::open itself, so a thread-owned
//   connection (MG-323) is created, used and destroyed on that thread only.
// - Every mutation is a job run on the writer thread, one at a time, in submission order. A job owns the service for
//   its duration and opens/finishes its own transactions through it; jobs never overlap.
// - Submitting never waits for execution (O(1) under a mutex) and returns a std::future; the queue is bounded and a
//   full queue refuses at once (ws.queue.full). The queue never calls back into the submitting thread.
// - Stale commits are returned to the submitter (ws.service.stale); the queue never retries or rebases.
// - Reader threads open their own store and service with openReader() on their own thread.
// - stop() (also run by the destructor) refuses new jobs (ws.queue.stopped), drains queued jobs and joins.
// Part of mg_core: no Qt, no network.
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/durability.h"
#include "midigenesis/workspace/read_model.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

// Creates (or returns) the storage handle for the calling thread.
using StoreFactory = std::function<Result<std::shared_ptr<WorkspaceStore>>()>;

struct WriterQueueOptions {
    std::size_t maxQueued = 1024;  // 1..65536
};

class WriterQueue {
public:
    // Starts the writer thread, opens the store and the service on it and returns once that succeeded or failed.
    // Errors: ws.queue.options, the factory's error, WorkspaceService::open errors.
    static Result<std::unique_ptr<WriterQueue>> start(StoreFactory factory, WriterQueueOptions options = {});
    ~WriterQueue();
    WriterQueue(const WriterQueue&) = delete;
    WriterQueue& operator=(const WriterQueue&) = delete;

    template <class T>
    std::future<Result<T>> submit(std::function<Result<T>(WorkspaceService&)> job) {
        auto promise = std::make_shared<std::promise<Result<T>>>();
        std::future<Result<T>> future = promise->get_future();
        auto task = [this, promise, job = std::move(job)](WorkspaceService* service, const Error* refused) {
            if (refused) {
                promise->set_value(Result<T>(*refused));
                return;
            }
            std::optional<Result<T>> result;
            try {
                result.emplace(job(*service));
            } catch (const std::exception& e) {
                result.emplace(Result<T>::fail("ws.queue.exception", std::string("job failed: ") + e.what()));
            } catch (...) {
                result.emplace(Result<T>::fail("ws.queue.exception", "job failed with an unknown exception"));
            }
            // Counted before the future becomes ready: a submitter that has its result always sees the job in completed().
            noteCompleted();
            promise->set_value(std::move(*result));
        };
        if (auto refused = enqueue(std::move(task))) task_refused(*refused, promise);
        return future;
    }

    std::future<Result<CommitResult>> commit(ChangeRequest request, Actor caller);
    std::future<Result<CommitResult>> restore(std::string branch, std::string baseToken, std::string target, ChangeKind kind,
                                              std::string reason, Actor caller);
    std::future<Result<BranchRecord>> createBranch(std::string name, BranchKind kind, std::string from, Actor caller);
    std::future<Result<CheckpointRecord>> checkpoint(std::string branch, CheckpointReason reason, std::optional<std::string> draft,
                                                     Actor caller);
    std::future<Result<Snapshot>> snapshot(std::string branch);

    // MG-326: after a successful commit, restore or createBranch submitted through the methods above, the writer
    // thread snapshots the affected branch and publishes it (strictly after the commit). nullptr disables. Set it
    // before submitting work; the publisher must outlive the queue or be cleared first.
    void setPublisher(ReadModelPublisher* publisher);
    // MG-337: commit, restore, createBranch and checkpoint jobs submitted through the methods above call
    // tracker->beginSave() when they start on the writer thread and tracker->finish(result) after the service
    // returned, i.e. strictly after the store commit (or its failure). nullptr disables. The tracker must outlive the
    // queue or be cleared first.
    void setSaveTracker(SaveTracker* tracker);

    // Refuses new jobs, runs the queued ones, joins the writer thread. Idempotent; must not be called from a job.
    void stop();
    std::thread::id writerThread() const { return writerId_; }
    std::size_t pending() const;
    // Jobs that ran (a job is counted before its future becomes ready).
    std::uint64_t completed() const;

private:
    using Job = std::function<void(WorkspaceService*, const Error*)>;
    WriterQueue() = default;
    // Returns the refusal (full/stopped) or nullopt when queued.
    std::optional<Error> enqueue(Job job);
    template <class T>
    static void task_refused(const Error& e, const std::shared_ptr<std::promise<Result<T>>>& p) {
        p->set_value(Result<T>(e));
    }
    void run(StoreFactory factory, std::promise<Status> opened);
    void noteCompleted();

    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Job> jobs_;
    std::size_t maxQueued_ = 1024;
    bool stopping_ = false;
    std::uint64_t completed_ = 0;
    std::thread thread_;
    std::thread::id writerId_;
    std::atomic<ReadModelPublisher*> publisher_{nullptr};
    std::atomic<SaveTracker*> tracker_{nullptr};
};

// A reader's own store handle and service, opened on the calling thread (never the writer's handle).
struct ReaderService {
    std::shared_ptr<WorkspaceStore> store;
    WorkspaceService service;
};
Result<ReaderService> openReader(const StoreFactory& factory);

}  // namespace mg::ws
