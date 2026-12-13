# Tasks: MG-3545

## Phase 1: the reader

- [ ] T001 [US1] Write two invented song texts and build their MIDI files with `build_song.py` in `tests/midi/song_text/` (SC-001)
- [ ] T002 [US2] Write a faulty text with planted mistakes in `tests/midi/song_text/`
- [ ] T003 [US1] Write `tests/midi/song_text_check.cpp` (SC-001 to SC-004)
- [ ] T004 [US1] Read lines, patterns and sections in `src/composer/song_text_parse.cpp` (FR-001, FR-004)
- [ ] T005 [US1] Play the sections in `src/composer/song_text_play.cpp` (FR-002, FR-003)
- [ ] T006 [US2] Limits, key and the finished song in `src/composer/song_text.cpp` (FR-006 to FR-008)

## Phase 2: the app

- [ ] T007 [US1] Format `songtext` in `src/workspace/legacy_import.cpp` and its callers (FR-005)
- [ ] T008 [US1] `src/cli/main.cpp` reads song texts (FR-005)
- [ ] T009 [US1] `.txt` in File > Open and File > Import MIDI, report box in `src/gui/mainwindow.cpp`, capability map, test (FR-004, FR-005)
- [ ] T010 Register the test and its audit row; compile
- [ ] T011 Run the tests of quickstart.md. Run deferred to the final test run.

T001 to T003 before T004; T004 before T005, T005 before T006, T006 before T007 to T009.
