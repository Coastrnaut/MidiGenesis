# Tasks: Five better sentences of the owner's texts

**Input**: Design documents from `specs/5256-mg-5256-five-better-owner-sentences/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/texts.md

**Tests**: asked for by FR-005. They are written first and seen red with the old words.

A box is ticked only from a build or test log or an independent reader's written report, named in the commit.

## Phase 1: Setup

- [x] T001 Read the approved list and note each place, its test and its older contract in specs/5256-mg-5256-five-better-owner-sentences/contracts/texts.md

## Phase 2: User Story 1 - After Stop (P1)

**Goal**: entries 14, 15 and 17. **Independent test**: `test_proof_e_gui`, `test_verb_reply_kept`, `test_mg4805_last_look`.

- [x] T002 [P] [US1] Whole-text tests for entry 14 (brief, Write, with a call's note, with an answer that had arrived) and for closing one send in tests/gui/test_proof_e_gui.cpp and tests/gui/test_verb_reply_kept.cpp
- [x] T003 [P] [US1] Whole-text test for entry 15, brief and Write, in tests/gui/test_mg4805_last_look.cpp
- [x] T004 [P] [US1] Test of entry 17: one, several, none known to have left, only some, in tests/gui/test_proof_e_gui.cpp
- [x] T005 [US1] Entry 14 and `closedSendsText` in src/orchestration/sentence_song.cpp and include/midigenesis/orchestration/sentence_song.h
- [x] T006 [US1] Entries 14 and 15 stand alone, and closing uses `closedSendsText`, in src/gui/brief_editor.cpp

## Phase 3: User Story 2 - A full history (P2)

**Goal**: entry 11. **Independent test**: `test_mg4806_ai_plan_in_history`, `core.composer_history`.

- [x] T007 [P] [US2] Whole-text test, and one for another reason, in tests/gui/test_mg4806_ai_plan_in_history.cpp
- [x] T008 [US2] The reason in src/composer/prompt_history.cpp and the line in src/gui/ai_song_flow.cpp

## Phase 4: User Story 3 - "counted" (P3)

**Goal**: entry 31. **Independent test**: the unknown-model price check.

- [x] T009 [P] [US3] Both lines, alone and in a batch, in tests/ai/budget/unknown_model_price_check.cpp
- [x] T010 [US3] One word in src/ai/keys/budget.cpp and src/ai/provider/batch_send.cpp

## Phase 5: Finish

- [x] T011 The new words in the contracts of specs/4784-*, specs/4805-*, specs/4806-* and specs/4969-*, where they quote the old ones; the guides under docs/guides, docs/cli and docs/architecture searched for the old words
- [x] T012 The tests of T002-T004, T007 and T009 red on a commit without T005, T006, T008 and T010, then green, by the logs
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: the tests of the touched areas Passed) The tests of the touched areas and the documents' checks, by the logs
- [ ] T014 One planted fault for each sentence, written as a patch; run only with the owner's yes

## Dependencies & Execution Order

The three stories don't depend on each other. In each story the tests come first. T011 after the code; T012 and T013 last.

## Parallel Example

T002, T003, T004, T007 and T009 touch different test files (T002 and T004 share one).

## Implementation Strategy

Story 1 alone is worth having. All three go in one commit after their tests.
