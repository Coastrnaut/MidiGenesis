# Tasks: The call-limit check and the rate-limit wait are used by the product (MG-4822)

**Input**: Design documents from `/specs/4822-mg-4822-call-limit-verdict-in-use/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/call-limit-and-wait.md

**Tests**: requested. A plant is a patch outside the repository that puts a fault back; the named test must turn red. A task that names a log stays open
until that log exists.

## Phase 1: Setup

- [ ] T001 Confirm the base holds MG-1363's `verifyCeiling` and `holdNextAfterRateLimit` (include/midigenesis/ai/ceiling_verdict.h, include/midigenesis/ai/resilience.h)

## Phase 2: Foundational

No shared prerequisite; the two stories touch different files.

## Phase 3: User Story 1 - A role task shows that it stayed within its call limit (Priority: P1) 🎯 MVP

**Goal**: the result names the counts. **Independent Test**: role tasks with a scripted provider; read `call_limit`.

- [ ] T002 [US1] Add the call_limit mode (early end, final turn, refused final turn, session, one request admitted, dry run) in tests/cli/studio/roles/roles_check.cpp and register it in tests/cli/studio/roles/roles.cmake (FR-001 to FR-004)
- [ ] T003 [US1] Send a run without a session through the counter too, and add `call_limit`, the warning and the event line in src/mcp/studio/studio_roles.cpp (FR-001 to FR-004)
- [ ] T004 [P] [US1] Describe `call_limit` in docs/cli/README.md

## Phase 4: User Story 2 - After a rate limit the next request waits as long as the provider asked (Priority: P1)

**Goal**: no request before the named time. **Independent Test**: a stand-in server that answers 429; retry at once; compare arrival times.

- [ ] T005 [P] [US2] Add the long, the partly passed and the exact wait to tests/core_standalone/budget_limits_check.cpp (FR-005, FR-007)
- [ ] T006 [US2] Refuse a hold above `maxRetryWaitMs` with `budget.rate_limit_wait` in src/ai/keys/budget.cpp and include/midigenesis/ai/budget.h (FR-007)
- [ ] T007 [US2] Add the chain option in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp and set it in src/gui/mainwindow.cpp (FR-005, FR-006, FR-009)
- [ ] T008 [US2] Keep Retry this step after the refusal, with its text, in src/orchestration/llm_song_plan.cpp, include/midigenesis/orchestration/llm_song_plan.h and src/gui/ai_song_flow.cpp (FR-008)
- [ ] T009 [US2] Add tests/gui/test_mg4822_rate_limit_wait.cpp (retryWaits, cancelEndsTheWait, longWaitKeepsTheRetry, noNamedWait) and register it in tests/qt/CMakeLists.txt (FR-005 to FR-008)
- [ ] T010 [P] [US2] Describe the wait in docs/guides/ai-composer.md

- [ ] T014 [US2] Let a provider chain say how long it still holds the request back: include/midigenesis/ai/provider.h, include/midigenesis/ai/budget.h, src/ai/keys/budget.cpp (with the last look at the cancel) and the layers above in src/qt/provider_factory.cpp, include/midigenesis/qt/consent.h, include/midigenesis/ai/send_rights.h (FR-010, FR-011)
- [ ] T015 [US2] Show the wait and the cancel in it in the AI song tab: src/gui/wait_notice.h, src/gui/ai_song_flow.cpp, src/gui/ai_connection.cpp, with retryWaits and cancelEndsTheWait in tests/gui/test_mg4822_rate_limit_wait.cpp (FR-010, FR-011)
- [ ] T016 [US2] Show it in the composer session: src/gui/composer_session.cpp, with pauseAfterRateLimitShown in tests/gui/test_composer_session.cpp, registered as ac07_wait_shown_in_session in tests/qt/CMakeLists.txt (FR-010, FR-011)
- [ ] T017 [US2] Show it in the window of an AI action: src/gui/context_action_dialog.cpp and src/gui/ai_connection.cpp, with pauseIsShown in tests/gui/test_mg4443_actions_reach_the_model.cpp, registered as ac08_wait_shown_in_action in tests/qt/CMakeLists.txt (FR-010, FR-011)

- [ ] T018 [US2] Wait a known pause out before a plan request is stored: `pauseBeforeNextMs` in include/midigenesis/ai/provider.h, src/ai/keys/budget.cpp and the layers above, `afterThePause` in src/gui/ai_song_flow.cpp, with programEndsInTheWait, pauseAfterTheRecord and otherSongEndsTheWait in tests/gui/test_mg4822_rate_limit_wait.cpp and the told pause in tests/core_standalone/budget_limits_check.cpp (FR-012)
- [ ] T019 [US2] Show the wait in the AI verbs tab: src/gui/ai_verb_panel.cpp, src/gui/ai_verb_transport.h, src/gui/api_verb_transport.cpp and include/midigenesis/ai/api_verb_route.h, with pauseShownInAiVerbs in tests/gui/test_api_verb_route.cpp, registered as ac12_wait_shown_in_ai_verbs in tests/qt/CMakeLists.txt (FR-013)

- [ ] T020 [US2] Record a refused long pause as a provider failure and not as a spent budget, in src/orchestration/roles/role.cpp, with its case in tests/core_standalone/role_fallback_check.cpp (FR-014)

- [ ] T021 [US2] Pause (MG-4749) while a request is held back: it counts as not sent, and the status stays with the pause, in src/gui/composer_session.cpp, with its case in pauseAfterRateLimitShown of tests/gui/test_composer_session.cpp (found when both features met for gate 10)

## Phase 5: Polish & Cross-Cutting Concerns

- [ ] T011 Build the targets of quickstart.md and run its tests green (log)
- [ ] T012 Apply each plant of C:/GIT/MidiGenesis-tmp/w-4783/plants-4822/ to the file it names; the test of its README turns red, and green without it (log per plant)
- [ ] T013 Renew the generated lists that name the command's output or the sources (docs/generated, tools/repo_check/data) in a last commit of their own

## Dependencies & Execution Order

T001 first. T002 → T003. T005 → T006 → T007 → T008 → T009 → T014 → T015 → T016 → T017 → T018 → T019 → T020 → T021. T011 needs all code; T012 needs T011; T013 is last.

### Parallel Opportunities

The two stories, T004, T005 and T010 touch files of their own.

## Implementation Strategy

US1 alone gives MG-1363's check its product caller, US2 its hold. They join together.
