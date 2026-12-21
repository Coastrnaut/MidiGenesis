# Tasks: Find a genre profile by text and metre

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `findPresetIds` to `include/midigenesis/generators/preset_alias.h` and `src/generators/preset_alias.cpp` (FR-001, FR-002, FR-003, FR-006)

## Phase 3: User Story 1 - Find a profile without knowing its id (P1)

**Independent test**: the test task of this phase.

- [X] T002 [US1] Write `tests/cli/presets_search.cmake` and register `cli.presets.search_and_meter_filter` in `tests/cli/CMakeLists.txt`: four spellings, a metre, both, no match, refusals (FR-001 to FR-006)
- [X] T003 [US1] Add the options to `cmdPresets`, the option table and the usage text in `src/cli/main.cpp` (FR-001 to FR-005)

## Phase 4: Polish

- [X] T004 Describe the options in `docs/cli/README.md`
- [X] T005 Add rows to `tests/test-audit.tsv`
- [X] T006 Compile midigenesis without warnings
- [x] T007 Run `cli.presets.search_and_meter_filter` (left to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

Phase 2 first. Within a story the test is written before the code. The last tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

The first story is useful alone.
