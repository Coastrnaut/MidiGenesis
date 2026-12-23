# Tasks: 'Vary with AI' keeps every answer that was already paid for (MG-4048)

**Input**: specs/4048-mg-4048-vary-keeps-paid-answers/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested by the spec (FR-008, a person's-way test plus a core check, one planted fault).

## Phase 1: Setup

- [X] T001 Confirm the fault in src/gui/ai_connection.cpp (`contextReply` returns an Error at the first failure) and src/orchestration/contextual_actions.cpp (`requests` 0 on a failed reply); record file:line in research.md R1

## Phase 2: Foundational

- [X] T002 Add `onAnswer` to `ContextProviderCall`, `delivered` and `failure` {code, message} to `ContextProviderReply`, and `failure` to `ContextActionView` in include/midigenesis/orchestration/contextual_actions.h ("`failure` (new, optional string)"; older records read as empty)

## Phase 3: User Story 1 - Answers already paid for wait in Approvals (P1)

**Goal**: send, store, send; the record counts requests and names the failure. **Independent test**: good, good, failure -> two candidates, requests 3, failure named.

- [X] T003 [US1] In src/orchestration/contextual_actions.cpp `ContextActionService::create` (provider route): move the judge-and-store step of one answer into a lambda; set it as `call.onAnswer`; after the reply judge the undelivered `roleResults` as before; record `requests` from the reply also when it carries a failure; outcome `stored` with `failure` when candidates exist, else `failed` with the failure code; write `failure` into `context.result` only when set
- [X] T004 [US1] In src/orchestration/contextual_actions.cpp read `failure` in `list()` and add "; stopped early (<failure>)" to `ContextActionView::stateText()` for Stored
- [X] T005 [US1] In src/gui/ai_connection.cpp `StudioAiConnection::contextReply`: after each good answer call `call.onAnswer` (when set; else collect as today), count `delivered`; on a provider failure, a cut-off reply (`ctx.reply_cut_off`) or a malformed reply (`ctx.reply_malformed`) set `reply.failure` and stop; return the reply (Error only when no route)
- [X] T006 [US1] In src/gui/context_action_dialog.cpp `createCandidates`: when the stored view has a failure, the status says "%1 of %2 alternatives stored; they wait in Approvals. The rest stopped: <failure>" (small helper of its own)
- [X] T007 [P] [US1] Core check tests/core_standalone/mg4048_context_answers_kept.cpp (Qt-free): seam calling onAnswer answers good, good, then failure -> 2 candidates, record requests 3, failure code; seam without onAnswer -> as before; the first request fails -> outcome failed, requests 1, the code (analysis C1); register `backlog.mg4048.ac01_answers_kept_core` next to the other contextual-action core tests (analysis I1) and a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T008 [US1] Person's-way test tests/gui/test_mg4048_vary_keeps_paid.cpp: MainWindow offscreen, Claude connected with a MOCK models list and a scripted MOCK adapter behind the real factory chain (as tests/gui/test_ai_connection_e2e.cpp), a song with notes, the window's ContextAiActions dialog for Vary with count 3 on the provider route, answers good, good, overloaded -> 2 patches in Approvals, dialog names "2 of 3" and the failure, record requests 3; register `backlog.mg4048.ac01_vary_keeps_paid_studio` in tests/gui CMake

## Phase 4: User Story 2 - A stop during a later request keeps the stored answers (P2)

- [X] T009 [US2] In tests/gui/test_mg4048_vary_keeps_paid.cpp: during the third send the MOCK reads the song's candidates of the action's task from the store (2 already stored); after closing, a new window on the same folder sends 0 requests

## Phase 5: User Story 3 - A failed store stops the sending (P3)

- [X] T010 [US3] In tests/core_standalone/mg4048_context_answers_kept.cpp: a store that refuses the candidate write (read-only store) -> the seam sees an error from onAnswer and sends no second request; the action ends with the store's error

## Phase 6: Polish

- [X] T011 Planted fault (contextReply returns at the first failure without storing, as before MG-4048): the studio test `backlog.mg4048.ac01_vary_keeps_paid_studio` fails; restore. The core check covers the service side (it drives the service with its own seam, so this plant does not reach it) (done: batch P's targeted run on d6683734a2 catches MG_PLANT_MG4048 and MG_PLANT_MG4048_PROFILE, the consent name passed again)
- [X] T012 Build only the needed targets (-DSLOTS=6) and run `^backlog\.mg4048\.` and the context-action tests (`test_context_ai_actions`, `test_ai_connection_e2e`, `core.context*`) (done: batch P's targeted run and plants on d6683734a2, the lead's report: the tests pass and the planted fault is caught)
- [X] T013 Record the AC-4 split (composer session run, tools off: answers kept only at the end of the run) for a new id in the report (done: MG-4103 in the ledger; the local-model route of the contextual actions, found by the studio test, is MG-4165)

## Dependencies

T001 -> T002 -> T003/T004/T005 -> T006 -> T007/T008 -> T009/T010 -> T011 -> T012 -> T013. US2 and US3 rely on US1's ordering.

## Parallel

T007 (core test) and T006 (dialog) touch different files.

## Strategy

MVP is US1 (the ordering and the record); US2 and US3 are proofs of the same change.

## Phase 7: Convergence

- [X] T014 Add a studio or core case where the second answer is not one result object (and one cut off at the output limit): the first is stored, no third request is sent, the record says requests 2 and names `ctx.reply_malformed` (`ctx.reply_cut_off`) per FR-002 and US1/AC2 (partial)
