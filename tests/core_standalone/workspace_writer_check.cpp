// Qt-free single writer queue check (MG-324): links only mg_core, runs in every preset including core-only.
// Concurrent clients commit through one writer thread (retrying when stale) while readers read snapshots on their own
// threads; the resulting history is a gap-free ordered chain. Also: FIFO order on the writer thread, non-blocking
// submission while a slow job runs, a UI heartbeat, the bound, stop/drain, exceptions and factory failure.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <thread>
#include <vector>

#include "midigenesis/workspace/writer_queue.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using Clock = std::chrono::steady_clock;

mg::Composition scoreWith(int client, int i) {
    mg::Composition c;
    c.title = "Writer";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.start = i * 10;
    n.duration = 120;
    n.pitch = 36 + (client * 13 + i) % 80;
    n.velocity = 1 + (client * 31 + i * 7) % 126;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

StoreFactory sharedMemory(std::shared_ptr<MemoryWorkspaceStore> store) {
    return [store]() -> mg::Result<std::shared_ptr<WorkspaceStore>> { return std::shared_ptr<WorkspaceStore>(store); };
}

int checkConcurrentOrderedRevisions() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "concurrency").ok());
    auto q = WriterQueue::start(sharedMemory(mem));
    CHECK(q.ok());
    WriterQueue& queue = *q.value();
    constexpr int kClients = 4, kPerClient = 25, kReaders = 4;
    std::atomic<int> committed{0}, staleRetries{0}, otherErrors{0}, offWriterThread{0};
    std::atomic<bool> writersDone{false};
    std::atomic<int> readerProblems{0}, readerSnapshots{0};
    std::vector<std::thread> threads;
    for (int c = 0; c < kClients; ++c)
        threads.emplace_back([&, c] {
            for (int i = 0; i < kPerClient; ++i) {
                for (;;) {
                    auto snap = queue.snapshot("main").get();
                    if (!snap.ok()) { ++otherErrors; return; }
                    ChangeRequest r;
                    r.branch = "main";
                    r.baseToken = snap->token.str();
                    r.proposed = envelopeFromScore(scoreWith(c, i)).value();
                    r.reason = "client edit";
                    const std::thread::id writer = queue.writerThread();
                    auto res = queue.submit<CommitResult>([r, writer, &offWriterThread](WorkspaceService& s) {
                        if (std::this_thread::get_id() != writer) ++offWriterThread;
                        return s.commit(r, Actor::user());
                    }).get();
                    if (res.ok()) { ++committed; break; }
                    if (res.error().code == "ws.service.stale") { ++staleRetries; continue; }
                    ++otherErrors;
                    return;
                }
            }
        });
    for (int rdr = 0; rdr < kReaders; ++rdr)
        threads.emplace_back([&] {
            auto reader = openReader(sharedMemory(mem));
            if (!reader.ok()) { ++readerProblems; return; }
            std::uint64_t last = 0;
            while (!writersDone) {
                auto s = reader->service.snapshot("main");
                if (!s.ok() || s->token.sequence < last || envelopeHash(s->envelope) != s->token.contentHash) ++readerProblems;
                if (s.ok()) last = s->token.sequence;
                ++readerSnapshots;
            }
        });
    for (int c = 0; c < kClients; ++c) threads[static_cast<std::size_t>(c)].join();
    writersDone = true;
    for (std::size_t i = kClients; i < threads.size(); ++i) threads[i].join();
    CHECK(otherErrors == 0 && readerProblems == 0 && offWriterThread == 0);
    CHECK(committed == kClients * kPerClient);
    CHECK(readerSnapshots > 0);
    // The chain: sequences 1..101 newest first, each linked to its predecessor.
    auto reader = openReader(sharedMemory(mem)).value();
    auto hist = reader.service.history("main", 1000).value();
    CHECK(hist.size() == static_cast<std::size_t>(kClients * kPerClient + 1));
    for (std::size_t i = 0; i < hist.size(); ++i) {
        CHECK(hist[i].record.sequence == hist.size() - i);
        if (i + 1 < hist.size()) CHECK(hist[i].record.parents.size() == 1 && hist[i].record.parents[0] == hist[i + 1].record.id);
    }
    std::printf("concurrent: %d commits, %d stale retries, %d reader snapshots\n", committed.load(), staleRetries.load(),
                readerSnapshots.load());
    return 0;
}

// One trial: FIFO order and completion are checked every time; the three load-sensitive measurements (longest submit,
// whether the slow job was still running after the submissions, longest heartbeat gap) are returned to the caller.
int fifoAndNonBlockingTrial(double& maxSubmitMs, bool& notWaited, double& maxGapMs) {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "fifo").ok());
    auto queue = WriterQueue::start(sharedMemory(mem)).take();
    CHECK(queue->writerThread() != std::this_thread::get_id());
    // A slow job, then many submissions from this ("UI") thread: each returns immediately.
    std::atomic<bool> slowStarted{false};
    auto slow = queue->submit<int>([&](WorkspaceService&) -> mg::Result<int> {
        slowStarted = true;
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return 0;
    });
    while (!slowStarted) std::this_thread::yield();
    std::vector<int> order;
    std::mutex orderMutex;
    std::vector<std::future<mg::Result<int>>> futures;
    maxSubmitMs = 0;
    for (int i = 0; i < 50; ++i) {
        const auto t0 = Clock::now();
        futures.push_back(queue->submit<int>([&, i](WorkspaceService&) -> mg::Result<int> {
            std::lock_guard g(orderMutex);
            order.push_back(i);
            return i;
        }));
        maxSubmitMs = std::max(maxSubmitMs, std::chrono::duration<double, std::milli>(Clock::now() - t0).count());
    }
    notWaited = slow.wait_for(std::chrono::seconds(0)) != std::future_status::ready;  // still running: we did not wait
    for (auto& f : futures) CHECK(f.get().ok());
    CHECK(slow.get().ok());
    for (int i = 0; i < 50; ++i) CHECK(order[static_cast<std::size_t>(i)] == i);  // FIFO
    CHECK(queue->completed() == 51 && queue->pending() == 0);
    // Heartbeat: a 5 ms UI loop keeps ticking while the writer is busy with slow jobs.
    std::vector<std::future<mg::Result<int>>> busy;
    for (int i = 0; i < 10; ++i)
        busy.push_back(queue->submit<int>([](WorkspaceService&) -> mg::Result<int> {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            return 0;
        }));
    maxGapMs = 0;
    auto prev = Clock::now();
    for (int tick = 0; tick < 60; ++tick) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        (void)queue->pending();
        const auto now = Clock::now();
        maxGapMs = std::max(maxGapMs, std::chrono::duration<double, std::milli>(now - prev).count());
        prev = now;
    }
    for (auto& f : busy) CHECK(f.get().ok());
    return 0;
}

// Load-robust timing (chore C8, 2026-12-06): the bounds (submit < 20 ms while the slow job runs, heartbeat gap < 100 ms)
// are wall-clock latencies, so a thread that waits for a core under parallel ctest and build load can exceed them
// although nothing blocked (core.workspace_writer_standalone failed with maxGapMs >= 100 under load). A trial whose
// timing misses a bound is run again, up to three trials; the check fails only when every trial misses. A submission
// or heartbeat that really blocks on the writer waits for the 300 ms / 30 ms jobs in every trial and still fails.
int checkFifoAndNonBlocking() {
    double maxSubmitMs = 0, maxGapMs = 0;
    bool notWaited = false, timingOk = false;
    for (int trial = 1; trial <= 3 && !timingOk; ++trial) {
        if (fifoAndNonBlockingTrial(maxSubmitMs, notWaited, maxGapMs)) return 1;
        timingOk = maxSubmitMs < 20.0 && notWaited && maxGapMs < 100.0;
        std::printf("non-blocking trial %d: max submit %.3f ms, slow job still running %s, max heartbeat gap %.3f ms "
                    "(bounds 20 / yes / 100 ms)\n",
                    trial, maxSubmitMs, notWaited ? "yes" : "no", maxGapMs);
    }
    CHECK(timingOk);
    return 0;
}

int checkBoundStopExceptionFactory() {
    auto mem = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WorkspaceService::create(*mem, "lifecycle").ok());
    WriterQueueOptions small;
    small.maxQueued = 2;
    auto queue = WriterQueue::start(sharedMemory(mem), small).take();
    std::atomic<bool> release{false}, started{false};
    auto blocker = queue->submit<int>([&](WorkspaceService&) -> mg::Result<int> {
        started = true;
        while (!release) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return 1;
    });
    while (!started) std::this_thread::yield();
    auto a = queue->submit<int>([](WorkspaceService&) -> mg::Result<int> { return 2; });
    auto b = queue->submit<int>([](WorkspaceService&) -> mg::Result<int> { throw std::runtime_error("boom"); });
    auto full = queue->submit<int>([](WorkspaceService&) -> mg::Result<int> { return 3; });
    CHECK(full.wait_for(std::chrono::seconds(0)) == std::future_status::ready);  // refused at once
    CHECK(full.get().error().code == "ws.queue.full");
    release = true;
    CHECK(blocker.get().value() == 1 && a.get().value() == 2);
    auto bres = b.get();
    CHECK(!bres.ok() && bres.error().code == "ws.queue.exception");
    // The queue keeps working after an exception; queued jobs drain on stop; later submissions are refused.
    std::atomic<int> drained{0};
    std::vector<std::future<mg::Result<int>>> last;
    for (int i = 0; i < 2; ++i)
        last.push_back(queue->submit<int>([&](WorkspaceService&) -> mg::Result<int> {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            ++drained;
            return 0;
        }));
    queue->stop();
    CHECK(drained == 2);
    for (auto& f : last) CHECK(f.get().ok());
    auto after = queue->submit<int>([](WorkspaceService&) -> mg::Result<int> { return 0; });
    CHECK(after.get().error().code == "ws.queue.stopped");
    queue->stop();  // idempotent
    // Options and factory failures.
    WriterQueueOptions zero;
    zero.maxQueued = 0;
    CHECK(WriterQueue::start(sharedMemory(mem), zero).error().code == "ws.queue.options");
    StoreFactory failing = []() -> mg::Result<std::shared_ptr<WorkspaceStore>> {
        return mg::Result<std::shared_ptr<WorkspaceStore>>::fail("ws.store.open", "cannot open");
    };
    CHECK(WriterQueue::start(failing).error().code == "ws.store.open");
    auto empty = std::make_shared<MemoryWorkspaceStore>();
    CHECK(WriterQueue::start(sharedMemory(empty)).error().code == "ws.service.no_workspace");
    // Convenience submissions go through the same service.
    auto q2 = WriterQueue::start(sharedMemory(mem)).take();
    auto br = q2->createBranch("alt", BranchKind::Alternative, "main", Actor::user()).get();
    CHECK(br.ok());
    auto cp = q2->checkpoint("main", CheckpointReason::Close, std::string("draft"), Actor::user()).get();
    CHECK(cp.ok());
    auto head = q2->snapshot("main").get().value();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head.token.str();
    r.proposed = envelopeFromScore(scoreWith(9, 9)).value();
    r.reason = "x";
    auto c1 = q2->commit(r, Actor::user()).get();
    CHECK(c1.ok());
    CHECK(q2->commit(r, Actor::user()).get().error().code == "ws.service.stale");  // no retry, no rebase
    auto undo = q2->restore("main", c1->token.str(), head.revision.id.str(), ChangeKind::Undo, "undo", Actor::user()).get();
    CHECK(undo.ok() && undo->token.contentHash == head.token.contentHash);
    return 0;
}

int runAll() {
    if (checkConcurrentOrderedRevisions()) return 1;
    if (checkFifoAndNonBlocking()) return 1;
    if (checkBoundStopExceptionFactory()) return 1;
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_writer_core_check) {
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_writer_check: OK\n");
    return 0;
}
