# Tasks: Chord symbols, no sound changes, and production MIDI from the studio command

**Input**: design documents in this folder. **Tests**: asked for by the acceptance text; written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: the folders, targets and test drivers exist.

## Phase 2: Foundational

- [X] T001 Add `ScoreOptions` and `BundleOptions::chordSymbols` to `include/midigenesis/export/package.h`, `programChanges` to `ProductionOptions` and `AssistantChoice`

## Phase 3: User Story 1 - Chord symbols in the score (P1)

**Independent test**: the first task of this phase.

- [X] T002 [US1] Write `tests/core_standalone/musicxml_chord_symbols_check.cpp` (`core.musicxml_chord_symbols`): every chord quality, bass, offset inside a held note, unknown text, late chord, drum-only song, default bytes (FR-001 to FR-003, FR-011)
- [X] T003 [US1] Write `tests/cmake/export_chord_symbols.cmake` (`cli.export_chord_symbols`): the command, and the schema check when the validator is built (FR-004, FR-005)
- [X] T004 [US1] Write the symbols in `toMusicXml` in `src/export/package.cpp` (FR-001 to FR-003)
- [X] T005 [US1] Add `--chord-symbols` to `src/cli/main.cpp` and `chord_symbols` to `src/cli/studio/studio_album_export.cpp` (FR-005)

## Phase 4: User Story 2 - MIDI without sound changes (P2)

**Independent test**: the first task of this phase.

- [X] T006 [US2] Write `tests/cmake/midi_export_no_program_changes.cmake` (`cli.midi_export.no_program_changes`): song, stems, clipless pack, `stems.json`, checklist, equal notes (FR-006, FR-007, FR-011, FR-012)
- [X] T007 [US2] Remove program changes and bank selects in `buildProductionSmf` in `src/export/production_midi.cpp`; record the choice (FR-006, FR-007)
- [X] T008 [US2] Add `--no-program-changes` to `src/cli/main.cpp`, the choice to `src/export/export_assistant.cpp` and the check box to `src/gui/export_assistant_dialog.cpp`; extend `tests/gui/test_export_assistant.cpp` (FR-008)

## Phase 5: User Story 3 - Production MIDI from the studio command (P2)

**Independent test**: the first task of this phase.

- [X] T009 [US3] Write `tests/cli/studio/export/studio_export_production.cmake` (`cli.studio_export_production`): equal to `midi-export`, manifest, refusals, dry run (FR-009, FR-010)
- [X] T010 [US3] Add the format `production` and its options to `src/cli/studio/studio_album_export.cpp` (FR-009, FR-010)

## Phase 6: Polish

- [X] T011 Describe the new behaviour in `docs/cli/README.md`, `docs/guides/professional.md` and `docs/lab/reference/production/midi-production-export.md`
- [X] T012 Add rows to `tests/test-audit.tsv` and, for `core.` and `cli.` tests, to `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [X] T013 Compile `midigenesis`, `midigenesis_studio_core`, `mg_core_tests`, `mg_qt_tests` without warnings
- [X] T014 Run the new tests and `test_export_assistant` (left to the final test run) (met: core.musicxml_chord_symbols, cli.export_chord_symbols, cli.midi_export.no_program_changes, cli.studio_export_production and test_export_assistant passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 first. Within a story the test is written before the code. The last three tasks follow in order.

## Parallel example

The documents can be written beside the code; they are other files.

## Implementation strategy

Each story is useful alone; User Story 1 comes first.
