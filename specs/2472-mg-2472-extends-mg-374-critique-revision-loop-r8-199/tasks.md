# Tasks: MG-2472 critique loop review

**Input**: plan.md, spec.md, data-model.md, contracts/critique-loop-review.md. Tests requested (backlog.r8_199.*).

## Phase 1: Setup

- [x] T001 Declare the contract types and functions in include/midigenesis/orchestration/critique_loop_review.h
- [x] T002 Register backlog.r8_199.ac01/ac02/ac07/ac10/ac11 (mg_core_tests mg2472_critique_review_check) in tests/core/CMakeLists.txt

## Phase 2: User Story 1 - missing context (P1)

- [x] T003 [US1] Implement criticMissingContext (cadence bars per section or song end, chord overlap) in src/orchestration/critique_loop_review.cpp
- [x] T004 [P] [US1] Test ac01 (bar 8 section B unmapped, full chords none, no sections last bar, no chords every cadence) in tests/core_standalone/mg2472_critique_review_check.cpp

## Phase 3: User Story 2 - superseded constraints (P1)

- [x] T005 [US2] Implement resolveIntentConstraints (later replaces earlier soft of the same kind except Other; earlier hard gives a conflict, both chosen) in src/orchestration/critique_loop_review.cpp
- [x] T006 [P] [US2] Test ac02 (tempo 100 -> 120 superseded, hard key conflict, different kinds all chosen, empty) in tests/core_standalone/mg2472_critique_review_check.cpp

## Phase 4: User Story 3 - rejected history and reopen (P1)

- [x] T007 [US3] Implement rejectedRoundHistory and reopenRejectedRound (errors orch.critique.review.round/kept/patch, hash with ws::contentHash kind patch, never applies) in src/orchestration/critique_loop_review.cpp
- [x] T008 [P] [US3] Test ac07 (history of rounds 2 and 3, reopen returns the transaction and base token, wrong bytes, kept and unknown refused, song unchanged) in tests/core_standalone/mg2472_critique_review_check.cpp

## Phase 5: User Story 4 - kept and unheard statuses (P2)

- [x] T009 [US4] Implement critiqueRoundStatuses in src/orchestration/critique_loop_review.cpp
- [x] T010 [P] [US4] Test ac10 (kept, unheard, kept; same after critiqueRoundToJson/critiqueRoundFromJson round trip; empty) in tests/core_standalone/mg2472_critique_review_check.cpp

## Phase 6: User Story 5 - false chromatic edits (P2)

- [x] T011 [US5] Implement falseChromaticEdits (declared key, pitched tracks, intentional ids or passing) in src/orchestration/critique_loop_review.cpp
- [x] T012 [P] [US5] Test ac11 (listed F# moved counted, in-key move not, passing counts all, none counts nothing, drums ignored) in tests/core_standalone/mg2472_critique_review_check.cpp

## Phase 7: Polish

- [x] T013 Build mg_core_tests, run the five tests and MG-374 tests; plant each check disabled and see its test fail; restore

## Dependencies

T001 before T003-T012; each story's implementation before its test run; T013 last. Stories are independent of each other.

## Strategy

US1-US3 first (the ledger's drafted tests), then US4-US5, then T013.

## Phase 8: Convergence

- [ ] T014 Call criticMissingContext, resolveIntentConstraints, rejectedRoundHistory, reopenRejectedRound, critiqueRoundStatuses and falseChromaticEdits from a product entry point (CLI diagnose output or an MCP read tool) per FR-001..FR-006 (missing)
- [ ] T015 Register a CLI or MCP gate test that runs that entry point and checks its output and the orch.critique.review.* refusal texts per FR-004, SC-001 (missing)

## Gate 4c review (2026-12-25)

- T014, T015 open: the six functions have no product entry point (CLI or MCP) and no gate test through one.
