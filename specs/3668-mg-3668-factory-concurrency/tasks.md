# Tasks: Song factory run control parity (MG-3668)

- [x] T001 Arm `wall_limit_s` (60..14400, default 3600) in include/midigenesis/ai/factory.h and src/ai/factory/factory_spec.cpp
- [x] T002 [US1] Usage source (`RunOptions::usage`, default usage.json) asked before every send in src/ai/factory/factory_run.cpp
- [x] T003 [US3] Attempt `class` and `next_action`, run effects per class (contracts/classes.md) in src/ai/factory/factory_run.cpp
- [x] T004 [US2] `endProcessTree` in include/midigenesis/qt/claude_cli.h and src/qt/claude_cli.cpp (job object / process group)
- [x] T005 [US2] CLI route: wall limit as the call timeout, endProcessTree on, timeout class, in src/cli_ws/factory_host.cpp
- [x] T006 [US3] `factory status` prints class and next action in src/cli/factory_batch_cli.cpp
- [x] T007 Fake claude `hang_tree` mode in tests/tools/fake_claude_cli.cpp; refusal fixture tests/fixtures/claude_cli/factory_refusal.jsonl
- [x] T008 Tests: classes, jobs 12 with a planted source and 96% plant in tests/core_standalone/factory_run_check.cpp; hang_tree at a 2 s limit, refusal and malformed fixtures in tests/cli/factory/test_factory_cli_route.cpp
- [x] T009 docs/cli/README.md: wall limit, classes
- [x] T010 Build Release; targeted tests core.factory_run, cli.factory_cli_route, the claude cli Qt tests, core.threat_model; record results here

## Phase 2: Convergence

- [x] T011 Print each cell's class in the plain `factory status` lines (src/cli/factory_batch_cli.cpp) and check it in tests/cli/factory/test_factory_cli_route.cpp per FR-005 (partial)
