# Tasks: Truncated role answers, no silent offline fallback

**Input**: `specs/1141-mg-1141-truncated-role-no-silent-fallback/` (plan, spec, research, data-model, contracts, quickstart)
**Tests**: requested by the spec (FR-009); each test is written before its code. Mocks and fakes only.

## Phase 1: Setup

- [X] T001 Merge main into the feature branch and confirm the role, coordinator and runner lines named in plan.md still match (src/orchestration/roles/role.cpp, src/orchestration/coordinator.cpp, tests/tools/real_validation.cpp)

## Phase 2: Foundational

- [X] T002 Add to Provenance in include/midigenesis/orchestration/role.h: `truncatedResponses` (int >= 0), `stopReasonRaw` (last response, "" if none), `fallbackCode` (one of `truncated`, `context_exhausted`, `refusal`, `invalid_answer`, `provider_failure`, `budget`, `cancelled`, `policy`, or ""), the code constants, and serialize them in provenanceToJson only when non-zero/non-empty (FR-007)
- [X] T003 Set them in askProvider in src/orchestration/roles/role.cpp: count MaxTokens responses (single request and every tool-loop turn through LoopBudgetGuard), keep the last raw stop reason, and set one code at every failure exit per research.md R2 (no resend added)

## Phase 3: User Story 1 - counted and named (P1)

- [X] T004 [US1] Write core.role_fallback_outcomes in tests/core_standalone/role_fallback_check.cpp (scripted providers): partial-text cut, empty cut (`response.truncated`), tool-loop cut, local `length` cut, context-window stop, budget skip, refusal, invalid answer, clean answer; each gives the expected code, truncated flag and count; exactly 1 provider request for a truncated role (SC-003)
- [X] T005 [US1] Add RoleOutcome and roleOutcomes() to include/midigenesis/orchestration/coordinator.h and fill it in Coordinator::account in src/orchestration/coordinator.cpp (one outcome per provenance; fallback = source offline and (calls > 0 or reason non-empty); code = provenance code, else `invalid_answer`)
- [X] T006 [US1] Write test_real_validation_role_outcomes in tests/qt/test_real_validation_role_outcomes.cpp with mock scripts role_cut (partial text), role_cut_empty, role_cut_loop and role_context; check the generation fields, counts, flags, wire totals and exit code 0; the clean run keeps every earlier field (FR-007)
- [X] T007 [US1] Add the mock scripts and the aisong record fields (generation.role_outcomes, truncated_by_role, fallback_by_role, roles_truncated, roles_fallback, all_roles_answered, all_roles_model_written, final.all_roles_model_written) and wire_log_totals results_truncated, results_context_exhausted, results_truncated_by_role (distinct ids) in tests/tools/real_validation.cpp

## Phase 4: User Story 2 - announced (P1)

- [X] T008 [US2] Extend tests: one `fallback` log event per fallback, including the second outcome of a two-outcome step (core check), and one warning `offline fallback (announced): role <role>: <reason>` with fallback_announced true (runner test)
- [X] T009 [US2] Emit the `fallback` session-log event for every fallback outcome in Coordinator::account (src/orchestration/coordinator.cpp); add top-level `warnings` and `generation.fallback_announced` in tests/tools/real_validation.cpp

## Phase 5: User Story 3 - Q11 (P1)

- [X] T010 [US3] Write the planted cells and expected table in tests/oracles/q11/cases (clean real-model-labelled pass; truncated, budget, flag/wire disagreement, missing role field, missing field fail)
- [X] T011 [US3] Implement mg_oracle_q11 in tests/oracles/q11/main.cpp with tests/oracles/q11/PROTOCOL.md (independence statement; only the oracle family's JSON reader), register it and `oracle.q11_planted` in tests/oracles/CMakeLists.txt

## Phase 6: Polish

- [ ] T012 Update docs/guides/privacy-security.md if a recorded-field list changes; build Release and run the targeted tests through the tokens (feature tests, ^(governance|docs)\., the orchestration, real_validation and oracle areas)
- [ ] T013 Name the new record fields, the `fallback` event and the Q11 oracle in the hand-back to the lead for research (no research file edits)

## Dependencies

T002-T003 before every story; US1 before US2 (the outcomes carry the announcement); US3 needs only the field names of US1/US2 (planted files), so it can run beside them.

## Parallel examples

T004 and T006 (different test files); T010/T011 beside T005-T009.

## Implementation strategy

MVP: US1 + US2 (the fallback is counted and announced); then US3 (Q11). Commit after each task.
