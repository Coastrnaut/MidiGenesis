# Tasks: "Save & close" in Run controls really closes (MG-4405)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/save-and-close.md, quickstart.md
**Rule**: a task is ticked only from a log; the log is named beside the tick. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

## Phase 1: Setup

- [X] T001 Register the window's cases as `backlog.mg4405.*` in tests/qt/CMakeLists.txt (own-3.log)

## Phase 2: Foundation

- [X] T002 Write a checkpoint with reason `stage` and the draft "of the newest checkpoint when it is of the same version, else none" in
  src/orchestration/session_controls.cpp (own-3.log)

## Phase 3: User Story 1 - The button does what it says (P1)

**Independent test**: closesTheStudio

- [X] T003 [US1] Write closesTheStudio (a run in progress, a run cancelled in Run controls, one not started, two presses; an edit right before; reopen) in tests/gui/test_save_and_close_closes.cpp (own-3.log)
- [X] T004 [US1] Close the window on the bar's request in src/gui/studio_shell.cpp and word it in src/gui/session_controls_bar.cpp (own-3.log)

## Phase 4: User Story 2 - The window stays open: no false record (P1)

**Independent test**: staysOpen, notSaved

- [X] T005 [P] [US2] Expect the reason `stage`, and the kept text, in tests/core_standalone/session_controls_check.cpp (own-3.log)
- [X] T006 [US2] Write staysOpen (the closing question, go back, stop without closing, reopen) and notSaved in
  tests/gui/test_save_and_close_closes.cpp (own-3.log)
- [X] T007 [US2] Say that the window stayed open, and keep the reason of a failure visible (it was overwritten by the state's sentence), in
  src/gui/session_controls_bar.h and src/gui/session_controls_bar.cpp (own-3.log)

## Phase 5: Finish

- [x] T008 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Say it in docs/guides/ai-composer.md, and record the changed promise in specs/459-mg-459-session-controls/amendments/001.md
- [X] T009 Adapt the text in tests/gui/test_session_controls_bar.cpp (own-3.log)
- [X] T010 Run all `backlog.mg4405` cases green on a build with nothing left to do (own-3.log)
- [X] T011 Make each planted fault of quickstart.md fail its case, and put the code back (plants-table.txt, plants-table-2.txt)
- [x] T012 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_session_controls_bar no. 2094, test_pause_resume no. 1425, core.pause_resume no. 1219, test_studio_shutdown no. 2129, test_studio_recovery no. 2127, test_mg4350_recovery_every_door no. 1940, test_unsaved_answer_kept no. 2147, docs.guide_ai_composer no. 3668, governance.interface_index no. 877 Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d) Run the neighbours (session controls, pause and resume, shutdown, recovery, MG-4350, MG-4399) and the list, guide and rule tests

## Dependencies

T001, T002 first. T003 -> T004. T005, T006 -> T007. T010 -> T011 -> T012. T008 and T009 at any time.

## Parallel example

T005 (core) beside T003 (window); T008 beside any task.

## Strategy

US1 and US2 go in together: closing without US2 leaves the false record when the window stays open.

## Phase 6: Convergence

- [ ] T013 In src/gui/studio_shell.cpp and src/gui/session_controls_bar.cpp, when the window's close only waits for a stopped AI request (MainWindow::mayStopSessionRequest), make Run controls say that the studio closes when the request has ended instead of "stayed open", and add a case to tests/gui/test_save_and_close_closes.cpp with a mock request under way per FR-005 (contradicts)
- [x] T014 (gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: docs.mg_4405_save_and_close_text no. 3809 Passed; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, section "MG-4405 T014", sha256 70e3f89516, read at ee3f57000f) Add a registered tier_gate docs test that fails when docs/guides/ai-composer.md no longer says that Save & close closes the studio and what happens when it can't per FR-008, SC-005 (missing) (Written 2026-12-30: docs.mg_4405_save_and_close_text in tests/docs/ai_guide_promises/ai_guide_promises.cmake, on the gate's list in tests/gate_scope.cmake. The script refuses a copy of the page without each sentence.)
