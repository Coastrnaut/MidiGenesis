# Outside converge: MG-3926
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged (tasks.md unchanged)
Replaces the joint-branch converge.md of 2026-12-23 (read at 1a94018253); that one stays in Git history. Its open tasks
T009-T012 are now in tests/gui/test_factory_claude_check.cpp (`unlistedEffortRefused` 4 rows, `listedOrNoEffortPasses` 2 rows).

Chains used below:
- Run page (studio window): Song factory panel built at src/gui/studio_shell.cpp:1526-1527 (`FactoryRunPage(factoryPanelRoutes(w_), ...)`)
  -> Start button src/gui/factory_run_page.cpp:225 -> `start` :406 -> `launch` :432 -> `fac::runFactory` :453/:459
  -> `resolve(arm, run)` src/ai/factory/factory_run.cpp:839 -> `factoryPanelRoutes` src/gui/studio_shell.cpp:1135, :1164
  -> `makeCheckedFactoryCliRoute` src/qt/factory_cli_route.cpp:166-167 -> `factoryProgramRefusal` :146-163.
- Ask view (studio window): Create on the compose page src/gui/studio_shell.cpp:1343-1349 (batch sentence) -> `openFactoryAsk` :2029-2051
  -> `FactoryAskView::plan` src/gui/factory_ask_view.cpp:124, :133 -> `env.arm` :413, :422 (`factoryProgramRefusal`);
  Release :197-204 -> `runStep` :225, :250 `runFactory` -> `env.resolve` :442 (`makeCheckedFactoryCliRoute`).
- CLI: `midigenesis_ws factory` host src/cli_ws/factory_host.cpp:88 (`makeCheckedFactoryCliRoute`).

Gate test T = `test_factory_claude_check` (tier_gate), Passed in gate 2. F = `cli.factory_cli_effort` (tier_gate), Passed.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | Run page and Ask view chains above; refusal at factory_cli_route.cpp:157-161 | yes | T `unlistedEffortRefused` (4 rows: level not listed, no --effort, help fails, help empty; Run page Start, Ask `arm()` and `resolve`) (tier_gate) | Passed | "factory.cli_effort_unavailable: the arm names effort max but Claude Code's --help does not list that level; nothing was sent" (Run page state; Ask view error via showError factory_ask_view.cpp:135) | T (runStateText and both error messages compared) | - |
| FR-002 | same; code and words only in factory_cli_route.cpp:158-161 | yes | T `unlistedEffortRefused` compares each view's message to `factoryProgramRefusal`'s; F checks the host's code and reason | Passed / Passed | as above | T, F | - |
| FR-003 | factory host :88, Run page studio_shell.cpp:1164, Ask view factory_ask_view.cpp:422/:442 all call the one function; no copy found | yes | T (equality with the shared function's words) | Passed | n/a | n/a | - |
| FR-004 | factory_cli_route.cpp:155 (only a named effort is checked) | yes | T `listedOrNoEffortPasses` (no effort, listed level `max`: Run page resolver gives a cli route; Ask `arm()` carries the effort and `resolve` gives a cli route) | Passed | none (route prepared as before) | n/a | - |
| FR-005 | resolver refusal returns before consent and any attempt, factory_run.cpp:839-840; fallback refused :842-845 | yes | T `nothingSent()` in every refusal row (no fake record, no attempt folder 1/1) | Passed | "nothing was sent" in the message | T | - |
| SC-001 | as FR-001/FR-002 | yes | T `unlistedEffortRefused` (all 3 refusal kinds, help unread as 2 rows, both views, 0 attempts) | Passed | as FR-001 | T | - |
| SC-002 | as FR-004 | yes | T `listedOrNoEffortPasses` | Passed | n/a | n/a | - |
| SC-003 | CLI chain | yes | F `cli.factory_cli_effort` (tier_gate) | Passed | "factory.cli_effort_unavailable ... does not list that level" (CLI stderr) | F | - |

## Gaps
None.
