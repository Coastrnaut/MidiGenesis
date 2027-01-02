# Tasks: A metre written in words is read, or the person is told (MG-4310, with MG-5030)

**Input**: specs/4310-mg-4310-metre-in-words-is-read-or-warned/ (spec, plan, research, data-model, contracts/words.md, quickstart)
**Tests**: required. A box is ticked only from a named log of the shared build.

## Phase 1: Setup

- [x] T001 Add tests/core_standalone/mg4310_metre_words_check.cpp (mg_core) with the cases `read`, `named`, `write`, `stored` and `planted`, registered as `core.metre_words_<case>` in tests/merge_faults_r7.cmake

## Phase 2: Foundational

- [x] T002 In include/midigenesis/ai/ai.h add `RequestReading::MetreWords = 4`, make it the newest reading and give `statedMeterInPrompt` the reading as a parameter; state the rule in the comment
- [x] T003 In src/composer/brief.cpp let `markNewBrief` store the lowest reading of 3 and 4 that reads the text like the newest (FR-007), and let `meterFromText` pass its reading

## Phase 3: User Story 1 - The words give the metre, on every route (P1)

**Independent test**: `core.metre_words_read` and `cli.metre_words`

- [x] T004 [US1] Write the case `read`: the 41 sentences of contracts/words.md, each through `generate`'s reader, the studio's plan, `compose` and `localBrief`, with one expected metre
- [x] T005 [US1] Write src/ai/metre_words.h and src/ai/metre_words.cpp (words, counts, clauses, FR-002 to FR-004) and use them in `statedMeterInPrompt` in src/ai/ai.cpp under reading 4
- [x] T006 [US1] Under reading 4 let a fraction with the upper number 1 count only before "time", "metre", "meter" or "signature" without "feel" after it, in src/ai/ai.cpp (FR-009, MG-5030)
- [x] T007 [US1] Replace the metre loop of `localBrief` in src/ai/brief.cpp by the shared reader; a metre read there is an explicit field
- [x] T008 [US1] Write tests/cli/metre_words.cmake: seven sentences through the real `generate`, `compose` (metre read from the written files) and `studio song create` (metre read from the plan); its planted run marks the briefs with reading 3

## Phase 4: User Story 3 - Stored requests stay as they are (P1)

**Independent test**: `core.metre_words_stored`

- [x] T009 [US3] Write the case `stored`: sentences under readings 1, 2 and 3 give the metre of today; a new request without metre words stores the number of today; one with "three-four" stores 4; the note of an unmarked "a waltz"
- [x] T010 [US3] Name in the reading note (src/composer/brief.cpp, src/ai/ai.cpp) a waltz that the plan leaves out and words that an earlier reading doesn't read
- [x] T011 [US3] Let the tests that mean "the newest reading" follow (tests/core_standalone/prompt_words_check.cpp, plan_length_check.cpp, adherence_reading_check.cpp, tests/cli/adherence_reading.cmake, tests/gui/test_failure_class_card.cpp); a stored value stays

## Phase 5: User Story 2 - Words that aren't understood are named, and Write waits (P2)

**Independent test**: `core.metre_words_named`, `core.metre_words_write`, `test_proof_e_gui`

- [x] T012 [US2] Write the case `named`: 9 sentences that give exactly one line, 12 that give none, the open row in `localBrief`, and "not a waltz"
- [x] T013 [US2] Add the lines to the conflicts in src/ai/ai.cpp (FR-005), the row `metre_map` in src/ai/brief.cpp (FR-006), and the notice "meter not read from the text" in src/cli/main.cpp
- [x] T014 [US2] Write the case `write` and the window test `offlineWriteWaitsForTheMetre` in tests/gui/test_proof_e_gui.cpp
- [x] T015 [US2] Add `readyToWrite` in src/ai/brief.cpp and ask it in `offlineRequest` and in `prepareWrite` of src/orchestration/sentence_song.cpp; let src/gui/brief_editor.cpp close the open row when the shown metre is typed

## Phase 6: Polish

- [x] T016 Extend docs/cli/README.md, docs/mcp/README.md and docs/guides/quickstart.md; let `reading` accept 4 in src/mcp/tools/evaluation_tools.cpp and renew tests/fixtures/mcp/interop/tools.catalog.txt with its pin
- [ ] T017 Planted faults, noted in plan.md "Results": `localBrief` drops the metre found (`read` red); the line left out (`named` and `write` red); the words read under reading 3 (`stored` red); only the profile check asked (`write` and `test_proof_e_gui` red); the upper number 1 counts again (`read` and `cli.metre_words` red)
  Note 2027-01-01: decision 494 closes this (not one of the five risk areas); what was run and what it showed is in plan.md, "Results"
- [ ] T018 Run `metre_words|prompt_|plan_length|adherence|brief|request_reading|proof_e|failure_class|mcp`
  Note 2027-01-01: these areas ran in gate 42 (20270101T234137Z, 994a631da9), without the tests labelled `full` or `history`; see plan.md, "Results"

## Dependencies

T001 to T003 first; User Story 1 before 3 and 2; then T016 to T018. Most tasks share src/ai/ai.cpp and one test file, so they run in order;
T008 and T016 can run beside the others. Smallest useful part: User Story 1 with T009.
