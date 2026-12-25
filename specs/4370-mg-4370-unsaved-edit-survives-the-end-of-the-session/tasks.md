# Tasks: An edit that could not be saved survives the end of the session (MG-4370)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/kept-edits.md, quickstart.md

**Tests**: requested (spec, SC-007): written first, red on the code before the repair, one planted fault per rule.

**Build and test tasks** (T005, T010, T025, T026, T027) wait for a build place from the lead. A result is one line beside its tick.

## Phase 1: Setup

- [X] T001 Register `core.mg4370_kept_edits` (program `mg_core_tests`) in tests/workspace_saving.cmake
- [X] T002 Register the 8 slots of quickstart.md as `backlog.mg4370.*` (program `mg_studio_tests`, offscreen, RESOURCE_LOCK qt-offscreen) in tests/qt/CMakeLists.txt

## Phase 2: Foundational (the file and the close rule, no Qt)

- [X] T003 Write tests/core_standalone/mg4370_kept_edits_check.cpp: the file (write, read back equal, oldest first, a damaged file named and left, a file of another song passed over, "at most 1000" names "each at most 200 bytes", removal twice) and every row of the close table in contracts/kept-edits.md
- [X] T004 Write include/midigenesis/workspace/kept_edits.h and src/workspace/kept_edits.cpp per data-model.md: `schema` `mg.ws.kept_edit/1`, `id` 16 lower-case hex characters, `reason.words` at most 2000 bytes, atomic writing, `sha256` over the other fields
- [ ] T005 Red run on the code before the repair: the studio slots of T007, T008, T011, T012, T013 fail with their own messages; ac03_normal_close passes in its part "no kept edit"
- [X] T006 Add `pendingLabels()` and `keptReason()` to include/midigenesis/workspace/autosave.h and src/workspace/autosave.cpp; add `ShutdownInputs::keepUnsaved` and `ShutdownReport::editsKept` with the close table to include/midigenesis/workspace/shutdown.h and src/workspace/shutdown.cpp, and the words of `describeShutdown`

## Phase 3: User Story 1 - Windows ends the session (P1)

**Goal**: nothing is dropped at the end of the session. **Independent test**: the three `ac01_*_kept` slots without the crash.

- [X] T007 [US1] Tests refusedEditKept, waitingEditKept, failedSaveKept in tests/gui/test_mg4370_unsaved_edit_survives.cpp (the signal's own path of the window, then a new window); failedSaveKept also with a song folder that takes no file (the second place, FR-004)
- [X] T008 [US1] In the same tests: no question at the signal, nor when the window is closed after it (clarification 2)
- [X] T009 [US1] `StudioDocument::shutdown` without a person asked: keep mode, `keepUnsaved` writes the file; `keepUnsavedEdit()` with the fallback folder, in src/gui/document.h and src/gui/document.cpp; the signal's handler and the close after it in src/gui/mainwindow.cpp
- [X] T010 [US1] Build and run the three slots: green (reader tick02, 2026-12-24: gate 2 test-product.log, backlog.mg4370.ac01_refused_edit_kept, ac01_waiting_edit_kept, ac01_failed_save_kept Passed)

## Phase 4: User Story 2 - The program crashes (P1)

**Goal**: the file is there before the program ends. **Independent test**: `ac01_crash_kept`.

- [X] T011 [US2] Test crashKept (three edits, no close; the file is there at most 1 second after the last edit, SC-003) in tests/gui/test_mg4370_unsaved_edit_survives.cpp
- [X] T014 [US2] The 250 ms timer on `saveStateChanged`, written again only when the edits changed, in src/gui/document.cpp

## Phase 5: User Story 3 - The person decides (P1), and User Story 4 - every door (P2)

**Goal**: the offer. **Independent test**: the three `ac02_*` slots.

- [X] T012 [US3] Tests newerVersionUntouched and choices (file, later, discard with and without the confirmation, a refused put back, read-only) in tests/gui/test_mg4370_unsaved_edit_survives.cpp
- [X] T013 [US4] Test offerEveryDoor (program start, start screen; once for each opening) in tests/gui/test_mg4370_unsaved_edit_survives.cpp
- [X] T015 [US3] Read the kept edits when a song is opened to write (already stored: removed silently), name them among the reasons of "Recover song", `putBackKeptEdit`, `saveKeptEditAs`, `discardKeptEdit` in src/gui/document.h and src/gui/document.cpp
- [X] T016 [US3] The question `askKeptEdit` and its second question for Discard, texts and button names of contracts/kept-edits.md, in src/gui/recovery_prompt.h and src/gui/recovery_prompt.cpp
- [X] T017 [US4] `MainWindow::offerKeptEdits()` as the last step of `afterSongAttached()`; status bar only when the window asks no questions, in src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 6: User Story 5 - A normal close stays as it is (P1)

**Goal**: no offer, no file, a normal record. **Independent test**: `ac03_normal_close`.

- [X] T018 [US5] Test normalClose (no file; removed after a save, after Undo and after "Close anyway (discard)") in tests/gui/test_mg4370_unsaved_edit_survives.cpp
- [X] T019 [US5] Remove the file when nothing is unsaved any more (src/gui/document.cpp) and at "Close anyway (discard)" (src/gui/mainwindow.cpp)

## Phase 7: Polish

- [X] T020 [P] docs/guides/professional.md: unsaved edits at the end of the session and after a crash; "Recovery" gets the offer
- [X] T021 [P] docs/guides/troubleshooting.md: the same after a crash
- [X] T022 [P] docs/guides/privacy-security.md: where a kept edit lies
- [X] T023 Write the 8 planted faults of quickstart.md as patch files outside the repository; each applies on the finished branch
- [X] T024 Check every changed or new source file with the compiler's syntax check: 8 files, no finding (2026-12-23; nothing is built or run yet)
- [X] T025 Build `mg_core_tests`, `mg_studio_tests`, `midigenesis_studio`, `mg_repo_check`; run the regex of quickstart.md: green (reader tick02, 2026-12-24: gate 2 test-product.log, all 30 tests of the quickstart regex Passed, core.mg4370_kept_edits and the 8 backlog.mg4370.* among them)
- [ ] T026 Each planted fault alone: exactly the tests named in quickstart.md fail
- [ ] T027 The candidate's policy, docs, governance, ux and Linux build checks: green (new dialog text and buttons may need the generated inventory)

## Dependencies

- T001 to T004 before T006; T006 before T009; T009 before T014 and T015; T015 before T016 and T017; T019 after T014.
- US1 and US2 need the foundation; US3 and US4 need US1; US5 needs US2.
- T020 to T022 can run together.

## Implementation strategy

US1 alone already stops the loss at the session's end, but the edit is only of use with the offer (US3). All stories go into one merge.

## Gate 4c review (2026-12-25)

- T005 open: no red-run log of the code before the repair is saved.
- T026 open: spec-handover/MG-4370-plants-run-2026-12-24/results.tsv: seven plants redden exactly their quickstart tests, but planted-4370-normal-and-nothing-kept also reddened ac01_refused_edit_kept and ac01_failed_save_kept, which quickstart.md:30 does not name.
- T027 open: gate 4c covers the product-scope governance and docs tests, but no Linux build log and no policy/ux run on the candidate is cited.
