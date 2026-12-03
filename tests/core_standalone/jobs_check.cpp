// MG-547 Qt-free check of the bounded job scheduler and thread roles: worker bound (measured peak), bounded queue
// refusal, priority order, cancel before start never runs the body, cooperative cancel of running jobs with measured
// cancel-to-stop latency (p50/p95/max over 50 jobs), exceptions, shutdown with waiting and running jobs, UI-thread
// guard records. Prints the measurements (evidence). Exit 0 and "jobs_check: OK".
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/jobs.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::jobs;
using Clock = std::chrono::steady_clock;

namespace {

static_assert(kMaxWorkers == 16 && kMaxQueued == 4096 && kDefaultQueued == 64);
static_assert(static_cast<int>(Priority::Interactive) < static_cast<int>(Priority::Normal) &&
              static_cast<int>(Priority::Normal) < static_cast<int>(Priority::Background));

// A latch the test opens: jobs block on it to saturate the workers deterministically.
struct Gate {
    std::promise<void> p;
    std::shared_future<void> f = p.get_future().share();
    void open() { p.set_value(); }
};

bool waitUntil(const std::function<bool()>& pred, int ms = 10000) {
    const auto end = Clock::now() + std::chrono::milliseconds(ms);
    while (!pred()) {
        if (Clock::now() > end) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return true;
}

double pct(std::vector<double> v, double q) {
    std::sort(v.begin(), v.end());
    const std::size_t rank = static_cast<std::size_t>(std::max(1.0, std::ceil(q * double(v.size()))));
    return v[std::min(rank, v.size()) - 1];
}

int checkOptions() {
    CHECK(validateSchedulerOptions({1, 1}).ok() && validateSchedulerOptions({16, 4096}).ok());
    for (SchedulerOptions bad : {SchedulerOptions{0, 64}, SchedulerOptions{17, 64}, SchedulerOptions{4, 0}, SchedulerOptions{4, 4097}}) {
        auto st = validateSchedulerOptions(bad);
        CHECK(!st.ok() && st.error().code == "jobs.options");
        auto s = JobScheduler::start(bad);
        CHECK(!s.ok() && s.error().code == "jobs.options");
    }
    const std::size_t d = defaultWorkerCount();
    CHECK(d >= 1 && d <= kDefaultMaxWorkers);
    CHECK(priorityName(Priority::Background) == "background" && jobStateName(JobState::Cancelled) == "cancelled");
    return 0;
}

int checkBoundsAndRefusal() {
    auto s = JobScheduler::start({3, 5});
    CHECK(s.ok());
    auto& sch = *s.value();
    Gate gate;
    std::atomic<int> concurrent{0}, peak{0};
    auto body = [&](const CancelToken&) {
        const int now = ++concurrent;
        int p = peak.load();
        while (now > p && !peak.compare_exchange_weak(p, now)) {}
        gate.f.wait();
        --concurrent;
    };
    std::vector<std::uint64_t> ids;
    for (int i = 0; i < 3; ++i) {
        auto id = sch.submit("block", Priority::Normal, body);
        CHECK(id.ok());
        ids.push_back(id.value());
    }
    CHECK(waitUntil([&] { return sch.stats().running == 3; }));
    for (int i = 0; i < 5; ++i) CHECK(sch.submit("wait", Priority::Normal, body).ok());
    CHECK(sch.stats().queued == 5 && sch.state(ids[0]) == JobState::Running);
    const auto t0 = Clock::now();
    auto full = sch.submit("one too many", Priority::Interactive, body);
    const double refuseMs = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
    CHECK(!full.ok() && full.error().code == "jobs.queue.full");
    CHECK(refuseMs < 50.0);  // refused at once, never blocks the caller
    gate.open();
    CHECK(waitUntil([&] { return sch.stats().done == 8; }));
    const auto st = sch.stats();
    std::printf("bounds: workers 3, queue 5: peak running %zu (measured by the bodies %d), peak waiting %zu, refused %llu, "
                "refusal took %.3f ms\n",
                st.peakRunning, peak.load(), st.peakQueued, static_cast<unsigned long long>(st.refused), refuseMs);
    CHECK(st.peakRunning == 3 && peak.load() == 3 && st.peakQueued == 5 && st.refused == 1);
    CHECK(sch.state(ids[0]) == JobState::Done);
    auto empty = sch.submit("empty", Priority::Normal, JobBody{});
    CHECK(!empty.ok() && empty.error().code == "jobs.body");
    return 0;
}

int checkPriority() {
    auto s = JobScheduler::start({1, 64});
    CHECK(s.ok());
    auto& sch = *s.value();
    Gate gate;
    std::mutex m;
    std::vector<std::string> order;
    CHECK(sch.submit("blocker", Priority::Normal, [&](const CancelToken&) { gate.f.wait(); }).ok());
    CHECK(waitUntil([&] { return sch.stats().running == 1; }));
    auto rec = [&](std::string n) { return [&, n](const CancelToken&) { std::lock_guard g(m); order.push_back(n); }; };
    const std::vector<std::pair<std::string, Priority>> plan = {{"b1", Priority::Background}, {"n1", Priority::Normal},
                                                                {"i1", Priority::Interactive}, {"b2", Priority::Background},
                                                                {"n2", Priority::Normal}, {"i2", Priority::Interactive}};
    for (const auto& [n, p] : plan) CHECK(sch.submit(n, p, rec(n)).ok());
    gate.open();
    CHECK(waitUntil([&] { return sch.stats().done == 7; }));
    const std::vector<std::string> want = {"i1", "i2", "n1", "n2", "b1", "b2"};
    CHECK(order == want);
    std::printf("priority: start order i1 i2 n1 n2 b1 b2 (interactive, normal, background; FIFO within)\n");
    return 0;
}

int checkCancelBeforeStart() {
    auto s = JobScheduler::start({1, 64});
    CHECK(s.ok());
    auto& sch = *s.value();
    Gate gate;
    CHECK(sch.submit("blocker", Priority::Normal, [&](const CancelToken&) { gate.f.wait(); }).ok());
    CHECK(waitUntil([&] { return sch.stats().running == 1; }));
    std::atomic<int> ran{0}, doneCalls{0};
    JobState seen = JobState::Queued;
    std::vector<std::uint64_t> ids;
    for (int i = 0; i < 20; ++i) {
        auto id = sch.submit("victim", Priority::Normal, [&](const CancelToken&) { ++ran; },
                             [&](std::uint64_t, JobState f, const std::string&) { seen = f; ++doneCalls; });
        CHECK(id.ok());
        ids.push_back(id.value());
    }
    for (auto id : ids) CHECK(sch.cancel(id));
    CHECK(!sch.cancel(ids[0]) && !sch.cancel(999999));  // already final / unknown: no effect
    gate.open();
    CHECK(waitUntil([&] { return sch.stats().done == 1; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    CHECK(ran.load() == 0 && doneCalls.load() == 20 && seen == JobState::Cancelled);
    CHECK(sch.state(ids[5]) == JobState::Cancelled && sch.stats().cancelledBeforeStart == 20);
    std::printf("cancel before start: 20 cancelled, bodies run 0, done callbacks 20 (cancelled)\n");
    return 0;
}

int checkCancelRunningLatency() {
    auto s = JobScheduler::start({4, 64});
    CHECK(s.ok());
    auto& sch = *s.value();
    std::vector<double> lat;
    for (int i = 0; i < 50; ++i) {
        auto started = std::make_shared<std::atomic<bool>>(false);
        auto fin = std::make_shared<std::promise<std::pair<JobState, Clock::time_point>>>();
        auto f = fin->get_future();
        auto id = sch.submit(
            "cooperative", Priority::Normal,
            [started](const CancelToken& t) {
                *started = true;
                while (!t.cancelled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));  // checks every 1 ms
            },
            [fin](std::uint64_t, JobState st, const std::string&) { fin->set_value({st, Clock::now()}); });
        CHECK(id.ok());
        CHECK(waitUntil([&] { return started->load(); }));
        const auto c0 = Clock::now();
        CHECK(sch.cancel(id.value()));
        CHECK(f.wait_for(std::chrono::seconds(5)) == std::future_status::ready);  // sanity bound against a hang
        const auto [st, t1] = f.get();
        CHECK(st == JobState::Cancelled);
        lat.push_back(std::chrono::duration<double, std::milli>(t1 - c0).count());
    }
    std::printf("cancel running (body polls every 1 ms, 50 jobs): cancel-to-stop p50 %.3f ms, p95 %.3f ms, max %.3f ms\n",
                pct(lat, 0.5), pct(lat, 0.95), *std::max_element(lat.begin(), lat.end()));
    CHECK(sch.stats().cancelled == 50 && sch.stats().cancelledBeforeStart == 0);
    return 0;
}

int checkExceptionAndShutdown() {
    auto s = JobScheduler::start({2, 64});
    CHECK(s.ok());
    auto& sch = *s.value();
    std::string err;
    std::promise<JobState> p;
    CHECK(sch.submit("throws", Priority::Normal, [](const CancelToken&) { throw std::runtime_error("boom"); },
                     [&](std::uint64_t, JobState st, const std::string& e) { err = e; p.set_value(st); })
              .ok());
    CHECK(p.get_future().get() == JobState::Failed && err == "boom");
    CHECK(sch.submit("after", Priority::Normal, [](const CancelToken&) {}).ok());  // the worker survived
    CHECK(waitUntil([&] { return sch.stats().done == 1; }));

    // Shutdown: 2 running (cooperative), 3 waiting.
    std::atomic<int> runningStarted{0}, waitingRan{0}, cancelledDone{0};
    for (int i = 0; i < 2; ++i)
        CHECK(sch.submit("long", Priority::Normal,
                         [&](const CancelToken& t) {
                             ++runningStarted;
                             while (!t.cancelled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
                         },
                         [&](std::uint64_t, JobState st, const std::string&) { if (st == JobState::Cancelled) ++cancelledDone; })
                  .ok());
    CHECK(waitUntil([&] { return runningStarted.load() == 2; }));
    for (int i = 0; i < 3; ++i)
        CHECK(sch.submit("waiting", Priority::Background, [&](const CancelToken&) { ++waitingRan; },
                         [&](std::uint64_t, JobState st, const std::string&) { if (st == JobState::Cancelled) ++cancelledDone; })
                  .ok());
    const auto t0 = Clock::now();
    sch.shutdown();
    const double ms = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
    CHECK(waitingRan.load() == 0 && cancelledDone.load() == 5);
    const auto st = sch.stats();
    CHECK(st.running == 0 && st.queued == 0);
    auto late = sch.submit("late", Priority::Normal, [](const CancelToken&) {});
    CHECK(!late.ok() && late.error().code == "jobs.stopped");
    sch.shutdown();  // idempotent
    std::printf("shutdown: 2 running asked to stop and joined, 3 waiting cancelled without running, took %.3f ms\n", ms);
    return 0;
}

int checkThreadRoles() {
    resetUiThreadViolations();
    unregisterUiThread();
    CHECK(!onUiThread());
    noteUiThreadEntry("generation.composeSong");
    CHECK(uiThreadViolations() == 0);  // nothing registered: inactive
    registerUiThread();
    CHECK(onUiThread());
    noteUiThreadEntry("generation.composeSong");
    noteUiThreadEntry("generation.composeSong");
    bool otherSaysUi = true;
    std::thread([&] {
        otherSaysUi = onUiThread();
        noteUiThreadEntry("generation.composeSong");  // a worker: not recorded
    }).join();
    CHECK(!otherSaysUi);
    CHECK(uiThreadViolations("generation.composeSong") == 2 && uiThreadViolations() == 2 && uiThreadViolations("transport.http") == 0);
    unregisterUiThread();
    resetUiThreadViolations();
    CHECK(uiThreadViolations() == 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN(jobs_core_check) {
    if (checkOptions()) return 1;
    if (checkBoundsAndRefusal()) return 1;
    if (checkPriority()) return 1;
    if (checkCancelBeforeStart()) return 1;
    if (checkCancelRunningLatency()) return 1;
    if (checkExceptionAndShutdown()) return 1;
    if (checkThreadRoles()) return 1;
    std::printf("logical processors %u, default workers %zu\n", std::thread::hardware_concurrency(), defaultWorkerCount());
    std::puts("jobs_check: OK");
    return 0;
}
