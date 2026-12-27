# Outside converge: MG-4164

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (5)

Entry points used below:
- E1 `midigenesis factory cells ...`: src/cli/main.cpp:3701-3706 (also `midigenesis_ws factory ...`: src/cli_ws/ws_cli.cpp:2757-2759)
  -> src/cli/factory_batch_cli.cpp:275 `runFactoryCommand` ("cells" is a batch command, :632).
  - `--check FILE [--json]`: factory_batch_cli.cpp:319-325 -> src/ai/factory/factory_cells.cpp:467 `checkBenchCellsJsonl`.
  - `--run DIR`: factory_batch_cli.cpp:434-437 -> factory_cells.cpp:420 `readRunCells` (route from run.json arm :425) -> :461
    `safetyGroupOf` (factory_cells.cpp:253-279).
- E2 `mg_evidence backend-check`: tools/evidence/commands.cpp:58 -> tools/evidence/cli_backend.cpp:219-227 -> 
  tools/evidence/cli_backend_check.cpp:250-260 `backendCheckCommand` -> `runCheck`; cell field parse cli_backend.cpp:156-162.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | E1 --run -> readRunCells :461 -> safetyGroupOf :259-273 (answer = bench done, or safety_retried with acceptance sha match :265-269; block/bench mark :272) | core.factory_cells; tier_gate; Passed (factory_cells_check.cpp:281-284, 306-321: block, bench mark, accepted / unaccepted retry, refusal) | `group: answered_after_safety_stop`; yes | no |
| FR-002 | E1 --run -> safetyGroupOf :274-278 (route `cli` only; readLimited 64 MiB; empty/missing -> unknown; streamFacts) | core.factory_cells; tier_gate; Passed (:323-337 missing, empty, retry line, normal stream, mock route; :341-343 export via run.json route) | `safety_stop_unknown`; yes. The >64 MiB branch is not planted | no |
| FR-003 | E1 --run -> readRunCells :461 adds `group` only when non-empty | core.factory_cells; tier_gate; Passed (:257-267 whole-text byte comparison with the five pre-MG-4164 fields) | n/a | no |
| FR-004 | E1 --check -> checkBenchCellsJsonl :488-494 | core.factory_cells (:301-305) and cli.factory_cells (factory_cells.cmake:62-67, exit 2); tier_gate; Passed | "line N: group (answered_after_safety_stop or safety_stop_unknown)", code factory.cell_incomplete; yes (cli test matches `line 2: group`) | no |
| FR-005 | E1 --check -> checkBenchCellsJsonl :509-527 (groups both keys, without_groups lines/old/states) | core.factory_cells (:285-290, :345-353); cli.factory_cells (:41-53); tier_gate; Passed | key names; yes | no |
| FR-006 | E1 --check -> :517 early return of today's summary | cli.factory_cells (:26-34, exact text with and without --json); core.factory_cells (:268-269); tier_gate; Passed | exact bytes; yes | no |
| FR-013 | E1 --check --json -> factory_batch_cli.cpp:323 passes has("--json") -> :521-524 | cli.factory_cells (:41-57, list [3], no `_cells` without --json); core.factory_cells (:291-295, :345-353 order 1,2,3); tier_gate; Passed | usage line factory_batch_cli.cpp:64-65 "--json also lists the group's cells"; usage text not checked | no |
| FR-007 | E2 -> cli_backend.cpp:156-162 (`backend_fields.safety_stop_group`) | evidence.cli_backend_fields (fields.cmake:72 bad-safety-group.jsonl); evidence,full,tier_gate; not in gate | "must be answered_after_safety_stop or safety_stop_unknown"; only in the non-gate test | yes: test not in gate |
| FR-008 | E2 -> cli_backend_check.cpp:142-143 counting, :157-161 `safety_pooled` after the pooled/mismatch rules; plan flag :69-72 | evidence.cli_backend_check (check.cmake:87-93 mixed unit fails, :111-113 included/only pass); evidence,full,tier_gate; not in gate. Case "unit with a pooled defect too" not planted | "unit X pools N answer(s) after a safety stop and M unknown cell(s) with K other cell(s); give them their own unit or say \"safety_stop_group\": \"included\""; checked only outside the gate | yes: test not in gate |
| FR-009 | E2 -> cli_backend_check.cpp:162-166 per unit, :190-219 totals, :231 report key only with a mark; printed line :243-245 unchanged | evidence.cli_backend_check (check.cmake:95-113; split/switched expected reports unchanged); evidence,full,tier_gate; not in gate | report keys; checked only outside the gate | yes: test not in gate |
| FR-010 | E2 -> cli_backend_check.cpp:69-72 badPlan (`backend_check.plan`) | none: no plan fixture with another value (fixtures/plans has no such file) | "`safety_stop_group` can only be \"included\""; not checked | yes: no test |
| FR-011 | n/a (doc/process only): plan.md and spec FR-011; no registered entry changed in this feature's touch points | n/a | n/a | no |
| FR-012 | E1/E2: readRunCells writes only cell, title, attempt, old, bench, group (:430-461); safetyGroupOf reads only record/acceptance/stream, prints nothing | core.factory_cells byte comparison of the export (:263-267); tier_gate; Passed | n/a | no |
| SC-001 | E1 (as FR-001, FR-005) | cli.factory_cells (:36-61 marked vs pooled list); core.factory_cells (:285-300); tier_gate; Passed | yes | no |
| SC-002 | E1 (as FR-003, FR-006) | core.factory_cells (:257-269), cli.factory_cells (:26-34); tier_gate; Passed | exact text compared, not sha; yes | no |
| SC-003 | E1 --run (as FR-002) | core.factory_cells (:323-343); tier_gate; Passed. Uses an inline retry line, not tests/fixtures/claude_cli/safety_stop_retry_ok.jsonl named in T009 | yes | no |
| SC-006 | E1 --check --json (as FR-013) | cli.factory_cells, core.factory_cells; tier_gate; Passed | yes | no |
| SC-004 | E2 (as FR-008, FR-009) | evidence.cli_backend_check; evidence,full,tier_gate; not in gate | checked only outside the gate | yes: test not in gate |
| SC-005 | process: all tests above use planted folders under the build tree, mock route, no send | n/a | n/a | no |

## Gaps

1. FR-007, FR-008, FR-009, SC-004: the `mg_evidence backend-check` and `backend-fields` MG-4164 cases exist
   (tests/evidence/cli_backend/check.cmake:87-113, fields.cmake:72) but their tests carry label `full`, so the gate did not
   run them (tasks.md T015).
2. FR-010: no test plants a unit value other than `included`; also no case of a unit with both `pooled` and
   `safety_pooled` (FR-008 "also for a unit that already has a pooled defect") (tasks.md T016).
3. Minor, not counted: the 64 MiB stream limit of FR-002 is not planted; the factory usage text of FR-013 is not asserted.
