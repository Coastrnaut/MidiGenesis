# Tasks: MG-1348 Role-limit worst case and the upper-bound line

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/worst-case.md. **Prerequisite**: MG-1319 tasks done on
the same branch (price block, `--prices`, `admissionFor`).

**Feature test regex**: `^(backlog\.cap_0062\.ac01_price_role_call_real_limit_dry_run|backlog\.cap_0033\.ac01_price_dry_run_role_call_real_limit|cli\.r6_studio_roles|governance\.interface_index)$`

**Planted faults** (research.md R4), modes of case `worst_case` in tests/cli/studio/roles/roles_check.cpp:
- W1 the worst case without the `upper_bound` line -> the "line present" assertion fails.
- W2 calls counted as max turns (no final no-tool turn) -> the computed numbers differ -> fails.

Mock provider only, planted test prices, fresh temporary workspace, 0 outbound connections, 0 USD.

## Phase 1: User Story 1 - Worst case from role limits (P1)

- [x] T001 [US1] Add `kRoleRunUpperBound` (the exact sentence of contracts/worst-case.md) to src/mcp/studio/studio_roles.cpp (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0062.ac01 passed; plant W1 red)
- [x] T002 [US1] In the dry-run branch of `cmdRoleRun` (studio_roles.cpp:214, after the MG-1319 price) set `price.worst_case`: `calls = maxTurns + 1` (because `opts.finalTurnWithoutTools`, line 233), `input_tokens = calls x price.input_tokens`, `output_tokens = calls x req.maxTokens`, `cost_usd` from `ai::estimateCost` on those tokens with the same prices and model (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0062.ac01 passed; plant W2 red)
- [x] T003 [US1] With `--session`, set `covered` by comparing each limited dimension (its `limits` entry set and above 0; names as MG-1319's `price.dimension`) by its remaining amount (limits - used, from the MG-1319 block) with the worst case in the order requests, input_tokens, output_tokens, cost; `false` sets `dimension`; without a session `covered: null`; `price.admission` is not changed (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0062.ac01 passed, session case covered false)

## Phase 2: User Story 2 - Upper-bound line always kept (P1)

- [x] T004 [US2] Always set `worst_case.upper_bound = kRoleRunUpperBound` (no condition on session or prices) (slot-6 145e9d7be1, 2026-12-24: built; backlog.cap_0062.ac01 passed; plant W1 red)
- [x] T005 [US2] Add `worst_case` to the `price` output schema of the `role run` row (studio_roles.cpp:379); regenerate tests/resources/generated/reference/interfaces/interface-index.json (reader judge D, 2026-12-24: right; gate 3 20261224T145510Z)

## Phase 3: Tests

- [x] T006 Add case `worst_case` to tests/cli/studio/roles/roles_check.cpp: max turns 2, 3 and 8 give 3, 4 and 9 calls with calls x 256 output tokens and the matching cost at planted prices; a session with a 500-token remaining output limit gives `covered: false`, `dimension` naming the output-token limit (MG-1319's name) and an unchanged `price.admission`; no session gives `covered: null`; the line is present in the `--json` answer and in the text answer; 0 mock requests; plants W1-W2 (`--plant W1|W2`, modes of the check only) (slot-6 145e9d7be1, 2026-12-24: backlog.cap_0062.ac01 passed, features-final.log)
- [x] T007 Register `backlog.cap_0062.ac01_price_role_call_real_limit_dry_run` in tests/cli/studio/roles/roles.cmake next to the MG-1319 entry: `COMMAND mg_core_tests r6_studio_roles_check worst_case "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_worst"`, `PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK worst_case"`, TIMEOUT 600 (slot-6 145e9d7be1, 2026-12-24: registered and run, passed)

## Dependencies

MG-1319 T001-T009 -> T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007.

## Implementation Strategy

About 1-1.5 hours after MG-1319 on the same group branch; no split.

## Phase 4: Convergence

- [X] T008 Check the upper-bound sentence in the text output of `studio role run --dry-run` (without `--json`), per FR-002 (partial) (tests/cli/studio/roles/roles_check.cpp:499-506, in backlog.cap_0062.ac01_price_role_call_real_limit_dry_run: Passed in gate 4c, run 20261225T034316Z; red with planted-1348-W1-no-upper-bound-line, group-logs/g1/plants-result2.txt)
- [X] T009 Regenerate the interface index so the `role run` price schema lists `worst_case`, per T005 (partial) (2026-12-25: nothing to regenerate. The index has one row per command, with owner and support, and no output schemas, interface-index.json:9524-9531; governance.interface_index, which compares it with a fresh one, Passed in gates 4c and 5. The schema that lists `worst_case` is src/mcp/studio/studio_roles.cpp:596-599)
