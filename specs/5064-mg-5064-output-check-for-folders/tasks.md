# Tasks: The two commands that write folders keep the output rules (MG-5064)

**Input**: Design documents from `specs/5064-mg-5064-output-check-for-folders/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, quickstart.md; MG-4917 on the branch

**Tests**: asked for by SC-001 to SC-004.

## Phase 1: Setup

- [ ] T001 Confirm in `src/cli/studio/studio_core.h` that `keepInputs`, `checkOutputPlace`, `writeOutput` and `alsoReads` of MG-4917 are on the branch

## Phase 2: Foundational

- [ ] T002 Name each file read under `--root` in `inv.alsoReads` in `src/cli/studio/studio_theory_fixtures.cpp` (FR-001)

## Phase 3: User Story 1 - A dry run writes nothing (P1)

**Independent Test**: a dry run into an empty folder.

- [ ] T003 [P] [US1] Test: dry run of `range variants` leaves the folder empty and reports 0 written in `tests/cli/range_cli.cmake` (FR-003, SC-001)
- [ ] T004 [US1] No folder, variant or table in a dry run in `src/cli/studio/studio_range.cpp` (FR-003)

## Phase 4: User Story 2 - A file that is read is never replaced (P1)

**Independent Test**: the definitions file has the name of a fixture in the output folder.

- [ ] T005 [P] [US2] Test: definitions under the name of a fixture; an unrelated set replaced in `tests/cli/output_never_input.cmake` (FR-001, FR-002, FR-006, SC-002)
- [ ] T006 [P] [US2] Test: `write-manifest` into the folder of the manifest it reads, changed and unchanged, in `tests/theory/fixtures/theory_fixtures_check_cli.cmake` (FR-001, FR-002, SC-002)
- [ ] T007 [US2] One checked set, asked before the first write, replaced atomically, in `src/cli/studio/studio_theory_fixtures.cpp` (FR-001, FR-002, FR-005)

## Phase 5: User Story 3 - Nothing is written into the project (P2)

**Independent Test**: an output folder inside a project.

- [ ] T008 [P] [US3] Test: `range variants --out` inside the project in `tests/cli/studio/album_cues/album_cues.cmake` (FR-004)
- [ ] T009 [US3] The table through `checkOutputPlace` and `writeOutput` in `src/cli/studio/studio_range.cpp` (FR-004)

## Phase 6: Polish

- [ ] T010 Run the tests of quickstart.md and each plant of plan.md (SC-003, SC-004)

## Dependencies & Execution Order

T001, T002, then the stories in any order; T004 and T009 share a file. T010 last.

## Parallel Example

T003, T005, T006 and T008 are in different files.

## Implementation Strategy

Story 1 alone already repairs the false "nothing was written". All three join together.
