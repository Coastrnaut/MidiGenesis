---

description: "Task list for MG-341 In-flight uncertainty"
---

# Tasks: MG-341 In-flight uncertainty

**Input**: specs/341-mg-341-in-flight-uncertainty/ (plan.md, spec.md, data-model.md, contracts/inflight.md)
**Tests**: Requested (test-first; crash tests with a real child process).

## Phase 1: Setup

- [X] T001 Register `core.workspace_inflight_standalone` (tests/core_standalone/workspace_inflight_check.cpp) in tests/CMakeLists.txt
- [X] T002 Add source S557 (Claude API "Streaming messages") to the register and research-review inventory; write docs/round3/research/mg-341-in-flight-uncertainty.md

## Phase 2: Foundational

- [X] T003 Declare `Outcome` (never_sent | in_flight | unknown | response_incomplete | committed | failed | cancelled), `outcomeName`, `classifyOutcome`, `PendingDecision`, `ResolveOptions`, `ResolveResult`, `recordIncomplete`, `pendingDecisions`, `resolve` in include/midigenesis/workspace/request_journal.h with red stubs in src/workspace/request_journal.cpp

## Phase 3: User Story 1 - After a restart I see exactly what happened (P1) - MVP

**Independent test**: each outcome classified; request log unchanged by reopen/recover/list.

- [X] T004 [P] [US1] tests/core_standalone/workspace_inflight_check.cpp: classification matrix per data-model.md (pure function and through the journal); recordIncomplete (dispatched only; code 1..64 [a-z0-9._-]; attempt failed + response_state incomplete + task failed + attempt.incomplete event); receipt sets response_state complete; recordFailure sets complete; pendingDecisions never writes (event count unchanged) and excludes committed/resolved
- [X] T005 [P] [US1] tests/workspace_qt/test_workspace_crash.cpp: kill after send -> reopen, recover, pendingDecisions shows unknown with [retry, abandon] and a possible-charge explanation; kill after intent -> never_sent with [send, abandon]; request log unchanged by reopen/recover/list
- [X] T006 Red-phase log .autonomy/evidence/MG-341/red-phase.log
- [X] T007 [US1] Implement classifyOutcome, recordIncomplete, pendingDecisions, response-state updates in recordReceipt/recordFailure (src/workspace/request_journal.cpp)

## Phase 4: User Story 2 - Re-sending needs my explicit choice (P1)

**Independent test**: retry refused without acknowledgement, allowed with it, sends exactly once; old attempt never re-dispatched.

- [X] T008 [P] [US2] Core tests: person-only (agent/system -> ws.journal.not_permitted); billable retry without acknowledgement -> ws.journal.confirmation and nothing stored; acknowledged retry creates a linked intent (retry_of, same or new digest, reservation, budget limit) and marks the old resolved (resolution retry, resolved_by user) in one transaction; non-billable retry without acknowledgement allowed; abandon of unknown -> cancelled and still counted, abandon of never_sent -> cancelled and counted 0, abandon of incomplete stays failed; send of never_sent records resolution and the caller dispatches once; second resolve -> ws.journal.state; unoffered choice -> ws.journal.choice; late receipt after abandon refused; song head token unchanged by all of the above (FR-011)
- [X] T009 [P] [US2] Crash test continuation: acknowledged retry then dispatch adds exactly one request; old attempt dispatch refused; abandon removes it from pending
- [X] T010 [US2] Implement RequestJournal::resolve (src/workspace/request_journal.cpp)

## Phase 5: Polish

- [X] T011 Release build, workspace ctest, core-only build + ctest; logs and README in .autonomy/evidence/MG-341/
- [X] T012 research_check, research_review_check, workspace_access_check

## Dependencies

T003 -> T004/T005/T008/T009 -> T006 -> T007 -> T010.

## Implementation strategy

MVP = US1 classification + listing. Optional real validation (not automated): a real interrupted Claude stream; not
performed (offline rules); the UI rendering of the choices belongs to the recovery/composer UI features.

## Phase 6: Convergence

- [X] T013 Assert in tests/core_standalone/workspace_inflight_check.cpp that a receipt for an attempt abandoned after restart is refused (ws.journal.state) and stores no candidate per Edge Cases "late response" / T008 (partial)
- [X] T014 Assert in tests/core_standalone/workspace_inflight_check.cpp that abandoning an unknown (dispatched) attempt keeps its reservation in budgetUsage while abandoning a never-sent one releases it per FR-009 (partial)
