# Tasks: A song that did not close normally is asked about from every door (MG-4350)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/doors.md, quickstart.md
**Tests**: requested (FR-008): red first on today's code, then the code, then one planted fault per acceptance part.
**Build and test tasks** (T003, T012, T013, T014, T015) wait for the lead's go (the full test run holds the machine).

## Phase 1: Setup

- [X] T001 Copy the red probe from the scratch folder into tests/gui/test_mg4350_recovery_every_door.cpp (cases: startupWorkspace; startScreenRecent with Open read-only, then a second open answered with Escape and asked again (SC-002); secondSongInWindow (a crashed song opened into a window that already shows a song, SC-001 door 3); newSongWay (backups scheduled and the save badge set; the storage warning by reading, it needs low space); draftBranchClose (no question, plan text, `activeBranch()` and the status naming the branch); messages name what the person loses)
- [X] T002 Register test_mg4350_recovery_every_door in tests/qt/CMakeLists.txt beside test_studio_recovery (mg_studio_tests, offscreen, timeout as its neighbours)

## Phase 2: Foundational (red run)

- [X] T003 Build mg_studio_tests on today's code and run `-R test_mg4350`: startupWorkspace passes; startScreenRecent, newSongWay, draftBranchClose fail with their own messages; log to C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/red.log

## Phase 3: User Story 1 - The question comes however the song is opened (P1)

**Goal**: one question for every door. **Independent test**: startScreenRecent and startupWorkspace.

- [X] T004 [US1] Move the MG-346 decider out of the constructor into a new private `MainWindow::installRecoveryQuestion()` in src/gui/mainwindow.cpp (declared in src/gui/mainwindow.h), unchanged text and buttons (Recover, Open read-only, Export..., Escape = Open read-only)
- [X] T005 [US1] Call `installRecoveryQuestion()` in the constructor whenever `opt_.workspaceRecoveryPrompt` is on, before the start-up open, not only when `workspaceDir` is set, in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - A new song gets the same care as an opened one (P2)

**Goal**: one set of after-open steps for every door. **Independent test**: newSongWay.

- [X] T006 [US2] Add signal `workspaceAttached()` to src/gui/document.h and emit it once at the end of a successful `StudioDocument::attachWorkspace` in src/gui/document.cpp, after the MG-4049 busy guard's attach (MG-4349's lines above it and its journal clear stay theirs)
- [X] T007 [US2] Move the after-open steps (plan text, composer session restore, autosave options and checkpoint interval, recovery summary, storage warning, save badge, backups) from `openSongWorkspace` into a new private `MainWindow::afterSongAttached()` in src/gui/mainwindow.cpp/.h; `openSongWorkspace` keeps its progress dialog, its messages and the damage notice (a New Song folder is new, never damaged)
- [X] T008 [US2] Connect `doc_`'s `workspaceAttached()` to `afterSongAttached()` once in the constructor (before the start-up open) in src/gui/mainwindow.cpp, so every door runs the steps exactly once

## Phase 5: User Story 3 - Closing on a draft branch is a normal close (P2)

**Goal**: open on the branch last worked on. **Independent test**: draftBranchClose.

- [X] T009 [US3] Add `lastWorkedBranch(ws::WorkspaceService&)` in src/gui/document.cpp (a file-local function, no header change): the non-archived branch whose `latestCheckpoint` is newest (by createdAt); "main" on a tie, with none, or on any read error
- [X] T010 [US3] In `attachImpl` (src/gui/document.cpp) attach that branch with `DocumentBridge::attach(*link->service, lastWorkedBranch())`, so `activeBranch()` and the checkpoints are on it; a damaged song keeps `attachNewestIntact(..., "main", ...)` (MG-4049)
- [X] T011 [US3] Name a non-main branch in the status after the open ("Opened on branch <name>, where you last worked.") in `afterSongAttached()` in src/gui/mainwindow.cpp

## Phase 6: Polish and proof

- [X] T012 Build mg_studio_tests and mg_qt_tests; run `-R "test_mg4350|test_studio_recovery|test_mg4049|test_studio_backup|test_studio_branch_switch|test_recovery_|test_start_screen|test_quick_start|test_ai_new_song"` (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/)
- [X] T013 Planted fault US1 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plant-4350-question.patch, `MG_PLANT_MG4350_QUESTION`: the question installed only with `--workspace`): startScreenRecent fails; restore
- [X] T014 Planted fault US2 (`MG_PLANT_MG4350_SIGNAL`: no emit of `workspaceAttached()`): newSongWay fails; restore
- [X] T015 Planted fault US3 (`MG_PLANT_MG4350_BRANCH`: `attachImpl` always on main): draftBranchClose fails; restore; `git grep MG_PLANT_ -- src include` finds nothing
- [X] T016 Converge: an FR/SC table with file:line or test for each item in specs/4350-mg-4350-recovery-every-door/converge.md

## Dependencies

T001-T002 -> T003 (red) -> US1 (T004-T005), US2 (T006-T008), US3 (T009-T011) in any order (US2's T007 and US3's T011 both
touch `afterSongAttached`, so T011 after T007) -> T012 -> T013-T015 -> T016.

## Parallel

US1 and US3's document part (T009-T010) touch different files and can be written side by side. Builds are serialized.

## Strategy

MVP: US1 (the question from the start screen). Then US2 and US3, one commit each.

## Phase 7: The lead's review (2026-12-23)

- [X] T017 [US3] Replace the newest-checkpoint rule with the branch the window last showed: file-local `shownBranch()` and `rememberShownBranch()` in src/gui/document.cpp (view preference scope `studio.window`, key `shownBranch`, the branch id; "main" when it is missing, archived or unreadable); `switchBranch` remembers the branch; `attachImpl` opens `shownBranch()`; per FR-005 (contradicts: other writers make checkpoints, src/workspace/commands.cpp:173)
- [X] T018 [US3] The status names the branch and the way back to main (Edit > Switch branch..., Ctrl+Alt+B) in `afterSongAttached()` in src/gui/mainwindow.cpp; per FR-006
- [X] T019 [US3] Test outsideCheckpointStaysMain (backlog.mg4350.ac06) in tests/gui/test_mg4350_recovery_every_door.cpp, registered in tests/qt/CMakeLists.txt: a newer outside checkpoint on another branch leaves the song on main; draftBranchClose also checks "back to main"; per SC-004
- [X] T020 Planted fault `MG_PLANT_MG4350_NEWEST` (the rejected newest-checkpoint rule) in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plant-4350.patch: outsideCheckpointStaysMain fails; restore (run with T013-T015)

## Phase 8: The repair after the independent reading (2026-12-23)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/. The red proof of each case is its planted fault; each fault of T025 to T028
marked "as before" is the code as it was before the repair.

- [X] T021 [US3] Tests for what was untested, in tests/gui/test_mg4350_recovery_every_door.cpp: crashOnDraft, recoverThroughRecent, planTextAfterRecover, outsideVersionSameBranch, exportNotWritten, updatedSongDraftClose, updatedSongRealStop; registered as backlog.mg4350.ac07 to ac13 in tests/qt/CMakeLists.txt; per SC-006 to SC-008 (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log)
- [X] T022 [US3] A start mark for every branch the window shows, then the memory of the branch: `startOnShownBranch()` in src/gui/document.cpp, called by `switchBranch` and `attachImpl`; per FR-009 (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log)
- [X] T023 [US1] A failed Export opens the song read-only and says why: `recoveryExportFailure()` in src/gui/document.h/.cpp, `announceExportFailure()` in src/gui/mainwindow.cpp/.h; per FR-003; amendment 001 of specs/346-mg-346-startup-recovery (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log)
- [X] T024 [US3] A song last closed on a draft by a studio that didn't remember the branch opens there: `branchClosedBefore()` in src/gui/document.cpp; per FR-005, SC-008 (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log)
- [X] T025 [US3] Planted faults no-start-mark (as before) and outside-version-silent: crashOnDraft; outsideVersionSameBranch fail
- [X] T026 [US1] Planted faults export-ends-open (as before) and export-silent: exportNotWritten fails (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt, plants-table-2.txt)
- [X] T027 [US3] Planted faults no-old-close (as before) and any-close: updatedSongDraftClose; updatedSongRealStop fail
- [X] T028 [US1] Planted faults recover-read-only and plan-text-lost: recoverThroughRecent and planTextAfterRecover fail (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/plants-table.txt, plants-table-2.txt)
- [ ] T029 Guide: docs/guides/professional.md and docs/guides/troubleshooting.md say which branch a song opens on and what Export does; per FR-010 The branch sentence for the troubleshooting guide waits for the owner (words-g22.md, W8); the rest was there. Open until a gate has run docs.plan_and_critique_texts, which reads the sentences of both guides.
- [X] T031 [US2] newSongWay goes both New Song ways with their own buttons (File > New song... to Create song; Create, Send and Apply of an AI song with a mock reply), in tests/gui/test_mg4350_recovery_every_door.cpp; per SC-003, FR-008; planted fault no-after-steps (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log, plants-table-2.txt: newSongWay fails in both ways)
- [X] T032 [US1] unsavedSongFirst: with an unsaved song in the window the recovery question comes only after MG-4349's question, and Cancel leaves the stopped song untouched, in tests/gui/test_mg4350_recovery_every_door.cpp (backlog.mg4350.ac14); per FR-007; planted fault recovery-first (C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/own-3.log, plants-table.txt)
- [x] T030 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_mg4350_recovery_every_door no. 1940, test_studio_recovery no. 2127, test_recovery_* no. 2052 to 2054, test_studio_branch_switch no. 2117, test_studio_backup no. 2116, test_start_screen no. 2109, test_workspace_backup no. 5895 and all other tests Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d) The recovery, branch, backup, start screen and workspace tests and the list, guide and rule tests pass on the last commit

## Phase 9: Convergence

- [ ] T033 Add a registered tier_gate docs test that reads docs/guides/professional.md and docs/guides/troubleshooting.md and fails when the sentences on the branch a song opens on, the way back to main and Export that can't write are missing per FR-010 (missing) Written 2026-12-30 inside docs.plan_and_critique_texts, which runs in the gate (green by hand). The troubleshooting guide is checked for Export only; the branch sentence there waits for the owner (words-g22.md, W8). Open until a gate has run it.
- [X] T034 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: backlog.mg4350.ac15_session_and_storage_warning no. 2922 Passed) Add a case to tests/gui/test_mg4350_recovery_every_door.cpp that opens a song from the start screen with a saved composer session and with a storage warning due, and checks both after the open per FR-004 (partial) Written 2026-12-30 as sessionAndStorageWarning (backlog.mg4350.ac15_session_and_storage_warning), not compiled; open until a gate has run it.
