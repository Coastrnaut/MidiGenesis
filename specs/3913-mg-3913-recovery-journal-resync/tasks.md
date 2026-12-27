# Tasks: Recovery journal resync and failed autosave notice (MG-3913)

## Phase 1: User Story 1 - work after a torn write is recovered (P1)

- [x] T001 [US1] Resync in `RecoveryJournal::recoverLatest` (src/core/project.cpp): at a record that does not verify, continue at the next "MGJ1 " text after its header start; hash only candidates whose body is followed by '\n' or the end of the file; the newest verified record wins
- [x] T002 [US1] Planted cases in tests/unit/test_project.cpp: good A, damaged (wrong hash, wrong length, torn header, torn body, body containing "MGJ1 9 abc"), good B recovers B; undamaged journal bytes equal the hand-built record bytes and recover the same content; all damaged gives journal.empty

## Phase 2: User Story 2 - a failed autosave is visible (P2)

- [x] T003 [US2] `MainWindow::runAutosave()` and the `autosaveStatusLabel` label in src/gui/mainwindow.h and src/gui/mainwindow.cpp: one status message per failure streak with the text of contracts/journal-recovery.md, label "Autosave failed", cleared after a good write; the timer calls it
- [x] T004 [US2] GUI test tests/gui/test_autosave_failure_notice.cpp (offscreen): journal path is a folder, three failed autosaves give one message, then a writable path clears the label, and a new failure shows the message again; register with timeout 300 in tests/workspace_saving.cmake

## Phase 3: Polish

- [x] T005 Build the targets and run quickstart.md's regex

## Dependencies

T001 before T002; T003 before T004; US1 and US2 independent. MVP: US1.

## Phase 4: Convergence

- [X] T006 Add a step to tests/gui/test_autosave_failure_notice.cpp: during a failure streak, an autosave skipped because nothing changed keeps the label "Autosave failed" and shows no new message per FR-005 (partial)
