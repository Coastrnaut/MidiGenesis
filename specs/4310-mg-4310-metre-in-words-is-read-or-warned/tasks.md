# Tasks: A metre written in words is read, or the person is told (MG-4310)

**Input**: specs/4310-mg-4310-metre-in-words-is-read-or-warned/ (spec, plan, research, data-model, quickstart)
**Tests**: required, written first and seen red.

## Phase 1: Setup

- [ ] T001 Add tests/core_standalone/mg4310_metre_words_check.cpp (mg_core) with the cases `read`, `named` and `stored`, registered as `core.metre_words_read`, `core.metre_words_named` and `core.metre_words_stored` in the CMake file of the neighbouring prompt_words_check

## Phase 2: Foundational

- [ ] T002 In include/midigenesis/ai/ai.h add `RequestReading::MetreWords = 4`, make it the newest reading and give `statedMeterInPrompt` the reading as a parameter; state the rule of data-model.md in the comment
- [ ] T003 In src/composer/brief.cpp let `markNewBrief` store the lowest reading of 3 and 4 that reads the text like the newest (FR-007), and let `meterFromText` pass its reading

## Phase 3: User Story 1 - The words give the metre, on both routes (P1)

**Independent test**: `core.metre_words_read`

- [ ] T004 [US1] Write the case `read`: a table of at least 20 sentences (fixed names, hyphen and space forms, capitals, a fraction beside words, two pairs, "1/16 hats", the counts of FR-003), each through `compilePrompt` with the newest reading and through `localBrief`, with one expected metre; see it red
- [ ] T005 [US1] Add the table and the scan to `statedMeterInPrompt` in src/ai/ai.cpp under reading 4 (FR-001 to FR-004)
- [ ] T006 [US1] Replace the loop at src/ai/brief.cpp:451-458 by the shared reader; a metre read there is an explicit field

## Phase 4: User Story 3 - Stored requests stay as they are (P1)

**Independent test**: `core.metre_words_stored`

- [ ] T007 [US3] Write the case `stored`: sentences with metre words under readings 1, 2 and 3 give the metre and the plan of today; a new request without metre words stores the number of today; one with "three-four" stores 4
- [ ] T008 [US3] Look through the tests that name the newest reading (tests/core_standalone/adherence_reading_check.cpp, plan_length_check.cpp, prompt_words_check.cpp, tests/cli/plan_length.cmake): a test that means "the newest" follows, a stored value stays

## Phase 5: User Story 2 - Words that aren't understood are named (P2)

**Independent test**: `core.metre_words_named` and the CLI test

- [ ] T009 [US2] Write the case `named`: 6 sentences that give exactly one line, 6 that give none, and the unresolved row in `localBrief`; add a CLI test in tests/cli/ that runs `generate --prompt "slow piano piece in seven"` and looks for the line
- [ ] T010 [US2] Add the line to the conflicts in src/ai/ai.cpp (FR-005) and the row `metre_map` in src/ai/brief.cpp (FR-006)

## Phase 6: Polish

- [ ] T011 Extend the paragraph on the metre in docs/cli/README.md: the words that are read, the line, reading 4
- [ ] T012 Planted faults, one build each, noted in plan.md "Results": `localBrief` drops the metre found and keeps the line (only `read` red), the line left out (only `named` and its CLI test red), the words read under reading 3 (only `stored` red)
- [ ] T013 Run `metre_words|prompt_words|plan_length|adherence_reading|brief|request_metre`

## Dependencies

T001 to T003 first; User Story 1 before 3 and 2; then T011 to T013. One test file, so work in order.
