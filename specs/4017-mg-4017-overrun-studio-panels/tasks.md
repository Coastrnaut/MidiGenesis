# Tasks: The input limit of a role and the estimate overruns in the studio window (MG-4017)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-panels.md, quickstart.md

Tests come first. The boxes stay open until a reader or a test log answers for them.

## Phase 1: Setup

- [ ] T001 Register `backlog.cap_0089.ac04_studio_overrun_view` for tests/gui/test_mg4017_studio_overrun_view.cpp in tests/qt/CMakeLists.txt

## Phase 2: Foundational (one rule for one call)

- [ ] T002 Add the cases for the words of one call and of the period to part `overruns` of tests/core_standalone/spend_guards_check.cpp
- [ ] T003 Add `callEstimate`, `callEstimateText` and `overrunText` to include/midigenesis/workspace/estimate_overrun.h and src/workspace/estimate_overrun.cpp; `estimateOverruns` uses `callEstimate`, and its report stays the same

## Phase 3: User Story 1 - the input limit in Role settings (P1)

**Independent Test**: 3 is stored for that role only and stops a loop; 65 is refused and nothing is stored.

- [ ] T004 [US1] Write the slots `limitIsStoredForOneRole`, `limitOutOfRangeIsRefused`, `offlineRoleHasNoLimit` and `savedLimitStopsTheLoop` in tests/gui/test_mg4017_studio_overrun_view.cpp
- [ ] T005 [US1] Add the field ("0 = no limit, else 1..64; 0 with an offline provider. The field takes 0 to 999, so that a wrong number can be refused aloud") and its note to src/gui/role_config_panel.h and src/gui/role_config_panel.cpp

## Phase 4: User Story 2 - the overruns in Cost and tokens (P1)

**Independent Test**: the planted period; row and sentence equal the report of the command.

- [ ] T006 [US2] Write the slots `overrunsMatchTheReport` and `nothingToCompareSaysSo` in tests/gui/test_mg4017_studio_overrun_view.cpp
- [ ] T007 [US2] Add the last column and the sentence to src/gui/cost_token_panel.h and src/gui/cost_token_panel.cpp

## Phase 5: Polish

- [ ] T008 [P] Describe the limit and the column in docs/guides/ai-composer.md
- [ ] T009 Build, run the tests of quickstart.md and renew the generated lists (tests/qt/CMakeLists.txt names the test)
- [ ] T010 Run the two planted faults of spec.md SC-003 on a build of their own, after the owner's approval, and take them out again
- [ ] T011 New shown words to the list for the owner and their yes (closeout/night-new-texts.md, outside the repository): the field "Input limit" with its note and spoken name, the column "Used more than estimated" with its words, the sentences under the calls, and the two entries in docs/guides/ai-composer.md

## Dependencies

T001 → T002 → T003 → T004..T007 → T009 → T010. The two stories are independent of each other after T003. T008 can be done at any time.

## Implementation strategy

User Story 1 first: it is the way in for MG-1375 AC-1.
