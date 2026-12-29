---
description: "Task list for MG-4846: a failed second output puts the first one back"
---

# Tasks: A failed second output puts the first one back

**Input**: `specs/4846-mg-4846-second-file-puts-first-back/` (spec.md, plan.md, research.md, data-model.md, contracts/files-of-one-command.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

## Phase 1: Setup

- [ ] T001 Use `writeFilesTogether` from `include/midigenesis/core/output_files.h` (MG-4754)

## Phase 2: Foundational

- [ ] T002 Add `withFileNames` to `src/core/output_files.cpp` and check it in `tests/core/util/output_files_check.cpp` for a set that was put back and for one that was not (FR-003)

## Phase 3: User Story 1 - a chart edited by hand survives a failed import (P1, MVP)

**Goal**: FR-001, FR-003..FR-006. **Independent test**: `ctest -R cli.second_file_first_back_chart-import`

- [ ] T003 [US1] Write `tests/cli/second_file_first_back.cmake` with the route `chart-import` and register it in `tests/cli/CMakeLists.txt`: a later file that is a folder, lies in a missing folder or (Windows) is write-protected; with and without older files; usual exit code, unchanged bytes, all names in the message, no working file; a good run replaces older files
- [ ] T004 [US1] Write the chart and the report in one call in `cmdChartImport` of `src/cli/main.cpp`, exit 6

## Phase 4: User Story 2 - the same for the three other commands (P2)

**Goal**: FR-002..FR-006. **Independent test**: `ctest -R "cli.second_file_first_back_(midi-export|recipes|preview)"`

- [ ] T005 [US2] Add the routes `midi-export`, `recipes` and `preview` to `tests/cli/second_file_first_back.cmake`; no `wrote` or `manifest` line after a failed write
- [ ] T006 [US2] Write the MIDI file and the occurrence file in one call in `cmdChartMidiExport` of `src/cli/main.cpp`, exit 6
- [ ] T007 [P] [US2] Write the MIDI file and the manifest in one call in `cmdCompose` of `src/cli/recipes_cli.cpp`, exit 3; print the lines about them afterwards
- [ ] T008 [US2] Write the manifest, the MIDI file and the fit report in one call in `cmdPreview` of `src/cli/main.cpp`, exit 3; remove `writeFitReport`

## Phase 5: Polish

- [ ] T009 [P] Name the four commands in `docs/cli/README.md`
- [ ] T010 Run the plants `C:/GIT/MidiGenesis-tmp/w-4754/P4846-1..4-*.patch`: each turns the test of its command red and no other; then the existing tests of the four commands (SC-003)

## Dependencies

T001 → T002 → T004, T006, T007, T008. T005 extends T003's script. T004, T006 and T008 change one file and follow each other.

## Parallel example

T007 and T009 can be written beside any other task.

## Implementation strategy

US1 is the MVP: the only one of the four files that a person writes by hand. US2 adds the other three commands.
