# Tasks: Keep the plan value per conflicting field in the AI song flow (MG-1280)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-value-choice-ui.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read AiSongFlow/AiSongFlowPanel in src/gui/ai_song_flow.h and src/gui/ai_song_flow.cpp and tests/gui/test_ai_song_flow.cpp

## Phase 2: Foundational

- [X] T002 Add to the panel in src/gui/ai_song_flow.h/.cpp a choice container under the status label with set/checked/clear accessors; each choice a QCheckBox, object name `planValueChoice_<field>`, text and accessible name "Use the plan's <field> (plan <p>, brief <b>)", unchecked

## Phase 3: User Story 1 - See each conflict with its own choice (P1)

**Independent test**: `test_plan_value_choice`

- [X] T003 [US1] Write tests/gui/test_plan_value_choice.cpp (offscreen, scripted mock): brief 84/4-4, plan 140/3-4 -> two unchecked choices; agreeing plan -> none (fails before T004)
- [X] T004 [US1] In AiSongFlow::showOutcome (src/gui/ai_song_flow.cpp) build the choices from the proposal's divergences at review; clear them on a new proposal, reset and after adoption
- [X] T005 [US1] Add RESOURCE_LOCK qt-offscreen and TIMEOUT 300 for `test_plan_value_choice` in tests/ai_song_flow.cmake

## Phase 4: User Story 2 - Choosing the plan value changes that field only (P1)

- [X] T006 [US2] In AiSongFlow::approvePlan collect checked fields, apply `planValueDecisions` + `applyPlanValueDecisions` to the draft, adopt with `adoptAndStart(attempt, draft, accept, ...)`; status line names each field, value used and source (FR-004a)
- [X] T007 [US2] Extend the test: tick tempo, approve -> adopted tempo 140 and metre 4/4; adoption decisions tempo plan_accepted/accept_plan_value, meter brief_kept/default

## Phase 5: User Story 3 - With no choice the brief wins (P1)

- [X] T008 [US3] Extend the test: no tick -> 84 and 4/4, both brief_kept/default; plan editor tempo edited to 140 with no tick -> brief tempo used

## Phase 6: Polish

- [X] T009 Add `test_plan_value_choice` to docs/lab/engineering/gates/core-step-dropped-tests.tsv in sorted order ("same test, same sources, runs in test-release", "yes") — not applicable: the list holds only tests of the Qt-free core build that the core filter drops; GUI tests are not built there, so an entry would make the core-mode list check fail (no entry added)
- [ ] T010 Build Release; run `test_plan_value_choice`, `test_ai_song_flow`, `core.ai_song_flow` (build token, QUIET check)

## Dependencies

T002 -> T004 -> T006; tests extend one file. Depends on the MG-674 core API only.

## Implementation strategy

MVP US1 + US2 (the choice must change the adopted value); US3 guards the default.
