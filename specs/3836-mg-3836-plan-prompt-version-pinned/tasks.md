# Tasks: Plan prompt version named in the experiment arms and the factory (MG-3836)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts/version-rule.md](contracts/version-rule.md)

## Phase 1: Setup

- [ ] T001 Add the program `tests/core_standalone/plan_prompt_version_check.cpp` and the test `core.plan_prompt_version_pinned` in `tests/prompt_kit.cmake`

## Phase 2: Foundational

- [ ] T002 Give the shared default one home (whole number, 1 to 7, value 2) and a switch for tests in `include/midigenesis/orchestration/llm_song_plan.h` and `src/orchestration/llm_song_plan.cpp`

## Phase 3: User Story 1 - the arms (P1)

**Independent test**: every arm request under every other default has the bytes and hashes from before.

- [ ] T003 [US1] Write the hashes from before the change as literals and compare the 4 arm requests and the run plan in `tests/core_standalone/plan_prompt_version_check.cpp`
- [ ] T004 [US1] Name version 1 in the first requests and the baseline, version 2 in the repair turn, in `src/orchestration/plan_rule_arms.cpp`; say so in `include/midigenesis/orchestration/plan_rule_arms.h`

## Phase 4: User Story 2 - the factory batch (P1)

**Independent test**: the same batch planned under two defaults has the same texts and plan hash.

- [ ] T005 [US2] Plan a test batch (create sheet and a pinned request) under every default in `tests/core_standalone/plan_prompt_version_check.cpp`; check there too that the default is 2 and that options without a version follow it (FR-004)

## Phase 5: User Story 3 - the X3 and X4 record (P2)

**Independent test**: each statement names its source.

- [ ] T006 [US3] List the X3 and X4 cells and the reach of a default in `specs/3836-mg-3836-plan-prompt-version-pinned/research.md` (plans only, nothing sent)

## Phase 6: Polish

- [ ] T007 Prove the planted fault (the repair turn takes the shared default again) and restore `src/orchestration/plan_rule_arms.cpp`
- [ ] T008 Run the prompt, arm and factory tests and the governance checks for the new test in `tests/test-audit.tsv`

## Dependencies

T001 and T002 come first; T003 and T004 need T002; T005 needs T001; T006 stands alone; T007 and T008 come last.
T006 can run in parallel with everything. MVP: phases 1 to 3.
