# Tasks: A composer change that the song refuses stays waiting

**Input**: Design documents from `specs/3932-mg-3932-composer-refused-approval-waits/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/approval-order.md

**Tests**: asked for by the spec (SC-001 to SC-004)

## Phase 1: Setup

- [X] T001 Confirm in src/gui/document.cpp that `StudioDocument::approve` leaves the song and its token as they were on every refusal, in both forms (needs MG-3931 on the branch)

## Phase 2: Foundational (blocks all stories)

- [X] T002 Add `checkApproval` to include/midigenesis/orchestration/state.h and src/orchestration/state.cpp; `approve` uses it, so both give the same error; only `approve` marks an outdated change as stale
- [X] T003 Extend tests/unit/test_orch_state.cpp: for each code of the contract `checkApproval` equals `approve`, and pending changes, history and current state are the same before and after the question

## Phase 3: User Story 1 - A refused change is still there (P1) - MVP

**Goal**: the song is asked first

**Independent test**: slot `refusedChangeStaysWaiting`

- [X] T004 [US1] New order in `ComposerSessionService::approveRow` in src/gui/composer_session.cpp: session question, song, session record; the text of contract step 4a if the last step fails
- [X] T005 [US1] Test `refusedChangeStaysWaiting` in tests/gui/test_composer_session.cpp, classic song and song folder: locked Lead, two staged changes; approving one is refused naming the lock, the row waits, the session state has no new step, song, undo steps and main version unchanged, in the folder the stored session record says "staged", one notice "not applied"
- [X] T006 [US1] Test `refusedPlanStaysWaiting` in the same file (extends the brief over a locked song of MG-3931): the session still awaits the plan, no further role in the log, rejecting continues it

## Phase 4: User Story 2 - The other changes stay usable (P1)

**Goal**: nothing of the refused change is carried along

**Independent test**: the second half of `refusedChangeStaysWaiting`

- [X] T007 [US2] In tests/gui/test_composer_session.cpp: after the refusal the other prepared change is the same as before; after a refused save another change is applied and the song equals its prepared result; after an unlock the refused change stays in the list and can be approved (amendment 003; approved in `lockSetDuringTheSession`); after an edit of the music it is answered with "review again" and stays in the list; it can be rejected

## Phase 5: User Story 3 - A failed save can be tried again (P2)

**Goal**: one version on the second try

**Independent test**: slot `failedSaveCanBeTriedAgain`

- [X] T008 [US3] Test `failedSaveCanBeTriedAgain` in tests/gui/test_composer_session.cpp, song folder: the store's statement hook gives `ws.store.io`; the row waits; hook removed, the same row is applied and main has exactly one more version

## Phase 6: Polish

- [x] T009 Build the targets, run the tests of quickstart.md
- [x] T010 Planted old order by hand; note the failing slots in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3932-results.md (result: 4 of 4 tests of quickstart.md passed, planted faults caught: 3932 by offlineJourneyFromPlan, refusedPlanStaysWaiting, refusedChangeStaysWaiting and more; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3932-results.md)

## Dependencies

T001 → T002 → T003, T004 → T005 → T007; T004 → T006, T008; T009, T010 last.

## Parallel example

T003 beside T004. T005 to T008 share one file and go in order.

## Implementation strategy

T001 to T005 are the smallest useful step. The other stories need no more product code; they show that the new order holds.
