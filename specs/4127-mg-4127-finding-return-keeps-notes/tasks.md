# Tasks: MG-4127 Coming back from a finding keeps the selected notes

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 2535, 2536 and 5943 Passed. "night B4" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3 (kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb), read at cd0451833d. Ticked by hand from that report on 2026-12-30.


**Input**: [plan.md](plan.md), [spec.md](spec.md), [data-model.md](data-model.md), [contracts/return-selection.md](contracts/return-selection.md)
**Tests**: required (each AC on the person's way, each with its planted fault).

## Phase 1: Setup

- [X] T001 Confirm the fault on fb5dd0b012 by reading src/pianoroll/gesture.cpp:30-35 and src/gui/studio_shell.cpp:2392-2407 (done in specify; recorded in spec.md).

## Phase 2: Foundational (view history carries the remembered notes)

- [X] T002 Add `std::vector<StableId> keptNotes` to `ViewPlace` in include/midigenesis/shell/view_history.h with a hand-written `operator==` over the view fields only ("not part of identity", data-model.md); comment MG-4127.
- [X] T003 In src/shell/view_history.cpp: `visit` of a place equal to the current one copies a non-empty `keptNotes` onto it; `settle` keeps the current place's `keptNotes`.
- [X] T004 [P] Extend tests/core_standalone/view_history_check.cpp (core.view_history): a place with keptNotes equals the same place without; visit-equal adopts the notes; back returns them; settle keeps them.

## Phase 3: User Story 1 - back from a finding, my notes are still selected (P1)

**Independent test**: backlog.mg_4127.ac01_return_keeps_notes and backlog.mg_4127.ac02_deleted_note_left_out.

- [X] T005 [US1] In `StudioShell::showPlace` (src/gui/studio_shell.cpp) record `shownPlace()` with `keptNotes = roll_->gesture().selectedIds()` (FR-001).
- [X] T006 [US1] In `StudioShell::stepView` after the viewport restore: when `to->keptNotes` is not empty and every id in `roll_->gesture().selectedIds()` is among them, `roll_->adoptSelection(to->keptNotes)` (FR-002, FR-003, FR-008); no document call (FR-005).
- [X] T007 [US1] tests/gui/test_finding_audition.cpp slot `returnKeepsNotes`: two notes of the "Work" track selected (focus mode), Enter on the finding of the imported track, Alt+Left: the roll's and `s->selection().notes()` are the two ids; the song JSON and undo/redo are unchanged. Planted (comment in the test): without T005/T006 the roll holds 0 notes.
- [X] T008 [US1] Same file, slot `returnLeavesOutDeleted`: one of the two notes deleted through `doc->apply` while the finding is shown; Alt+Left selects the other only. Also (FR-003): a note of the finding's track chosen meanwhile means the remembered notes are not adopted; the roll then holds what the restored scope leaves (none).

## Phase 4: User Story 2 - the roll and the inspector agree (P1)

**Independent test**: backlog.mg_4127.ac03_roll_and_inspector_agree.

- [X] T009 [US2] In `LayeredRollWidget::setEditScope` (src/gui/pianoroll_raster.cpp:844) remember `gesture_.selectedIds()` before `setScope`; when it changed, `statusText_ = selectionText()` and `emit selectionChanged()` (FR-004).
- [X] T010 [US2] Same test file, slot `rollAndInspectorAgree`: after Enter, the roll's selection, `s->selection().notes()` and the inspector's `currentSelection().notes` are equal (empty); after Alt+Left all three hold the two notes. Planted: without T009 the shared selection still names two notes while the roll holds none. Same track: opening a finding of the "Work" track keeps the two notes (US2 scenario 2).

## Phase 5: Polish

- [X] T011 Register in tests/qt/CMakeLists.txt beside the MG-3113 block: backlog.mg_4127.ac01_return_keeps_notes;returnKeepsNotes, backlog.mg_4127.ac02_deleted_note_left_out;returnLeavesOutDeleted, backlog.mg_4127.ac03_roll_and_inspector_agree;rollAndInspectorAgree (RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen environment).
- [X] T012 After the gate has ended: one build `--target mg_core_tests mg_studio_tests` (-j 5, token), then tests through the test pool with the quickstart regex plus `^backlog\.mg_4127\.`; also the tests of the touched areas by name (`^(gui\.(pianoroll|layered_roll|context_inspector|shared_selection)|core\.view_history)`, adjusted to the registered names); check the programs are newer than the last source edit. Plant each fault once (revert T005/T006, then T009) and record that the matching test fails.

## Dependencies

T002-T003 before T005-T006; T009 is independent of T002-T006 (different files) [P]; T007, T008, T010 after their code; T011 with the tests; T012 last. AC-4: MG-4126 touches studio_shell.cpp:946-950 and track_manager_panel.cpp; no shared lines.

## Strategy

US1 first (the reported fault), US2 next; both in one build.

## Phase 6: Convergence

- [X] T013 Add a check where the notes the person chose while the finding was shown can still be edited after Alt+Left (multi-track mode, or notes of a track in the restored scope) and stay selected, not replaced by the remembered ones, per US1/AC3 and FR-003 (partial: `returnLeavesOutDeleted` with Return::ChosenElse only shows the earlier notes are not forced back; the new choice falls outside the restored scope, so "kept where it can still be edited" is not exercised)

## Phase 7: Reader W (2026-12-23, rechecks/read-w-studio.md)

- [x] T014 (independent reader, by reading, the fault was not run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5968 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) src/shell/view_history.cpp, include/midigenesis/shell/view_history.h, src/gui/studio_shell.cpp showPlace: a finding opened again from the same place replaces the remembered notes, also with nothing selected (`visit(place, true)`); tests/core_standalone/view_history_check.cpp (core.view_history) checks it; planted-4127-old-notes-kept.patch makes it fail, per FR-001 and the first edge case
- [x] T015 (night B4) spec: the first and last edge cases made consistent, FR-001 says the notes are replaced, Assumptions say MG-4126 is passed; requirements counts; CHK016 note; CHK018 public page (open)

## Phase 8: Convergence

- [x] T016 (independent reader, by reading, the fault was not run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5968 and 2546 to 2551 Passed, named here in place of converge.md. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Build `--target mg_core_tests mg_studio_tests` and run `^core\.view_history$|^backlog\.mg_4127\.` through the test pool, then planted-4127-old-notes-kept.patch (core.view_history fails), and name both logs in converge.md, per FR-001 and edge case 1 (partial)
- [x] T017 (gate 32: core.view_history no. 5943; night B4) Name a log of core.view_history on this branch for the rested-place and forward-and-back checks (view_history_check.cpp:56-58), per FR-007 and edge case 2 (partial)
- [x] T018 (gate 32: backlog.mg_4127.edge3_two_findings_two_returns no. 2535; night B4) tests/gui/test_finding_audition.cpp: a second finding opened from the first, then Alt+Left twice: each return selects what was selected before that step, per edge case 3 (partial)
- [x] T019 (gate 32: backlog.mg_4127.edge4_deleted_track no. 2536; night B4) tests/gui/test_finding_audition.cpp: the track of the remembered notes deleted while the finding is shown: Alt+Left selects none of them, the view returns as MG-3113 says, per edge case 4 (partial)

## Phase 9: Convergence

- [x] T020 (gate 38, run 20261231T112840Z at 61ca852466: backlog.mg_4127.ac01_return_keeps_notes Passed; independent reader: yes, test_finding_audition.cpp:161-169, :218, :333, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) tests/gui/test_finding_audition.cpp returnFromFinding: count the undo steps (not only canRedo and the song JSON) before opening the finding and after Alt+Left, and require them equal, per FR-005 and SC-004 (partial)
- [x] T021 (gate 38, run 20261231T112840Z at 61ca852466: backlog.mg_4127.ac01_return_keeps_notes Passed; independent reader: yes, on the as-built words below, test_finding_audition.cpp:185-194, :246-247, :331-332; the patch named there was not run; read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add a check that the remembered notes are never stored: the saved view session (captureViewSession / ViewSession JSON) after opening a finding and returning names no notes, per FR-006 (partial) (as built 2026-12-31: tests/gui/test_finding_audition.cpp `returnFromFinding` also saves the song and its view for real while the history holds the notes, and counts the notes' own numbers in every file of the studio. Red when the history is written to the settings, the song or the library: planted-4127-history-in-settings.patch)
