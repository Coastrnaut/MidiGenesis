# Tasks: real_validation CLI dry run (MG-1216)

**Input**: spec.md, plan.md, data-model.md, contracts/dry-run.md

## Phase 1: Foundational

- [x] T001 Add `cliDryPlan(...)` building the `cli_plan` block (single-turn argv via `ai::buildCliArgs` with the placeholder system prompt, loop `argv_template`, bridge program file name and args, `mcp_server: mgcell`, isolation, preflight, flag_support, cli_version, binary_sha256, `estimate_basis: "api_prices_worst_case"`) in tests/tools/real_validation.cpp
- [x] T002 Make `dryCaps` return only the "nothing booked" note for provider `claude-cli` in tests/tools/real_validation.cpp

## Phase 2: User Story 1 - planned CLI cells, nothing started (P1)

- [x] T003 [US1] fullsong dry-run branch: when `g_cli`, add `cli_plan`, per-cell `max_turns`, `output_cap_tokens`, `timeout_seconds`, `processes`, `worst_usd`, `tools` (loop cells, `mcp__mgcell__<tool>` names of the first window's tool set) in tests/tools/real_validation.cpp
- [x] T004 [US1] aisong dry-run branch: same, per role loop with the MG-611 role tool set and the loop turn budget in tests/tools/real_validation.cpp
- [x] T005 [US1] Print `run worst_estimate_usd X` for CLI dry runs in `finishDryRun` in tests/tools/real_validation.cpp
- [x] T006 [US1] Tests: dry plan fields present, fake record file (FAKE_CLAUDE_RECORD) absent, transport spy zero, no wire/cli-cells/checkpoint, refusal writes no dry-run.json, API dry plan has no `cli_plan` in tests/qt/test_real_validation_cli.cpp

## Phase 3: Polish

- [x] T007 Build and run test_real_validation_cli and test_real_validation_authz through the token

## Dependencies

T001-T002 before T003-T005; T006 after T003-T005; T007 last.
