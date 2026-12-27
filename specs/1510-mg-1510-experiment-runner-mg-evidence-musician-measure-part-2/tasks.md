# Tasks: One melody, harmonised by several families

**Input**: Design documents from `specs/1510-mg-1510-experiment-runner-mg-evidence-musician-measure-part-2/`
**Tests**: planted cases first (constitution Principle V). Tests are written, not run; a task that runs a test stays open with
"run deferred to the final test run".

## Phase 1: User Story 1 - Compare families on one melody (P1)

**Goal**: one call, one file per family and a report. **Independent Test**: `evidence.harmonise_families`.

- [X] T001 [US1] Write the case `families` in `tests/evidence/harmonise/test_harmonise.cpp`: planted eight-bar melody, at least two families, every method with a fit or a reason, the melody unchanged in every file, the same bytes twice, a folder with files refused.
- [X] T002 [US1] Write the command in `tools/evidence/harmonise.cpp` (FR-001..FR-005, FR-007, FR-008) and add it to `tools/evidence/commands.h`, `commands.cpp` and `CMakeLists.txt`.

## Phase 2: User Story 2 - One family is not a comparison (P1)

**Goal**: a refusal and no files. **Independent Test**: `evidence.harmonise_one_family_refused`.

- [X] T003 [US2] Write the case `one_family_refused` in `tests/evidence/harmonise/test_harmonise.cpp`: named methods of one family, one family left after refusals, an unknown method, a track that does not exist, a drum track and a melody that is too long.
- [X] T004 [US2] Refuse before anything runs and again after the results in `tools/evidence/harmonise.cpp` (FR-006).

## Phase 3: Registration and evidence

- [X] T005 Register both tests in `tests/evidence/CMakeLists.txt` and add two rows to `tests/test-audit.tsv`.
- [X] T006 Run the tests `evidence.harmonise_*` (quickstart.md). Run deferred to the final test run. (met: evidence.harmonise_families and evidence.harmonise_one_family_refused passed in the gate on 5a4c65af3e, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. MVP: all, because the refusal is part of the acceptance text.

## Phase 4: Second review

- [X] T007 Say in the note of `report.json` that a family with more methods gets more tries, in `tools/evidence/harmonise.cpp` (FR-007).
