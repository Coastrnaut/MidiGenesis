# Tasks: real_validation backend option (MG-1215)

**Input**: specs/1215-mg-1215-rv-backend-option (spec, plan, data-model, contracts/options.md)
Tests are requested by the spec (acceptance runs on fakes).

## Phase 1: Setup

- [x] T001 Link `mg_cli_bridge` and the Qt CLI provider into `mg_real_validation`; add the `test_real_validation_cli` definitions (fake program paths, RUN_SERIAL, TIMEOUT 600) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add the option names (`backend`, `cli-program`, `cli-version`, `cli-program-args`, `cli-loop-program`, `cli-loop-program-args`, `cli-bridge-program`, `cli-bridge-args`, `loop-turn-budget`) to the option table and parse them into a `CliBackend` value with the contract's errors (`real.backend_invalid`, `real.backend_unsupported`, `real.backend_options`, `real.cli_program`, `real.cli_version`; loop budget "1..32") in tests/tools/real_validation.cpp
- [x] T003 Add the `tool-bridge --pipe NAME` subcommand calling `mg::clibridge::toolBridgeMain` before authorization in tests/tools/real_validation.cpp
- [x] T004 Add an optional tool-loop runner seam to `orch::FullSongOptions` (null = `ai::runToolLoop`) in include/midigenesis/orchestration/full_song_workflow.h and src/orchestration/full_song_workflow.cpp

## Phase 3: User Story 1 - backend per cell (P1)

- [x] T015 Add mode `subscription` (provider `claude-cli`, share `none`, cap 0) to mg.auth/1 in src/ai/authorization.cpp and its header comment; the gate asks for it on real CLI runs (FR-013) in tests/tools/real_validation.cpp
- [x] T005 [US1] Record `backend` in every fullsong/aisong result record and dry plan, print `backend: <b>` and write the `backend` wire event before the first send in tests/tools/real_validation.cpp
- [x] T006 [US1] Tests: dry plans with no backend / api / cli name the backend; bad value and unsupported commands exit 2 in tests/qt/test_real_validation_cli.cpp

## Phase 4: User Story 2 - CLI cell end to end on the fakes (P1)

- [x] T007 [US2] Auth preflight (MG-1209) before any process, exit 3 `cli.api_key_env`; preflight line on stdout and in the wire log in tests/tools/real_validation.cpp
- [x] T008 [US2] `ChainBuilder` CLI configuration (entry `experiment_cli`, `ClaudeCodeCliConfig`, zero prices, no key ring) and a `CliWireGuard` inner guard writing wire lines and `cli-cells.jsonl` request records (schema `mg.rv.cli_cell/1`) in tests/tools/real_validation.cpp
- [x] T009 [US2] CLI tool loops: fullsong tool_use (gen-t too) through the T004 seam and aisong role loops through `makeCliToolLoopRunner`, bridge `<exe> tool-bridge`, isolation extra arguments, loop records with census appended to `cli-cells.jsonl` in tests/tools/real_validation.cpp
- [x] T010 [US2] Result record `cli` block (program file name, sha256, version, auth mode, isolation, cells, `arm: cli`, mock) in tests/tools/real_validation.cpp
- [x] T011 [US2] Tests: mock plan_only fullsong on the group A fake, mock aisong on the group B fake, API-key refusal, CLI with `--share` refused, in tests/qt/test_real_validation_cli.cpp

## Phase 5: User Story 3 - loop turn budget (P2)

- [x] T012 [US3] `--loop-turn-budget` sets `ToolLoopOptions.maxIterations` (fullsong, aisong role policy) and the CLI `--max-turns`; records `loop_turn_budget`, `turns_counted_by`, per-loop `loop_budget_pair` in tests/tools/real_validation.cpp
- [x] T013 [US3] Tests: budget 5 recorded and `--max-turns 5` in the loop argv; 0 and 33 exit 2, in tests/qt/test_real_validation_cli.cpp

## Phase 6: Polish

- [x] T014 Update the header comment of tests/tools/real_validation.cpp and the option docs; regenerate tests/test-audit.tsv; run feature + governance/docs tests

## Dependencies

T001-T004 before stories; US1 -> US2 -> US3 (same file, sequential). No [P] tasks: one shared file.
MVP: US1 + US2.

## Phase 6: Convergence

- [x] T016 Write the `backend` wire event on CLI runs only, so an API run's wire log keeps its first line (test_real_validation_connect keyRingRolloverIsAnnouncedBeforeTheNextCall) per FR-008/FR-012 (contradicts)
