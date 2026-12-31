# Tasks: A note value is no metre (MG-5030)

**Input**: specs/5030-mg-5030-a-note-value-is-no-metre/ and the table of MG-4310 (contracts/words.md)
**Tests**: required. A box is ticked only from a named log of the shared build.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.metre_words no. 5756 and core.metre_words_read, _named, _write and _stored no. 5751 to 5754 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

None: the test files come with MG-4310 (its T001).

## Phase 2: Foundational

None: reading number 4 comes with MG-4310 (its T002, T003).

## Phase 3: User Story 1 - Note values describe a part, not the metre (P1)

**Independent test**: `core.metre_words_read` and `cli.metre_words`

- [x] T001 (gate 32; g34d) [US1] Put the 9 sentences with note values into the table of tests/core_standalone/mg4310_metre_words_check.cpp and two of them into tests/cli/metre_words.cmake
- [x] T002 (gate 32; g34d) [US1] Write `oneBeatMetreAt` in src/ai/metre_words.cpp and ask it in `statedMeterInPrompt` of src/ai/ai.cpp under reading 4 (FR-001, FR-002)

## Phase 4: User Story 2 - Stored requests stay as they are (P1)

**Independent test**: `core.metre_words_stored`

- [x] T003 (gate 32; g34d) [US2] Add "techno with a 1/16 synth line" under readings 2, 3 and 4 to the case `stored` in tests/core_standalone/mg4310_metre_words_check.cpp (FR-003)

## Phase 5: Polish

- [x] T004 (independent reader, by reading, the fault was not run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5776 and 5781 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Planted fault: leave out the question to `oneBeatMetreAt` in src/ai/ai.cpp; `core.metre_words_read` and `cli.metre_words` must turn red; note the log in plan.md "Results"
- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, last section, sha256 6197395896, read at 2a09e6ba67: plan.md "Results" names the log, the count of 65 is right) Run `metre_words|prompt_` and note the log in plan.md

## Dependencies

After MG-4310 T001 to T003. T001 and T002 can be written side by side; T004 and T005 last. Smallest useful part: User Story 1.
