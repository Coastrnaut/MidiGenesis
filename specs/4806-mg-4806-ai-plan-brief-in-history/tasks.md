# Tasks: A brief sent to the AI is in the prompt history (MG-4806)

**Input**: Design documents from `/specs/4806-mg-4806-ai-plan-brief-in-history/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md, quickstart.md

**Tests**: requested (SC-003: with a planted fault)

## Phase 1: Setup

- [x] T001 Confirm the callers of `recordPrompt` and `saveForDispatchAndRecord` in src/

## Phase 2: Foundational

- [x] T002 The limit of "at most 5000" counts "entries without a deletion date", in src/composer/prompt_history.cpp

## Phase 3: User Story 1 - Find the brief again (P1)

**Goal**: the entry is there, usable and deletable. **Independent test**: `backlog.mg_4806.listed_reused_deleted`

- [x] T003 [US1] Test listed_reused_deleted in tests/gui/test_mg4806_ai_plan_in_history.cpp
- [x] T004 [US1] `saveForDispatchAndRecord` in `AiSongFlow::askForPlan`, src/gui/ai_song_flow.cpp
- [x] T005 [P] [US1] Read again when shown, in src/gui/prompt_history_panel.h and src/gui/prompt_history_panel.cpp

## Phase 4: User Story 2 - No record, no request (P1)

**Goal**: 0 requests without an entry. **Independent test**: `backlog.mg_4806.full_history_sends_nothing`

- [x] T006 [US2] Test full_history_sends_nothing in tests/gui/test_mg4806_ai_plan_in_history.cpp
- [x] T007 [US2] The texts of contracts/texts.md in src/composer/prompt_history.cpp and src/gui/ai_song_flow.cpp

## Phase 5: Polish

- [x] T008 Register the tests in tests/qt/CMakeLists.txt
- [x] T009 Build; run `^backlog\.mg_4806\.`, test_ai_song_flow, test_prompt_history_panel and the prompt history unit tests. Log: gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6.
- [x] T010 Planted fault of quickstart.md, red, then restored

## Dependencies

T002 before T006. T004 before T007. T009 and T010 last. Parallel: T005 (other files).

## Implementation Strategy

US1 alone already gives the entry; US2 makes it a condition of the request.
