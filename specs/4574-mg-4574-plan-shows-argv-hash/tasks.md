# Tasks: The factory plan shows the argv hash of every planned call (MG-4574)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-output.md, quickstart.md
**Tests**: required; each red test is seen failing on today's code first.

## Phase 1: Setup

- [X] T001 (log: MidiGenesis-tmp/t1-build-logs/4462-t2.log, both passed) Register `cli.factory_plan_argv` and `cli.factory_argv_mismatch` in tests/cli/CMakeLists.txt beside `cli.factory_cli_route` (MG_WS_EXE, MG_FAKE_CLAUDE, offscreen)

## Phase 2: Foundational

- [X] T002 (log: 4462-t2.log) Move the argv hash into mg_core as `cliArgvSha256` in src/ai/provider/claude_cli_args.cpp (declared in include/midigenesis/ai/claude_cli.h), same bytes ("SHA-256 over the arguments joined by NUL"); src/qt/claude_cli_provider.cpp:17-23 calls it; existing cell-record tests unchanged

## Phase 3: User Story 1 - The person approves the command line too (P1)

- [X] T003 [US1] (logs: 4462-t2.log; red with planted-4574-not-pinned, spec-handover/4574-plants-run-2026-12-24/round-B.txt) Red test tests/cli/factory/test_factory_plan_argv.cpp: `midigenesis_ws factory plan` on a 2-cell pool with a cli arm shows `argv_sha256 <64 hex>` per cell and cell 1's command line; a plan with effort medium gives other hashes and another plan hash; the label's flags field is cell 1's hash; a mock arm shows `argv_sha256 -`
- [X] T004 [US1] (log: 4462-t2.log; a cli arm whose command line cannot be made is planned with an empty hash and argv_error, as test_factory_panel needs) In src/ai/factory/factory_run.cpp (pin rows, :394) build each cli cell's `CliInvocation` and store `argv_sha256` ("64 hex chars, or `-` for a mock arm") and cell 1's `argv` in run.json; include both in `planSha256`; set `label["flags"]` (:1779)
- [X] T005 [US1] (log: 4462-t2.log) Print the cell lines and cell 1's command line in src/cli/factory_batch_cli.cpp:613-617 exactly as contracts/plan-output.md

## Phase 4: User Story 2 - A send with another command line is refused (P1)

- [X] T006 [US2] (logs: 4462-t2.log cli.factory_argv_mismatch passed, written as the mismatch mode of tests/cli/factory/test_factory_plan_argv.cpp; red with planted-4574-no-send-check, round-A.txt) Red test tests/cli/factory/test_factory_argv_mismatch.cpp: plan, consent, then the test sets the fake program's route's test-only argument change (one extra argument, only with `--fake-claude`; help and flags unchanged): exit 4, `factory.argv_mismatch`, 0 starts of the fake; kill and run again: the same; no argument change: 1 start and the record's `argv_sha256` equals the plan's; an old run.json without argv hashes: `factory.plan_without_argv`, 0 starts; `factory rerun --cell 1` with the argument change: the same refusal (spec Edge Cases)
- [X] T007 [US2] (log: 4462-t2.log) Pass the planned hash with the request to the route and compare it in `beforeStart` in src/qt/factory_cli_route.cpp:50-54 (`cliArgvSha256(args)`); return `factory.argv_mismatch` with the contract's message
- [X] T008 [US2] (log: 4462-t2.log) Map `factory.argv_mismatch` to a pause in src/ai/factory/factory_run.cpp and refuse a cli run.json without `argv_sha256` with `factory.plan_without_argv` before `resolve` (:839)
- [X] T009 [US2] (log: 4462-t2.log core.factory_run passed) Extend tests/core_standalone/factory_run_check.cpp: a planted route whose argv hash differs gives 0 sends and the pause

## Phase 5: Polish

- [X] T010 [P] (log: t1.log docs.factory_plan_argv_text passed) Paragraph (FR-007) in docs/cli/README.md, section "Song factory (MG-3656)"; `docs.factory_plan_argv_text` (new)
- [X] T011 (log: t1-build-logs/final-targeted.log cli.factory_plan_argv, cli.factory_argv_mismatch, cli.factory_cli_route, cli.factory_cli_effort, cli.factory_ask passed; reset-wait4.log core.factory_run passed; auto-usage3.log cli.factory_auto_usage passed) Run the targeted tests and `cli.factory_cli_route`, `cli.factory_cli_effort`, `cli.factory_auto_usage`, `core.factory_run` (request bytes and mock runs unchanged, FR-006)

## Dependencies

T001-T002 first; red tests T003 and T006 before their code; US2 needs T004 (planned hashes).

## Implementation strategy

MVP: US1 (visible hashes). US2 makes them binding. Lands with part F on one gate.
