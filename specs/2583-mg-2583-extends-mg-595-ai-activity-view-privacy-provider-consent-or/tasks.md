# Tasks: AI activity view additions: cancelled runs, keyboard reach, unknown counts (MG-2583)

**Input**: `specs/2583-mg-2583-extends-mg-595-ai-activity-view-privacy-provider-consent-or/` (plan.md, spec.md, research.md, data-model.md,
contracts/ai-activity-additions.md)

**Tests**: requested by the ledger (`backlog.r8_310.ac01`, AC-2 and AC-3 assertions).

## Phase 1: Setup

- [ ] T001 Write RESUME.md in the feature folder (done, next step, commands)

## Phase 2: Foundational

- [ ] T002 Add `struct ActivityCancelled` (session, label, mode, cancelledAt, roles, requestsAfter, link, text()) and `AiActivity::cancelled`, `AiActivity::earlierCancelled`, `ActivityCost::unknownUsageAttempts` to include/midigenesis/orchestration/ai_activity.h ("newest 5 by cancelledAt (then session id)")

## Phase 3: User Story 1 - cancelled song says cancelled, nothing billed after (P1)

- [ ] T003 [US1] In src/orchestration/ai_activity.cpp read sessions with status Cancelled (cancel time `updatedAt`, roles from task records), count dispatched provider attempts of every stored budget period with a role among the roles and `createdAt` after the cancel time; keep the 5 newest, count the rest
- [ ] T004 [US1] In src/orchestration/ai_activity.cpp add `ActivityCancelled::text()` ("no provider request was recorded after the cancel" / "N provider request(s) by its roles were recorded after the cancel"), the "Recently cancelled:" section of `AiActivity::text()` after the song sessions, and `empty()` counting cancelled sessions
- [ ] T005 [US1] Create tests/core_standalone/ai_activity_cancel_check.cpp: cancel a running session, assert the row, the cancel refusal of `markDispatchIntent`, a planted attempt after the cancel (count 1), a reserved-not-sent attempt not counted, the MG-595 planted filter (cancelled dropped) failing the acceptance predicate, and building writes nothing
- [ ] T006 [US1] Register `backlog.r8_310.ac01` (program `ai_activity_cancel_check`, PASS_REGULAR_EXPRESSION "ai_activity_cancel_check: OK", TIMEOUT 300) in tests/ai_actions.cmake and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [ ] T007 [US1] Add the "Recently cancelled" section to the tree in src/gui/ai_activity_view.cpp (rows link to the session; "None." when empty; overflow line)

## Phase 4: User Story 2 - button reachable during a long status message (P1)

- [ ] T008 [US2] Create tests/gui/test_ai_activity_reach.cpp: 300-character status message; button visible, width above 0, accessible name "AI activity", takes tab focus; Space opens dock "dockAiActivity"

## Phase 5: User Story 3 - unknown named after a restart (P2)

- [ ] T009 [US3] In src/orchestration/ai_activity.cpp set `unknownUsageAttempts` (dispatched, not released, usage not recorded) and append to `ActivityCost::text()` "Unknown: cost of N attempt(s), token use of M attempt(s); they are not counted as zero." and, when no attempt has a known cost, "The cost is unknown."
- [ ] T010 [US3] Add to tests/core_standalone/ai_activity_cancel_check.cpp: a dispatched attempt with no usage and no cost, `recoverInterrupted`, view names 1 unknown cost and 1 unknown token use and "The cost is unknown."

## Phase 6: Polish

- [ ] T011 Build `mg_core_tests` and `mg_studio_tests` through the token; run `^(backlog\.r8_310\.ac01|core\.ai_activity|test_ai_activity_(view|reach))$` and the governance checks `^governance\.(interface_index|r6_test_honesty)$`
- [ ] T012 Delete RESUME.md in the last commit of the feature

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006; T007 after T004; T008 independent of T003-T007 [file-wise]; T009 → T010; T011 last.

## Implementation Strategy

MVP is US1 (T002-T007); US2 is a test only; US3 adds one field and one sentence.
