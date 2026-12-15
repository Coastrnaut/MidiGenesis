# Tasks: Sounds from track names (MG-3552)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - Hear the album song as a band (P1, first useful step)

**Independent test**: open a file with the 26 lanes and no programs

- [x] T001 [US1] Add the cases to `tests/core_standalone/opened_song_check.cpp` and `tests/midi/song_text_check.cpp` (SC-001 to SC-003)
- [x] T003 [US1] Words, sounds and roles in `src/theory/opened_song.cpp` (FR-001, FR-002, FR-005)
- [x] T004 [US1] Use it where songs are opened: `src/workspace/legacy_import.cpp`, `src/cli/main.cpp`, `src/gui/mainwindow.cpp`; lanes of a song text are marked in `src/composer/song_text.cpp` (FR-003, FR-007)

## Phase 2: User Story 2 - The file for the DAW stays clean (P1)

**Independent test**: open, export, count programs

- [x] T002 [US2] The mark in `src/core/preview_sound.cpp`; `src/midi/smf.cpp` reports tracks without a program and leaves marked programs out (FR-003, FR-006)
- [x] T007 [US2] Each function that sets an instrument takes the mark away (files in plan.md), also for the same sound and the piano (FR-004)
- [x] T008 [US2] "None" as a choice of its own: `src/arrange/track_ops.cpp`, `src/gui/editors.cpp`, `src/gui/track_manager_panel.cpp` (FR-004)
- [x] T009 [US2] The mark goes into songs made from this one and to new parts: `src/arrange/song_from_source.cpp`, `src/arrange/part_proposals.cpp` (edge cases)
- [x] T010 [US2] Correct the case with the piano in `tests/core_standalone/opened_song_check.cpp`, which asserted the fault; cases for each way to choose, for "none" and for the remark
- [x] T011 [US1] Cases for the rules of a name ("12 Guitar Left", "guitars", "Padding") in `tests/core_standalone/opened_song_check.cpp` (FR-001)

## Phase 3: Finish

- [x] T005 Compile
- [x] T006 Run the tests. Run deferred to the final test run. _[ran: core.opened_song, midi.song_text Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Order

T001 before T002 to T004; T002 before T007 to T009; T007 before T010. A test is written before the code that it checks. The first phase alone is of use to a person.
