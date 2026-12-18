# Tasks: Add one part to a song (MG-3521)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - One more part, nothing else touched (P1, first useful step)

**Independent test**: add a pad to a song and compare all other parts

- [x] T001 [US1] Write `tests/core_standalone/part_proposals_check.cpp` (SC-001, SC-002)
- [x] T002 [US1] New part in `src/arrange/part_proposals.cpp` (FR-001, FR-002, FR-004, FR-006)

## Phase 2: User Story 2 - The part belongs to the song (P1)

**Independent test**: a song whose chords change; a pad written for it

- [x] T003 [US2] `studio part add` in `src/cli/studio/studio_part.cpp`, registered in `src/cli/studio/studio_commands.cpp`, as in contracts/part-add.md (FR-003, FR-005, SC-003)
- [x] T006 [US2] Key changes inside the song: `src/arrange/part_proposals.cpp` and a case in `tests/core_standalone/part_proposals_check.cpp` (edge case)
- [x] T007 [US2] The new part leaves its sound to the DAW when the song does: `src/arrange/part_proposals.cpp` (with MG-3552)

## Phase 3: Finish

- [x] T004 Register the test and its audit row in `tests/test-audit.tsv`; compile
- [x] T008 Row for `studio part add` in `docs/cli/README.md`
- [x] T005 Run the tests: core.part_proposals and the studio part, parity and catalog tests green on 2026-12-18 (feat/mg-3521-3523).

## Order

T001 before T002; T002 before T003, T006 and T007. A test is written before the code that it checks. The first phase alone is of use to a person.

## Phase 4: Convergence

- [x] T009 Name the valid roles and the usual engines of the role when a role or an engine is refused: `src/cli/studio/studio_part.cpp`, `src/arrange/part_proposals.cpp`, case in `tests/core_standalone/part_proposals_check.cpp` per Edge Cases (partial)
