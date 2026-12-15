// Single writer queue (MG-324). See include/midigenesis/workspace/writer_queue.h.
#include "midigenesis/workspace/writer_queue.h"

#include <utility>

namespace mg::ws {

Result<std::unique_ptr<WriterQueue>> WriterQueue::start(StoreFactory factory, WriterQueueOptions options) {
    using R = Result<std::unique_ptr<WriterQueue>>;
    if (options.maxQueued < 1 || options.maxQueued > 65536) return R::fail("ws.queue.options", "maxQueued must be 1..65536");
    if (!factory) return R::fail("ws.queue.options", "a storage factory is required");
    std::unique_ptr<WriterQueue> q(new WriterQueue());
    q->maxQueued_ = options.maxQueued;
    std::promise<Status> opened;
    auto openedFuture = opened.get_future();
    q->thread_ = std::thread(&WriterQueue::run, q.get(), std::move(factory), std::move(opened));
    q->writerId_ = q->thread_.get_id();
    Status s = openedFuture.get();
    if (!s.ok()) {
        q->thread_.join();  // the thread has already returned
        q->stopping_ = true;
        return s.error();
    }
    return q;
}

void WriterQueue::run(StoreFactory factory, std::promise<Status> opened) {
    // The store and the service are created, used and destroyed on this thread only.
    std::shared_ptr<WorkspaceStore> store;
    std::optional<WorkspaceService> service;
    {
        auto st = factory();
        if (!st.ok()) {
            opened.set_value(st.error());
            return;
        }
        store = std::move(st).take();
        auto svc = WorkspaceService::open(*store);
        if (!svc.ok()) {
            opened.set_value(svc.error());
            return;
        }
        service.emplace(std::move(svc).take());
    }
    opened.set_value(okStatus());
    for (;;) {
        Job job;
        {
            std::unique_lock lock(mutex_);
            wake_.wait(lock, [&] { return stopping_ || !jobs_.empty(); });
            if (jobs_.empty()) break;  // stopping and drained
            job = std::move(jobs_.front());
            jobs_.pop_front();
        }
        job(&*service, nullptr);  // the job catches its own exceptions and counts itself before its result (see submit)
    }
    service.reset();
    store.reset();
}

std::optional<Error> WriterQueue::enqueue(Job job) {
    {
        std::lock_guard lock(mutex_);
        if (stopping_) return Error{"ws.queue.stopped", "the workspace writer has stopped"};
        if (jobs_.size() >= maxQueued_) return Error{"ws.queue.full", "the workspace writer queue is full"};
        jobs_.push_back(std::move(job));
    }
    wake_.notify_one();
    return std::nullopt;
}

void WriterQueue::stop() {
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_all();
    if (thread_.joinable() && std::this_thread::get_id() != writerId_) thread_.join();
}

WriterQueue::~WriterQueue() { stop(); }

std::size_t WriterQueue::pending() const {
    std::lock_guard lock(mutex_);
    return jobs_.size();
}

void WriterQueue::noteCompleted() {
    std::lock_guard lock(mutex_);
    ++completed_;
}

std::uint64_t WriterQueue::completed() const {
    std::lock_guard lock(mutex_);
    return completed_;
}

namespace {
// MG-337: a mutation job is "saving" from the moment it runs on the writer thread; it is finished with the service's
// result, which exists only after the store commit returned (or failed).
template <class T, class F>
Result<T> tracked(SaveTracker* tracker, F&& run) {
    if (tracker) tracker->beginSave();
    Result<T> r = run();
    if (tracker) tracker->finish(r);
    return r;
}

// MG-326: publish the branch's committed head (a verified snapshot taken on the writer thread, after the commit).
// A snapshot failure leaves the commit result unchanged; the next successful publication supersedes.
void publishBranch(ReadModelPublisher* publisher, WorkspaceService& s, const std::string& branch) {
    if (!publisher) return;
    auto snap = s.snapshot(branch);
    if (snap.ok()) publisher->publish(buildReadModel(snap.value()));
}
}  // namespace

void WriterQueue::setPublisher(ReadModelPublisher* publisher) { publisher_ = publisher; }
void WriterQueue::setSaveTracker(SaveTracker* tracker) { tracker_ = tracker; }

std::future<Result<CommitResult>> WriterQueue::commit(ChangeRequest request, Actor caller) {
    return submit<CommitResult>([this, request = std::move(request), caller = std::move(caller)](WorkspaceService& s) {
        auto r = tracked<CommitResult>(tracker_.load(), [&] { return s.commit(request, caller); });
        if (r.ok()) publishBranch(publisher_.load(), s, request.branch);
        return r;
    });
}

std::future<Result<CommitResult>> WriterQueue::restore(std::string branch, std::string baseToken, std::string target, ChangeKind kind,
                                                       std::string reason, Actor caller) {
    return submit<CommitResult>([=, this](WorkspaceService& s) {
        auto r = tracked<CommitResult>(tracker_.load(), [&] { return s.restore(branch, baseToken, target, kind, reason, caller); });
        if (r.ok()) publishBranch(publisher_.load(), s, branch);
        return r;
    });
}

std::future<Result<BranchRecord>> WriterQueue::createBranch(std::string name, BranchKind kind, std::string from, Actor caller) {
    return submit<BranchRecord>([=, this](WorkspaceService& s) {
        auto r = tracked<BranchRecord>(tracker_.load(), [&] { return s.createBranch(name, kind, from, caller); });
        if (r.ok()) publishBranch(publisher_.load(), s, r->name);
        return r;
    });
}

std::future<Result<CheckpointRecord>> WriterQueue::checkpoint(std::string branch, CheckpointReason reason, std::optional<std::string> draft,
                                                              Actor caller) {
    return submit<CheckpointRecord>([=, this](WorkspaceService& s) {
        return tracked<CheckpointRecord>(tracker_.load(), [&] { return s.checkpoint(branch, reason, draft, caller); });
    });
}

std::future<Result<Snapshot>> WriterQueue::snapshot(std::string branch) {
    return submit<Snapshot>([branch = std::move(branch)](WorkspaceService& s) { return s.snapshot(branch); });
}

Result<ReaderService> openReader(const StoreFactory& factory) {
    if (!factory) return Result<ReaderService>::fail("ws.queue.options", "a storage factory is required");
    auto st = factory();
    if (!st.ok()) return st.error();
    std::shared_ptr<WorkspaceStore> store = std::move(st).take();
    auto svc = WorkspaceService::open(*store);
    if (!svc.ok()) return svc.error();
    return ReaderService{std::move(store), std::move(svc).take()};
}

}  // namespace mg::ws
