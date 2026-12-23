---
description: "Task list for MG-3907"
---

# Tasks: CLI sends run until the CLI account's weekly usage reaches 100% (MG-3907)

**Input**: specs/3907-mg-3907-cli-weekly-to-100/ (spec.md, plan.md, research.md, data-model.md, contracts/weekly-stop.md)

**Tests**: requested by the spec (FR-007, FR-008).

## Phase 1: Setup

- [X] T001 Configure the slot's Ninja build tree (`cmake --preset windows-msvc-ninja`) in build/windows-msvc-ninja

## Phase 2: Foundational

- [X] T002 Set `kCliWeeklyStopPercent` to 100.0 and update its comments (the weekly stop, the session-stop clear rule) in include/midigenesis/ai/cli_send_guard.h

## Phase 3: User Story 1 - The studio sends until the account is empty (P1)

**Goal**: `decideSend` stops only at 100%. **Independent test**: `core.cli_send_guard`.

- [X] T003 [US1] Rewrite the session-stop and stop messages to name the 100% stop ("the account has nothing left"; "enter a new reading below 100% to continue") in src/ai/cli_send_guard.cpp
- [X] T004 [US1] Replace the 79.0 stop case with planted weekly 78, 79, 95 and 99 allowed and 100 refused `cli.usage.weekly_stop` with `setsSessionStop`, keep every other case, in tests/core_standalone/cli_send_guard_check.cpp
- [X] T005 [P] [US1] Update the studio route test: consent wording names 100%, a reading of 100 refuses `cli.usage.weekly_stop`, a reading below 100 clears, in tests/qt/test_claude_cli_studio_route.cpp
- [X] T006 [P] [US1] Update the proof-D case's planted refusal to a 100% reading and its expected message in tests/gui/test_proof_d_cases.cpp

## Phase 4: User Story 2 - The factory keeps running until 100% (P1)

**Goal**: the factory stops only at 100%, exit 5 unchanged. **Independent test**: `core.factory_run`, `cli.factory_auto_usage`, `gui.factory_ask`.

- [X] T007 [US2] Rewrite the factory stop message to name the 100% stop in src/ai/factory/factory_run.cpp
- [X] T008 [US2] Rewrite the help line to name the 100% weekly stop in src/cli/factory_batch_cli.cpp (the guard line already prints the constant)
- [X] T009 [US2] Change the factory run check: planted weekly 79 and 99 send, 100 stops (with and without a five-hour figure), in tests/core_standalone/factory_run_check.cpp
- [X] T010 [US2] Change the automatic-usage CLI test: a 99% weekly report sends, 100% (and weekly-only 100%) stops with exit 5, in tests/cli/factory/test_factory_auto_usage.cpp and its CMake comment in tests/cli/CMakeLists.txt
- [X] T011 [P] [US2] Change the factory ask view test: a planted 100% reading stops before any send; 79% no longer does, in tests/gui/test_factory_ask.cpp

## Phase 5: User Story 3 - Every place says 100% (P2)

- [X] T012 [P] [US3] Settings panel "100% (fixed)" in src/gui/cli_route_settings_panel.cpp
- [X] T013 [P] [US3] Send preview "stop at 100% weekly" in src/gui/cli_send_preview.cpp
- [X] T014 [P] [US3] Route consent wording "stops at 100% of the week" in src/qt/cli_studio_route.cpp
- [X] T015 [P] [US3] CLI reference and proof-D how-to name the 100% stop in docs/cli/README.md and docs/lab/engineering/proof-d-how-to-test.md
- [X] T016 [US3] Search live sources and docs for a 79% weekly stop and fix any left (`grep -rn -E "79(\.0)?%" src include docs/cli`); update GUI tests that read the panel or preview text if any assert 79

## Phase 6: User Story 4 - Parallel factory runs do not interfere (P2)

**Independent test**: `factory.parallel_processes`.

- [X] T017 [US4] Write tests/cli/factory/test_factory_parallel_processes.cpp: per run k its own pool (cells `P<k>-1`, `P<k>-2`, distinct briefs), run folder and FAKE_CLAUDE_RECORD; plan and consent serially; start N `midigenesis_ws factory run --auto-usage --fake-claude` processes at once with a planted 99% weekly report and credential variables removed; assert exit 0 and `run done`, cells 001..002 replied once each, record title and request_sha256 match the run's own plan, route_actual `cli`, no foreign title in the folder, every JSON file parses, each fake record exists; N = 5, plus N = 20 when N = 5 takes under 15 s; print N and seconds
- [X] T018 [US4] Register `factory.parallel_processes` (PASS_REGULAR_EXPRESSION "factory_parallel_processes: OK", TIMEOUT 600, offscreen env) in tests/cli/CMakeLists.txt; add rows to tests/r6/end_user_paths/honesty-reasons.json and tests/governance/gate_core_step/core-step-dropped-tests.tsv if the checks require them
- [X] T019 [US4] Fix under this id any shared-state defect the test finds and record it in this file

## Phase 7: Polish

- [X] T020 Build the needed targets through the token (mg_core_tests, mg_qt_tests, midigenesis, midigenesis_ws and the studio) and run the feature tests plus `^(cli\.|factory\.|ai\.cli|test_cli|backlog\.mg36|governance\.(interface_index|r6_test_honesty)|core\.gate_core_step_dropped_list|mcp\.tool_catalog_current)` and the touched gui/qt/core tests, offscreen
- [X] T021 Regenerate catalogues with cmake/regen_generated.cmake if any generated file changes; check the interface index (0 defects) and test honesty (OK)

## Dependencies

T002 blocks T003-T016. US1 and US2 are independent after T002; US3 is text only; US4 is independent of US1-US3. T020-T021 last.

## Parallel examples

T005, T006, T011, T012-T015 touch disjoint files.

## Implementation strategy

MVP: T002-T004 and T007-T010 (both guards at 100%). Then wording, then the parallel test.

## Results (implement)

- T017: factory.parallel_processes passes at N = 5 (9.6 s). N = 20 measured 78.5 s, over the ~60 s budget, and is split to a
  follow-up (lead, 2026-12-22: "ship N=5 and split N=20 into a follow-up").
- T019: no shared-state defect in the product was found; the first failures came from the test's own pool text (a `%3%2`
  placeholder read as `%31`) and from the CLI route passing only an allow-list of variables to the program (the test now
  gives each process its own home folder and checks it in the fake's record).
- T020: on integ/music-drop-3907 (MG-3907 + MG-3908) 61 of 62 targeted tests pass; governance.r6_test_honesty fails only on
  tests whose programs this targeted tree did not build (program ''), not on this feature.
- T021: no generated file changed (governance.interface_index: 0 defects; no new schema, command or tool).

## Phase 8: Convergence

- [X] T022 Record the measured N = 20 outcome in the spec clarification and FR-008 (N = 5 only; N = 20 measured 78.5 s, follow-up) per FR-008 (partial)
