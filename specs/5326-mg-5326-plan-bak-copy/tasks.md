# Tasks: A plan that is replaced leaves a copy (MG-5326)

**Input**: `specs/5326-mg-5326-plan-bak-copy/` (spec, plan, research, data-model, contracts/save.md, quickstart)

**Tests**: required and written first. A box is ticked only from a named log of the shared build (TICK-RULE.md).

## Phase 1: Setup

None.

## Phase 2: Foundational

- [ ] T001 In `src/core/plan_project_pair.cpp`: read an older copy before the save and put it back after a failed one, taken out of `writeProject` and used by it (behaviour of the project's copy unchanged)

## Phase 3: User Story 1 - The hand-written plan can be had back (P1)

**Independent test**: `cli.mgl_pair_together`

- [ ] T002 [US1] `tests/cli/mgl_pair_together.cmake`: after `patch` and `fill` in place `song.mgl.bak` equals the plan with the author's comment, both notes are there, the folder's list has the one file more; to new files no copy and no note (FR-001, FR-002, SC-001)
- [ ] T003 [P] [US1] `tests/cli/mgl/mg5271_failed_save.cmake`, mode `whole`: the list and the content of `song.mgl.bak` (FR-001)
- [ ] T004 [P] [US1] `tests/core_standalone/mg5271_pair_check.cpp`: a changed plan, an unchanged plan with an older copy, a new plan (data-model.md, the three "saved" rows; FR-001)
- [ ] T005 [US1] `savePlanAndProject` and `planCopied` in `src/core/plan_project_pair.cpp`, `include/midigenesis/core/plan_project_pair.h`; the note in `savePair` of `src/cli/mgl_cli.cpp` (FR-001, FR-002)

## Phase 4: User Story 2 - A change that isn't made costs nothing (P1)

**Independent test**: `mg5271_pair_check`

- [ ] T006 [US2] `tests/core_standalone/mg5271_pair_check.cpp`: both copies, with and without older ones, after a failure at the plan, at the project and at both; after a stop at each step and after the finishing; an older copy that is a folder or held (FR-003, FR-004, FR-006, SC-002)
- [ ] T007 [P] [US2] `tests/cli/mgl_pair_together.cmake`: the refused and failed runs of part 1 and 2 with an older `song.mgl.bak`, which stays; `tests/cli/mgl/mg5271_failed_save.cmake`, mode `project`: no copy is left beside the plan
- [ ] T008 [US2] The putting back, and the refusal before the note is written, in `src/core/plan_project_pair.cpp` (FR-003, FR-004)

## Phase 5: User Story 3 - The copy never replaces a file of the command (P2)

**Independent test**: `cli.mgl_pair_together`

- [ ] T009 [US3] `tests/cli/mgl_pair_together.cmake`: the copy's place as the plan, the project and the patch file that are read and as `--out-project`, exit 2, words of contracts/save.md; `tests/core_standalone/mg5271_pair_check.cpp`, `capitals`: the project as the plan's copy (FR-005)
- [ ] T010 [US3] `checkPairNames` and the check for capitals in `src/core/plan_project_pair.cpp`; `refusePairNames` in `src/cli/mgl_cli.cpp` (FR-005)

## Phase 6: Polish

- [ ] T011 [P] `docs/mgl/README.md` and `docs/cli/README.md`, "Existing files": the copy and its limit (FR-008); new words into closeout/words-g17.md for the owner's yes
- [ ] T012 Planted fault SC-001: the plan is written without a copy in `src/core/plan_project_pair.cpp`; `cli.mgl_pair_together` turns red (waits for the owner's yes on plants)
- [ ] T013 Planted fault SC-002: the plan's older copy isn't put back in `src/core/plan_project_pair.cpp`; `mg5271_pair_check` turns red (waits likewise)
- [ ] T014 Run quickstart.md and the area tests of tests/cli, and note the log in plan.md "Results" (FR-007)

## Dependencies

T002-T004, T006, T007 and T009 before the code. T001 before T005 and T008. T011 can go beside them. Smallest useful part: User Stories 1 and 2 together, because a copy that
a failed save destroys is a new loss.
