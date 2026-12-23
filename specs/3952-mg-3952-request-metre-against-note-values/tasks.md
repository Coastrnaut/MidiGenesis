# Tasks: MG-3952 A note value in a request is not a metre

**Input**: Design documents from `specs/3952-mg-3952-request-metre-against-note-values/`

**Tests**: requested; each acceptance check has a planted fault that it must reject.

## Phase 1: Setup

- [ ] T001 Register `ai.prompt_meter_note_words`, `ai.prompt_meter_readers_agree` and `ai.prompt_meter_replay` (cases of prompt_words_check) in tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/test-audit.tsv

## Phase 2: Foundational

- [ ] T002 Add the reading value 3 and `statedMeterInPrompt` with the rules of contracts/metre.md in include/midigenesis/ai/ai.h and src/ai/ai.cpp

## Phase 3: User Story 1 - Note values stay note values (P1)

**Independent test**: the request table gives the stated metres.

- [ ] T003 [US1] Use `statedMeterInPrompt` in `compilePrompt` for the reading value 3 in src/ai/ai.cpp
- [ ] T004 [US1] Write the metre table (note words, describing words, both orders, dates, ratios, ordinals, waltz) and the planted earlier pattern in tests/core_standalone/prompt_words_check.cpp

## Phase 4: User Story 2 - An impossible metre is named (P1)

**Independent test**: "a song in 0/4" gives no metre and one note.

- [ ] T005 [US2] Add the conflict line of contracts/metre.md in src/ai/ai.cpp and the cases "0/4" and "33/4" with the planted "zero accepted" in tests/core_standalone/prompt_words_check.cpp

## Phase 5: User Story 3 - Studio and command line agree (P1)

**Independent test**: 20 made-up requests, equal metre from both readers.

- [ ] T006 [US3] Give `meterFromText` a reading and use the brief's own in `toCompositionBrief`, `toPlanBrief` and `planDraftFromBrief` in include/midigenesis/composer/brief.h and src/composer/brief.cpp
- [ ] T007 [US3] Write the 20 requests and the planted "only one reader corrected" in tests/core_standalone/prompt_words_check.cpp

## Phase 6: User Story 4 - Stored work stays as it is (P1)

**Independent test**: an unmarked brief with "1/16" gives the earlier request and one note.

- [ ] T008 [US4] Accept the mark value 3, mark a text whose metre readings differ and name the fraction in the note, in src/composer/brief.cpp
- [ ] T009 [US4] Write the replay check for an unmarked brief and one marked 2, with the planted "new reading for a stored brief", in tests/core_standalone/prompt_words_check.cpp

## Phase 7: Polish

- [ ] T010 Describe note values, the mark value 3 and the "0/4" line in docs/cli/README.md
- [ ] T011 Run the new checks and the tests of quickstart.md; 0 recorded hashes change

## Dependencies

MG-3948 first (reading argument, mark, note). T001 and T002, then US1; US2 and US3 need US1; US4 needs US3. The checks share one file, so
nothing runs in parallel.

## Implementation strategy

First delivery: T001 to T005 (the command line). Then the studio's reader, then the stored briefs.

## Phase 8: Convergence

- [ ] T012 Add the rows of the new tests (ai.prompt_metre, ai.prompt_metre_agree, ai.prompt_metre_replay) to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial)
- [ ] T013 Run the new checks, their planted runs and the existing prompt, brief, read-back and composer tests from the batch Q try build, and record the summary lines per SC-001..SC-004 (partial)
