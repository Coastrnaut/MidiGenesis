# Converge: MG-4048 (speckit-converge, 2026-12-22, after batch P's targeted run on d6683734a2; P's gate fb5dd0b012 still running)

Outcome: one task appended (T014, Phase 7). Checked 8 FR, 4 SC, 6 acceptance scenarios (US1 AC1-3, US2 AC1-2,
US3 AC1), the plan's touch-points and constitution I-VII. Judged by reading the code at fb5dd0b012; no script.
Evidence: the lead's report of batch P's targeted run and plants on d6683734a2 (P's gate on fb5dd0b012 has no result yet) (backlog.mg4048.ac01_answers_kept_core and
backlog.mg4048.ac01_vary_keeps_paid_studio pass; MG_PLANT_MG4048 and MG_PLANT_MG4048_PROFILE caught).

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/orchestration/contextual_actions.cpp:728-751 (`judge` stores each answer as it arrives, set as `call.onAnswer`); src/gui/ai_connection.cpp:422-436 (`handOverContextAnswer`), :472 | studio: `storedAtThird == 2` (two candidates stored when the third request is sent) | none |
| FR-002 | ai_connection.cpp:411-420 (provider failure, `ctx.reply_cut_off`), :467-470 (`ctx.reply_malformed`), each `break`s; contextual_actions.cpp:768-772 | provider failure: core `good, good, failure` and studio `mock.overloaded` | **partial**: no test reaches the cut-off or the malformed reply (T014) |
| FR-003 | contextual_actions.cpp:769-784 (outcome stored with `failure`, or failed with the code), :799 (`failure` written only when stored), :910 (read, "" when absent) | core :115-117 (2 candidates, requests 3, `provider.overloaded`); core :178 (first fails: failed, requests 1, no `failure`); studio record requests 3, failure `mock.overloaded` | none |
| FR-004 | src/gui/context_action_dialog.cpp:216-226 (`storedStatusText`), :241 | studio: status contains "2 of 3", `mock.overloaded`, "nothing was sent again" | none |
| FR-005 | contextual_actions.cpp:741-744, :753 (store error returned); ai_connection.cpp:429-432, :472 | core :166 `sent == 1` with a refusing store | none |
| FR-006 | ai_connection.cpp:438-475 sends at most `count` requests and never retries; no send on reopening | studio: reopened window lists 2, `adapter->calls == 3` (no new request) | none |
| FR-007 | research.md R5 audit table (file and line for every place) | the tools-off composer run has its own id: MG-4103 (ledger, scope names coordinator.cpp:893, roles/role.cpp:512, composer_session.cpp:454 and :154) | none |
| FR-008 | tests/gui/test_mg4048_vary_keeps_paid.cpp `varyKeepsPaidAnswers` (studio2 offscreen, Connect Claude, Vary with AI, count 3, MOCK behind the real chain); `everyActionClaude` (regenerate, vary, revise through the binding, profile `pp_...`) | planted faults MG_PLANT_MG4048 (answers held to the end) and MG_PLANT_MG4048_PROFILE (consent name as profile) are caught | none |
| SC-001 | as FR-001/FR-003 | studio: 2 candidates in Approvals | none |
| SC-002 | contextual_actions.cpp:758 (requests from the seam), ai_connection.cpp:457 (`++reply.requests` per send) | core :116 and studio: record requests 3 = 3 provider calls; core :178 requests 1 | none |
| SC-003 | candidates stored before the next send; no send on reopening | studio reopening: 2 listed, 0 new requests | none (a real process stop is not simulated; the stored-before-send ordering is what the reopening reads) |
| SC-004 | as FR-005 | core :166 | none |
| US1 AC1 | as FR-001..004 | studio `varyKeepsPaidAnswers` | none |
| US1 AC2 | ai_connection.cpp:467-470 | none | **partial** (T014) |
| US1 AC3 | contextual_actions.cpp:760-765 (a seam without onAnswer is judged after the reply) | core :190-191 (3 candidates, requests 3, no failure) | none |
| US2 AC1, AC2 | as FR-001, FR-006 | studio `storedAtThird == 2`; reopened window | none |
| US3 AC1 | as FR-005 | core :166 | none |
| Contextual binding (found by FR-008) | ai_connection.cpp:251 (`profileId` from `profileFromSettings`), :492 | `everyActionClaude`: each stored action's `providerProfile` passes `isValidProviderProfileId` | none; the local-model route is MG-4165 (`everyActionLocal` asserts today's offline-only offer and 0 sends) |
| Constitution II (offline default, no silent fallback, no resend) | no new connection; MOCK providers only; no retry | as FR-006 | none |
