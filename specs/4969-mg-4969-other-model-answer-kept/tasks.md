# Tasks: A paid answer of another model is kept

**Input**: Design documents from `/specs/4969-mg-4969-other-model-answer-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

## Phase 1: Setup

- [x] T001 Confirm in src/ai/consent/audit.cpp, src/qt/provider_factory.cpp and src/gui/ which paid requests pass the model comparison and what happens to the answer

## Phase 2: Foundational

- [x] T002 Extend the check of the refused answer in tests/core_standalone/r6_pin_model_check.cpp: the text is handed on, both names, counted as sent; the later refusal has no text and counts as not sent (FR-001, FR-002, FR-007, FR-008)
- [x] T003 Hand the text on and mark the refusal in src/ai/consent/audit.cpp; `answeredByOtherModel` in include/midigenesis/ai/audit.h (FR-001, FR-002)
- [x] T004 The two reasons in tests/gui/test_served_model_text.cpp and docs/guides/ai-composer.md (FR-002)

## Phase 3: User Story 1 - The notes of a refused answer stay in the song (P1)

**Goal**: the entry in AI activity. **Independent test**: `backlog.mg_4969.other_model_notes_kept` and `backlog.mg_4969.other_model_window_kept`

- [x] T005 [US1] Core cases in tests/core_standalone/refused_answer_check.cpp: notes and names kept, no candidate, no model named, a later stop leaves no entry (FR-003, FR-006, FR-007)
- [x] T006 [US1] Window test `otherModelKept` in tests/gui/test_mg4131_tuned_answers.cpp: second of three alternatives, AI activity, reopened, nothing sent afterwards (SC-001, SC-002, SC-003, SC-004)
- [x] T007 [US1] The failure of a contextual request carries the answer, in include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp and src/gui/ai_connection.cpp (FR-003)

## Phase 4: User Story 2 - A refused plan can be read (P1)

**Goal**: the plan's text stays. **Independent test**: `backlog.mg_4969.other_model_plan_kept` and `backlog.mg_4969.other_model_compose_kept`

- [x] T008 [US2] Window tests for both ways in tests/gui/test_mg4806_ai_plan_in_history.cpp and tests/gui/test_mg4802_paid_plan_kept.cpp (SC-001, SC-002)
- [x] T009 [US2] The refused plan in src/orchestration/llm_song_plan.cpp and its text in src/gui/ai_song_flow.cpp (FR-004)
- [x] T010 [US2] The kept plan of Compose in src/gui/kept_plans.cpp (FR-004)

## Phase 5: User Story 3 - A refused answer of the other windows is shown (P2)

**Goal**: shown as not used; the session's entry. **Independent test**: `core.api_verb_route` and `backlog.mg_4969.other_model_session_listed`

- [x] T011 [US3] The verb route's answer and booking in tests/ai/budget/api_verb_route_check.cpp and src/ai/api_verb_route.cpp (FR-005, FR-008)
- [x] T012 [US3] The session's entry in src/gui/composer_session.cpp, with its test in tests/gui/test_composer_session.cpp (FR-005)

## Phase 6: Polish

- [x] T013 Register the tests in tests/qt/CMakeLists.txt and tests/ai_actions.cmake
- [x] T014 Build; run the tests of quickstart.md and the area tests of the touched folders. Logs (C:/GIT/MidiGenesis-tmp/w-4749/logs): test-green454.log, test-join3.log.
- [x] T015 The planted faults of quickstart.md, each red, then restored
- [x] T016 Price of the model that answered, in src/ai/api_verb_route.cpp; a dearer model, one without a price and no name in tests/ai/budget/api_verb_route_check.cpp; too long a plan in src/orchestration/llm_song_plan.cpp and tests/gui/test_mg4806_ai_plan_in_history.cpp

## Dependencies & Execution Order

T001 to T003 first; every story needs them. US1, US2 and US3 don't depend on each other. T014 and T015 last.

## Parallel Example

T007, T009, T010 and T011 change different files. Their tests are in different files too.

## Implementation Strategy

Phase 2 with US1 already meets the ruling for notes; plans follow because they cost the most.
