# Tasks: Deleting transcripts asks first

**Input**: Design documents from `/specs/4965-mg-4965-transcript-delete-asks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/question.md, quickstart.md

**Tests**: asked for (ruling 299, project rules): each test is written before its code and shown red by its plant.

**A box is ticked only from a named log.**

## Phase 1: Setup

- [x] T001 (`closeout/small-g14-runs/names-ctest.log` at 41fc77d7d2: all six backlog.mg_4965.* green) Register the slots of tests/gui/test_mg4965_transcripts_ask_first.cpp as `backlog.mg_4965.*` in tests/qt/CMakeLists.txt: `all_asks_first`, `kept_asks_first`, `nothing_stored_no_question`, `change_while_open_asks_again`, `all_clears_the_kept_count` and `kept_question_reads_well`. The sixth name was missing until 2026-12-28. Log needed: a run after that in which all six are green; MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) has the first five

## Phase 2: Foundational

- [x] T002 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4965.change_while_open_asks_again green in gate 11, MG-1807 run 20261228T052659Z) Add the shared question (text from the dry count, asked again when the text has changed after a Yes, hourly check held back) to src/gui/provider_studio.cpp and src/gui/provider_studio.h

## Phase 3: User Story 1 - "Delete all transcripts" asks first (P1)

**Goal**: nothing goes without a Yes. **Independent test**: `backlog.mg_4965.all_asks_first`

- [x] T003 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4965.all_asks_first green in gate 11, MG-1807 run 20261228T052659Z) [US1] Test `allAsksFirst` in tests/gui/test_mg4965_transcripts_ask_first.cpp: the real box, five answers, files compared byte for byte, the named numbers, foreign file kept
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4965.nothing_stored_no_question, .change_while_open_asks_again and .all_clears_the_kept_count green in gate 11, MG-1807 run 20261228T052659Z) [US1] Tests `nothingStoredNoQuestion`, `changeWhileOpenAsksAgain` (the hourly check waits too) and `allClearsTheKeptCount` in tests/gui/test_mg4965_transcripts_ask_first.cpp
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4965.all_asks_first green in gate 11, MG-1807 run 20261228T052659Z) [US1] `deleteAllTranscripts` in src/gui/provider_studio.cpp asks first
- [x] T006 (`closeout/boxes-gate12.md` at 6ce317f03b; test_provider_studio green in gate 11, MG-1807 run 20261228T052659Z) [US1] The two tests of tests/gui/test_provider_studio.cpp that delete all answer the question with yes

## Phase 4: User Story 2 - "Delete the kept transcripts" asks first (P1)

**Goal**: entries kept by a no go only after a Yes. **Independent test**: `backlog.mg_4965.kept_asks_first`

- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; backlog.mg_4965.kept_asks_first green in gate 11, MG-1807 run 20261228T052659Z) [US2] Test `keptAsksFirst` in tests/gui/test_mg4965_transcripts_ask_first.cpp: five answers, the stored answer unchanged after a refusal
- [x] T008 (`closeout/boxes-gate12.md` at 6ce317f03b; test_provider_studio green in gate 11, MG-1807 run 20261228T052659Z) [US2] `deleteKeptTranscripts` in src/gui/provider_studio.cpp asks first; the test of the first start in tests/gui/test_provider_studio.cpp answers yes

## Phase 5: Polish

- [ ] T009 Run the plants of quickstart.md; each turns its test red
- [x] T010 (`closeout/boxes-gate12.md` at 6ce317f03b; the five backlog.mg_4965.* and test_provider_studio green in gate 11, MG-1807 run 20261228T052659Z) Run `^(backlog\.mg_4965\..*|test_provider_studio)$` green on the final commit
- [x] T011 (`closeout/boxes-gate12.md` at 6ce317f03b; the row at tests/gui/test_safe_questions.cpp:512, test_safe_questions green in gate 11, MG-1807 run 20261228T052659Z) Put the row of contracts/question.md into the list of tests/gui/test_safe_questions.cpp where this branch and MG-4864 meet, and run `test_safe_questions` there
- [x] T012 (`closeout/boxes-gate12.md` at 6ce317f03b: closeout/converge-4965.md, section "Boxes", reads both lists) Outside reader: checklists/requirements.md and checklists/deletion.md

T013 (the fuller wording) belongs to MG-5094 since 2026-12-26.

## Dependencies

T001 and T002 before the stories. US1 and US2 share provider_studio.cpp, so they are built one after the other. T011 waits for MG-4864.

## Parallel example

T003 and T007 are in one file and are written together; T006 can be done at the same time.

## Implementation strategy

US1 alone already closes the larger loss. US2 uses the same question.
