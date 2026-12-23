# Tasks: Unreported token usage counted at its limit (MG-1372)

**Input**: Design documents from `specs/1372-mg-1372-privacy-provider-song-workspace-system-measure/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/usage-measure.md, quickstart.md

**Targeted test regex** (cycle-time rule 2a/2b, run after the final `git merge main`):
`^(backlog\.cap_0086\.ac01_measure_unreported_token_usage_limit|backlog\.mg_2975\.|backlog\.cap_0214\.ac02_all_20_roles_in_song_flow|core\.orchestration_standalone|core\.role_fallback_outcomes|core\.r6_studio_|cli\.r6_studio_)`
Rule 2c also applies (tests/privacy_provider.cmake changes): `ctest --preset agent-ninja-product`.

**New test**: `backlog.cap_0086.ac01_measure_unreported_token_usage_limit` (program `unreported_usage_check`). No new CLI
command, MCP tool or schema name, so the interface index is not regenerated.

**Planted faults** (each must make the new test fail if the product code is wrong, and each planted record must be caught):
- P1 "bound reported as actual": a session `usage` object with `unreported_calls` 2, `output_tokens` 2048,
  `output_tokens_bound` 2048, `tokens_reported` true -> `bound_as_actual`.
- P2 "observed shown as a number": the same block with `output_tokens_observed` 2048 -> `bound_as_actual`.
- P3 "bound below observed": `unreported_calls` 1, `output_tokens` 500, `output_tokens_bound` 300 -> `bound_below_reported`.
- P4 "unreported counted as zero" (product fault the test must detect): if the session drops the unreported calls, the
  2 x 1024 session shows bound 0 or 0 unreported calls and the test fails on SC-001.
- P5 "unsent call counted": a role refused before sending must leave the bound and count unchanged.
- N1/N2 (must pass): the three User Story 1 records and one record without the added keys give no problem.

**Tests**: requested by the ledger acceptance (named test). Scripted mock providers only; zero outbound connections.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge main into the build slot branch and re-read include/midigenesis/orchestration/role.h, src/orchestration/roles/role.cpp (askProvider single path and LoopBudgetGuard), include/midigenesis/orchestration/coordinator.h (SessionUsage) and src/orchestration/coordinator.cpp (account, toJson); if MG-1374 or MG-1375 has landed, keep their fields and adjust line references only
- [ ] T002 Repeat research R7: search tests/ (file names first, dropping every path containing "holdout") for whole-dump or hash comparisons of a session `usage` object or a provenance `usage` object from a mock run; if one exists, stop and report it (do not change the keys' placement under this id)

## Phase 2: Foundational

- [ ] T003 Add `int unreportedCalls = 0;` and `std::int64_t unreportedOutputBound = 0;` to `Provenance` in include/midigenesis/orchestration/role.h, each with a one-line comment "MG-1372: sent calls without reported usage and the sum of their sent output limits"
- [ ] T004 Add `int unreportedCalls = 0;` and `std::int64_t outputTokensBound = 0;` to `SessionUsage` in include/midigenesis/orchestration/coordinator.h ("reported output tokens plus the sent limits of unreported calls; the session stop still uses outputTokens", FR-008)

## Phase 3: User Story 1 - conservative bound and unknown observed count (P1)

**Goal**: FR-001..FR-004, FR-007, FR-008, FR-010. **Independent test**: 2 unreported calls x 1024 -> bound 2048, 2 unreported, observed null.

- [ ] T005 [US1] In src/orchestration/roles/role.cpp single-request path (after the response, near the `resp.usage.reported` block): when the call was sent (its failure is not `ai::failedBeforeSending`) and `!resp.usage.reported`, add 1 to `prov.unreportedCalls` and add `req.maxTokens` (or `budget.maxOutputTokens` when `req.maxTokens` is 0) to `prov.unreportedOutputBound`
- [ ] T006 [US1] In src/orchestration/roles/role.cpp `LoopBudgetGuard::send`: count each sent turn whose ok-or-failed-after-send response has `usage.reported` false and sum its clamped `r.maxTokens`; expose `unreportedCalls()` and `unreportedBound()` accessors; after `tools->run` in askProvider add them to `prov`; for replayed turns (`r.replayedTurns > 0`) whose loop result has `r.usage.reported` false, add `r.replayedTurns` calls and `r.replayedTurns x req.maxTokens` (spec Edge Cases)
- [ ] T007 [US1] In src/orchestration/roles/role.cpp `provenanceToJson`: inside the `usage` object write `"unreported_calls"` and `"output_tokens_bound"` (= reported `output_tokens` + `unreportedOutputBound`) only when `p.unreportedCalls > 0`, so earlier records are unchanged (same rule as `late_ms`, `truncated_responses`)
- [ ] T008 [US1] In src/orchestration/coordinator.cpp `Coordinator::account`: add `p.unreportedCalls` to `usage_.unreportedCalls`; keep `usage_.outputTokens` as the reported sum; set `usage_.outputTokensBound = usage_.outputTokens + sum of unreportedOutputBound`; do not change `contextFor` or the output-token stop (FR-008)
- [ ] T009 [US1] In src/orchestration/coordinator.cpp `Coordinator::toJson` usage block: when `usage_.unreportedCalls > 0` add `"unreported_calls"`, `"output_tokens_bound"` and `"output_tokens_observed": null`; leave `tokens_reported`, `input_tokens`, `output_tokens` unchanged (FR-007)
- [ ] T010 [US1] Write tests/core_standalone/unreported_usage_check.cpp part 1: a scripted mock provider (`isMock()` true, `usage.reported` false, records each `req.maxTokens`) in two roles with one call each at limit 1024 -> session JSON `unreported_calls` 2, `output_tokens_bound` 2048, `output_tokens_observed` null, `output_tokens` 0 (SC-001, P4); a mixed session (300 reported + one unreported at 1024) -> bound 1324, observed null, `output_tokens` 300; an all-reported session (300 + 200) -> none of the three added keys, `output_tokens` 500; a role refused before sending -> bound and count unchanged (P5); the session record still carries its mock label; the all-reported session's `usage` object, minus the session's own counters, dumps byte-equal to a literal pre-feature dump (no added key, SC-004); the scripted provider is an in-process `ai::ModelProvider` with no socket, client or credential (FR-009); expected numbers are literals in the test, not product calls

## Phase 4: User Story 2 - compare with an independent figure (P1)

**Goal**: FR-005, FR-011. **Independent test**: six cases give agrees, agrees, agrees, above_bound, below_reported, not_available.

- [ ] T011 [P] [US2] Create include/midigenesis/orchestration/usage_measure.h with `UsageMeasure`, `usageMeasureOf(const SessionUsage&)`, `IndependentUsage`, `UsageComparison`, `compareUsage`, `usageComparisonJson`, `usageMeasureProblems` exactly as in contracts/usage-measure.md (mg_core, no Qt, no network)
- [ ] T012 [US2] Create src/orchestration/usage_measure.cpp: `compareUsage` returns `not_available` when the figure is empty or negative or the source is not "1..64 bytes of `[A-Za-z0-9 ._-]`", `below_reported` when figure < reported, `above_bound` when figure > bound, else `agrees` (both ends inclusive); it reads and sends nothing; re-run the configure preset (src/orchestration is globbed)
- [ ] T013 [US2] Add part 2 to tests/core_standalone/unreported_usage_check.cpp: measure (reported 300, bound 1324) against 300, 900, 1324, 1500, 200 and none -> agrees, agrees, agrees, above_bound, below_reported, not_available (SC-002); a label of 65 bytes and a label with `/` -> not_available; the verdict names the source label

## Phase 5: User Story 3 - bound reported as actual is caught (P2)

**Goal**: FR-006. **Independent test**: planted P1-P3 named, N1/N2 not flagged.

- [ ] T014 [US3] In src/orchestration/usage_measure.cpp implement `usageMeasureProblems(const Json& usage)`: `bound_as_actual` when `unreported_calls > 0` and (`output_tokens_observed` is a number or `output_tokens >= output_tokens_bound`); `bound_below_reported` when `output_tokens_bound < output_tokens`; empty when the added keys are absent (old route)
- [ ] T015 [US3] Add part 3 to tests/core_standalone/unreported_usage_check.cpp: planted P1, P2, P3 give exactly their codes; N1 (the three session records produced in part 1) and N2 (a literal pre-feature usage block with only `tokens_reported`, `input_tokens`, `output_tokens`) give no problem (SC-003); print `unreported_usage_check: OK` only when every check passed

## Phase 6: Polish & Cross-Cutting

- [ ] T016 Register the test in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests unreported_usage_check core_standalone/unreported_usage_check.cpp)`, `target_link_libraries(unreported_usage_check PRIVATE mg_core)`, `mg_apply_flags(unreported_usage_check)`, `add_test(NAME backlog.cap_0086.ac01_measure_unreported_token_usage_limit COMMAND mg_core_tests unreported_usage_check)` with `PASS_REGULAR_EXPRESSION "unreported_usage_check: OK"` and `TIMEOUT 300`
- [ ] T017 If the gate's core filter drops the new test, add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv, kept sorted
- [ ] T018 Build (`agent-ninja-release`, through the build token, `-j 5`), run the targeted regex above and `ctest --preset agent-ninja-product`; confirm SC-004 by checking that the all-reported and offline session records in the existing session tests are unchanged (no failing golden) and report per story

## Dependencies & Execution Order

- T001-T002 first (T002 can stop the id). T003-T004 block every story.
- US1 (T005-T010) then US3's record check uses US1's records (T015 needs T010); US2 (T011-T013) only needs T004.
- T011 [P] can be written beside T005-T009 (different file). T016-T018 last.

## Parallel Example

```text
T011 (usage_measure.h) beside T005-T007 (role.cpp)
```

## Implementation Strategy

MVP is US1 (the measure and the null observed total). US2 and US3 add the comparison and the record check in the new
unit. Splits stay out (plan "Splits"): the session stop using the bound and the studio budget line.
