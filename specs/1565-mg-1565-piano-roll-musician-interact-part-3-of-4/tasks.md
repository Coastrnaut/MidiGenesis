# Tasks: Piano roll findings and note menu from the keyboard (MG-1565)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/finding-pair.md](contracts/finding-pair.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0198.ac01_enter_selects_finding_note_pair`,
`backlog.cap_0198.ac02_shift_f10_note_menu`).

## Phase 1: Setup

- [ ] T001 Confirm the reuse points (read only): theory::Finding in include/midigenesis/theory/checkers.h, adoptSelection / gesture cursor / copySelection / duplicateSelection in src/gui/pianoroll_raster.h, NoteTarget in include/midigenesis/pianoroll/edit.h

## Phase 2: Foundational (Qt-free)

- [ ] T002 Add include/midigenesis/pianoroll/finding_pair.h and src/pianoroll/finding_pair.cpp: findingNotePair (start at tick, else sounding; ties "lowest pitch, then lowest note id"; refusals pianoroll.finding_not_pair, pianoroll.finding_track_missing, pianoroll.finding_note_missing naming "bar B beat b") and describeFinding ("<rule id>, bar B beat b: <voice> and <voice>"); add the source to the mg_core source list
- [ ] T003 [P] Write tests/core_standalone/pianoroll_finding_pair_check.cpp and register `core.pianoroll_finding_pair` in tests/pianoroll.cmake

## Phase 3: User Story 1 - finding to note pair (P1)

- [ ] T004 [US1] LayeredRollWidget (src/gui/pianoroll_raster.h/.cpp): voice findings list (setVoiceFindings, voiceFindingsList, hidden when empty, after the roll in Tab order); Enter resolves against the current song, adopts the pair, sets the note cursor to the first voice's note, status on refusal, no song change
- [ ] T005 [US1] Test slot enterSelectsFindingPair in tests/gui/test_layered_roll_interact.cpp (planted parallel fifths found by the checker, Enter through the list, exactly 2 notes on 2 tracks; stale finding refused); register `backlog.cap_0198.ac01_enter_selects_finding_note_pair` in tests/qt/CMakeLists.txt

## Phase 4: User Story 2 - note menu from the keyboard (P1)

- [ ] T006 [US2] LayeredRollWidget: openNoteMenu on Shift+F10, Key_Menu and keyboard QContextMenuEvent; QMenu popup with Copy, Duplicate, Delete, Louder (+8), Softer (-8) at the cursor note rect top-left clamped into the roll; aboutToHide returns focus to the roll and keeps the cursor note; "No note under the cursor" otherwise
- [ ] T007 [US2] Test slot shiftF10NoteMenu in tests/gui/test_layered_roll_interact.cpp (menu open at the note, Escape -> roll focus and same cursor, 0 song changes; Delete action one undo step; no-note case) and register `backlog.cap_0198.ac02_shift_f10_note_menu`

## Phase 5: Polish

- [ ] T008 Add the dropped-list row for `core.pianoroll_finding_pair` if the gate core filter drops it (tests/governance/gate_core_step/core-step-dropped-tests.tsv), and the UX keyboard inventory rows (tools/repo_check/data/ux/keyboard.md) for Shift+F10 / Menu on a note and Enter on a finding
- [ ] T009 Build mg_core_tests and mg_studio_tests through the build token; run `core.pianoroll_finding_pair|backlog.cap_0198.ac0[12]` and the studio roll tests
- [ ] T010 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003, T004 → T005; T006 → T007; T008-T010 last.

## Parallel example

T003 while T004 is written; US1 and US2 touch the same widget, so they run one after the other.

## Implementation strategy

MVP = the Qt-free resolver and the Enter path (US1); then the note menu (US2).
