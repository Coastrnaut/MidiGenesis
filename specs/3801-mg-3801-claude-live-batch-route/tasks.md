# Tasks: Live batch route to the Claude API

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/batch-route.md, quickstart.md

Tests come first in each story and use only servers on 127.0.0.1.

## Phase 1: Setup

- [ ] T001 Register the five tests of quickstart.md in tests/qt/CMakeLists.txt and tests/privacy_provider.cmake, with the rows they need in tests/governance/gate_core_step/core-step-dropped-tests.tsv; new sources in src/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 The batch body and its preview, one function for both: `{"requests":[{"custom_id":NAME,"params":BODY}]}` in src/qt/claude_batch.cpp and src/qt/payload.cpp (FR-010, R5)
- [ ] T003 The common request step: network mode and address, consent, key, then the guarded transport with no retry and the key scrubbed from every message, in include/midigenesis/qt/claude_batch.h and src/qt/claude_batch.cpp (FR-001, FR-002, FR-004)

## Phase 3: User Story 1 - One accepted offer is sent once (P1)

**Goal**: one submission. **Independent test**: `backlog.cap_0044.ac05_live_batch_one_guarded_submission`

- [ ] T004 [US1] Scenarios 1 to 5 with two stand-ins, each refusal with its reason and no connection, in tests/qt/test_claude_batch_route.cpp
- [ ] T005 [US1] Submission: status 400 to 499 except 408 is refused, a `message_batch` with a name of "1 to 128 letters, digits, `-` or `_`" is accepted, in src/qt/claude_batch.cpp; refusal messages that do not blame the provider for a local refusal, in src/ai/provider/batch_send.cpp (FR-003)

## Phase 4: User Story 2 - A lost answer is never repaired by sending again (P1)

**Goal**: uncertain stays uncertain. **Independent test**: `backlog.cap_0044.ac06_live_batch_uncertain_not_resent`

- [ ] T006 [US2] Scenarios 1 to 4: closed, silent, unreadable, without a usable name, server error, redirect, in tests/qt/test_claude_batch_route.cpp
- [ ] T007 [US2] Every other end of a submission that may have left is uncertain, with its reason, in src/qt/claude_batch.cpp and src/ai/provider/batch_send.cpp (FR-003)

## Phase 5: User Story 3 - Results come only from the same address (P1)

**Goal**: safe results. **Independent test**: `backlog.cap_0044.ac07_live_batch_results_same_host`

- [ ] T008 [US3] Scenarios 1 to 7 and the user name part in the address, in tests/qt/test_claude_batch_route.cpp
- [ ] T009 [US3] Status and results: the address compared, never followed; 64 KiB, 32 MiB and 100 lines; the four result types and an unknown one; stop, in src/qt/claude_batch.cpp (FR-005 to FR-007)
- [ ] T010 [US3] The open batch keeps the address it was sent to; another address is refused with `batch.other_destination`, in include/midigenesis/ai/batch_send.h and src/ai/provider/batch_send.cpp (FR-005)

## Phase 6: User Story 5 - The provider window sends an accepted offer (P1)

**Goal**: a usable control. **Independent test**: `backlog.cap_0044.ac09_studio_control_uses_live_route`

- [ ] T011 [US5] Scenarios 1 to 7 in the window against a stand-in, in tests/gui/test_batch_control.cpp
- [ ] T012 [US5] Open batches count for normal requests: the sender reports its open worst case and takes new prices and rules, in include/midigenesis/ai/batch_send.h and src/ai/provider/batch_send.cpp (FR-013)
- [ ] T013 [US5] One sender per window session, `studioBatchSend` and `studioBatchCollect`, withdrawal on a setting change, payload approval, session totals, the saver, and no "not available" text, in src/gui/provider_studio.h and src/gui/provider_studio.cpp (FR-009, FR-010, FR-011, FR-013)
- [ ] T014 [US5] The test of MG-1330 that expected the old text follows the new control, in tests/gui/test_uncached_counter.cpp

## Phase 7: User Story 4 - The offer says how long the provider keeps the data (P2)

**Goal**: informed acceptance. **Independent test**: `backlog.cap_0044.ac08_batch_offer_states_retention`

- [ ] T015 [US4] Scenarios 1 and 2, with the time, the source and the date each left out once, in tests/core_standalone/batch_retention_check.cpp; the mock routes state a retention in tests/core_standalone/batch_send_cases.h
- [ ] T016 [US4] The batch statement in include/midigenesis/ai/privacy.h and src/ai/consent/privacy.cpp; the offer states it or is refused with `batch.retention_missing`, in src/ai/provider/batch_send.cpp (FR-008)

## Phase 8: Polish

- [ ] T017 [P] docs/guides/privacy-security.md says what the window can send and how long the provider keeps it
- [ ] T018 Build mg_core_tests, mg_qt_tests and mg_studio_tests; run the batch, transport, Claude, payload and provider window tests (FR-012)
- [ ] T019 The five fail checks of quickstart.md; results in specs/3801-mg-3801-claude-live-batch-route/analysis.md (SC-001 to SC-005)

## Dependencies

T001 to T003 come first. US1, US2 and US3 share one source file and follow each other. US4 is needed before the window can
make an offer, so T016 is done before T013. US5 needs all others.

## Strategy

The smallest useful part is US1, US2 and US4: a batch that is sent once and honestly reported. US3 and US5 complete it.
