# Tasks: Three alternatives for chosen bars (MG-1663)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - Compare three versions of some bars (P1, first useful step)

**Independent test**: ask for three versions of bars 5 to 8 of the lead

- [x] T001 [US1] Add the cases to `tests/core_standalone/part_proposals_check.cpp` (SC-001 to SC-003)
- [x] T002 [US1] Alternatives in `src/arrange/part_proposals.cpp` (FR-001 to FR-004)
- [x] T003 [US1] `studio part alternatives` in `src/cli/studio/studio_part.cpp` as in contracts/part-alternatives.md (FR-005)
- [x] T006 [US1] Versions equal to the song are left out: `src/arrange/part_proposals.cpp` and a case in the test (FR-001)
- [x] T007 [US1] A failed store says how many versions were kept: `src/cli/studio/studio_part.cpp` (edge case)

## Phase 2: User Story 2 - Carry a part on (P2)

**Independent test**: a lead that ends after bar 4 of 8; covered by T001 and T002 (FR-004)

## Phase 3: Finish

- [x] T004 Compile
- [x] T008 Row for `studio part alternatives` in `docs/cli/README.md`
- [X] T005 Run the tests. Run deferred to the final test run. (met: core.part_proposals passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Order

T001 before T002; T002 before T003 and T006; T003 before T007. A test is written before the code that it checks. The first phase alone is of use to a person.
