---
description: "Task list for MG-4869: small losses of an import, a chart and a restore are kept or named"
---

# Tasks: Small losses of an import, a chart and a restore are kept or named

**Input**: `specs/4869-mg-4869-small-losses-kept-or-named/` (spec.md, plan.md, research.md, data-model.md, contracts/lines.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4868/plants/` and are never committed.

## Phase 1: Setup

- [ ] T001 Add `tests/core_standalone/small_losses_check.cpp` (builds its MIDI files and charts itself; `write` puts them into a folder for the command line test) and register its cases as `core.small_losses_*` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `utf16Text`, `looksShiftJis` and `fileText` to `include/midigenesis/core/text.h`; case `text` checks marks, byte orders, no mark, surrogates, odd length, Latin-1 and Shift JIS

## Phase 3: User Story 1 - an import says what it could not keep (P1, MVP)

**Goal**: FR-001..FR-004. **Independent test**: `ctest -R "^core.small_losses_(import|quiet)$"`

- [ ] T003 [US1] Test each line and its code, class and count, and UTF-16 names, marker and title (case `import`); that the option off gives today's song and report and that the program's own file names nothing (case `quiet`), in `tests/core_standalone/small_losses_check.cpp`
- [ ] T004 [US1] Decode UTF-16 texts and add the lines in `src/midi/song_open.cpp`, codes in `include/midigenesis/midi/song_open.h`, the key line in `src/midi/smf.cpp`

## Phase 4: User Story 3 - a chart from a MIDI file has readable names (P1)

**Goal**: FR-006, FR-007. **Independent test**: `ctest -R "^(core.small_losses_chart_names|cli.small_losses)$"`

- [ ] T005 [US3] Test Latin-1, UTF-16 and Shift JIS names, a changed and a trimmed name, and that a file without changes has today's report keys, in case `chart_names`
- [ ] T006 [US3] Decode names and list changed ones in `src/mgl/chart_import.cpp`; say the numbers in `cmdChartImport` of `src/cli/main.cpp`

## Phase 5: User Story 4 - a score with odd names can be opened (P2)

**Goal**: FR-008. **Independent test**: `ctest -R "^core.small_losses_xml$"`

- [ ] T007 [US4] Test forbidden characters, invalid text and unchanged bytes for plain names in case `xml`
- [ ] T008 [US4] Leave out forbidden characters in `xmlEscape` of `src/export/package.cpp`

## Phase 6: User Story 6 - a restore that can't succeed leaves nothing (P2)

**Goal**: FR-010. **Independent test**: `ctest -R "^(core.small_losses_folder|cli.small_losses_ws)$"`

- [ ] T009 [US6] Test names with a blank or point at the end, on systems that change and that keep them (case `folder`), and restore, create and import with the real program in `tests/cli/small_losses.cmake`, registered in `tests/cli/CMakeLists.txt`
- [ ] T010 [US6] Add `keepsLastName` to `include/midigenesis/core/paths.h` and `src/core/paths.cpp`; ask it in `checkTarget` of `src/workspace/restore.cpp` and in `cmdCreate` and `cmdImport` of `src/cli_ws/ws_cli.cpp`

## Phase 7: User Story 2 - a long gap keeps its length (P3)

**Goal**: FR-005. **Independent test**: `ctest -R "^core.small_losses_gap$"`

- [ ] T011 [US2] Test gaps of 268,435,455, 268,435,456 and 500,000,000 ticks before a note and before the end mark in case `gap`
- [ ] T012 [US2] Write long gaps in steps and pass over the steps when reading in `src/midi/smf.cpp`

## Phase 8: User Story 5 - a number too large for a chart is refused (P3)

**Goal**: FR-009. **Independent test**: `ctest -R "^core.small_losses_numbers$"`

- [ ] T013 [US5] Test each kind of number and the largest allowed one in case `numbers`
- [ ] T014 [US5] Check every number in `src/mgl/chart_reader.cpp`

## Phase 9: Polish

- [ ] T015 [P] Say the lines and rules in `docs/cli/README.md` (FR-011)
- [ ] T016 Run the plants in `C:/GIT/MidiGenesis-tmp/w-4868/plants/` (P4869-*), each turns its test red (SC-004), then the existing tests of import, export, charts, restore and the protected hashes (SC-002, SC-003)

## Dependencies

T001 → T002 → T004, T006, T008. The other stories don't depend on each other.

## Parallel example

T008, T010, T012 and T014 change different files.

## Implementation strategy

User story 1 first; each story can be released alone.
