# Tasks: Section clips by command and in the window

**Input**: design documents in this folder. **Tests**: asked for by the spec; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Extend `tests/unit/test_production_midi.cpp`: names of the clips of all sections (same name, no name, capital letters, a taken number, zero bars), each
  accepted and refused text of `--clips`, and the clip files named beforehand equal to the written ones (FR-001 to FR-004)
- [X] T002 Add `sectionClips`, `parseClips`, `productionClips` and `clipListText` to `include/midigenesis/export/production_midi.h` and `src/export/production_midi.cpp`;
  a clip request has "at least one bar, inside the song, folder not used by another clip" (FR-001 to FR-004)

## Phase 3: User Story 1 - Clips by command (P1)

**Independent test**: T003.

- [X] T003 [US1] Write `tests/cmake/midi_export_clips.cmake` and register `cli.midi_export.clips` in `tests/generators/CMakeLists.txt`: all sections, a list with a
  numbered name and a range, the length of each clip with the independent reader, preview, muted tracks left out, refusals without files, unchanged files, result line
  and song without the option (FR-001, FR-002, FR-004 to FR-007, FR-011, FR-012)
- [X] T004 [US1] Add `--clips` to `cmdMidiExport` and to the help in `src/cli/main.cpp` (FR-001, FR-005 to FR-007)

## Phase 4: User Story 2 - Clips in the window (P2)

**Independent test**: T005, T006.

- [X] T005 [P] [US2] Extend `tests/core_standalone/export_assistant_check.cpp`: the listed clip files are the written ones and equal to those of the production export,
  clips alone, an earlier clip file is named for replacement, a song without sections is refused (FR-009, FR-010)
- [X] T006 [P] [US2] Extend `tests/gui/test_export_assistant.cpp`: box off by default, remembered, its letter and spoken name, not available without sections, the list
  follows the box (FR-008, FR-009)
- [X] T007 [US2] Add `AssistantChoice::sectionClips` and `AssistantKind::SectionClip` in `include/midigenesis/export/export_assistant.h` and
  `src/export/export_assistant.cpp` (FR-009, FR-010)
- [X] T008 [US2] Add the box `exportSectionClips` with the setting `export/assistant/sectionClips` ("yes or no, default no") in `src/gui/export_assistant_dialog.h` and
  `src/gui/export_assistant_dialog.cpp` (FR-008)

## Phase 5: User Story 3 - Clips of a stored version (P3)

**Independent test**: T009.

- [X] T009 [US3] Extend `tests/cli/studio/export/studio_export_production.cmake`: equal folders for both commands with clips, refusal with another format, refusal of an
  unknown name also in a dry run (FR-004, FR-005, FR-010)
- [X] T010 [US3] Add the option in `src/cli/studio/studio_core.cpp` and `src/cli/studio/studio_album_export.cpp`, with its published description (FR-001, FR-005)

## Phase 6: Polish

- [X] T011 Describe the option and the box in `docs/cli/README.md`, `docs/lab/reference/guides/daw-compatibility.md` and `docs/guides/professional.md`
- [X] T012 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T013 Say in `specs/3481-mg-3481-clip-start-bend/amendments/004.md` that its clips can be reached now
- [X] T014 Compile all programs and test programs named above without warnings
- [x] T015 Run `cli.midi_export.clips`, `cli.studio_export_production`, `test_production_midi`, `test_export_assistant`, `core.export_assistant_standalone` (left to
  the final test run) _[ran: cli.midi_export.clips, cli.studio_export_production, test_production_midi, test_export_assistant, core.export_assistant_standalone Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Dependencies

T001 and T002 first; the three stories then do not depend on each other. Within a story the tests are written before the code. The last five tasks follow in order.

## Parallel example

T005 and T006 are in different files.

## Implementation strategy

User story 1 alone makes the clips reachable. The window and the stored version follow.
