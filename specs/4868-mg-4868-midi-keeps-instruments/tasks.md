---
description: "Task list for MG-4868: MIDI import and export keep instruments and channels"
---

# Tasks: MIDI import and export keep instruments and channels

**Input**: `specs/4868-mg-4868-midi-keeps-instruments/` (spec.md, plan.md, research.md, data-model.md, contracts/sounds-and-ports.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4868/plants/` and are never committed.

## Phase 1: Setup

- [ ] T001 Add `tests/core_standalone/file_sounds_check.cpp` (builds its MIDI files itself; `write` puts them into a folder for the command line test) and register its cases as `core.file_sounds_*` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `FileSounds` to `include/midigenesis/core/preview_sound.h` and `ImportOptions::keepFileSounds`, `ImportReport::sounds` to `include/midigenesis/midi/smf.h`; collect them in `src/midi/smf.cpp`; the returned song is the same with the option on and off
- [ ] T003 Pass `OpenOptions::keepFileSounds` on in `include/midigenesis/midi/song_open.h` and `src/midi/song_open.cpp`; `import.program_unused` is an open note

## Phase 3: User Story 1 - the instruments of a file with a set-up track arrive (P1, MVP)

**Goal**: FR-001, FR-002, FR-004..FR-007. **Independent test**: `ctest -R "^(core.file_sounds_setup|core.file_sounds_off|cli.midi_instruments_kept)$"`

- [ ] T004 [US1] Test set-up programs, own program, two ports, format 2, unused channels, drums, roles and the messages (case `setup`), and that the option off and the reading without the third argument give today's song and report (case `off`), in `tests/core_standalone/file_sounds_check.cpp`
- [ ] T005 [US1] Give the sounds to the parts in `completeOpenedSong` (`include/midigenesis/theory/opened_song.h`, `src/theory/opened_song.cpp`), roles as today
- [ ] T006 [US1] Turn the option on in `src/cli_ws/ws_cli.cpp` (import), `src/gui/mainwindow.cpp` (import command) and, through a new argument of `openSongForAnalysis` (`include/midigenesis/analysis/metrics_batch.h`, `src/analysis/metrics_batch.cpp`), in the two export commands of `src/cli/main.cpp`; `src/workspace/legacy_import.cpp` passes the sounds on
- [ ] T007 [US1] Read the returned file and the song's own export with the same reader in `src/workspace/midi_reimport.cpp` and `src/orchestration/candidates/reimport_candidate.cpp` (FR-013)

## Phase 4: User Story 2 - no instrument is invented (P1)

**Goal**: FR-003. **Independent test**: `ctest -R "^core.file_sounds_late$"`

- [ ] T008 [US2] Test a late program on a shared channel, on an own channel, and an instrument set by the person afterwards (case `late`) in `tests/core_standalone/file_sounds_check.cpp`
- [ ] T009 [US2] Mark a part whose entry is -1 as preview sound in `src/theory/opened_song.cpp`; such a part is not counted in the remark about files without sounds

## Phase 5: User Story 3 - a bank change in mid-song works (P1)

**Goal**: FR-008. **Independent test**: `ctest -R "^core.file_sounds_(order|tracked)$"`

- [ ] T010 [US3] Test the order at a tick (bank before program, program before bank, tick 0, a second sort) in case `order`, and in case `tracked` that every tracked MIDI file of the given folders is read and written with the bytes of the old order and of the option off, in `tests/core_standalone/file_sounds_check.cpp`
- [ ] T011 [US3] Keep bank select before program in `Track::sortEvents` (`src/core/score.cpp`)

## Phase 6: User Story 4 - a song from two MIDI ports is not mixed (P2)

**Goal**: FR-009..FR-011. **Independent test**: `ctest -R "^cli.midi_instruments_kept$"`

- [ ] T012 [US4] Write `tests/cli/midi_instruments_kept.cmake` and register `cli.midi_instruments_kept` in `tests/cli/CMakeLists.txt`: import and export of the made-up files with the real programs; refusal without `--ports 2` and nothing written; two files; an existing second file; `--ports` with another format, 0 and 33; the re-import of an unchanged file is refused; `midigenesis analyze` still says today's sentence
- [ ] T013 [US4] Use the channel plan, `--ports N` and `writeFilesTogether` in `cmdExport` of `src/cli_ws/ws_cli.cpp`

## Phase 7: Polish

- [ ] T014 [P] Say the rules, `--ports` and the need for a new import in `docs/cli/README.md` (FR-012)
- [ ] T016 [US1] Read the song with the keeping reader in every command of `src/cli/main.cpp` that writes or plays it (`loadToWrite`), and test each in `tests/cli/midi_instruments_kept.cmake` (FR-014), `song-from-source` with an invented file of eight bars and one chord
- [ ] T017 [US2] Count no part as "without a sound" when a set-up track names its instrument later (`src/midi/smf.cpp`), tested in case `late` of `tests/core_standalone/file_sounds_check.cpp` (FR-004)
- [ ] T015 Run the plants in `C:/GIT/MidiGenesis-tmp/w-4868/plants/`, each turns its test red, then the existing tests of import, export, re-import, sorting and the protected hashes (SC-002, SC-003): P4868-1-setup-lost → `core.file_sounds_setup`; P4868-6-writers-read-as-analysis → `cli.midi_instruments_kept`; P4868-7-later-program-uncounted → `core.file_sounds_late`; P4868-2-piano-invented → `core.file_sounds_late`; P4868-3-program-first → `core.file_sounds_order`; P4868-4-ports-dropped → `cli.midi_instruments_kept`; P4868-5-analysis-reads-it → `core.file_sounds_off`

## Dependencies

T001 → T002 → T003 → T005 → T006, T007, T009. T011 and T013 don't depend on the import.

## Parallel example

T011 (`src/core/score.cpp`) and T013 (`src/cli_ws/ws_cli.cpp`) can be written beside T002.

## Implementation strategy

US1 is the MVP; US2 needs its report. US3 and US4 stand alone.

## Phase 8: Convergence

- [ ] T018 Re-import one of the two port files in `tests/cli/midi_instruments_kept.cmake`: the version has the parts of that file, the message names the missing parts, the version before it stays per US4/AC4 (partial)
