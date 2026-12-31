# Tasks: The two commands that write folders keep the output rules (MG-5064)

**Input**: Design documents from `specs/5064-mg-5064-output-check-for-folders/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, quickstart.md; MG-4917 on the branch

**Tests**: asked for by SC-001 to SC-004.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.range no. 4446, cli.output_never_input no. 4412, cli.r7_theory_fixtures no. 4180 and backlog.cap_0563.ac01 no. 4347 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Confirm in `src/cli/studio/studio_core.h` that `keepInputs`, `checkOutputPlace`, `writeOutput` and `alsoReads` of MG-4917 are on the branch

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Name each file read under `--root` in `inv.alsoReads` in `src/cli/studio/studio_theory_fixtures.cpp` (FR-001)

## Phase 3: User Story 1 - A dry run writes nothing (P1)

**Independent Test**: a dry run into an empty folder.

- [x] T003 (gate 32; g34d) [P] [US1] Test: dry run of `range variants` leaves the folder empty and reports 0 written in `tests/cli/range_cli.cmake` (FR-003, SC-001)
- [x] T004 (gate 32; g34d) [US1] No folder, variant or table in a dry run in `src/cli/studio/studio_range.cpp` (FR-003)

## Phase 4: User Story 2 - A file that is read is never replaced (P1)

**Independent Test**: the definitions file has the name of a fixture in the output folder.

- [x] T005 (gate 32; g34d) [P] [US2] Test: definitions under the name of a fixture; an unrelated set replaced in `tests/cli/output_never_input.cmake` (FR-001, FR-002, FR-006, SC-002)
- [x] T006 (gate 32; g34d) [P] [US2] Test: `write-manifest` into the folder of the manifest it reads, changed and unchanged, in `tests/theory/fixtures/theory_fixtures_check_cli.cmake` (FR-001, FR-002, SC-002)
- [x] T007 (gate 32; g34d) [US2] One checked set, asked before the first write, replaced atomically, in `src/cli/studio/studio_theory_fixtures.cpp` (FR-001, FR-002, FR-005)

## Phase 5: User Story 3 - Nothing is written into the project (P2)

**Independent Test**: an output folder inside a project.

- [x] T008 (gate 32; g34d) [P] [US3] Test: `range variants --out` inside the project in `tests/cli/studio/album_cues/album_cues.cmake` (FR-004)
- [x] T009 (gate 32; g34d) [US3] The table through `checkOutputPlace` and `writeOutput` in `src/cli/studio/studio_range.cpp` (FR-004)

## Phase 6: Polish

- [ ] T010 Run the tests of quickstart.md and each plant of plan.md (SC-003, SC-004)

## Dependencies & Execution Order

T001, T002, then the stories in any order; T004 and T009 share a file. T010 last.

## Parallel Example

T003, T005, T006 and T008 are in different files.

## Implementation Strategy

Story 1 alone already repairs the false "nothing was written". All three join together.
