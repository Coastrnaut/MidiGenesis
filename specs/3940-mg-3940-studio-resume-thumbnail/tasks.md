# Tasks: Resume choice with thumbnails and a legend that match the screen (MG-3940)

**Input**: Design documents from `specs/3940-mg-3940-studio-resume-thumbnail/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/resume-choice.md, quickstart.md
**Tests**: requested by the spec (FR-010, SC-001..SC-005): one offscreen QtTest file.

## Phase 1: Setup

- [x] T001 Create src/gui/resume_choice.h and src/gui/resume_choice.cpp (namespace mg::gui, picked up by the src/gui glob) with the header comment naming MG-3940 and contracts/resume-choice.md

## Phase 2: Foundational

- [x] T002 In src/gui/resume_choice.h/.cpp add `ResumeItem` {key, role, state (orch::TaskState), runsStarted} and `resumableItems(const orch::SessionView&)`: tasks in queue order whose state is Queued, Ready, WaitingApproval, Interrupted or Uncertain; runsStarted = history transitions whose target is Running (data-model.md "ResumeItem")
- [x] T003 In src/gui/resume_choice.h/.cpp add `ResumeMark` (NotStarted, WaitingApproval, Interrupted, Uncertain), `markFor(TaskState)` and `markText`/`markMeaning` with the exact texts of contracts/resume-choice.md
- [x] T004 In src/gui/resume_choice.h/.cpp add `SizeClass` (Compact, Regular, Wide), `sizeClassFor(std::optional<QSize>)` (width < 1024 compact, 1024-1919 regular, >= 1920 wide, none regular) and `thumbnailSize(SizeClass)` (96x54, 160x90, 240x135)

## Phase 3: User Story 1 - See what Resume will continue (P1) MVP

**Goal**: a resume choice with one thumbnail per resumable task. **Independent test**: planted session, read the dialog.

- [x] T005 [US1] `drawThumbnail(const ResumeItem&, QSize)` in src/gui/resume_choice.cpp: a QImage of that size with the mark's shape (circle outline, hourglass, broken bar, question mark), the mark's short text (contracts/resume-choice.md), the name shortened with an ellipsis and "runs N" (FR-004: shape and text)
- [x] T006 [US1] `ResumeChoiceDialog` in src/gui/resume_choice.h/.cpp: title "Resume this run?", count line, a scroll area with one QLabel per item (pixmap, tooltip = full name, accessible name "<name>: <state>"), Resume and Not now buttons (Not now default); accessors thumbnailCount(), thumbnailSizes(), thumbnailNames()
- [x] T007 [US1] In src/gui/session_controls_bar.h/.cpp add `setResumeItemsSource`, `setAvailableScreenSource`, `setResumeChooser`; `resume()` with a source: no items -> status "Nothing to resume." and false; else build the dialog and ask the chooser (default exec() == Accepted)
- [x] T008 [US1] Wire the items source in src/gui/studio_shell.cpp from `s.sessions.load(sid)` and `resumableItems`; add `hasResumeItemsSource()` to SessionControlsBar and assert it on the studio's bar in tests/gui/test_context_ai_actions.cpp (its run-controls block)
- [x] T009 [US1] tests/gui/test_resume_choice.cpp (new, offscreen, planted SQLite session as in test_session_controls_bar.cpp): slots for 2 resumable + 1 finished (2 thumbnails in task order, names and states), 0 resumable (no dialog, "Nothing to resume."), 12 resumable (12 thumbnails), and a changed state changes its mark

## Phase 4: User Story 2 - Sized for the available screen (P1)

- [x] T010 [US2] Size-class line in `ResumeChoiceDialog` ("Thumbnails sized for a <class> screen (available W x H px)" or "(available size not known)"); `sizeClassText()` accessor; the default screen source reads `QGuiApplication::screenAt(window centre)` then `screen()` -> `availableGeometry().size()` once at open
- [x] T011 [US2] Slot in tests/gui/test_resume_choice.cpp: available 800x600, 1366x768, 2560x1440 and none -> 96x54, 160x90, 240x135, 160x90 and the matching size line

## Phase 5: User Story 3 - Legend of exactly the marks shown (P2)

- [x] T012 [US3] Legend in `ResumeChoiceDialog`: one row per distinct mark in mark order, "<short text> - <meaning>"; `legendEntries()` accessor
- [x] T013 [US3] Slot in tests/gui/test_resume_choice.cpp: interrupted + uncertain -> 2 entries; only queued -> 1 entry (not started); the entries equal the drawn marks for each mix

## Phase 6: User Story 4 - Resume sends nothing again (P1)

- [x] T014 [US4] In src/gui/session_controls_bar.cpp: Not now -> status "Nothing was resumed." and false, no controls call; Resume -> the existing `controls_.resume` path only
- [x] T015 [US4] Slots in tests/gui/test_resume_choice.cpp: Resume keeps the uncertain task uncertain and no task's runs-started count grows (reload the session after); Not now leaves every task state and history unchanged

## Phase 7: Polish

- [x] T016 [P] Keyboard and default button check in tests/gui/test_resume_choice.cpp (Not now is the default, both buttons focusable) per FR-009, and a 50-task open under 200 ms (QElapsedTimer) per SC-005
- [X] T017 Build mg_studio_tests (-j 5, build token) and run `^(test_resume_choice|test_session_controls_bar|test_context_ai_actions)$` offscreen through the test token; record the result in the commit (2026-12-24, slot-2b at e184ec5595: all three passed, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log)

## Dependencies

T001 -> T002-T004 -> US1 (T005-T009) -> US2, US3, US4 (each needs T006/T007) -> T016-T017. US2, US3 and US4 touch the
same two files, so they run in order; their test slots can be written in parallel with the code.

## Implementation strategy

MVP is US1 (the choice with thumbnails). US2 and US3 complete the ledger's AC-1/AC-2; US4 is the AC-3 safety proof.

## Phase 8: Convergence

- [X] T018 Prove the window's own Resume source on the person's way: slot `studioWindowResumeShowsTheChoice` in tests/gui/test_resume_choice.cpp (studio window offscreen, Run controls tab, Start, Pause, the Resume button: one thumbnail per resumable task of the saved session, Not now changes nothing); planted C:/GIT/MidiGenesis-tmp/spec-handover/planted-3940-window-no-source.patch must turn it red, per FR-001, FR-003, FR-008 (partial: the studio_shell.cpp source was asserted only by hasResumeItemsSource) (run 2026-12-24, slot-2b at e184ec5595: passes, C:/GIT/MidiGenesis-tmp/group-logs/g3/test-green-1.log; with planted-3940-window-no-source studioWindowResumeShowsTheChoice fails, and so does test_group3_studio_journey, spec-handover/3940-plants-run-2026-12-24/test-plantA.log)

## Phase 9: Outside converge (2026-12-25, research)

- [ ] T019 The window's items source reports a failed `sessions.load` as its own status line, never "Nothing to resume." (src/gui/studio_shell.cpp, src/gui/session_controls_bar.cpp; FR-001); the end of slot studioWindowResumeShowsTheChoice damages the stored session and presses Resume (written 2026-12-25; not built)
- [ ] T020 [US4] Slot resumeSendsNothingAgain books the running task's request as possibly sent, so the reopened session holds an uncertain task; it is checked before and after Resume (FR-007) (written 2026-12-25; not built)
- [ ] T021 Slots marksDifferWithoutColour (FR-004), defaultSourceReadsTheWindowsScreen (FR-005, two offscreen screens in a child process) and Enter on the open choice in keyboardAndOpenTime (US1 scenario 4) (written 2026-12-25; not built)
