# Tasks: Deleting transcripts asks first

**Input**: Design documents from `/specs/4965-mg-4965-transcript-delete-asks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/question.md, quickstart.md

**Tests**: asked for (ruling 299, project rules): each test is written before its code and shown red by its plant.

**A box is ticked only from a named log.**

## Phase 1: Setup

- [ ] T001 Register the slots of tests/gui/test_mg4965_transcripts_ask_first.cpp as `backlog.mg_4965.*` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add the shared question (text from the dry count, asked again when the text has changed after a Yes, hourly check held back) to src/gui/provider_studio.cpp and src/gui/provider_studio.h

## Phase 3: User Story 1 - "Delete all transcripts" asks first (P1)

**Goal**: nothing goes without a Yes. **Independent test**: `backlog.mg_4965.all_asks_first`

- [ ] T003 [US1] Test `allAsksFirst` in tests/gui/test_mg4965_transcripts_ask_first.cpp: the real box, five answers, files compared byte for byte, the named numbers, foreign file kept
- [ ] T004 [US1] Tests `nothingStoredNoQuestion`, `changeWhileOpenAsksAgain` (the hourly check waits too) and `allClearsTheKeptCount` in tests/gui/test_mg4965_transcripts_ask_first.cpp
- [ ] T005 [US1] `deleteAllTranscripts` in src/gui/provider_studio.cpp asks first
- [ ] T006 [US1] The two tests of tests/gui/test_provider_studio.cpp that delete all answer the question with yes

## Phase 4: User Story 2 - "Delete the kept transcripts" asks first (P1)

**Goal**: entries kept by a no go only after a Yes. **Independent test**: `backlog.mg_4965.kept_asks_first`

- [ ] T007 [US2] Test `keptAsksFirst` in tests/gui/test_mg4965_transcripts_ask_first.cpp: five answers, the stored answer unchanged after a refusal
- [ ] T008 [US2] `deleteKeptTranscripts` in src/gui/provider_studio.cpp asks first; the test of the first start in tests/gui/test_provider_studio.cpp answers yes

## Phase 5: Polish

- [ ] T009 Run the plants of quickstart.md; each turns its test red
- [ ] T010 Run `^(backlog\.mg_4965\..*|test_provider_studio)$` green on the final commit
- [ ] T011 Put the row of contracts/question.md into the list of tests/gui/test_safe_questions.cpp where this branch and MG-4864 meet, and run `test_safe_questions` there
- [ ] T012 Outside reader: checklists/requirements.md and checklists/deletion.md
- [ ] T013 FR-008: the owner's word on the wording; then merge feat/mg-4965-wording and run T010 again

## Dependencies

T001 and T002 before the stories. US1 and US2 share provider_studio.cpp, so they are built one after the other. T011 waits for MG-4864.

## Parallel example

T003 and T007 are in one file and are written together; T006 can be done at the same time.

## Implementation strategy

US1 alone already closes the larger loss. US2 uses the same question.
