# Tasks: Evidence backend check (MG-1222)

**Input**: spec.md, plan.md, data-model.md, contracts/backend-check.md
**Tests**: requested (SC-001..SC-004): one cmake -P test over synthetic `mock: true` cells and plans.

## Phase 1: Setup

- [X] T001 Add `cli_backend_check.cpp` to tools/evidence/CMakeLists.txt; declare `Command backendCheckCommand();` in tools/evidence/cli_backend.h and add it in `cliBackendCommands()` (tools/evidence/cli_backend.cpp)

## Phase 2: Foundational

- [X] T002 Plan parser in tools/evidence/cli_backend_check.cpp: `units` non-empty list of {`name` unique, `arm`, `backend` "api|cli", `cells` non-empty list of `<cell_id>#<attempt>`}, optional `excluded[]` {`cell`, `reason` non-empty}; any defect exits 7 `backend_check.plan` with no report

## Phase 3: User Story 1 - pooled plans fail (P1, MVP)

**Independent test**: plans/pooled.json fails `backend_check.pooled`; plans/split.json passes.

- [X] T003 [US1] Rule `pooled` and the pass/fail outcome (exit 0 / exit 5 with the first defect's code) in tools/evidence/cli_backend_check.cpp
- [X] T004 [P] [US1] Fixtures tests/evidence/cli_backend/fixtures/plans/cells.jsonl, pooled.json, split.json
- [X] T005 [US1] Test tests/evidence/cli_backend/check.cmake and its registration `evidence.r8_cli_backend_check` in tests/evidence/cli_backend/cli_backend.cmake

## Phase 4: User Story 2 - hidden pooling (P2)

- [X] T006 [US2] Rules `declared_mismatch`, `arm_shared`, `cell_twice`, `cell_unassigned`, `unknown_cell` in plan order, then unassigned cells in cell-file order (tools/evidence/cli_backend_check.cpp)
- [X] T007 [P] [US2] One planted plan per rule plus malformed plans and an invalid cell file; cases in check.cmake asserting codes and that refusals write no report

## Phase 5: User Story 3 - side-by-side counts (P3)

- [X] T008 [US3] Report `mg.evidence.backend_check_report/1`: result, defects, `arms` {arm: {api, cli}}, counts {cells, api, cli, excluded, mock_cells, switched_cells} (tools/evidence/cli_backend_check.cpp)
- [X] T009 [US3] Fixtures plans/switched-cells.jsonl and switched.json (attempt 1 api excluded `spend_refusal`, attempt 2 cli); check.cmake asserts `switched_cells` 1 and identical bytes on two runs

## Phase 6: Polish

- [X] T010 Build mg_evidence (build token, -j 8) and run `ctest -R "^evidence\.r8_cli_backend_check$"`
- [ ] T011 Test-audit rows and the governance/docs run (group end, shared with MG-1221 T013)

## Dependencies

T001 -> T002 -> T003 -> T006 -> T008; fixtures (T004, T007, T009) in parallel with code.

## Strategy

MVP = US1 (ledger acceptance); US2 and US3 in the same file.
