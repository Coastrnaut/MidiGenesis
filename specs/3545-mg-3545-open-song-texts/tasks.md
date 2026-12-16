# Tasks: MG-3545

## Phase 1: the reader

- [x] T001 [US1] Write two invented song texts and build their MIDI files with `build_song.py` in `tests/midi/song_text/` (SC-001)
- [x] T002 [US2] Write a faulty text with planted mistakes in `tests/midi/song_text/`
- [x] T003 [US1] Write `tests/midi/song_text_check.cpp` (SC-001 to SC-004)
- [x] T004 [US1] Read lines, patterns and sections in `src/composer/song_text_parse.cpp` (FR-001, FR-004)
- [x] T005 [US1] Play the sections in `src/composer/song_text_play.cpp` (FR-002, FR-003)
- [x] T006 [US2] Limits, key and the finished song in `src/composer/song_text.cpp` (FR-006 to FR-008)

## Phase 2: the app

- [x] T007 [US1] Format `songtext` in `src/workspace/legacy_import.cpp` and its callers (FR-005)
- [x] T008 [US1] `src/cli/main.cpp` reads song texts (FR-005)
- [x] T009 [US1] `.txt` in File > Open and File > Import MIDI, report box in `src/gui/mainwindow.cpp`, capability map, test (FR-004, FR-005)
- [x] T010 Register the test and its audit row; compile
- [x] T011 Run the tests of quickstart.md. Run deferred to the final test run. _[ran: midi.song_text Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

T001 to T003 before T004; T004 before T005, T005 before T006, T006 before T007 to T009.

## Convergence

2026-12-12: no work left except T011. The built command line (not a test program) wrote `cold_press`, `night_shift` and `planted_mistakes` as MIDI files: names, starts, lengths,
pitches and velocities of all notes equal the files of `build_song.py` (562, 412 and 12 notes). `midigenesis_ws studio snapshot --input` and `midigenesis_ws import` read the texts and
list the 19 lines of `planted_mistakes` that cannot be read, with their numbers.

## Second read, 2026-12-12

- [x] T012 Save asks for a place after opening a song text or a MIDI file (FR-009)
- [x] T013 One limit for all work, also while the lines are read (FR-007, SC-005)
- [x] T014 Lengths are limited where they are read (FR-007, SC-005)
- [x] T015 Notes dropped because the same note starts again are a remark; the tool tip is plain text of at most 10 lines
