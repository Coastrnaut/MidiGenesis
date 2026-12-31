# Tasks: MG-4428 An edited candidate keeps two authors

**Input**: `specs/4428-mg-4428-edited-candidate-marks/` (spec, plan, research, data-model, contracts/edited-candidate.md, quickstart)

**Tests**: asked for. Written before the code they check. A task is ticked only from a saved log. Planted faults are patch files outside the
repository.

## Phase 1: Setup

- [X] T001 (2026-12-24, group-logs/g4/test-all-1.log: the seven backlog.mg_4428 tests registered and passed) Register the Qt-free check `mg4428_edited_candidate_check` in tests/pianoroll.cmake and the studio test `test_mg4428_edited_candidate_marks` with its ledger names in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 (2026-12-24, test-all-1.log: backlog.mg_4428.core_rule) Check of the reading rule in tests/core_standalone/mg4428_edited_candidate_check.cpp: a version with person notes, a note it did not change, an unknown version, undo and redo
- [X] T003 (2026-12-24, build-4.log, test-all-1.log) `changedNotes` and `AuthoredVersion::personNotes` in include/midigenesis/pianoroll/authorship.h and src/pianoroll/authorship.cpp

## Phase 3: User Story 1 - The roll shows who wrote which note (P1)

**Goal**: two authors after an edit in the window. **Independent test**: keep, edit as child, apply, read the marks.

- [X] T004 (2026-12-24, test-all-1.log: backlog.mg_4428.core_edits) [US1] Check of record and reading in tests/core_standalone/mg4428_edited_candidate_check.cpp: one edit, two edits in a row, parent discarded, child undone and discarded, new opening
- [X] T005 (2026-12-24, test-all-1.log: backlog.mg_4428.ac01_window_two_authors) [US1] Studio test in tests/gui/test_mg4428_edited_candidate_marks.cpp: Edit as child, Keep as child, Apply, marks of the main roll, undo and redo, a new opening
- [X] T006 (2026-12-24, test-all-1.log) [US1] `CandidateEdit` with `model` (1..128 printable characters, no space, `@` or backslash) and `personNotes` (ascending, each once, each a note of the child) kept by `keepEdit`, in include/midigenesis/orchestration/candidate_flow.h and src/orchestration/candidates/candidate_flow.cpp
- [X] T007 (2026-12-24, test-all-1.log) [US1] Apply with `candidate.edited`, and the lookup's answer with the person's notes, in the same files and include/midigenesis/workspace/approval_author.h
- [X] T008 (2026-12-24, test-all-1.log) [US1] The tracker asks for such a version, in src/pianoroll/authorship.cpp

## Phase 4: User Story 2 - The same for a candidate edited as a file (P1)

**Goal**: the command line says the same. **Independent test**: `candidate export`, change the file, `candidate edit`, apply in the tab.

- [X] T009 (2026-12-24, test-all-1.log: backlog.mg_4428.ac02_file_two_authors) [US2] Slot in tests/gui/test_mg4428_edited_candidate_marks.cpp with the command line in process

## Phase 5: User Story 3 - The export and the history name the model (P1)

**Goal**: the mark is there. **Independent test**: export with the AI mark on.

- [X] T010 (2026-12-24, test-all-1.log: backlog.mg_4428.ac03, ac04) [US3] Slots in the same test: export mark and `studio revision show`; an offline variant's child without model and mark

## Phase 6: User Story 4 - Songs of today stay as they are (P1)

**Goal**: nothing stored is rewritten. **Independent test**: records before and after.

- [X] T011 (2026-12-24, test-all-1.log: backlog.mg_4428.core_stored) [US4] Check in tests/core_standalone/mg4428_edited_candidate_check.cpp: records without the field byte for byte as before, an old child and its approval read as before, a malformed field makes the record damaged, an unreadable child gives "author unknown"

## Phase 7: Polish

- [X] T012 (2026-12-24, group-logs/g4/mg4428-t012-docs.log) One paragraph each in docs/cli/README.md and docs/guides/professional.md
- [X] T013 (2026-12-24, all ten planted-4428-*.patch red against their tests, MidiGenesis-tmp/spec-handover/4428-plants-run-2026-12-24/: B01, B05-B13, B23) Planted faults as patches in MidiGenesis-tmp/spec-handover (planted-4428-*.patch), each run against its test: model not recorded; all changed notes the model's; the first edit's notes forgotten; approval without the model; an offline variant's child names a model; unknown shown as the model's; discarded children not read; malformed field accepted
- [X] T014 (2026-12-24: backlog.mg_4428.* passed at 5ae0ef074e, test-all-1.log, and no later commit touches this feature's code; list, guide and rule tests on e3f1de2194, test-lists-2.log) Tests of the changed areas and all list, guide and rule tests on the last commit

## Dependencies

T001 -> T002, T003 -> US1 -> US2, US3, US4 -> Phase 7. In each story the test comes before the code.

## Parallel work

T009, T010 and T011 can be written beside each other after T007. T012 is independent.

## Gate 4c review (2026-12-25)

- Checklists judged by an outside reader in this review: all met except provenance.md CHK016 (what an earlier build shows for a kept child with the new edit note is not stated); fix through an amendment or a spec edit by the feature's owner.

## Phase 8: Outside review (2026-12-25)

- [x] T015 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: backlog.mg_4428.fr007_redo_discard_keep_marks no. 2542 Passed) Slot redoAndDiscardKeepTheMarks in tests/gui/test_mg4428_edited_candidate_marks.cpp: Undo and Redo of the Edit menu, then the tab's Undo, Discard of child and parent, and the applied version restored, all with the marks of FR-007 (written 2026-12-25; not built)
- [x] T016 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34.md, sha256 dcea685408, read at fa8b25def2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) FR-010 and contracts/edited-candidate.md say what an earlier build shows for a kept child with the note of its edit (provenance.md CHK016); written 2026-12-25 from the record reader before c68da9a30b, which checks no unknown field; CHK016 waits for the outside reader
