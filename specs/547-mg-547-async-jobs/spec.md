# Feature Specification: MG-547 Async jobs

**Feature Branch**: `547-mg-547-async-jobs`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-547 Async jobs: Bound worker count and task queue, prioritize UI and cancellation. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No GUI-thread networking or heavy generation; cancellation evidence. Preserve existing functionality and approved Round 3 decisions."

**Context**: autocreator.md sections 4 and 7: the UI thread only paints and processes input; no provider or generation work on it; <=100 ms input feedback (a design target, reported as measured). Today the studio's job list (compose, plan with Claude, plan with a local model) starts every job at once on a process-wide pool whose queue has no bound; a job shown as "running" may in fact be waiting for a pool thread, and cancelling a job that has not started yet still lets it run. The single guarded HTTP transport and the song generator have no check that they are not called on the UI thread, so nothing proves the rule. The MG-545 measurement showed ending a drag on a 100,000-note song blocked the UI thread for 1.22 s because the version was stored synchronously on release; that defect is fixed in a separate commit before this feature (the durable commit now runs on the workspace writer thread behind the autosave debounce) and this feature keeps that path inside the same bounded-work rules.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults; no owner blocker.

- Q: Is the studio job list persisted across restarts? → A: No. It is session state of the window; durable AI work (tasks, attempts, candidates) is already persisted by the workspace task DAG (MG-355..MG-376) and is unchanged. Nothing new is written to the workspace.
- Q: What happens to the result of a job cancelled while it runs? → A: It is discarded: never applied to the song and never shown as done; the state stays cancelled even if the body returned a result after the request.
- Q: Which studio jobs use which priority? → A: Compose and provider planning jobs are normal; interactive is reserved for work the person waits on (none of today's job-list jobs); background for maintenance-like work. Changing a job's class is a code change.
- Q: How is "no GUI-thread networking or heavy generation" demonstrated? → A: The transport refuses on the registered UI thread (tested directly, zero network objects); the generator records UI-thread entries; a studio journey (compose job end to end, drag edit, durable commit) asserts zero violations; plus a source audit list in the research note of every transport and generator call site in the GUI and whether it runs on a worker.
- Q: What is the cancellation evidence? → A: Tests that (a) cancelled-before-start bodies never run, (b) cancel-to-stop latency of a cooperative job is measured (p50/p95/max over 50 jobs), (c) shutdown with queued and running jobs leaves no worker running; numbers saved under .autonomy/evidence/MG-547/.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio stays responsive while work runs (Priority: P1)

The person starts several compose and planning jobs in a row. The studio keeps accepting clicks, key presses and roll edits while they run; jobs beyond the worker limit wait visibly as "queued" and start in order.

**Why this priority**: The UI-thread rule is the core of section 4; work that floods the machine or the UI thread makes every other feature feel broken.

**Independent Test**: Saturate the job workers with blocking jobs and queue more; measure UI event-loop turnaround while saturated; count concurrently running jobs; check states.

**Acceptance Scenarios**:

1. **Given** the worker limit N, **When** N+3 jobs are started, **Then** at most N run at the same time and the other 3 show "queued" until a worker is free.
2. **Given** saturated workers, **When** the UI event loop is pinged repeatedly, **Then** the measured p95 turnaround is reported and is <=100 ms on this host (actual value recorded, miss reported as a miss).
3. **Given** a full queue, **When** another job is started, **Then** it is refused at once with a plain reason ("too many jobs are waiting") and nothing runs.

---

### User Story 2 - Cancelling stops work and is honest (Priority: P1)

The person cancels a queued job: it never runs and shows "cancelled". They cancel a running job: it stops at its next cancellation point and shows "cancelled"; completed results of other jobs are kept.

**Why this priority**: Cancellation evidence is the feature's acceptance; cancelling paid or long work must be dependable.

**Independent Test**: Cancel queued and running jobs; record whether the queued body ran (never) and the measured time from cancel request to stop for a cooperative job.

**Acceptance Scenarios**:

1. **Given** a queued job, **When** cancelled, **Then** its body is never entered and its state is cancelled.
2. **Given** a running job that checks the cancel flag, **When** cancelled, **Then** it stops; the cancel-to-stop latency p95 is measured and recorded.
3. **Given** the job list is closed (window shutdown), **When** jobs are queued or running, **Then** queued jobs are cancelled without running and running jobs are asked to cancel and joined; nothing is left running.

---

### User Story 3 - Interactive work goes first (Priority: P2)

Work the person is waiting on (an interactive request such as a preview render or validation) is taken before normal jobs, which are taken before background maintenance.

**Independent Test**: With one worker blocked, queue background, normal and interactive jobs in that order; the start order is interactive, normal, background; within a class first in, first out.

---

### User Story 4 - The rule is enforced, not assumed (Priority: P1)

When code on the UI thread tries to use the network transport, the transport refuses before any network object exists; when song generation is entered on the UI thread, the violation is recorded (and visible to tests and diagnostics). Studio jobs, which run on workers, are unaffected.

**Independent Test**: Register the UI thread; call the transport on it (refused, zero network objects); call it from a worker (policy evaluated normally); run the studio compose job and check zero recorded generation violations.

### Edge Cases

- Worker count outside 1..16 or queue bound outside 1..4096: refused as invalid options.
- Cancelling an unknown or finished job: no effect, no error.
- A job body that throws: the job fails with the message; the worker survives.
- No UI thread registered (command line tools, core tests): guards are inactive; behaviour unchanged.
- Retry of a failed job re-enters the queue (it may wait as queued again).
- Timeout of a running job requests cancellation and shows "timeout".
- A running job cancelled whose body still returns a result: the result is discarded, state cancelled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A Qt-free job scheduler MUST run jobs on a fixed number of workers (1..16; default min(4, logical processors - 1), at least 1) and hold at most a bounded number of waiting jobs (default 64); a submission to a full queue MUST be refused at once with `jobs.queue.full`, a submission after shutdown with `jobs.stopped`.
- **FR-002**: Waiting jobs MUST start by priority (interactive, then normal, then background) and first in, first out within a priority.
- **FR-003**: Each job MUST carry a cancellation flag; cancelling a waiting job MUST remove it so its body never runs; cancelling a running job MUST set the flag the body observes; the final state MUST be one of done, failed, cancelled.
- **FR-004**: The scheduler MUST expose counts (running, waiting, peak running, peak waiting, completed, cancelled-before-start) for tests and diagnostics.
- **FR-005**: The studio job list MUST use the scheduler: states queued/running/done/failed/cancelled/timeout follow the real job state (queued until a worker starts it); a refused start MUST show the job as failed with the refusal reason; shutdown MUST cancel and drain.
- **FR-006**: A Qt-free thread-role registry MUST let the application register its UI thread; `onUiThread()` answers for the calling thread; with no registration every check answers false.
- **FR-007**: The guarded HTTP transport MUST refuse a call made on the registered UI thread with `net.ui_thread` before any network object is created (counted as a transport attempt, not as a network object).
- **FR-008**: Song generation entry points MUST record a violation (name and count) when entered on the registered UI thread; generation itself is not refused (compatibility); tests assert zero violations for studio journeys.
- **FR-009**: The manual-edit durable commit (fixed before this feature) MUST stay off the UI thread and keep one version per gesture and an honest save badge; this feature's tests re-check it under saturated job workers.

### Non-functional requirements

- **NFR-001**: The scheduler and registry are part of mg_core (no Qt, no network); compile-time constants checked with static_assert.
- **NFR-002**: Measurements (UI turnaround p95 under saturation, cancel-to-stop latency p95) are taken on this host with load recorded and reported as measured; a missed target is reported as missed.
- **NFR-003**: Existing jobs, composer session, coordinator, provider and workspace tests stay green.

### Key Entities

- **Job**: id, name, priority, state, cancel flag, error text.
- **Scheduler counters**: running, waiting, peaks, completed, cancelled before start.
- **UI-thread violation record**: guard name, count.

### Non-goals

- Pre-emptive cancellation (killing threads); a job must check its flag.
- Moving the coordinator's own bounded role pool (MG-374) or the workspace writer thread into the scheduler.
- Automatic retry of refused submissions; a GUI to change the worker count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Peak concurrently running jobs never exceeds the configured worker count in any test (measured peak recorded).
- **SC-002**: 0 bodies of cancelled-before-start jobs run.
- **SC-003**: Cancel-to-stop latency p95 for a job checking every 1 ms is measured and recorded (expected well under 100 ms).
- **SC-004**: UI event-loop turnaround p95 with all workers busy is measured and recorded against 100 ms.
- **SC-005**: 0 network objects created from the registered UI thread; 0 generation violations in the studio compose journey.

## Assumptions

- Default worker count min(4, logical processors - 1) leaves the UI thread and the workspace writer a core each; owners can change it in code only.
- Generation called on the UI thread elsewhere (if any) is recorded rather than refused to avoid breaking existing journeys; any recorded violation is reported.
