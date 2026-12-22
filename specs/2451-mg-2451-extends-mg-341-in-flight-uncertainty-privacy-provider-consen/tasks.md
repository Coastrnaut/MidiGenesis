# Tasks: In-flight uncertainty, three persisted states and the restored connection (MG-2451)

**Input**: specs/2451-mg-2451-extends-mg-341-in-flight-uncertainty-privacy-provider-consen/ (spec, plan, research, data-model, contracts/status-note.md, quickstart)
**Tests**: requested (SC-001..SC-005).

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/inflight_states_check.cpp with a memory-store world (session, task), a counting sender and a reopen helper (drop the service and journal, open a new `WorkspaceService` on the same store, run `recover()`)

## Phase 2: User Story 1 - three persisted states (P1)

- [ ] T002 [US1] Mode `never_sent`: recordIntent, reopen, recover and pendingDecisions twice: outcome never_sent, choices send+abandon, "Nothing was charged", the attempt still in state intent after both recoveries (analyze C2), 0 sends
- [ ] T003 [US1] Mode `unknown`: recordIntent, beginDispatch, reopen, recover and list twice: outcome unknown, choices retry+abandon, "may already have been charged", 0 sends
- [ ] T004 [US1] Mode `incomplete`: dispatched then recordIncomplete, reopen, recover and list twice: outcome response_incomplete, 0 sends; and in every mode a planted auto-resend on recovery (the test's own stand-in sender called once by a "recover and resend" helper) must be caught by the zero-send oracle (a test stand-in: the journal has no resend switch to plant; analyze C1)
- [ ] T005 [US1] Register backlog.r8_178.ac02_never_sent, backlog.r8_178.ac02_unknown and backlog.r8_178.ac02_incomplete in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "inflight_states_check: OK", TIMEOUT 300)

## Phase 3: User Story 2 - restored connection note (P1)

- [ ] T006 [US2] In include/midigenesis/ai/connection_status.h and src/ai/provider/connection_status.cpp add `uncertainRequestsNote(std::size_t)` ("" for 0; "; 1 request with no known outcome, not resent"; "; N requests with no known outcome, not resent") and `connectionStatusText(const ConnectionStatus&, std::size_t uncertainRequests)`
- [ ] T007 [US2] Mode `ac03`: machine connectRequested -> failed(outage) -> retryRequested (stale: text says connecting + note) -> connected(model) (restored: connected + model + note, no "connecting"); every transition has resendsRequest and switchesProvider false; with 0 the overload equals the old text byte for byte; the journal attempt is still unknown after the transitions; a planted note without the count is caught; register backlog.r8_178.ac03

## Phase 4: User Story 3 - retry child (P2)

- [ ] T008 [US3] In src/workspace/request_journal.cpp `resolve`: when the attempt was already resolved by a retry, the `ws.journal.state` message ends "; a retry already exists: <child id>" (read-only lookup of the journal entry whose retry_of is the attempt)
- [ ] T009 [US3] Mode `ac01`: retry an unknown attempt (acknowledged), retry it again: refused `ws.journal.state` naming the child id, exactly one child; register backlog.r8_178.ac01

## Phase 5: Polish

- [ ] T010 Add core-step dropped-list rows for the five new tests if the core filter drops them (tests/governance/gate_core_step/core-step-dropped-tests.tsv, sorted)
- [ ] T011 Build mg_core_tests; run `^(backlog\.r8_178\..*|core\.workspace_inflight_standalone|core\.connection_status)$` (analyze I1) and governance interface_index and r6_test_honesty; record results in plan.md

## Dependencies

T001 -> T002..T005; T006 -> T007; T008 -> T009; T010, T011 last.

## Implementation strategy

MVP: US1 (proof per state). Then the note (US2), then the child message (US3).
