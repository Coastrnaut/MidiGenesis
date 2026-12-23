# Tasks: MG-4428 An edited candidate keeps two authors

**Input**: `specs/4428-mg-4428-edited-candidate-marks/` (spec, plan, research, data-model, contracts/edited-candidate.md, quickstart)

**Tests**: asked for. Written before the code they check. A task is ticked only from a saved log. Planted faults are patch files outside the
repository.

## Phase 1: Setup

- [ ] T001 Register the Qt-free check `mg4428_edited_candidate_check` in tests/pianoroll.cmake and the studio test `test_mg4428_edited_candidate_marks` with its ledger names in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Check of the reading rule in tests/core_standalone/mg4428_edited_candidate_check.cpp: a version with person notes, a note it did not change, an unknown version, undo and redo
- [ ] T003 `changedNotes` and `AuthoredVersion::personNotes` in include/midigenesis/pianoroll/authorship.h and src/pianoroll/authorship.cpp

## Phase 3: User Story 1 - The roll shows who wrote which note (P1)

**Goal**: two authors after an edit in the window. **Independent test**: keep, edit as child, apply, read the marks.

- [ ] T004 [US1] Check of record and reading in tests/core_standalone/mg4428_edited_candidate_check.cpp: one edit, two edits in a row, parent discarded, child undone and discarded, new opening
- [ ] T005 [US1] Studio test in tests/gui/test_mg4428_edited_candidate_marks.cpp: Edit as child, Keep as child, Apply, marks of the main roll, undo and redo, a new opening
- [ ] T006 [US1] `CandidateEdit` with `model` (1..128 printable characters, no space, `@` or backslash) and `personNotes` (ascending, each once, each a note of the child) kept by `keepEdit`, in include/midigenesis/orchestration/candidate_flow.h and src/orchestration/candidates/candidate_flow.cpp
- [ ] T007 [US1] Apply with `candidate.edited`, and the lookup's answer with the person's notes, in the same files and include/midigenesis/workspace/approval_author.h
- [ ] T008 [US1] The tracker asks for such a version, in src/pianoroll/authorship.cpp

## Phase 4: User Story 2 - The same for a candidate edited as a file (P1)

**Goal**: the command line says the same. **Independent test**: `candidate export`, change the file, `candidate edit`, apply in the tab.

- [ ] T009 [US2] Slot in tests/gui/test_mg4428_edited_candidate_marks.cpp with the command line in process

## Phase 5: User Story 3 - The export and the history name the model (P1)

**Goal**: the mark is there. **Independent test**: export with the AI mark on.

- [ ] T010 [US3] Slots in the same test: export mark and `studio revision show`; an offline variant's child without model and mark

## Phase 6: User Story 4 - Songs of today stay as they are (P1)

**Goal**: nothing stored is rewritten. **Independent test**: records before and after.

- [ ] T011 [US4] Check in tests/core_standalone/mg4428_edited_candidate_check.cpp: records without the field byte for byte as before, an old child and its approval read as before, a malformed field makes the record damaged, an unreadable child gives "author unknown"

## Phase 7: Polish

- [ ] T012 One paragraph each in docs/cli/README.md and docs/guides/professional.md
- [ ] T013 Planted faults as patches in MidiGenesis-tmp/spec-handover (planted-4428-*.patch), each run against its test: model not recorded; all changed notes the model's; the first edit's notes forgotten; approval without the model; an offline variant's child names a model; unknown shown as the model's; discarded children not read; malformed field accepted
- [ ] T014 Tests of the changed areas and all list, guide and rule tests on the last commit

## Dependencies

T001 -> T002, T003 -> US1 -> US2, US3, US4 -> Phase 7. In each story the test comes before the code.

## Parallel work

T009, T010 and T011 can be written beside each other after T007. T012 is independent.
