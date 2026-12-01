# Contract: mg::jobs::JobScheduler and thread roles (MG-547)

| Call | Result | Errors |
|---|---|---|
| `JobScheduler::start(opts)` | running scheduler with `opts.workers` threads | `jobs.options` (workers 0 or > 16, maxQueued 0 or > 4096) |
| `submit(name, prio, body, done)` | job id; body runs later on a worker | `jobs.queue.full` (queued == maxQueued), `jobs.stopped` (after shutdown) |
| `cancel(id)` | true when the job was queued or running | false for unknown/final |
| `shutdown()` | queued jobs -> cancelled (done called, bodies never run), running flags set, workers joined | none |

Order: lower Priority value first; FIFO within a priority. `done(id, state)` is called exactly once per accepted job, on a
worker thread (or on the shutdown caller's thread for queued jobs cancelled by shutdown/cancel - documented).

Thread roles: `registerUiThread()` marks the calling thread; `onUiThread()` true only on it; `noteUiThreadEntry(g)`
increments `uiThreadViolations(g)` only on it. With no registration nothing is recorded.

Transport: `guardedPostJson` on the registered UI thread returns `decision.allowed == false`, `decision.code ==
"net.ui_thread"`; transport attempts counted, network objects not.
