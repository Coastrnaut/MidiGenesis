# Tasks: MG-550 Startup/resume performance

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/open-progress.md, quickstart.md
**Tests**: required (test-first; red phase recorded)

## Phase 1: Setup

- [x] T001 Add MG-550 to the informs of the reused sources S756 and S751 (`docs/research/sources.json`, register, review)

## Phase 2: Foundational (tests first)

- [x] T002 Write `tests/core_standalone/workspace_open_progress_check.cpp` (phase order, names, texts, fractions "0, 0.05, 0.15, 0.6, 0.75, 0.85, 0.95, 1.0" non-decreasing, cancellable = before recovery, kOpenPhaseCount by static_assert) and register `core.workspace_open_progress`
- [x] T003 Write `tests/gui/test_open_progress.cpp` (phases in order on a clean open and on an unclean open with Recovery; cancel at Lock/Database/Head/RecoveryScan: database file hash unchanged, lock free, not attached, a following open works; cancel request at SessionStart ignored; failure has no Done)
- [x] T004 Write `scripts/startup_resume_check.py` + fixtures `tests/fixtures/perf/startup_resume_*.json`; register checker/smoke/record in `tests/performance.cmake`
- [x] T005 Record the red phase in `.autonomy/evidence/MG-550/red-phase.log`

## Phase 3: US1 progress (P1)

- [x] T006 [US1] `include/midigenesis/workspace/open_progress.h`, `src/workspace/open_progress.cpp`
- [x] T007 [US1] Observer parameter and phase reporting in `StudioDocument::attachWorkspace`/`attachImpl` (`src/gui/document.h/.cpp`)
- [x] T008 [US1] Progress dialog after 500 ms in `MainWindow` (`src/gui/mainwindow.cpp`)

## Phase 4: US2 cancellation (P1)

- [x] T009 [US2] `doc.open.cancelled` path (lock released through the link's destructor, nothing written) and the status message

## Phase 5: US3 measurement (P1)

- [x] T010 [US3] `tests/tools/startup_resume_bench.cpp` (open, open_after_unclean, import_mgproj, import_smf, import_archive; 5 runs; phases)
- [x] T011 [US3] Native run into `.autonomy/evidence/MG-550/startup.json` / `startup.log`

## Phase 6: Polish

- [x] T012 Research note `docs/round3/research/startup-resume.md`
- [x] T013 Release + core-release builds, targeted ctest, research_check; verification log; scoped commit

## Dependencies

T002-T005 before T006-T010; T011 after T010; T012-T013 last.

## Phase 7: Convergence

- [x] T014 Make the Recovery phase cancellable at its start (nothing is written before recoverSession), so every phase before session start can be cancelled as the clarification states; update openPhaseCancellable, attachImpl, the core and GUI tests and contracts/open-progress.md per FR-001/FR-002 (partial)
