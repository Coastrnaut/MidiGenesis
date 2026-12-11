# Tasks: CLI tool-loop runner (MG-1212)

**Input**: specs/1212-mg-1212-cli-tool-loop-runner/ (spec, plan, research, data-model, contracts/cli-loop-record.md)
**Tests**: requested; before the runner code. Fake CLI only (`mock: true`); never the real `claude`.

## Phase 1: Setup

- [ ] T001 Add tools/cli_bridge/cli_tool_loop.h/.cpp to `mg_cli_bridge`, the `cli_bridge_fake_claude` test program (tools/cli_bridge/bridge_fake_cli.cpp) and `test_cli_tool_loop` (link + MG_QT_TESTS_EXE + MG_FIXTURE_DIR) in tests/qt/cli_bridge.cmake
- [ ] T002 Synthetic fake session scripts in tests/fixtures/mg1212/ (three_turn.json, locked.json, long.json, swap.json, no_result.json, unknown_tool.json) and README.md

## Phase 2: Foundational

- [ ] T003 Fake CLI: parse `-p`, `--model`, `--max-turns`, `--mcp-config`, `--resume`; read the MCP config, start the bridge, MCP initialize + tools/list; emit system/init (tools as mcp__mgcell__ names), assistant/user events per scripted turn with tools/call through the bridge, result (success | error_max_turns), honour `no_result`, `model` override and `resume_final`, from the script named by MG_FAKE_CLAUDE_SCRIPT, in tests/tools/cli_bridge/bridge_fake_cli.cpp

## Phase 3: User Story 1 - one CLI call runs the loop (P1)

- [ ] T004 [US1] Test cases `threeTurnSessionMatchesApiLoop` (fake vs runToolLoop with a scripted provider: text, ok, tool order, executed/error flags, notes, handler runs, iterations, limitReached; record backend cli, mock true) and `lockedTrackRefusedThroughCli` in tests/qt/test_cli_tool_loop.cpp
- [ ] T005 [US1] `runCliToolLoop`, `ProcessCliInvoker` (QProcess, wall clock "default 900000" ms, pump between reads, kill own child), stream reader, MCP config in a QTemporaryDir, argv (no `--bare`), allow-listed env, census (MG-1213) and record in tests/tools/cli_bridge/cli_tool_loop.h/.cpp

## Phase 4: User Story 2 - loop turn budget (P1)

- [ ] T006 [US2] Test case `loopBudgetRecordedAndMismatchFlagged` (CLI argv has `--max-turns N`; CLI record and `apiLoopRecord` both hold loop_turn_budget N with turns_counted_by cli/api; budgets 2 vs 40 flagged `loop_turn_budget_mismatch`) in tests/qt/test_cli_tool_loop.cpp
- [ ] T007 [US2] `apiLoopRecord(const ToolLoopOptions&)`, `loopBudgetPair(api, cli)` in tests/tools/cli_bridge/cli_tool_loop.cpp

## Phase 5: User Story 3 - typed stops (P1)

- [ ] T008 [US3] Test cases `limitReachedThenFinalTurnByResume`, `modelSwapRefused`, `noResultIsUncertainNoRestart`, `unknownToolStopsLoop` in tests/qt/test_cli_tool_loop.cpp, with the matching handling in tests/tools/cli_bridge/cli_tool_loop.cpp

## Phase 6: Polish

- [ ] T009 `makeCliToolLoopRunner(...)` adapter to `orch::ToolLoopRunner` with test case `runnerSeamAdapter` in tests/tools/cli_bridge/cli_tool_loop.cpp and tests/qt/test_cli_tool_loop.cpp
- [ ] T010 Build Release (build token), run `test_cli_tool_loop`, `test_cli_bridge_*`, `test_cli_tool_census`, `^(governance|docs)\.` (test token); results into quickstart.md; divergence note (interim invoker/parser until MG-1206/1207)

## Dependencies

T001-T003 -> stories; US1 -> US2 -> US3 -> T009 (same files). MG-1215 wires the runner into mg_real_run.
