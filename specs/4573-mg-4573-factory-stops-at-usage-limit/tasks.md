# Tasks: The song factory stops at its usage limit before the next paid song (MG-4573)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/factory-usage-headroom.md, quickstart.md
**Tests**: required (spec §Tests and planted faults); each red test is written and seen failing on today's code first.

## Phase 1: Setup

- [ ] T001 Register `cli.factory_usage_headroom` in tests/cli/CMakeLists.txt beside `cli.factory_auto_usage` (same fake Claude program, MG_WS_EXE, offscreen, TIMEOUT 600)
- [ ] T002 [P] Register `core.factory_usage_estimate` in tests/core/CMakeLists.txt beside `core.factory_run` (mg_core_tests)

## Phase 2: Foundational

- [ ] T003 Add optional arm field `usage_points_per_song` ("number 0.1..100; absent = no planned estimate") to `Arm` in include/midigenesis/ai/factory.h and to the allowed keys and checks in src/ai/factory/factory_spec.cpp:43; it enters the plan hash
- [ ] T004 [P] Red test tests/core_standalone/factory_usage_estimate_check.cpp: settled records of 4 and 3 points give 4; an unsettled record and a 0 or negative use are left out; another arm label is left out; no record and no arm field give "none"

## Phase 3: User Story 1 - No song starts that the usage left cannot finish (P1)

**Independent test**: `cli.factory_usage_headroom` at 93% five-hour, 4-point estimate, limit 95: 0 sends for cell 3; at 85%: 1 send.

- [ ] T005 [US1] Red test tests/cli/factory/test_factory_usage_headroom.cpp over `midigenesis_ws factory run --auto-usage --jobs 1` with the fake program: two settled 4-point cells, then the planted 93% reading; expects exit 4, no attempt folder for cell 3, one `usage_headroom` event; NOT case 85% sends cell 3; seen failing on today's figure-only check
- [ ] T006 [US1] Same test: weekly 97% with a 4-point weekly estimate stops with `factory.usage_headroom_weekly`; `--jobs 2` with one going song counts two estimates
- [ ] T006a [US1] Same test (FR-008): no option of `factory run|rerun` starts cell 3 at 93%; the usage lists no override flag
- [ ] T007 [US1] Same test: `--wait-for-reset` with the fake reset poll waits and then sends cell 3 once; kill after the pause and run again gives 0 sends for cell 3
- [ ] T008 [US1] Implement `usageEstimate(run, arm)` in src/ai/factory/factory_run.cpp beside `spendSoFar` (:522) per data-model.md
- [ ] T009 [US1] In `gate()` after `checkUsage` (src/ai/factory/factory_run.cpp:1071) refuse when figure + estimate x (1 + going sends) >= limit; codes `factory.usage_headroom_five_hour` (paused) and `factory.usage_headroom_weekly` (stopped); with `canWait` go through `reachLimit`

## Phase 4: User Story 2 - The person reads why (P1)

**Independent test**: the line in the output, `factory status` and the Run page.

- [ ] T010 [US2] Message function in src/ai/factory/factory_run.cpp: "<window> usage F% + about E points for one song (the largest use of one song so far) would pass the limit L%; cell N was not started; nothing was sent"; "no estimate yet" in the status when there is none; used for haltMessage and the event note
- [ ] T011 [US2] Red test tests/gui/test_factory_run_page_usage_headroom.cpp (`gui.factory_run_page_usage_headroom`, offscreen, through the MG-4572 runner once it lands): the Run page shows the text of T010; register it in tests/qt/CMakeLists.txt
- [ ] T012 [US2] `factory status` prints the same line: assert in tests/cli/factory/test_factory_usage_headroom.cpp

## Phase 5: Polish

- [ ] T013 [P] Paragraph (FR-007) in docs/cli/README.md, section "Song factory: automatic usage readings (MG-3769)"; `docs.factory_usage_headroom_text` (new) checks the sentence
- [ ] T014 Run the targeted tests and `cli.factory_auto_usage`, `cli.factory_reset_wait`, `core.factory_run` (unchanged below the limit, FR-006)

## Dependencies

T001-T004 first; T005-T007 (red) before T008-T009; US2 after T009. T004 and T013 are parallel.

## Implementation strategy

MVP: US1 (the refusal). US2 adds the wording in three places. Part F (MG-4562, MG-4574, MG-4462) lands with it on one gate.
