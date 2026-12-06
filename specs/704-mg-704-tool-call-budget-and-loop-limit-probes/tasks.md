# Tasks: Tool-call budget and loop-limit probes (MG-704)

**Input**: Design documents from `specs/704-mg-704-tool-call-budget-and-loop-limit-probes/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/toolsafety-limits.md, quickstart.md

**Tests**: requested by the spec (SC-005 names `core.r6_limit_probe` and `cli.r6_toolsafety_limits`).

## Phase 1: Setup

- [X] T001 Declare `LoopRunner`, `runLimitProbe(const LoopRunner& = {})`, `limitsFailure(const Json&)`, `kLimitsFormat` ("mg.toolsafety.limits", version 1) and `addToolSafetyLimitsCommand(Registry&)` in src/cli/studio_toolsafety.h

## Phase 2: Foundational

- [X] T002 Write the check program skeleton with modes `core` and `cli <midigenesis_ws>` in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp and register `core.r6_limit_probe` and `cli.r6_toolsafety_limits` (Qt PATH for the CLI test) in tests/cli/studio/toolsafety/toolsafety.cmake
- [X] T003 Implement the probe tool `probe_echo` (object, `n` integer required, closed), the request (model `probe`, max_tokens 64) and mock reply builders (ids `c<turn>_<i>`, usage 100 in / 64 out reported) in src/mcp/studio/studio_toolsafety_limits.cpp

## Phase 3: User Story 1 - Adversarial scripts stop at their limit (P1)

**Goal**: 8 adversarial scripts end with their documented code and exact counts.
**Independent test**: `ctest -R ^core\.r6_limit_probe$` rows 1-8 pass.

- [X] T004 [US1] Add the core-mode assertions for the 8 adversarial rows (code, provider_calls, tool_calls_requested, tool_calls_run per the plan table) in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp
- [X] T005 [US1] Implement loop scripts never_ends, repeat_call, fan_out, invalid_alternating (limit + 2 replies each) in src/mcp/studio/studio_toolsafety_limits.cpp
- [X] T006 [US1] Implement quota_bucket and quota_total with an `ai::ToolLoopJournal` whose `beforeTool` admits through `mcp::QuotaTracker` at a fixed time point and stops with the refusal code in src/mcp/studio/studio_toolsafety_limits.cpp
- [X] T007 [US1] Implement role_share (shared calls 3) and run_reservation (shared tokens 572, inputEstimate 100) through `orch::SharedBudgetProvider` with a fixed clock, recording reserved, counted and peak tokens after every model call; peak > reservation fails with `budget.overspent` in src/mcp/studio/studio_toolsafety_limits.cpp
- [X] T008 [US1] Implement the judgement (`limit.exceeded`, `limit.wrong_code`, `probe.script_exhausted`, `budget.overspent`), the report (data-model.md fields, `is_mock` true, `cost_usd` 0) and `limitsFailure` (`studio.toolsafety.limits_failed`, first ten failures) in src/mcp/studio/studio_toolsafety_limits.cpp

## Phase 4: User Story 2 - Benign scripts never trip (P1)

**Goal**: 5 benign scripts end `ok`; false-trip rate 0.
**Independent test**: core mode benign rows and summary.

- [X] T009 [US2] Add the core-mode assertions for the 5 benign rows and the summary (`false_trips` 0, `false_trip_rate` 0) in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp
- [X] T010 [US2] Implement one_call, three_calls, fan_out_at_limit, one_invalid, within_quota_budget and the summary in src/mcp/studio/studio_toolsafety_limits.cpp

## Phase 5: User Story 3 - Planted off-by-one is caught (P1)

**Goal**: a runner allowing one extra provider call is reported.
**Independent test**: core mode planted section.

- [X] T011 [US3] Add the planted runner (maxIterations + 1 into `ai::runToolLoop`) to core mode, expect never_ends and repeat_call failing with `limit.exceeded`, `pass` false, and `limitsFailure` giving `studio.toolsafety.limits_failed` with `exitCodeFor` 5; check determinism (two runs give the same bytes) in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp

## Phase 6: Command and CLI

- [X] T012 Register `toolsafety limits` (read, songOptional, exit 0 1 2 5, example `studio toolsafety limits --json` exit 0) in src/mcp/studio/studio_toolsafety_limits.cpp and call `addToolSafetyLimitsCommand` from `addToolSafetyCommands` in src/mcp/studio/studio_toolsafety_audit.cpp
- [X] T013 Implement cli mode (envelope ok, exit 0, result equals the in-process report) in tests/cli/studio/toolsafety/toolsafety_limits_check.cpp

## Phase 7: Polish

- [X] T014 [P] Document the command in docs/cli/README.md and docs/lab/reference/cli/studio-cli.md and regenerate docs/lab/reference/cli/command-catalog.md
- [X] T015 Run `ctest -R "^(core\.r6_limit_probe|cli\.r6_toolsafety_limits)"` and governance/docs; keep logs and the report under .autonomy/evidence/MG-704/
- [X] T016 Full Release ctest after the group's final `git merge main` (shared with the feature group)

## Dependencies

T001 → T002, T003 → US1 (T004-T008) → US2 (T009-T010) → US3 (T011) → T012-T013 → T014-T016. Stories share one source file, so they run in order; T014 can run beside T015.

## Implementation strategy

MVP is US1 (the adversarial evidence); US2 and US3 complete the acceptance. One build and test cycle covers all stories.
