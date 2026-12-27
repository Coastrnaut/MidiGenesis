# Tasks: MG-2478 Hear each conflict on its own before merging

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/conflict-audition.md
**Tests**: required

**CTest regex**: `^(backlog\.r8_205\.ac0[12]|core\.workspace_merge_conflict_audition|core\.workspace_merge_conflicts_standalone|gui\.merge\..*|test_studio_merge)$`

**Planted faults** (temporary, one at a time, then reverted):
- PF-1 (FR-001): MG-385 as passed: `enableAudition` not called from the window and the controls missing; backlog.r8_205.ac01 fails (no `mergeHearConflict`).
- PF-2 (FR-002): a side built from the whole side envelope (no filtering); core check and ac01 fail.
- PF-3 (FR-003): after `toggle()` the dialog reloads B from the full incoming song; ac01 fails after the switch.
- PF-4 (FR-006): `hearSelected` calls `setChoice(row, TakeIncoming)`; ac02 fails (choices and merged song differ).
- PF-5 (FR-007): no `cancel()` in `done(int)`; ac02 fails (`audition()->loaded()` is still true after `done`).
- PF-6 (FR-008): `mergeNow` resolves from a copy of the choices taken before the last `setChoice`; ac02 fails.

**Song kinds and edit path**: song workspace only (the merge action refuses without one, mainwindow.cpp:953-955); classic `.mgproj` unchanged. Auditions use no edit path; the merge commits only through `StudioDocument::commitMerge` (workspace service).

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/merge_conflicts.h and src/workspace/merge_conflicts.cpp (conflictRows, resolveConflicts), include/midigenesis/workspace/selective_merge.h:43-98, src/gui/merge_dialog.h/.cpp (constructor 32-90, prepare 106, setChoice 148, mergeNow 157), src/gui/ab_audition_controller.h/.cpp (load, setSideLabels, setStartBar 220 and the bar numbering of `exporter::planAlignedAudition`, setLoopRegion 294 with 1-based inclusive bars, cancel), src/gui/mainwindow.cpp:952-958, src/gui/studio_shell.cpp:1033 and 1445-1456, tests/core_standalone/workspace_merge_conflicts_check.cpp, tests/workspace_alternatives.cmake:47-54, tests/gui/test_studio_merge.cpp, tests/gui/test_finding_audition.cpp:148-160

## Phase 2: Foundational (core, Qt-free)

- [ ] T002 Add to include/midigenesis/workspace/merge_conflicts.h and src/workspace/merge_conflicts.cpp: `ConflictAuditionSide { Composition song; bool absent = false; int notes = 0; }`, `ConflictAudition { std::string key; ConflictAuditionSide base, current, incoming; int fromBar = 1, toBar = 1; }` ("1-based, inclusive; the bars all sides' notes sound in") and `Result<ConflictAudition> conflictAudition(const StagedMerge& staged, const std::string& key)`; rules from data-model.md: "Note and Track rows only; other kinds `ws.merge.audition_none`; an unknown key `ws.merge.audition_key`; the staged merge is not changed". Note row: per side copy `staged.<side>.score`, keep only track `value.noteTrack` with only `*value.note`; Track row: only track `identity` with that side's notes; absent side: header of the track from a side that has it, no notes, `absent = true`; bars per plan (current song's time map)
- [ ] T003 [P] New tests/core_standalone/merge_conflict_audition_check.cpp: a staged merge with two note conflicts, one delete-modify note (absent on current), one track conflict and one chord conflict (build like workspace_merge_conflicts_check.cpp); for each note and track row every side holds exactly the row's notes (count and pitches) and the tempo map and metre of the song; the absent side has the track header and 0 notes; the chord row gives `ws.merge.audition_none`; an unknown key gives `ws.merge.audition_key`; `staged` compares equal before and after; bars match the notes; prints "merge_conflict_audition_check: OK". Register in tests/workspace_alternatives.cmake after line 54 as `core.workspace_merge_conflict_audition` (mg_test_program into mg_core_tests, PASS_REGULAR_EXPRESSION)

## Phase 3: User Story 1 - hear one conflicting note in isolation (P1)

- [ ] T004 [US1] In src/gui/merge_dialog.h/.cpp add `enableAudition(qt::TransportService*, qt::MidiOutputService*, std::function<void()> beforeLoad)` creating `ab_` and the controls of the contract (`mergeHearConflict` "&Hear this conflict", `mergeAuditionPlay` "Pla&y / pause", `mergeAuditionSwitch` "S&witch sides", `mergeAuditionStop` "St&op", `mergeCompareBase` "Compare with b&ase", `mergeAuditionStatus`), each with an accessible name; disabled until a merge is prepared; `AbAuditionController* audition() const`
- [ ] T005 [US1] Add `bool hearSelected()`: current row's key -> `ws::conflictAudition`; `audition_none` -> status "This conflict has no notes to hear." and nothing loads; else `beforeLoad()`, `ab_->load(A, B, {}, idA, idB)` with A = current (base when `mergeCompareBase` is ticked), B = incoming; `setSideLabels` with "current"/"base"/"incoming" plus " (absent in <side>)"; `setStartBar(fromBar)`; in-app output `setLoopRegion(fromBar, toBar, 0, 0)`; status shows `ab_->describe()`; toggling the box while loaded calls `hearSelected()` again
- [ ] T006 [US1] Connect `table_->currentCellChanged` (row changes) to `ab_->cancel()`; call `ab_->cancel()` at the start of `mergeNow()` and in an override of `QDialog::done(int)`
- [ ] T007 [US1] In src/gui/studio_shell.h/.cpp add `void cancelAuditions()` (cancels `findingAb_` and `compare_->abController()` when loaded); in src/gui/mainwindow.cpp merge action call `dlg.enableAudition(transport_, midiOutput_, [this] { if (shell_) shell_->cancelAuditions(); })` before `exec()`
- [ ] T008 [US1] Add slot `isolatedAudition` to tests/gui/test_studio_merge.cpp: the fixture of prepareResolveAndMerge plus a second conflicting note and a note deleted on alt but changed on main; `qt::TransportService t(false)`; `dlg.enableAudition(&t, nullptr, [&] { ++beforeLoads; })` (each `hearSelected()` that loads calls it once: one sound source); prepare; for each note row: select, `hearSelected()`, every note of `audition()->pair()` sides (A and B songs) is only that row's note; after `play()`, after `toggle()` and after `pause()` the controller's `activeSong()` still holds only that note, and `loopRegion()` covers `fromBar..toBar` (a loop repeat replays the loaded material without a reload, ab_audition_controller.h:85-87, so the loaded sides are what a repeat plays); compare with base gives labels "base"/"incoming"; the delete-modify row's absent side says "(absent in incoming)" with 0 notes; a chord row (add one to the fixture) gives the no-notes message and `loaded()` false; all dialog mnemonics are unique (collect `&x` letters of every QAbstractButton and form label); version count unchanged
- [ ] T009 [US1] Register in tests/qt/CMakeLists.txt beside gui.merge.stale_parts_shown (line 1360): `backlog.r8_205.ac01` = `mg_studio_tests test_studio_merge isolatedAudition`, RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen ENVIRONMENT, comment `# MG-2478 (R8-205): each conflict heard on its own.`

## Phase 4: User Story 2 - decide and merge note by note (P1)

- [ ] T010 [US2] Add slot `noteByNoteMerge` to tests/gui/test_studio_merge.cpp: two note conflicts; through the dialog select row 0, `hearSelected()`, `setChoice(0, TakeIncoming)`, select row 1 (the audition is no longer loaded), `hearSelected()`, `setChoice(1, KeepCurrent)`; record the dialog's `staged()` and the row choices unchanged by each audition; `mergeNow()`; the committed song bytes equal those of a second workspace (same fixture) merged by a plain MergeDialog with the same choices and no audition; after `done(QDialog::Accepted)` (the dialog object still exists), `audition()->loaded()` is false and `audition()->stateWord()` is "cleared"; register `backlog.r8_205.ac02` = `mg_studio_tests test_studio_merge noteByNoteMerge` like T009

## Phase 5: Polish

- [ ] T011 Run the CTest regex through the test token; apply PF-1..PF-6 one at a time, record each failure, revert

## Dependencies

T001 -> T002 -> (T003 [P], T004) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Parallel

T003 (core check) beside T004-T006 (GUI).

## Strategy

Both stories are P1 and share the dialog; US1 first. Commit after T003, T006, T009, T010 and T011.

## Phase 6: Convergence

- [ ] T012 Add `ws::conflictAudition` (ConflictAudition/ConflictAuditionSide, errors ws.merge.audition_key and ws.merge.audition_none) to include/midigenesis/workspace/merge_conflicts.h and src/workspace/merge_conflicts.cpp, Qt-free, per FR-002 (missing)
- [ ] T013 Add the dialog audition controls, `enableAudition`, `hearSelected`, `audition()` and the cancel on row change, mergeNow and done(int) to src/gui/merge_dialog.h/.cpp per FR-001, FR-003, FR-004, FR-005, FR-007 (missing)
- [ ] T014 Wire `dlg.enableAudition(...)` into the merge action at src/gui/mainwindow.cpp:1107 and add `StudioShell::cancelAuditions()` per FR-001 and the one-sound-source edge case (missing)
- [ ] T015 Add and register core.workspace_merge_conflict_audition, backlog.r8_205.ac01 (isolatedAudition) and backlog.r8_205.ac02 (noteByNoteMerge) in the gate's product scope per FR-006, FR-008, SC-001..SC-003 (missing)
- [ ] T016 Apply planted faults PF-1..PF-6 and record each failure per FR-009 and SC-004 (missing)
