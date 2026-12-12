# Tasks: real_validation CLI caps and usage ledger (MG-1217)

**Input**: spec.md, plan.md, data-model.md, contracts/options.md

## Phase 1: Foundational

- [ ] T001 Add `--usage-file`, `--usage-start` (0..100), `--cell-time-cap` (30..3600) to the fullsong and aisong option rows and parse them in `parseBackend` (CLI only, both-or-neither, required on non-mock CLI runs, refuse start or current reading >= 85 with exit 3 `cli.usage_stop`) in tests/tools/real_validation.cpp
- [ ] T002 Add `readUsage()` (schema `mg.cli_usage_reading/1`, `weekly_used_percent` 0..100) and `cliUsageGate(wire)` (delta >= start + 5, ceiling >= 85, unknown; halts the wire, writes the `usage_stop` wire event) in tests/tools/real_validation.cpp

## Phase 2: User Story 1 - weekly usage stop (P1)

- [ ] T003 [US1] Call `cliUsageGate` before every single-turn cell in `CliCellGuard::send` and every loop in `runCliLoopCell`, returning a LimitExceeded failure with nothing started, in tests/tools/real_validation.cpp

## Phase 3: User Story 2 - CLI usage ledger (P1)

- [ ] T004 [US2] Add `appendCliUsage(...)` writing `mg.rv.cli_usage/1` rows (label "estimate: subscription", cost_basis "estimate_subscription", charged_usd 0, API-price estimate, usage_source, reading, start) after each started cell, and sum the estimate in `cliRunJson` in tests/tools/real_validation.cpp

## Phase 4: User Story 3 - per-cell caps (P2)

- [ ] T005 [US3] Apply the time cap to single-turn and loop processes, pass the output cap to loops through `CLAUDE_CODE_MAX_OUTPUT_TOKENS`, record `caps` on every cell record and in the MG-1216 dry plan in tests/tools/real_validation.cpp

## Phase 5: Tests and polish

- [ ] T006 Tests (readings 12 / 15 / 90 / missing, spend file sha256 unchanged, cli-usage rows, caps, time-cap range) in tests/qt/test_real_validation_cli.cpp
- [ ] T007 Build and run test_real_validation_cli through the token

## Dependencies

T001-T002 before T003-T005; T006 after; T007 last.
