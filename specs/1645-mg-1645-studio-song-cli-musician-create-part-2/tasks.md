# Tasks: A length in time, a flag for every brief field, and notes that count in the metre

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `compoundBeats` to `Context` and `ComposeRequest` (`include/midigenesis/generators/generators.h`, `song.h`, `src/generators/song.cpp`) and store it in `src/export/package.cpp` only when on (FR-004, FR-005)
- [X] T002 Share the instrument words and the choice of parts in `include/midigenesis/ai/ai.h` and `src/ai/ai.cpp` (FR-007)

## Phase 3: User Story 1 - A song of a given length in a given metre (P1)

**Independent test**: the test task of this phase.

- [X] T003 [US1] Write `tests/core_standalone/compound_metre_check.cpp` and register `generators.compound_metre_grouping`: positions per family in 6/8, 9/8 and 12/8, the old pattern rejected, no change without the switch or in other metres (FR-003, FR-004, FR-005)
- [X] T004 [US1] Count dotted beats in the four pattern families in `src/generators/rhythm_arrangement.cpp` (FR-003)
- [X] T005 [US1] Write `tests/cli/generate_meter_duration.cmake` and register `backlog.cap_0232.ac02_generate_meter_and_duration_flags` in `tests/cli/CMakeLists.txt` (FR-001, FR-002, FR-006, FR-008, FR-009)
- [X] T006 [US1] Read `--duration`, print the length and set the switch in `src/cli/brief_options.cpp` and `src/cli/main.cpp` (FR-001, FR-002, FR-003)

## Phase 4: User Story 2 - Every field of a brief as a flag (P2)

**Independent test**: the test task of this phase.

- [X] T007 [US2] Add `--mood`, `--instruments`, `--constraints`, `--layers` and `--tuning` in `src/cli/brief_options.cpp` and `src/cli/main.cpp`, with the rules of a brief and one line for each field that changes no note (FR-006 to FR-009)

## Phase 5: Polish

- [X] T008 Describe the flags in `docs/cli/README.md`
- [X] T009 Add rows to `tests/test-audit.tsv`
- [X] T010 Compile midigenesis and the test program without warnings
- [X] T011 Run `backlog.cap_0232.ac02_generate_meter_and_duration_flags`, `generators.compound_metre_grouping` (left to the final test run)

## Phase 6: Corrections after the second reader's review (2026-12-13)

- [X] T012 Add `--beats dotted` and stop `--meter` from switching the counting on, in `src/cli/main.cpp` (FR-003, FR-004)
- [X] T013 Keep the choice in the song and read it in one place for all later notes: `src/generators/song.cpp`, `pipeline.cpp`, `edit.cpp`, `src/export/package.cpp`, `src/evolution/evolution.cpp`, `src/arrange/song_from_source.cpp`, `src/ai/ai.cpp`, `src/orchestration/specialists/harmony_specialist.cpp` (FR-010)
- [X] T014 Match instrument words whole, print the parts and refuse an empty list in `src/cli/brief_options.cpp` and `src/cli/main.cpp` (FR-007)
- [X] T015 Extend `tests/core_standalone/compound_metre_check.cpp` and `tests/cli/generate_meter_duration.cmake` with these cases; run deferred to the final test run

## Dependencies

Phase 2 first. Within a story the test is written before the code. The last tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

The first story is useful alone; the second follows on it.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
