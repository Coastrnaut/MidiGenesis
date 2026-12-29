# Tasks: A note value is no metre (MG-5030)

**Input**: specs/5030-mg-5030-a-note-value-is-no-metre/ and the table of MG-4310 (contracts/words.md)
**Tests**: required. A box is ticked only from a named log of the shared build.

## Phase 1: Setup

None: the test files come with MG-4310 (its T001).

## Phase 2: Foundational

None: reading number 4 comes with MG-4310 (its T002, T003).

## Phase 3: User Story 1 - Note values describe a part, not the metre (P1)

**Independent test**: `core.metre_words_read` and `cli.metre_words`

- [ ] T001 [US1] Put the 9 sentences with note values into the table of tests/core_standalone/mg4310_metre_words_check.cpp and two of them into tests/cli/metre_words.cmake
- [ ] T002 [US1] Write `oneBeatMetreAt` in src/ai/metre_words.cpp and ask it in `statedMeterInPrompt` of src/ai/ai.cpp under reading 4 (FR-001, FR-002)

## Phase 4: User Story 2 - Stored requests stay as they are (P1)

**Independent test**: `core.metre_words_stored`

- [ ] T003 [US2] Add "techno with a 1/16 synth line" under readings 2, 3 and 4 to the case `stored` in tests/core_standalone/mg4310_metre_words_check.cpp (FR-003)

## Phase 5: Polish

- [ ] T004 Planted fault: leave out the question to `oneBeatMetreAt` in src/ai/ai.cpp; `core.metre_words_read` and `cli.metre_words` must turn red; note the log in plan.md "Results"
- [ ] T005 Run `metre_words|prompt_` and note the log in plan.md

## Dependencies

After MG-4310 T001 to T003. T001 and T002 can be written side by side; T004 and T005 last. Smallest useful part: User Story 1.
