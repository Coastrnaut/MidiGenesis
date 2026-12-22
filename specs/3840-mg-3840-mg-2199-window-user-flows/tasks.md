# Tasks: Window user flows (MG-3840)

**Input**: `specs/3840-mg-3840-mg-2199-window-user-flows/` (spec, plan, research, data-model, contracts/flow-steps.md)

## Phase 1: Setup

- [X] T001 Create tests/gui/window_user_flows.cmake registering `gui.window_user_flows` (mg_studio_tests, mg_gui, TIMEOUT 300, offscreen env) and `gui.studio_missing_runtime`, Windows only through tests/windows_only.cmake (mg_qt_tests, compile definitions for `midigenesis_studio` path, the Qt bin folder and the guide path, TIMEOUT 180, RESOURCE_LOCK qt-offscreen); include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Write the window fixture (temporary settings, journal, library, extensions, `audioDevice=false`, `autosaveMs=0`, optional workspace folder) and the `settle()` helper in tests/gui/window_user_flows_test.cpp

## Phase 3: US1 View > Panels (W7-43)

- [X] T003 [US1] Add `viewPanelsOpenPanels`: flow check over the 12 actions of FR-002 (hide dock, trigger, require visible, song unchanged) run unplanted (empty) and with plant `rehide` (failure text starts `panel `) in tests/gui/window_user_flows_test.cpp

## Phase 4: US2 Register planner (W7-47)

- [X] T004 [US2] Add `registerPlannerFromWindow`: crowded song (bass, pad, keys), queued step answering the modal planner (3 rows, song unchanged on open, apply, record after collisions), one undo step, collisions equal the shown after, `actionUndo` restores; plant `locked` gives `apply refused`; a 5 s guard closes any modal left open, in tests/gui/window_user_flows_test.cpp

## Phase 5: US3 Preview fallback (W7-54)

- [X] T005 [US3] Add `previewFallsBackWhenFluidSynthMissing`: missing library and SoundFont paths, FluidSynth source, `applyBackendSettings`, `actionPlay`; status names the original oscillator synth, banner visible, transport playing; plant `configured-none` gives `no fallback banner`, in tests/gui/window_user_flows_test.cpp

## Phase 6: US4 Candidate decisions (W7-67)

- [X] T006 [US4] Add `candidateDecisionsFromWindow`: window on a temporary song workspace, seed through the document, store one assistant candidate (as test_candidate_decisions_panel), `actionCandidateDecisions`, select, Bass bars 3-3, preview safe, accept; main has a new head, the window song equals main, +1 note; plant `stale-preview` gives `accept refused`, in tests/gui/window_user_flows_test.cpp

## Phase 7: US5 Missing runtime (W7-118, S-19)

- [X] T007 [US5] Write tests/gui/studio_missing_runtime_test.cpp: cases no-Qt PATH, empty plugin folder (copied exe + qt.conf), complete; `QT_FORCE_STDERR_LOGGING=1`; 30 s bound and kill of its own child; guide section names both messages; the complete case must be reported as "studio started" by the does-not-start check

## Phase 8: Polish

- [X] T008 Update tests/docs/user_flows/user-flows.tsv (W7-43, W7-47, W7-54, W7-67, W7-118 covered with test and note; W7-01 and W7-117 open with the scope-finding reasons) and S-19 in tests/docs/failure_paths/failure-paths.tsv
- [X] T009 Add the new test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops them, and an honesty entry if any uses PASS_REGULAR_EXPRESSION (none planned)
- [X] T010 Build `mg_studio_tests mg_qt_tests midigenesis_studio` and run `^(gui\.window_user_flows|gui\.studio_missing_runtime|docs\.user_flows|docs\.failure_paths)$` through the tokens; record results in specs/3840-mg-3840-mg-2199-window-user-flows/quickstart.md Evidence

## Dependencies

T001 → T002 → T003..T006 (same file, in order) ; T007 independent of T002..T006 (other file) → T008 → T009 → T010.

## Parallel opportunities

T007 [P with T003..T006] (different file).

## Implementation strategy

MVP: US1..US4 in one test program; US5 after. W7-01 and W7-117 are reported as proposed splits, not built.
