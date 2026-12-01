# Tasks: MG-547 Async jobs

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/job-scheduler.md, quickstart.md
**Tests**: required (constitution V, test-first; red-phase log before implementation)

## Phase 1: Setup

- [X] T001 Confirm the drag-release prerequisite fix is committed (off-UI-thread store, `.autonomy/evidence/MG-545/fix-*`) and record the dependency in `docs/round3/research/async-jobs.md`
- [X] T002 Add sources S815..S817 (QThreadPool, Threads and QObjects, TerminateThread; renumbered from S810..S813 after an ID collision) to `docs/research/sources.json`, `docs/research/source-register.md` and `docs/round3/research/research-review.md`

## Phase 2: Foundational (tests first)

- [X] T003 Write `tests/core_standalone/jobs_check.cpp` (options "1..16 workers, 1..4096 queued", bounds with measured peak, `jobs.queue.full` refusal timing, priority order, cancel-before-start never runs, cooperative cancel latency p50/p95/max over 50 jobs, exception -> failed, shutdown drain, thread roles) and register `core.jobs_standalone` in `tests/CMakeLists.txt` (core-only build too)
- [X] T004 Record the red phase (missing header/target) in `.autonomy/evidence/MG-547/red-phase.log`
- [X] T005 Implement `include/midigenesis/core/jobs.h` and `src/core/jobs.cpp` per contracts/job-scheduler.md (constants checked with static_assert)

## Phase 3: User Story 1 - responsive studio with bounded jobs (P1)

**Independent test**: N+3 jobs -> at most N run; UI turnaround p95 measured under saturation.

- [X] T006 [US1] Write `tests/gui/test_async_jobs.cpp` (JobManager: worker bound, honest queued/running states, refused start shown as failed, UI event-loop turnaround p50/p95 with all workers blocked) and register `test_async_jobs`
- [X] T007 [US1] Move `JobManager` in `src/gui/panels.h`/`src/gui/panels.cpp` onto `jobs::JobScheduler` (Priority::Normal, queued until started, results posted with a queued call)

## Phase 4: User Story 2 - cancellation (P1)

- [X] T008 [US2] Extend `tests/gui/test_async_jobs.cpp`: cancel queued (body never runs, state cancelled), cancel running (state cancelled, late result discarded), window shutdown cancels and joins
- [X] T009 [US2] Implement cancel of queued jobs and destructor drain in `src/gui/panels.cpp`

## Phase 5: User Story 3 - priority (P2)

- [X] T010 [US3] Priority order covered by `core.jobs_standalone` (interactive, normal, background; FIFO within)

## Phase 6: User Story 4 - enforced UI-thread rule (P1)

- [X] T011 [US4] Extend `tests/gui/test_async_jobs.cpp`: registered UI thread -> `guardedPostJson` refused `net.ui_thread`, zero network objects; from a worker the policy runs normally (offline refusal, no request)
- [X] T012 [US4] Add the guard to `src/qt/llm.cpp` (`guardedPostJson`) and `jobs::noteUiThreadEntry("generation.composeSong")` to `src/generators/song.cpp`; register the UI thread in `src/gui/main.cpp`
- [X] T013 [US4] Studio journey in `tests/gui/test_async_jobs.cpp`: compose job end to end plus a drag-like edit with the off-UI-thread store under saturated workers -> 0 generation violations

## Phase 7: Polish

- [X] T014 Research note `docs/round3/research/async-jobs.md` with measurements (load recorded), the GUI call-site audit of transport/generation, limitations
- [X] T015 Release build, `ctest -R "core.jobs|test_async_jobs|test_studio_autosave|provider|transport"` -j 16, core-only build + `core.jobs_standalone`; logs in `.autonomy/evidence/MG-547/`
- [X] T016 `python -I scripts/research_check.py`; scoped commit

## Dependencies

T001-T002 -> T003-T005 -> US1 (T006-T007) -> US2 (T008-T009); US3 rides on T003/T005; US4 (T011-T013) after T005. Parallel: T002 with T003; T011 with T006.

## Strategy

MVP = Phase 2 + US1 (bounded scheduler under the job list); then cancellation and guards.
