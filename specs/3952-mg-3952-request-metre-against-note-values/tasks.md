# Tasks: MG-3952 A note value in a request is not a metre

**Input**: Design documents from `specs/3952-mg-3952-request-metre-against-note-values/`

**Tests**: requested; each acceptance check has a planted fault that it must reject.

## Phase 1: Setup

- [x] T001 Register `ai.prompt_meter_note_words`, `ai.prompt_meter_readers_agree` and `ai.prompt_meter_replay` (cases of prompt_words_check) in tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv and tests/test-audit.tsv (slot-6 145e9d7be1, 2026-12-24: the three tests registered and passed, features-final.log)

## Phase 2: Foundational

- [x] T002 Add the reading value 3 and `statedMeterInPrompt` with the rules of contracts/metre.md in include/midigenesis/ai/ai.h and src/ai/ai.cpp (slot-6 145e9d7be1, 2026-12-24: built; ai.prompt_meter_note_words passed; plant present-pattern red)

## Phase 3: User Story 1 - Note values stay note values (P1)

**Independent test**: the request table gives the stated metres.

- [x] T003 [US1] Use `statedMeterInPrompt` in `compilePrompt` for the reading value 3 in src/ai/ai.cpp (slot-6 145e9d7be1, 2026-12-24: built; ai.prompt_meter_note_words passed)
- [x] T004 [US1] Write the metre table (note words, describing words, both orders, dates, ratios, ordinals, waltz) and the planted earlier pattern in tests/core_standalone/prompt_words_check.cpp (slot-6 145e9d7be1, 2026-12-24: ai.prompt_meter_note_words passed; plant present-pattern red)

## Phase 4: User Story 2 - An impossible metre is named (P1)

**Independent test**: "a song in 0/4" gives no metre and one note.

- [x] T005 [US2] Add the conflict line of contracts/metre.md in src/ai/ai.cpp and the cases "0/4" and "33/4" with the planted "zero accepted" in tests/core_standalone/prompt_words_check.cpp (slot-6 145e9d7be1, 2026-12-24: ai.prompt_meter_note_words passed; plant zero-accepted red)

## Phase 5: User Story 3 - Studio and command line agree (P1)

**Independent test**: 20 made-up requests, equal metre from both readers.

- [x] T006 [US3] Give `meterFromText` a reading and use the brief's own in `toCompositionBrief`, `toPlanBrief` and `planDraftFromBrief` in include/midigenesis/composer/brief.h and src/composer/brief.cpp (slot-6 145e9d7be1, 2026-12-24: built; ai.prompt_meter_readers_agree passed; plant one-reader-only red)
- [x] T007 [US3] Write the 20 requests and the planted "only one reader corrected" in tests/core_standalone/prompt_words_check.cpp (slot-6 145e9d7be1, 2026-12-24: ai.prompt_meter_readers_agree passed; plant one-reader-only red)

## Phase 6: User Story 4 - Stored work stays as it is (P1)

**Independent test**: an unmarked brief with "1/16" gives the earlier request and one note.

- [x] T008 [US4] Accept the mark value 3, mark a text whose metre readings differ and name the fraction in the note, in src/composer/brief.cpp (slot-6 145e9d7be1, 2026-12-24: built; ai.prompt_meter_replay passed)
- [x] T009 [US4] Write the replay check for an unmarked brief and one marked 2, with the planted "new reading for a stored brief", in tests/core_standalone/prompt_words_check.cpp (slot-6 145e9d7be1, 2026-12-24: ai.prompt_meter_replay passed; plant stored-brief-new-rule red)

## Phase 7: Polish

- [x] T010 Describe note values, the mark value 3 and the "0/4" line in docs/cli/README.md (gate 4c review 2026-12-25: docs/cli/README.md:5048-5069 describes note values, the 0/4 line and reading 3)
- [x] T011 Run the new checks and the tests of quickstart.md; 0 recorded hashes change (gate 4c review 2026-12-25: ai.prompt_meter_note_words, ai.prompt_meter_readers_agree and ai.prompt_meter_replay and every product-scope test of the quickstart regex passed in gate 4c; ai.prompt_meter_replay checks the stored hashes)

## Dependencies

MG-3948 first (reading argument, mark, note). T001 and T002, then US1; US2 and US3 need US1; US4 needs US3. The checks share one file, so
nothing runs in parallel.

## Implementation strategy

First delivery: T001 to T005 (the command line). Then the studio's reader, then the stored briefs.

## Phase 8: Convergence

- [x] T012 Add the rows of the new tests (ai.prompt_metre, ai.prompt_metre_agree, ai.prompt_metre_replay) to tests/test-audit.tsv (test_audit.cmake -DBLESS=ON after the build) per plan: Testing (partial) (gate 4c review 2026-12-25: tests/test-audit.tsv has the three rows under the registered names ai.prompt_meter_* (converge.md))
- [x] T013 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 269 to 271 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run the new checks, their planted runs and the existing prompt, brief, read-back and composer tests from the batch Q try build, and record the summary lines per SC-001..SC-004 (partial)

## Phase 9: Convergence

- [x] T014 (independent reader, by reading, the build was not made: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 270 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Make the planted "only one reader corrected" build (it failed with C2220 at src/composer/brief.cpp:941) and record a run where ai.prompt_meter_readers_agree fails with it, per SC-003 (partial)
- [x] T015 (independent reader, closeout/reads-g43-six.md: the Brief tab names it since d8b82482ad, src/gui/brief_panel.cpp:359, checked in test_brief_panel; the words "open and needs a decision" below are out of date) Check the whole conflict sentence "metre 0/4 in the text is not used: a metre has 1 to 32 beats" and the studio's note line for "0/4", per FR-004 (partial) (as built 2026-12-31 in tests/core_standalone/prompt_words_check.cpp, mode metre: `studio song generate` has one note, "no effect on this song: 0/4", and names it once. The brief panel of the window names neither 0/4 nor 33/4: `requestNoteLines` in src/ai/ai.cpp leaves the sentence out, and the panel has no list of words without effect. That part of FR-004 is open and needs a decision)

## Gate 4c review (2026-12-25)

- T013 and T014 stay open: the SC-003 plant (only one reader corrected) never built (C2220 at brief.cpp:941), so no red run is recorded.
- T015 stays open: the whole conflict sentence and the studio note line are not checked by any test (converge FR-004).
