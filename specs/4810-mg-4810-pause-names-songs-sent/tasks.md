# Tasks: A factory pause names the songs already sent

**Input**: Design documents from `/specs/4810-mg-4810-pause-names-songs-sent/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

## Phase 1: Setup

- [x] T001 Read every message with "nothing was sent" and every caller of the runner in src/ai/factory/, src/cli/factory_batch_cli.cpp and src/gui/

## Phase 2: Foundational

- [x] T002 `withSongsSent` in include/midigenesis/ai/factory.h and src/ai/factory/factory_run.cpp: 0, 1 and several songs, text without the words (FR-001, FR-004)

## Phase 3: User Story 1 - A halted batch says what it already sent (P1)

**Goal**: the sentence with the right number. **Independent test**: `backlog.mg_4810.pause_names_songs_sent`

- [x] T003 [US1] Cases in tests/cli/factory/test_factory_songs_sent_before.cpp: at the limit after song 1, no room for song 2, the wait ran out, the stored state (SC-001, SC-002)
- [x] T004 [US1] Count the songs that left and use the number at a halt and in the wait for the reset in src/ai/factory/factory_run.cpp (FR-001, FR-002, FR-005, FR-006)

## Phase 4: User Story 2 - Several batches in turn count together (P2)

**Goal**: one count for the command. **Independent test**: the case with two batches in the same test

- [x] T005 [US2] The case with two batches in tests/cli/factory/test_factory_songs_sent_before.cpp (SC-001)
- [x] T006 [US2] Pass the count on in src/ai/factory/factory_interleave.cpp (FR-003)

## Phase 5: User Story 3 - A start that sent nothing keeps its words (P2)

**Goal**: no change there. **Independent test**: the first and the repeated start in the same test

- [x] T007 [US3] Both cases in tests/cli/factory/test_factory_songs_sent_before.cpp (FR-004)

## Phase 6: Polish

- [x] T008 Register the test in tests/cli/CMakeLists.txt
- [x] T009 Build; run the tests of quickstart.md. Log: gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6.
- [x] T010 The planted faults of quickstart.md, each red, then restored (SC-003)
- [x] T011 The number after the last song has ended, in src/ai/factory/factory_run.cpp; eight songs at once in tests/core_standalone/factory_reset_wait_check.cpp

## Dependencies & Execution Order

T001, T002, then T004, then T006. T009 and T010 last.

## Parallel Example

None: the cases share one test file.

## Implementation Strategy

Phases 2 and 3 already remove the false sentence for one batch.
