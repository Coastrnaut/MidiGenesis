# Tasks: Import a song from ABC text or a JSON note list (MG-1600)

**Input**: spec.md, plan.md, contracts/import.md. Tests are requested by the acceptance text.

## Phase 1: Foundational

- [X] T001 Move the note name, note value and identifier helpers of src/mgl/decompiler.cpp into src/mgl/plan_values.h unchanged and use them from there
- [X] T002 Declare `NoteTable`, `ImportResult`, `importSong` in include/midigenesis/mgl/note_import.h
- [X] T003 Builder in src/mgl/note_import.cpp: note table to JSON plan, plan loader, compiler; place of the input added to each message (FR-001, FR-002, FR-003, FR-007)

## Phase 2: User Story 2 - JSON note list (P1)

- [X] T004 [US2] JSON reader in src/mgl/note_import.cpp per contracts/import.md (FR-005)

## Phase 3: User Story 1 - ABC tune (P1)

- [X] T005 [US1] ABC reader in src/mgl/abc_reader.cpp: header, notes, lengths, tuplets, ties, chords, rests, voices (FR-004)
- [X] T006 [US1] Repeats with endings, bar check, left-out counts and named refusals in src/mgl/abc_reader.cpp

## Phase 4: User Story 3 - refusals and the command (P1)

- [X] T007 [US3] `midigenesis mgl import` in src/cli/mgl_cli.cpp; nothing is written on a refusal (FR-006)
- [X] T008 [US3] Register the three codes in src/mgl/diagnostic_registry.cpp and regenerate resources/mgl/diagnostics.json

## Phase 5: Tests and reference

- [X] T009 tests/core_standalone/note_import_check.cpp (`backlog.cap_0220.ac01_abc_json_import_via_mgl`): expected note tables, planted invalid inputs, plan recompile gives the same song, one changed plan note changes one song note (SC-001, SC-002, SC-003)
- [X] T010 tests/cli/mgl_import.cmake (`cli.mgl_import`): files written, exit codes, nothing written on refusal
- [X] T011 Command reference docs/lab/reference/mgl/README.md (the `mgl` commands are described there, not in docs/cli/README.md)
- [x] T012 Run the two tests and the decompiler and registry tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Phase 6: Limits (lead review 2026-12-12)

- [X] T013 Limits of contracts/import.md in src/mgl/abc_reader.cpp: voices, notes written and played, chord size; lengths and times checked before each multiplication and addition (FR-008)
- [X] T014 Voice limit and number range in `readNoteList`, src/mgl/note_import.cpp; `Names::make` in src/mgl/plan_values.h no longer restarts its search for a repeated name (FR-008)
- [X] T015 One planted input per limit in tests/core_standalone/note_import_check.cpp (SC-004); run deferred with T012

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T013 -> T014 -> T015 -> T012. MVP: T001..T004, T009.

## Phase 7: Convergence

- [X] T016 A `:|` without `|:` goes back to the last double bar, as ABC 2.1 says; it went back to the last repeat sign or the start and played too much, src/mgl/abc_reader.cpp per US1/AC2 (contradicts)
- [X] T017 A `:|` that closes a second ending repeats nothing; it played the second ending twice per US1/AC2 (contradicts)
- [X] T018 A line of music that starts with a note and a repeat sign (`G:|`) is read as music, not as a field, and the spacer `y20` is skipped per FR-004 (partial)
- [X] T019 Cases for T016 to T018 in tests/core_standalone/note_import_check.cpp (written, not run)

## Phase 8: Convergence (amendment 001)

- [X] T020 End the second ending at its first bar line or at a new first ending, so that a later `:|` without `|:` is repeated, src/mgl/abc_reader.cpp per amendments/001.md point 2 (contradicts)
- [X] T021 Read a line that starts with `z:|`, `x:|`, `Z:|` or `y:|` as music, src/mgl/abc_reader.cpp per amendments/001.md point 3 (partial)
- [X] T022 One case per rule in tests/core_standalone/note_import_check.cpp (written, not run)
- [X] T023 Corrects T020: a plain `|` does not end a second ending, only `||`, `:|`, `|]`, `[|` or a new first ending; cases for endings of several bars and for `y:|` (written, not run), per amendments/001.md point 2 (contradicts)

## Phase 9: Convergence (a test for each half)

- [x] T024 note_import_check (checkNotation and five more refusals) and cli.mgl_import: the rows of the ABC table that no test used, left-out content with its count, the optional fields of a note list and their defaults, and equal bytes from the same input, per FR-004, FR-005 and FR-007 (partial) (written, not run)
