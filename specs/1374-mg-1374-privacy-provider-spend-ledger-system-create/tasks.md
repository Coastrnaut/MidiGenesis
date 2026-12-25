# Tasks: Honest output and input limits on every role request (MG-1374)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-limits.md

**Test regex (targeted run)**: `^(backlog\.cap_0088\.ac0[1-3]_.*|ai\.toolloop_truncated_code|core\.budget_estimate_vs_recorded|core\.budget_price_missing_admission|core\.provider_budget_(standalone|concurrency|crash)|test_provider_budget_sqlite|governance\.r6_test_honesty)$`

**Tests**: requested by the acceptance text (planted faults); one Qt-free program, three rows.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1374-mg-1374-privacy-provider-spend-ledger-system-create/RESUME.md

## Phase 2: Foundational

- [X] T002 Add `ProviderBudget::outputLimitConfigured` (bool, default false), `OutputLimitSent {int tokens; source}` with source "`configured`, `step_default`, `provider_max`, `budget_left`", `Provenance::outputLimits` and `int stepOutputLimit(const ProviderBudget&, int stepDefault)` declarations with contract comments in include/midigenesis/orchestration/role.h
- [ ] T003 Add `conservativeInputBound(const StructuredRequest&) -> std::optional<std::int64_t>`, `kToolPreambleAllowanceTokens = 600` (comment: MidiGenesis's own allowance; documented tool-use system prompt figures read 2026-12-22 from https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview, research.md R3), a model table `{claude-opus-4-7: 804}` used instead of 600 for that model, and `kInputBoundUnknownCode = "budget.input_bound_unknown"` declarations in include/midigenesis/ai/budget.h
- [ ] T004 Add optional `boundInputTokens`, `boundCostMicros` ("nullopt = unknown") and `bool boundUnknown` ("unset = old route") to `ReservationRequest` in include/midigenesis/workspace/provider_budget.h

## Phase 3: User Story 1 - a cut-off tool call never changes the song (P1)

**Independent test**: `backlog.cap_0088.ac01_partial_tool_call_never_applied`

- [X] T005 [US1] Case `ac01` in tests/core_standalone/role_limits_check.cpp: a `RoleToolSession` over a MemoryWorkspaceStore song, a `PersistentBudgetProvider` on an in-memory ledger and a scripted mock provider replying `max_tokens` with (a) a non-parsing and (b) a parsing partial tool input to a request of max_tokens 400; assert provenance `stopReasonRaw == "max_tokens"`, `truncatedResponses == 1`, `fallbackCode` for `tool.arguments_truncated`, exactly 1 dispatched ledger attempt, workspace head revision and the session's staged proposals unchanged (read through the RoleToolSession's proposal list), 0 handlers run
- [X] T006 [US1] Planted run in tests/core_standalone/role_limits_check.cpp: a wrapper provider that rewrites the cut reply's stop reason to `tool_use` (a parser treating the partial object as finished) must make the ac01 expectations fail (counted quietly, the run passes only when the plant is caught)

## Phase 4: User Story 2 - the configured per-role limit is the one sent (P1)

**Independent test**: `backlog.cap_0088.ac02_configured_role_limit_sent`

- [X] T007 [US2] Set `outputLimitConfigured = true` in `roleProviderBudget` when `c.budget.maxOutputTokens > 0` in src/orchestration/roles/role_configuration.cpp
- [X] T008 [US2] Implement `stepOutputLimit` in src/orchestration/roles/role.cpp ("configured → budget.maxOutputTokens; else min(budget.maxOutputTokens, stepDefault)") and replace `std::min(ctx.budget.maxOutputTokens, 400)` in src/orchestration/specialists/specialist_util.cpp:155 and src/orchestration/specialists/theorist.cpp:443, and `std::min(ctx.budget.maxOutputTokens, 600)` in src/orchestration/specialists/melody_specialist.cpp:222
- [X] T009 [US2] Record each sent limit in src/orchestration/roles/role.cpp: `askProvider` single request (source `configured`/`step_default`, `provider_max` when `caps.maxOutputTokens` lowered it) and `LoopBudgetGuard::send` (`budget_left` when the loop budget lowered it); `provenanceToJson` writes `output_limits` only when non-empty
- [ ] T010 [US2] Case `ac02` in tests/core_standalone/role_limits_check.cpp: three roles configured 1024, 4096, 8192 run the commentary, theorist and melody-hook steps and one tool-loop step against a recording mock; every request's `maxTokens` and every ledger attempt's `reservedOutputTokens` equal the configured limit; a mock declaring `maxOutputTokens 2048` gives 2048 with source `provider_max`; an unconfigured role sends the step default with source `step_default`; a Provenance with no sent limits serialises byte-identically to today (no `output_limits` key, FR-006 old route); planted run restoring a fixed 400 for every role must be caught

## Phase 5: User Story 3 - the input bound under a cap is really a bound (P2)

**Independent test**: `backlog.cap_0088.ac03_conservative_input_bound`

- [ ] T011 [US3] Implement `conservativeInputBound` in src/ai/keys/budget.cpp per contracts/role-limits.md (ASCII prose ceil(ceil(bytes/2) x 1.25); non-ASCII bytes, tool declarations, output schema, tool inputs, tool results and thinking blocks 1 per byte; 16 per turn + 1; +600 when tools offered; never below `estimateInputTokensUpperBound`; nullopt for a content block type other than text, tool_use, tool_result, thinking, redacted_thinking)
- [ ] T012 [US3] In `BudgetedProvider::preflight` (src/ai/keys/budget.cpp:390) use the bound for the input and cost checks when `limits_.maxInputTokens > 0 || limits_.maxCost > 0`; nullopt there → `kInputBoundUnknownCode` (limit exceeded, not retryable, nothing sent); `PreflightEstimate.inputTokens` keeps the heuristic with its label
- [ ] T013 [US3] In src/workspace/provider_budget.cpp: `PersistentBudgetProvider::reservationFor` fills `boundInputTokens`, `boundCostMicros` (rounded up) and `boundUnknown`; `admit`/`reserve` use and store them only when the session or role budget has `maxInputTokens > 0` or `maxCostMicros > 0`, and refuse `boundUnknown` there with `ws.budget.input_bound_unknown`
- [ ] T014 [P] [US3] Add tests/fixtures/spend_limits/synthetic-requests.json (`mg.spend_limits.synthetic/1`: one mostly non-Latin request, one with a tool declaration over 8 KB, one with an image block; each `"label": "synthetic"` with `reference_tokens`)
- [ ] T015 [US3] Case `ac03` in tests/core_standalone/role_limits_check.cpp (argument: repository root): every MG-286 dispatch/result pair in tests/fixtures/r6/spend_safety/mg286/wire.jsonl and every synthetic request has bound >= reference (printed table of estimate, bound, reference, label; pairs without a reported count listed as skipped); the image request is refused under an input cap by both `BudgetedProvider` and the ledger and admitted unchanged without a cap; planted estimator that counts tool declarations at chars/2 must be caught

## Phase 6: Polish

- [ ] T016 Register program `role_limits_check` and rows `backlog.cap_0088.ac01_partial_tool_call_never_applied`, `backlog.cap_0088.ac02_configured_role_limit_sent`, `backlog.cap_0088.ac03_conservative_input_bound` (PASS_REGULAR_EXPRESSION "role_limits_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops them
- [ ] T017 Add a reviewed entry for `role_limits_check` to tests/r6/end_user_paths/honesty-reasons.json and run `mg_repo_check test-honesty` (must print "test honesty: OK")
- [ ] T018 Build `mg_core_tests` through the build token and run the targeted regex above; record the results in specs/1374-mg-1374-privacy-provider-spend-ledger-system-create/RESUME.md

## Dependencies

T002-T004 before every story. US1 (T005-T006) needs only T002 for provenance fields already present. US2 (T007-T010) needs T002. US3
(T011-T015) needs T003-T004. T016-T018 last. Stories are independent of each other.

## Parallel examples

T014 (fixture file) runs beside T011-T013. US1 and US3 can be implemented by two people at once (disjoint files except
the shared test program, edited in separate cases).

## Implementation strategy

MVP: US1 (test only, proves the existing rule end to end), then US2 (smallest product change), then US3.
