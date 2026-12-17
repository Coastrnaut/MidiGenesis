# Tasks: Song factory batch runner over Create (MG-3656)

**Input**: spec.md, plan.md, data-model.md, contracts/factory.md

## Phase 1: Foundational (core, Qt-free)

- [x] T001 Declare the factory types and functions in include/midigenesis/ai/factory.h (arm, pool, mock script, route interface, run options, results, join_turns)
- [x] T002 Arm/pool/mock readers and the label in src/ai/factory/factory_spec.cpp (`number` "1..9999 unique", `title` "unique non-empty", `brief` "1..4000 chars", `max_tokens` "1..128000", `pause_limit` "1..95")
- [x] T003 join_turns seam rule (repeat, line_end, cut_line, undecidable -> held) in src/ai/factory/factory_join.cpp

## Phase 2: User Stories 1, 3, 5 - plan, run, records, uncertain, rerun, dry run (P1)

- [x] T004 [US1] Run folder (pin, status, cells/NNN/attempt-K records written before send and before display), plan and dry run, bounded worker threads, cap in src/ai/factory/factory_run.cpp
- [x] T005 [US3] Uncertain cells skipped, `rerun` as attempt K+1 with the same request hash in src/ai/factory/factory_run.cpp
- [x] T006 [US1] Scripted mock route (`mg.factory.mock/1`, `mock: true`) in src/ai/factory/factory_spec.cpp

## Phase 3: User Story 2 - guards (P1)

- [x] T007 [US2] PAUSE/STOP files, usage reading re-read before every CLI send (unknown, stale, five-hour, weekly), consent, spend refusal stop, 429 pause in src/ai/factory/factory_run.cpp

## Phase 4: Commands and routes

- [x] T008 Commands plan|run|rerun|usage|consent|status|pause|resume|stop in src/cli/factory_batch_cli.cpp (+ .h), dispatched from src/cli/main.cpp (mock only; `cli` -> exit 7 naming midigenesis_ws)
- [x] T009 Claude Code CLI route over ClaudeCodeCliProvider (transcript in the attempt folder, raw stream for join_turns) in src/cli_ws/factory_host.cpp (+ .h), dispatched from src/cli_ws/ws_cli.cpp; sources added in src/CMakeLists.txt and src/cli_ws/CMakeLists.txt

## Phase 5: User Story 4 - joins in records (P2)

- [x] T010 [US4] Record turns, joined.txt with seams and hashes, held on an undecidable seam (runner uses the route's per-turn texts) in src/ai/factory/factory_run.cpp

## Phase 6: Tests and polish

- [x] T011 Test tests/core/core/test_factory_run.cpp registered as core.factory_run in tests/core/CMakeLists.txt
- [x] T012 Test tests/qt/test_factory_cli_route.cpp registered as qt.factory_cli_route in tests/qt/CMakeLists.txt (fake claude by absolute path)
- [x] T015 [US1] Pilot hold and release (`--pilot N`, `factory release --author`, release.json) and frozen request bytes (cells/NNN/request.txt, hash checked before every send) in src/ai/factory/factory_run.cpp and src/cli/factory_batch_cli.cpp (FR-017, FR-018)
- [x] T013 Document the factory commands in docs/cli/README.md
- [x] T016 Owner decisions 207/208 (FR-019, FR-020): refuse run folders inside MidiGenesis-out (`factory.out_repo`); completion per batch (`completion()`, `completionLine()`, status JSON, run output, `status.json` attended); tests in tests/core_standalone/factory_watch_check.cpp and tests/cli/factory/test_factory_cli_route.cpp
- [x] T017 Lead decision: pool schema `mg.factory.cells/1`; the CLI also reads an MG-3653 brief pool (checked, converted, schema and sha pinned); unknown schemas refused (`factory.pool_schema`); tests in factory_run_check.cpp and test_factory_cli_route.cpp
- [x] T014 Build Release and run the targeted tests (core.factory_run, qt.factory_cli_route, the CLI and studio suites touched: core.ai_verbs, core.cli_send_guard, qt claude cli tests) through the test token; record results here
