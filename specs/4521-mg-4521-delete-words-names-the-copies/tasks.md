# Tasks: "Delete words" says where the same words remain

**Input**: Design documents from `specs/4521-mg-4521-delete-words-names-the-copies/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: asked for (the window test comes first). Each names the planted fault that must turn it red.

## Phase 1: Setup

No task: existing files only.

## Phase 2: User Story 1 - I know what is still in the song before I share it (P1)

**Goal**: question, answer and guide name the copies. **Independent test**: test_prompt_history_panel.

- [ ] T001 [US1] Test deletingNamesTheCopiesThatStay in tests/gui/test_prompt_history_panel.cpp: a request with a saved plan; the real question window, "No" and "Yes"; the plan still holds the word; the answer names the places
  [planted: the old question; the old answer] (FR-001, FR-002, SC-001)
- [ ] T002 [US1] The existing test recordSearchReuseDelete in tests/gui/test_prompt_history_panel.cpp and the store test of the history stay green (FR-003, SC-002)
- [ ] T003 [US1] The question in src/gui/prompt_history_panel.cpp
- [ ] T004 [US1] The answer in src/composer/prompt_history.cpp and the comment in include/midigenesis/composer/prompt_history.h
- [ ] T005 [P] [US1] The entry "Your briefs" in docs/guides/privacy-security.md (FR-004)

## Phase 3: Polish

- [ ] T006 Run the areas history, brief and Composer

## Dependencies

T003, T004 and T005 don't depend on each other.

## Implementation Strategy

One story, one delivery.
