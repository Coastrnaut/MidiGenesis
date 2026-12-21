# Tasks: A tempo stated in another beat unit

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Write the phrase reader in `include/midigenesis/ai/beat_unit.h` and `src/ai/beat_unit.cpp` (FR-001, FR-003)

## Phase 3: User Story 1 - The tempo as written in the score (P1)

**Independent test**: the test task of this phase.

- [X] T002 [US1] Write `tests/core_standalone/tempo_beat_unit_check.cpp` and register `core.brief.tempo_beat_unit`: the hand-made table in both readers, the sentences that must not convert, the tempo note (FR-001 to FR-005)
- [X] T003 [US1] Use the reader in `currentTempi` and in `tempoAnnouncement` in `src/ai/ai.cpp`, with the new fields in `include/midigenesis/ai/ai.h` (FR-001, FR-002, FR-004, FR-005)
- [X] T004 [US1] Use the reader in `tempoPhrases` in `src/composer/brief.cpp` (FR-001, FR-004)

## Phase 4: Polish

- [X] T005 Describe the forms in `docs/cli/README.md`
- [X] T006 Add rows to `tests/test-audit.tsv`
- [X] T007 Compile midigenesis and the test program without warnings
- [x] T008 Run `core.brief.tempo_beat_unit`, `prompt_tempo_check`, `composer_brief_check` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

Phase 2 first. Within a story the test is written before the code. The last tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

The first story is useful alone.
