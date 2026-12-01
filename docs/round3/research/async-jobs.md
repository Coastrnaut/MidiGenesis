# Research notes: MG-547 Async jobs

Sources: S815 (Qt QThreadPool), S816 (Qt Threads and QObjects), S817 (Win32 TerminateThread); the cooperative-cancellation design follows the C++20 stop-token model (not recorded as a source: the range allocated to this branch was exhausted).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S815 QThreadPool | start() queues without a documented bound when threads are busy; tryStart never queues; tryTake removes an unstarted runnable | A job list needs a bounded queue that refuses at once and removable waiting jobs; an own Qt-free pool provides both and is testable in the core-only build | QThreadPool + tryTake (no bound, Qt in core); std::async (unbounded threads) | `core.jobs_standalone` |
| S816 Threads and QObjects | widgets only on the main thread; queued calls and posted events run in the receiver's thread | Workers report back by queued calls; the UI thread only paints and processes input | blocking waits on futures (freeze); polling timers | `test_async_jobs`, `test_studio_autosave` |
| (not recorded) C++20 stop-token model | cooperative cancellation: the body polls and decides when to stop | per-job shared flag; cancel latency depends on the polling interval | jthread (equivalent), pre-emption (S817) | cancel latency in `core.jobs_standalone` |
| S817 TerminateThread | killing a thread leaves locks and process state inconsistent | never kill workers; shutdown cancels waiting jobs, flags running ones and joins | kill on timeout (rejected) | shutdown checks |

## What was built

- `mg::jobs::JobScheduler` (mg_core, `include/midigenesis/core/jobs.h`): 1..16 workers (default clamp(logical
  processors - 1, 1, 4) = 4 here), 1..4096 waiting jobs (default 64), refusal `jobs.queue.full` / `jobs.stopped`,
  priorities interactive > normal > background with FIFO inside, per-job cancel flag, counters, shutdown.
- Thread roles: `registerUiThread()` (studio `main`), `onUiThread()`, `noteUiThreadEntry()` and violation counters.
- Studio `JobManager` (compose, plan with Claude, plan with a local model) runs on the scheduler instead of the
  process-wide QtConcurrent pool: "queued" until a worker starts the job; a cancelled waiting job never runs; a refused
  start shows "failed" with the reason; destruction cancels and joins.
- `guardedPostJson` (the single provider transport) refuses on the registered UI thread with `net.ui_thread` before
  any policy, lookup or network object; `gen::composeSong` records entries on the UI thread.
- Two GUI actions sent their provider request on the UI thread and would now be refused: Models > Test connection and
  the provider studio's check. Both run the request on a worker thread (`off_ui_thread.h`) while the UI thread keeps
  painting (input excluded until it returns); the budget approver and account notices are marshalled back to the
  widget's thread.
- The drag-release durable store (separate fix commit) already runs on the workspace writer thread.

## GUI call-site audit (source review of this tree)

| Call site | Thread after MG-547 |
|---|---|
| MainWindow compose / plan with Claude / plan with local model (`startComposeJob`, `startProviderComposeJob`) -> `composeSong`, provider chain | job worker (JobManager scheduler) |
| Composer session coordinator (`ComposerSessionService::runAsync`) -> role providers | QtConcurrent worker (unchanged; its own bounded role pool, MG-374) |
| ModelManager::testConnection -> provider chain | short-lived worker (`runOffUiThread`) |
| ProviderStudio check -> provider chain | short-lived worker (`runOffUiThread`) |
| Generator browser preview (`gen::previewStrategy`, one strategy over the current song) | UI thread (not a full-song generation; not guarded; listed as a remaining item) |
| Manual edit durable store | workspace writer thread (debounce > 0); synchronous only for pause 0 and explicit actions (undo, approval, export, close) |

## Measured on this host (`.autonomy/evidence/MG-547/`)

Intel Core i9-14900K, 32 logical processors, Windows 11, Qt 6.11.1, Release; other agents were building on the host
during the runs (load not controlled).

- Bounds (3 workers, 5 waiting): peak running 3 (by the scheduler's counter and by the bodies themselves), peak waiting
  5, the sixth submission refused in 0.001 ms.
- Priority: start order i1 i2 n1 n2 b1 b2.
- Cancel before start: 20 cancelled, 0 bodies ran.
- Cancel running (body polls every 1 ms, 50 jobs): cancel-to-stop p50 15.7 ms, p95 16.1 ms, max 33.9 ms (second run:
  15.7 / 16.1 / 17.3 ms). The ~15.6 ms floor is the Windows default timer resolution of `sleep_for(1 ms)` inside the
  body, not the scheduler.
- Shutdown with 2 running and 3 waiting: joined in 0.14 ms (second run 15.9 ms, the same timer floor); 0 waiting bodies
  ran.
- Studio job list: UI event-loop turnaround with 3/3 workers busy and 3 waiting, 200 samples: p50 0.004 ms, p95
  0.005 ms (offscreen test platform); cancel of a running job shown as cancelled after 62 ms; destruction with 2
  running and 3 waiting 16 ms.
- Transport on the registered UI thread: refused `net.ui_thread`, 0 network objects, 0 host lookups.
- Compose job end to end and an off-UI-thread durable edit under saturated workers: 0 UI-thread generation entries.

## Limits

- Cancellation is cooperative: a provider request already in flight ends at the transport's 25 ms cancel poll; a
  generator that never polls finishes its current step.
- The job list's turnaround figure is measured on the offscreen platform without painting a large song; the studio's
  paint costs are MG-544's frame-budget numbers.
- Strict priority can starve background work under constant interactive load (no aging); no background work is
  scheduled through the job list today.
- Generator-browser previews still run on the UI thread (single strategy, not measured here).
