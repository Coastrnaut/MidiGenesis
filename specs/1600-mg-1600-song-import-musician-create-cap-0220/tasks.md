# Tasks: Import a song from ABC text or a JSON note list (MG-1600)

**Input**: spec.md, plan.md, contracts/import.md. Tests are requested by the acceptance text.

## Phase 1: Foundational

- [ ] T001 Move the note name, note value and identifier helpers of src/mgl/decompiler.cpp into src/mgl/plan_values.h unchanged and use them from there
- [ ] T002 Declare `NoteTable`, `ImportResult`, `importSong` in include/midigenesis/mgl/note_import.h
- [ ] T003 Builder in src/mgl/note_import.cpp: note table to JSON plan, plan loader, compiler; place of the input added to each message (FR-001, FR-002, FR-003, FR-007)

## Phase 2: User Story 2 - JSON note list (P1)

- [ ] T004 [US2] JSON reader in src/mgl/note_import.cpp per contracts/import.md (FR-005)

## Phase 3: User Story 1 - ABC tune (P1)

- [ ] T005 [US1] ABC reader in src/mgl/abc_reader.cpp: header, notes, lengths, tuplets, ties, chords, rests, voices (FR-004)
- [ ] T006 [US1] Repeats with endings, bar check, left-out counts and named refusals in src/mgl/abc_reader.cpp

## Phase 4: User Story 3 - refusals and the command (P1)

- [ ] T007 [US3] `midigenesis mgl import` in src/cli/mgl_cli.cpp; nothing is written on a refusal (FR-006)
- [ ] T008 [US3] Register the three codes in src/mgl/diagnostic_registry.cpp and regenerate resources/mgl/diagnostics.json

## Phase 5: Tests and reference

- [ ] T009 tests/core_standalone/note_import_check.cpp (`backlog.cap_0220.ac01_abc_json_import_via_mgl`): expected note tables, planted invalid inputs, plan recompile gives the same song, one changed plan note changes one song note (SC-001, SC-002, SC-003)
- [ ] T010 tests/cli/mgl_import.cmake (`cli.mgl_import`): files written, exit codes, nothing written on refusal
- [ ] T011 Command reference docs/lab/reference/mgl/README.md (the `mgl` commands are described there, not in docs/cli/README.md)
- [ ] T012 Run the two tests and the decompiler and registry tests (run deferred to the final test run)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012. MVP: T001..T004, T009.
