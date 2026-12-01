# Tasks: MG-371 Cancellation semantics

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/cancellation.md](contracts/cancellation.md)
**Tests**: required (red-phase log in .autonomy/evidence/MG-371/).

## Phase 1: Setup

- [X] T001 Register `core.cancellation` and `test_cancellation_sqlite` in tests/CMakeLists.txt (unit test globbed)

## Phase 2: Foundational

- [X] T002 Declare the contract in include/midigenesis/orchestration/cancellation.h (`CancellationSignal`, `waitCancellable`, `StreamOutcome` complete | failed | cancelled, `consumeStream`, `recordCancelledStream`, `CancellationRecord`, `SessionCanceller`; event `session.cancel_record` `mg.cancel/1`; reason "<= 2000 bytes, no control characters other than tab")

## Phase 3: User Story 1 - cancel mid-stream (P1)

- [X] T003 [US1] Failing tests: scripted SSE chunks; cancel after two text deltas; 0 events consumed after cancel; bound provider's `cancel()` called exactly once (also when bound after cancel); outcome cancelled and no result; `recordCancelledStream` makes the attempt response-incomplete with retry/abandon choices, in tests/unit/test_cancellation.cpp
- [X] T004 [US1] Implement `CancellationSignal`, `bindProvider`, `consumeStream`, `recordCancelledStream` in src/orchestration/cancellation.cpp

## Phase 4: User Story 2 - cancel during wait (P1)

- [X] T005 [US2] Failing tests: a thread waits 10 s with `waitCancellable`; cancel after 50 ms; returns true in < 1 s; uncancelled short wait returns false after its delay, in tests/unit/test_cancellation.cpp
- [X] T006 [US2] Implement `waitCancellable` (condition_variable_any interrupted by the stop token) in src/orchestration/cancellation.cpp

## Phase 5: User Story 3 - retained work, flagged uncertainty, no retries (P1)

- [X] T007 [US3] Failing tests: session with succeeded (with candidate), waiting, running+dispatched, queued tasks and a never-sent intent; person cancel -> record lists cancelled tasks, in-flight attempt, abandoned intent, kept count; succeeded history and candidates unchanged; dispatched attempt still unresolved (recover -> uncertain -> pending decision); `admit` refuses; journal attempt count unchanged; second cancel returns the existing record; system cancel leaves the intent pending; agent cancel refused, in tests/unit/test_cancellation.cpp
- [X] T008 [US3] Implement `SessionCanceller::cancel`, `record`, `admit` in src/orchestration/cancellation.cpp

## Phase 6: Polish

- [X] T009 [P] SQLite reopen test (record identical, pending decisions after recovery, admission still refused) in tests/workspace_qt/test_cancellation_sqlite.cpp
- [X] T010 [P] Qt-free check printing `cancellation_check: OK` in tests/core_standalone/cancellation_check.cpp
- [X] T011 [P] Research note docs/round3/research/mg-371-cancellation-semantics.md; sources S685, S686 registered; research checks
- [X] T012 Release + core builds and targeted tests; logs in .autonomy/evidence/MG-371/
- [X] T013 Scoped commit for MG-371

## Dependencies

T001 -> T002 -> US1 -> US2 -> US3 -> polish (US1 and US2 touch independent functions and could proceed in parallel).

## Phase 7: Convergence

- [X] T014 Test that a validated result recorded after the cancel keeps its candidate while the cancelled task stays cancelled and nothing is applied, in tests/unit/test_cancellation.cpp per Spec Edge Cases (partial)
- [X] T015 Test that a paused session can be cancelled, in tests/unit/test_cancellation.cpp per Spec Edge Cases (partial)
