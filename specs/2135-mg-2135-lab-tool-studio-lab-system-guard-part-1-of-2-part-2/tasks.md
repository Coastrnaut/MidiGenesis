# Tasks: Empty start state of a new song (MG-2135)

**Input**: spec.md, plan.md, data-model.md, contracts/song-start.md

## Phase 1: Foundational

- [X] T001 Declare `songStartState`, `songStateHash`, `checkSongStart` in include/midigenesis/composer/song_start.h (contract)
- [X] T002 Implement them in src/composer/song_start.cpp: title briefTitle(prompt) or "Untitled"; tempo brief else 120 qpm ("tempoDeclared = brief gives a tempo"); meter brief else 4/4; keyDeclared false; section "song" of ceil(seconds x qpm / 60 / (num x 4 / den)) bars (min 1) only when the brief gives a duration; zero tracks, chords, motifs

## Phase 2: User Story 1 - a new song starts clean (P1)

- [X] T003 [US1] Write the fixture tests/fixtures/song_start/empty-start.json (brief tempo 96, meter 3/4, 20 s; recorded sha256)
- [X] T004 [US1] Write tests/core_standalone/song_start_check.cpp: recorded hash match, 0 notes, 11 bars, determinism, empty-brief defaults, three planted refusals (carried_notes, carried_material, structure)
- [X] T005 [US1] Register program song_start_core_check and test backlog.cap_0511b.ac01_empty_song_start_state in tests/generators/CMakeLists.txt; add the sorted dropped-list row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: Polish

- [ ] T006 Build mg_core_tests, run the test and governance.r6_test_honesty / gate_core_step checks; record results in quickstart.md

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006. MVP = all (one story).
