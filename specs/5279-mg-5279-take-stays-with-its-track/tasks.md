# Tasks: A take is kept on the track it was played for

**Input**: Design documents from `specs/5279-mg-5279-take-stays-with-its-track/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md
**Tests**: written first and seen red.

A box is ticked only from a log or an outside reader's written report.

## Phase 1: Setup

- [ ] T001 The CTest names of the plan in tests/qt/CMakeLists.txt

## Phase 2: Foundational (blocks all stories)

- [ ] T002 The take's track (number and name), song number, title and project file, noted when a recording starts, in src/gui/midi_recorder.h and src/gui/midi_recorder.cpp (FR-001)

## Phase 3: User Story 1 - The arm is switched off (P1)

**Goal**: Keep works after the arm is off. **Independent test**: `ac01_kept_after_disarm`.

- [ ] T003 [US1] Write `keptAfterDisarm` in tests/gui/test_midi_recording.cpp, through the menu actions and the review window's buttons, and see it red
- [ ] T004 [US1] Keep writes into the take's track in src/gui/midi_recorder.cpp (FR-002, FR-003, FR-007); that very track by its mark, `trackMark` in src/gui/document.h and src/gui/document.cpp (FR-008)

## Phase 4: User Story 2 - Another track is armed (P1)

**Goal**: the take stays with its track. **Independent test**: `ac01_kept_after_arming_another`.

- [ ] T005 [US2] Write `keptAfterArmingAnother` in tests/gui/test_midi_recording.cpp and see it red
- [ ] T006 [US2] The text at the end of a recording names the take's track in src/gui/midi_recorder.cpp (FR-006)

## Phase 5: User Story 3 - The track can't take it (P2)

**Goal**: the take waits, and the window says why. **Independent test**: `ac01_waits_when_gone_or_locked`.

- [ ] T007 [US3] Write `waitsWhenGoneOrLocked` in tests/gui/test_midi_recording.cpp and see it red
- [ ] T008 [US3] The refusals for a track that is gone and for another song in src/gui/midi_recorder.cpp (FR-004, FR-005)

- [ ] T013 [US3] Write `newTrackWithTheSameNumber`, `keptInAnotherSong` and `keptWithTheBeatsOfAnotherSong` in tests/gui/test_midi_recording.cpp and see them red
- [ ] T014 [US3] "Use the armed track" in src/gui/take_review_dialog.cpp and `useArmedTrack` in src/gui/midi_recorder.cpp, with its row in tools/repo_check/data/ux/capability-map.md (FR-009)

## Phase 6: Polish

- [ ] T009 [P] How a recording is kept, in docs/guides/professional.md (what closing does with one that waits: MG-4461)
- [ ] T010 The tests of MG-522 and `test_midi_recording` as a whole pass, the older slots unchanged (SC-004), in tests/gui/test_midi_recording.cpp
- [ ] T011 The planted faults of plan.md as patches, run only on the lead's order
- [ ] T012 Generated lists in a last commit of their own

## Dependencies

T001, T002 → US1 → US2, US3 (same files). T009 any time. T010 and T011 after all stories. T012 last.

## Parallel example

T009 beside any story.

## Implementation strategy

US1 alone closes the reported loss; US2 comes from the same line; US3 names the refusals.
