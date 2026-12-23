# Tasks: MG-2788 Resume never resends a single provider request

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/check.md](contracts/check.md)
**Tests**: requested by the spec (FR-005, CTest `backlog.r8_515.ac01`).

## Phase 1: Setup

- [X] T001 Create tests/core_standalone/mg2788_resume_no_resend_check.cpp with a rig (in-memory store, song with branch draft-1, SessionService, RequestJournal, PauseControl, SessionControls) reusing tests/core_standalone/session_mode_fixture.h, a counting sender for `RequestJournal::dispatch`, and a snapshot (sender calls, attempts of the session, dispatched attempts, pending decision ids with outcomes, branch head)

## Phase 2: User Story 1 - pause and resume keep unresolved single requests unsent (P1)

**Independent test**: unknown and incomplete single requests; pause, resume; the snapshot is unchanged and both are still pending decisions.

- [X] T002 [US1] Scenario A in the check: a dispatched single request made unknown by `recover()`, then PauseControl pause -> settle -> resume; snapshot before == after; the request is listed with outcome unknown and choices retry, abandon
- [X] T003 [US1] Scenario B in the check: a single request answered incomplete (`recordIncomplete`), then SessionControls pause -> resume; snapshot before == after; outcome response_incomplete kept
- [X] T004 [US1] After resume, `beginDispatch` of each unresolved request is refused and the counting sender stays at 0 calls

## Phase 3: User Story 2 - stop, reopen and resume (P1)

**Independent test**: a request in flight at a stop; save and close (or crash), reopen, resume; outcome unknown, 0 sends.

- [X] T005 [US2] Scenario C in the check: a dispatched single request with no answer, SessionControls saveAndClose -> reopen -> resume; the request reads unknown, is a pending decision, snapshot attempts and sends unchanged
- [X] T006 [US2] The person's explicit retry (resolve Retry with the possible-duplicate-charge acknowledgement) records exactly 1 new request, proving resume's refusal is not a permanent block
- [X] T007 [US2] Planted fault: a test-only faulty resume that retries and dispatches the unresolved request after the real resume; the snapshot comparison must flag it and print `planted fault (resume re-sends the single request): caught`

## Phase 4: Polish

- [X] T008 Register `backlog.r8_515.ac01` (PASS_REGULAR_EXPRESSION `mg2788_resume_no_resend_check: OK`, TIMEOUT 300) in tests/orchestration/CMakeLists.txt
- [X] T009 Add the sorted row for `backlog.r8_515.ac01` to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate's core filter drops it
- [X] T010 Build mg_core_tests through the build token and run `^backlog\.r8_515\.ac01$` through the test token (quickstart.md); if a scenario fails because resume sends, fix the smallest product path and re-run

## Dependencies

T001 -> T002..T007 -> T008/T009 -> T010. US2 does not depend on US1 beyond the rig.

## Parallel

T008 and T009 touch different files.

## Strategy

MVP is User Story 1; User Story 2 adds the stop path, the explicit retry and the planted fault.

## Phase 5: Convergence

- [X] T011 Add a scenario with two unresolved single requests (one unknown, one response incomplete) in one session to tests/core_standalone/mg2788_resume_no_resend_check.cpp; after resume both stay pending and the counts are unchanged, per Spec Edge Cases (partial)
- [X] T012 Make the second-resume check in tests/core_standalone/mg2788_resume_no_resend_check.cpp assert the refusal and the unchanged counts, per Spec Edge Cases (partial)
