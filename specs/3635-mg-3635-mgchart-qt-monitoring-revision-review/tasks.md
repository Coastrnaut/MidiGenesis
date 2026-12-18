---
description: "Task list for MG-3635 MGChart Qt monitoring and revision review (built on main before the spec; built tasks are verified, gap tasks implemented)"
---

# Tasks: MG-3635 · MGChart Qt monitoring and revision review (F26)

**Input**: Design documents from `specs/3635-mg-3635-mgchart-qt-monitoring-revision-review/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/monitor.md, quickstart.md
**Tests**: requested by the ledger acceptance (offscreen GUI tests): `test_experiment_monitor`.

## Phase 1: Setup

- [X] T001 Register `test_experiment_monitor` (offscreen, 180 s timeout, RESOURCE_LOCK qt-offscreen) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Define the Qt-free read model (RunRow, ChoiceRow, RevisionNode, EvidenceLink, DiffLine, PointerState, RunDetail, MonitorSource, FolderMonitorSource, runState with the six states "queued, running, paused, completed, retained, failed", lineDiff, validRunId "32 lowercase hex") in include/midigenesis/workspace/experiment_monitor.h
- [X] T003 Implement the folder reader with size caps and confinement of record paths (no absolute, rooted or `..` paths) in src/workspace/experiment_monitor.cpp (depends on T002)
- [X] T004 Add `--monitor DIR` (5 s refresh, quits after 200 ms under --smoke-test) in src/gui/main.cpp and one line in docs/guides/quickstart.md

## Phase 3: User Story 1 - watch the queue (P1) MVP

- [X] T005 [US1] Build the queue with text and state filters, sorting by title then run id, and keyboard (Ctrl+F, Escape, Up/Down, Return, F5) in src/gui/experiment_monitor_panel.cpp
- [X] T006 [US1] Test filters and keyboard in tests/gui/test_experiment_monitor.cpp (queueFiltersAndKeyboard)
- [X] T007 [US1] List lifecycle controller workspaces (folder with `run.json` of schema `mg.experiment.run/1` and no `experiment.json`) in `FolderMonitorSource::listRuns` and resolve them in `runFolder`, with derived run id = first 32 hex of SHA-256 of the folder name; read state and stop from `run.json`, decision and promoted from `result.json`, title and question from `plan.json`, update time from `run.json`, in src/workspace/experiment_monitor.cpp
- [X] T008 [US1] Test a controller workspace in the queue (listed beside review runs with its run record's state and stop; details open; Cancel of a running controller run writes its cancel request; a retained one is refused `monitor.cancel.not_running`) in tests/gui/test_experiment_monitor.cpp

## Phase 4: User Story 2 - review revisions, scores and evidence (P1)

- [X] T009 [US2] Fill the details tabs: summary, revision tree with current selection and candidates, protected diff, score table ("unknown" for missing values), evidence links with exists and SHA-256 match, in src/gui/experiment_monitor_panel.cpp and src/workspace/experiment_monitor.cpp
- [X] T010 [US2] Test details, revisions, diff, scores and evidence, and the state derivation and line diff, in tests/gui/test_experiment_monitor.cpp (detailsRevisionsDiffScoresEvidence, storeStatesAndDiff)

## Phase 5: User Story 3 - responsive and honest (P1)

- [X] T011 [US3] Run list, detail and diff reads on worker threads with generation counters; keep last rows marked stale on a failed read, read "Disconnected", disable controls and reconnect on the next good read; mark running runs without updates in the stale window (600 s default) "running (no update)", in src/gui/experiment_monitor_panel.cpp
- [X] T012 [US3] Test long reads (refresh under 200 ms during a 1.5 s read), dropped stale answers, the stale-run mark and reconnect in tests/gui/test_experiment_monitor.cpp (longReadsDoNotBlock, staleAnswerIsDropped, reconnectAfterFolderReturns)

## Phase 6: User Story 4 - safe writes (P2)

- [X] T013 [US4] Implement confirmed Cancel (queued or running only) and Roll back (generation-checked, verified prior only, journal line then atomic replace) in src/gui/experiment_monitor_panel.cpp and src/workspace/experiment_monitor.cpp
- [X] T014 [US4] Test cancel (declined writes nothing, confirmed writes, finished refused, bad id refused) and rollback (stale generation refused, fresh read applies with generation +1 and journal, no prior refused, bad title refused) in tests/gui/test_experiment_monitor.cpp (cancelIsConfirmedAndBounded, rollbackChecksGeneration)
- [X] T015 [US4] Test the rollback refusal of an unverified prior revision (`monitor.rollback.unverified`, pointer unchanged) and the code of a bad title (`monitor.rollback.title`) in tests/gui/test_experiment_monitor.cpp

## Phase 7: Polish

- [X] T016 Keep the panel offline and confined to the named folder (FR-012: no network module linked or used by the panel and read model); share runStatus/cancelRun with the CLI (`midigenesis experiment status|cancel`) and keep the read model in src/workspace (Qt-free; guarded by the mg_core link closure check and governance.qt_free_core)
- [X] T017 Record the passing run of `test_experiment_monitor` in the product gate (gate 20261217T051341Z test-release.log) and, after T007/T008/T015, a targeted run of the test

## Dependencies

T002 -> T003 -> all stories. T007 before T008. T015 needs nothing new in code (verification of existing behaviour).
Parallel: T004 with any story; tests share one file, so sequential.

## Implementation strategy

US1-US3 are built and gated; the gap work is T007, T008 and T015. MVP is US1.

## Verification (speckit-implement, 2026-12-17)

Checked against main 2a88e4b76 and gate 20261217T051341Z (`test_experiment_monitor` Passed 3.31 s in
.autonomy/evidence/MG-3606/20261217T051341Z/test-release.log). 13 of 17 tasks hold and are ticked.

Open:
- T007, T008, T015: the lifecycle-workspace listing and its tests were written (commit fe82841a2) but not built or
  tested before the lead's 12:15 EST gate cut-off (a cold Release build of the slot was needed); they were reverted on
  this branch (revert commit after fe82841a2) and stay open. Re-apply with `git cherry-pick fe82841a2`, then build
  `test_experiment_monitor` and run it.
- T017: the targeted run after T007/T008/T015 is not done; the gated run covers T001-T016 as built.

## Phase 8: Convergence

- [X] T018 Move the panel's rollback onto the MG-3632 revision store (title lease, generation-checked pointer, its journal) behind MonitorSource::rollback in src/workspace/experiment_monitor.cpp, so the studio and `midigenesis revisions` move one pointer, per plan: shared services and Clarifications Q4 (partial)

Verification 2026-12-18 (slot-3, branch feat/mg-3635-monitor-review on proto/1217 041a34025's parent): T007, T008 and T015
are in proto (commit 2da9cb54a, lifecycleWorkspacesListed and the rollback refusals in rollbackChecksGeneration). T018
is done under amendments/001.md (rollbackThroughRevisionStore). T017: targeted Release run, test_experiment_monitor
Passed (3.75 s) with the revision store, experiment and workspace suites (32/33; the one failure,
cli.experiment_atomic_bundles, is in scripts/experiments, untouched here: KeyError 'parts' after "stop: required
comparison failed").
