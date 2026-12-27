# Tasks: Compose fallback announced (MG-4051)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fallback-notice.md, quickstart.md
**Tests**: requested (FR-006: person's-way studio test, planted fault)

## Phase 1: Setup

- [X] T001 Confirm the fault and list every writer of planNote (research R1, R2) with `git grep planNote -- src`

## Phase 2: Foundational (the note names the failure)

- [X] T002 [P] Claude route note in src/ai/provider/structured.cpp `planWithStructuredFallback`: "provider plan rejected (<code>, <kind>) after <n> request(s); algorithmic fallback; nothing was sent again" (kind from `failureKindName(sr.failure.kind)`, n = `sr.attempts`)
- [X] T003 [P] Local route note in src/ai/ai.cpp `planWithFallback`: "provider failed (<message>) after <n> request(s); algorithmic fallback; nothing was sent again" (n = `rep.retries.attempts`)

## Phase 3: User Story 1 - failed Claude plan announced (P1)

**Independent test**: backlog.mg4051.ac01_claude_failure_announced

- [X] T004 [US1] Add `QString announcePlanFallback(const Composition&)` to src/gui/mainwindow.h (private) and src/gui/mainwindow.cpp: when planProvenance is "algorithmic" and planNote starts with "provider ", post one NotificationHub notice "Compose: the AI plan failed - <note>. The song was made offline with the algorithmic planner." and return " - made offline: the AI plan failed (see notices)"; otherwise return empty
- [X] T005 [US1] Call it once in the `startComposeJob` finish handler after the "(plan: ...)" suffix, src/gui/mainwindow.cpp
- [X] T006 [US1] Write tests/gui/test_mg4051_compose_fallback_announced.cpp: MainWindow offscreen, MOCK adapter builder on `providerFactory()` returning a failed StructuredResponse (overloaded, code "mock.overloaded"), composeWithProvider; assert done, 1 adapter send, exactly 1 notice containing "mock.overloaded", "offline" and "nothing was sent again", status bar contains "made offline"
- [X] T007 [US1] A second slot: a successful mock plan gives 0 such notices (SC-003)

## Phase 4: User Story 2 - failed local plan announced (P2)

**Independent test**: backlog.mg4051.ac01_local_failure_announced

- [X] T008 [US2] Slot in the same test: composeWithLocalLlm with the failing MOCK; same assertions, 1 adapter send
- [X] T009 [US2] Register backlog.mg4051.ac01_claude_failure_announced, ac01_local_failure_announced and ac02_no_notice_on_success in tests/qt/CMakeLists.txt (mg_studio_tests test_mg4051_compose_fallback_announced <slot>)

## Phase 5: Polish

- [X] T010 Update existing note readers if a substring changed (tests/unit/test_structured.cpp, tests/core_standalone/mg2570_no_resend_check.cpp): none changed; they check the code and "algorithmic fallback", both kept
- [X] T011 Planted fault: `announcePlanFallback` returns empty and posts nothing; the studio test fails; restore (done: batch P's targeted run on d6683734a2 catches MG_PLANT_MG4051)
- [X] T012 Build mg_studio_tests and mg_core_tests; run `^backlog\.mg4051\.` and the readers of planNote (test_streaming_studio, test_provider_entrypoints, test_structured) (done: batch P's targeted run and plants on d6683734a2, the lead's report: the tests pass and the planted fault is caught)

## Dependencies

T001 → T002/T003 (parallel) → T004 → T005 → T006..T009 → T010 → T011 → T012. US2 shares the function of US1.

## Implementation strategy

MVP is US1 (Claude route); US2 adds one slot because the function is shared.

## Phase 6: Convergence

- [x] T013 Add a studio slot where Claude answers with text that is not a plan: one notice names the rejected plan (its code), "made offline" and "nothing was sent again", per US1/AC2 (partial) (slot-6 145e9d7be1, 2026-12-24: backlog.mg4051.ac01_claude_not_a_plan_announced passed; plant only-status-word red in 5 of 6 slots)
