# Tasks: Factory status shows a live send as sending (live) (MG-3772)

**Input**: Design documents from `specs/3772-mg-3772-factory-status-live-send/`
**Tests**: requested by AC-1..AC-4.

## Phase 1: Foundational

- [X] T001 Add `bool runnerLive = false` to cellStates in include/midigenesis/ai/factory.h and src/ai/factory/factory_run.cpp: with it true, a latest attempt `sending` with no recovery.json reads state `sending`, class `live`, empty code, next action "the live runner is sending this cell; wait for its outcome (do not rerun)"; false is unchanged

## Phase 2: User Story 1 - status shows the live send (P1)

- [X] T002 [US1] runStatus(runDir, now = 0, live = {}) in src/ai/factory/factory_run.cpp: liveness by runnerAlive (now 0 = the current time), passes it to cellStates, adds `runner_live`
- [X] T003 [US1] watchOnce and attention in src/ai/factory/factory_watch.cpp use the liveness; `sending` counts in flight and is not "needs a person"; writeStatusTsv(runDir, runnerLive = false) and the runner passes true while it holds the lock (src/ai/factory/factory_run.cpp)
- [X] T004 [US1] CLI text in src/cli/factory_batch_cli.cpp prints `sending (live)` for class live
- [X] T005 [US1] tests/cli/factory_status_live.cmake (registered in tests/cli/CMakeLists.txt): planted folder, lock on another host with a fresh heartbeat: `sending (live)`, no `factory rerun`, `--json` runner_live true, `--attention` does not list the cell; lock removed: uncertain with `factory rerun --cell 1` (AC-1, AC-2)

## Phase 3: User Story 2 - rerun refused on a live run (P1)

- [X] T006 [US2] tests/core_standalone/factory_run_check.cpp: with a planted live lock (Liveness seam), runStatus shows sending/live, attention lists nothing for the cell, rerunCell gives factory.runner_busy with 0 planted sends; with the lock gone the cell is uncertain with the rerun advice (AC-3, AC-4)

## Phase 4: Polish

- [X] T007 docs/cli/README.md: sending (live), runner_live, rerun refusal on a live run
- [X] T008 Build midigenesis and mg_core_tests through the build token; run `^cli\.factory_status_live$|^core\.factory_run$|^cli\.factory_`

## Dependencies

T001 before T002-T004; tests after their code; T008 last.
