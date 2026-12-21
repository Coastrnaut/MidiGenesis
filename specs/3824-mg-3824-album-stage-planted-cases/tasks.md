# Tasks: Album stage planted cases (MG-3824)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md)

**Tests**: requested by the ledger (`backlog.mg_3824.ac01_album_stage_planted_cases`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register program `album_stage_cases_check` and test `backlog.mg_3824.ac01_album_stage_planted_cases` in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - Check a measure before it is used (P1)

**Goal**: 14 cases with known labels. **Independent test**: judge every record and compare label and place.

- [ ] T002 [US1] Album and songs in tests/fixtures/album_stage/planted/album.json and tests/fixtures/album_stage/planted/*.mgl (FR-006)
- [ ] T003 [US1] Index tests/fixtures/album_stage/planted/cases.json: "7 measures with one P and one F each, in `cases` or in `not_expressible`, no name twice" (FR-001, FR-005)
- [ ] T004 [US1] Checker that reads the record's text alone, by the seven rules, in tests/core_standalone/album_stage_cases_check.cpp (FR-004)
- [ ] T005 [US1] Planted fault: swap each known label in turn; the check names the case (SC-003), in tests/core_standalone/album_stage_cases_check.cpp

## Phase 3: User Story 2 - Notice a changed or missing case (P2)

**Goal**: a changed set is refused. **Independent test**: change one byte, drop one case, drop one reason.

- [ ] T006 [US2] sha256 of every file and of the index per version, in tests/fixtures/album_stage/planted/cases.json and tests/core_standalone/album_stage_cases_check.cpp (FR-002, FR-003)
- [ ] T007 [US2] Planted: changed file, changed index with the old version, dropped case, doubled case, missing reason (SC-004), in tests/core_standalone/album_stage_cases_check.cpp

## Phase 4: Polish

- [ ] T008 Run the feature test and `album.stage_contract`; planted results in specs/3824-mg-3824-album-stage-planted-cases/evidence/planted.md

## Dependencies

T001 first, then T002 to T005, T006 and T007, T008. No [P]: the stories share the test file.

## Implementation Strategy

US1 is the smallest useful step.
