# Implementation Plan: MG-547 Async jobs

**Branch**: `547-mg-547-async-jobs` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free `mg::jobs::JobScheduler` in mg_core (fixed worker threads, bounded priority queue, per-job cancellation flag,
counters) and a Qt-free thread-role registry (`registerUiThread`, `onUiThread`, `noteUiThreadEntry`, violation
counters). The studio `JobManager` (src/gui/panels.cpp) moves from the unbounded QtConcurrent global pool to one
scheduler (results posted back to the UI thread with a queued call), with honest queued/running states and cancel of a
queued job that never runs it. The guarded HTTP transport (`guardedPostJson`, src/qt/llm.cpp) refuses on the registered
UI thread with `net.ui_thread` before any network object; `gen::composeSong` records UI-thread entries. The studio main
registers its UI thread. Evidence: core scheduler check (bounds, priority, refusal, cancellation latency), Qt test of
JobManager under saturation (UI turnaround p95, states, shutdown drain), transport refusal test, studio journey with zero
violations (compose job, drag edit with the off-UI-thread durable commit).

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: mg_core (`std::thread`, `std::condition_variable`); Qt 6 Widgets for JobManager only
**Storage**: none (session state only, spec clarification 1)
**Testing**: `core.jobs_standalone` (Qt-free executable, also in the core-only build), Qt tests in the existing gui test
executable pattern (`tests/gui`), transport test with the existing provider transport tests
**Target Platform**: Windows x64
**Performance Goals**: UI event-loop turnaround p95 under saturated workers recorded against 100 ms; cancel-to-stop p95
recorded (no hard assertion beyond a generous 1 s sanity bound against hangs)
**Constraints**: no Qt/network in mg_core; constants via static_assert; no busy waits on the UI thread
**Scale/Scope**: 1..16 workers, 1..4096 queued

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Core Qt-free, offline | Pass: scheduler and registry are std-only in mg_core; no network |
| III Safe integrations | Pass: transport gains a refusal only; policy order unchanged otherwise |
| V Test-first | Pass: red phase recorded before implementation |
| VI Honest | Pass: measured latency with load, misses reported |
| Studio 2.0 durability | Pass: no workspace writes; the durable edit commit stays on the writer thread |

## Design

### Core: `include/midigenesis/core/jobs.h`, `src/core/jobs.cpp`

```cpp
namespace mg::jobs {
enum class Priority { Interactive = 0, Normal = 1, Background = 2 };
enum class JobState { Queued, Running, Done, Failed, Cancelled };
inline constexpr std::size_t kMaxWorkers = 16, kMaxQueued = 4096, kDefaultQueued = 64;
std::size_t defaultWorkerCount();  // clamp(hardware_concurrency - 1, 1, 4)
struct SchedulerOptions { std::size_t workers = defaultWorkerCount(); std::size_t maxQueued = kDefaultQueued; };
Status validateSchedulerOptions(const SchedulerOptions&);  // jobs.options
class CancelToken { bool cancelled() const; };            // shared atomic flag
using JobBody = std::function<void(const CancelToken&)>;
using JobDone = std::function<void(std::uint64_t id, JobState final)>;  // called on the worker thread
struct SchedulerStats { running, queued, peakRunning, peakQueued, completed, cancelledBeforeStart, failed; };
class JobScheduler {
  static Result<std::unique_ptr<JobScheduler>> start(SchedulerOptions);
  Result<std::uint64_t> submit(std::string name, Priority, JobBody, JobDone = {});  // jobs.queue.full / jobs.stopped
  bool cancel(std::uint64_t id);    // queued: removed, done(Cancelled) called, body never runs; running: flag set
  std::optional<JobState> state(std::uint64_t id) const;  // last 1024 finished kept
  SchedulerStats stats() const;
  void shutdown();                  // refuse new, cancel queued, set flags of running, join (idempotent; dtor)
};
// Thread roles
void registerUiThread();  void unregisterUiThread();  bool onUiThread();
void noteUiThreadEntry(std::string_view guard);           // records when onUiThread()
std::uint64_t uiThreadViolations(std::string_view guard = {});  void resetUiThreadViolations();
}
```

A body that throws makes the job Failed (message kept in `error(id)`); the worker continues. A running job cancelled
whose body returns normally ends Cancelled (spec clarification 2). `done` runs on the worker after the state is final.

### GUI: JobManager

- Owns `std::unique_ptr<jobs::JobScheduler>` (default options). `launch(id)` submits with Priority::Normal; the body runs
  the existing `JobFn` with the scheduler's token mirrored into the existing `JobContext{cancel, progress}` atomic (the
  JobFn API is unchanged; the cancel atomic is set by `cancel()` and timeout and also via the token); the `done` callback
  posts `QMetaObject::invokeMethod(this, ..., Qt::QueuedConnection)` with the result string.
- State "queued" until the body starts (body posts "running"); cancel of a queued job -> "cancelled", body never runs.
- Refused submit -> state "failed", error "too many jobs are waiting" / "the job list is closed".
- Destructor: cancel flags, `scheduler.shutdown()` (joins), then no queued calls are delivered (object gone).
- `waitFor` unchanged (processes events).

### Guards

- `guardedPostJson`: after `countTransportAttempt()`, `if (jobs::onUiThread())` -> decision refused `net.ui_thread`.
- `gen::composeSong`: `jobs::noteUiThreadEntry("generation.composeSong")` at entry.
- `src/gui/main.cpp` (studio app) calls `jobs::registerUiThread()` after QApplication creation.

### Fixture / oracle

- Blocking jobs controlled by a latch (std::promise/shared_future) to saturate workers deterministically.
- Oracle: peak running <= workers; bodies of cancelled-queued jobs set a flag that must stay false; start order log.
- Cancellation latency: body polls the token every 1 ms; time from `cancel()` to `done` callback, 50 samples.
- UI turnaround: QTimer::singleShot(0) round trips measured with steady_clock while N workers are blocked, 200 samples.

## Project Structure

```text
include/midigenesis/core/jobs.h, src/core/jobs.cpp
tests/core_standalone/jobs_check.cpp  (core.jobs_standalone; core-only build too)
src/gui/panels.h/.cpp (JobManager), src/gui/main.cpp, src/qt/llm.cpp, src/generators/song.cpp
tests/gui/test_async_jobs.cpp (gui.async_jobs)
docs/round3/research/async-jobs.md, sources S815..S817, .autonomy/evidence/MG-547/
```

## Complexity Tracking

None.
