# Tasks: MG-1570 Exact-tick copies, duplicates as one edit, scale fold

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/roll-commands.md](contracts/roll-commands.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first. Plants live in the tests only.
**Regex**: `^(backlog\.cap_0201\.(ac02_copy_keeps_exact_ticks|ac03_duplicate_phrase_one_undo|ac06_scale_fold_rows)|core\.pianoroll_scale_rows)$`
**Proposed split**: A = T001-T007 (US1, US2), B = T008-T011 (US3).

## Phase 1: Setup

- [ ] T001 Register the three backlog tests in tests/qt/CMakeLists.txt (`COMMAND mg_studio_tests test_mg1570_copy_ticks|test_mg1570_duplicate|test_mg1570_scale_fold`, RESOURCE_LOCK qt-offscreen, TIMEOUT 300, the environment of line 986) and core.pianoroll_scale_rows in tests/pianoroll.cmake (pattern of lines 111-113, PASS_REGULAR_EXPRESSION "pianoroll_scale_rows_check: OK")

## Phase 2: User Story 1 - Copies keep my timing (P1)

- [ ] T002 [P] [US1] Write tests/gui/test_mg1570_copy_ticks.cpp: a song with bars 1-2 in 4/4 and bar 3 on in 7/8; a phrase with notes at +7, +13 and +29 ticks off the 1/16 grid in bar 1; through the roll: Ctrl+C then Ctrl+V at bar 4, Ctrl+D, and a Ctrl-drag to bar 5; each copy keeps every note's tick offset from the phrase's first note and the phrase's offset in its bar; plant: the test's own grid-snapped paste of the same phrase fails the offset check. Record whether it passes before T004-T007 (research R1)

## Phase 3: User Story 2 - Duplicates go after the phrase and undo at once (P1)

- [ ] T003 [P] [US2] Write tests/gui/test_mg1570_duplicate.cpp: phrase in bars 3-4; note menu "Duplicate several times..." with 3: copies start at bars 5, 7, 9 at the phrase's offset in the bar, originals unchanged, the undo stack grew by one, one undo removes all three; count 1 and 65 refused with "Choose 2 to 64 copies"; Ctrl-drag two bars later: copy there, originals unchanged, one undo removes it; Ctrl click without moving toggles and copies nothing; Escape during a Ctrl-drag makes nothing; a duplicate onto a locked track is refused with nothing made; plant: the test applies three separate pastes and the one-undo check fails
- [ ] T004 [US2] Add the `duplicateEdit(song, selection, scope, int times)` overload (2..64, else pianoroll.duplicate_count) to include/midigenesis/pianoroll/clipboard.h and src/pianoroll/clipboard.cpp; the old overload calls it with 1 copy
- [ ] T005 [US2] Add `State::CopyPressed` and the copy drag to include/midigenesis/pianoroll/gesture.h and src/pianoroll/gesture.cpp (an additive press on a selected note defers its toggle to a release under kDragThresholdPx; past it, a copy drag whose preview reads "Copy N notes: ..."; release = one Create edit; cancel makes nothing); update `describePreview`
- [ ] T006 [US2] In src/gui/pianoroll_raster.cpp add "Duplicate several times..." to the note menu (after "Duplicate", line 1879) with a count dialog and the contract's status texts, and pass copy-drag edits through `submitPaste`
- [ ] T007 [US2] Update the MG-419 selection test expectations only where the deferred toggle of a selected note is visible (the change is named in the spec's Assumptions)

## Phase 4: User Story 3 - Fold the roll to the scale (P2)

- [ ] T008 [P] [US3] Write tests/core_standalone/pianoroll_scale_rows_check.cpp: C major with one F# note gives the 75 C major pitches of 0-127 plus that F#, highest first; a key change to G major adds F#; no key gives empty; plant: a function that ignores used pitches (test-local) fails the F# check
- [ ] T009 [P] [US3] Write tests/gui/test_mg1570_scale_fold.cpp: View > Fold to scale shows exactly the rows of T008; drawing on the F# row with Snap to scale on lands on F or G as `theory::snapToScale` chooses, and, with fold off and snap on, a C note moved up one row lands where `theory::snapToScale` puts C# (not on C#); the stored song is byte-identical after turning fold and snap on and off; fold off shows 128 rows; a song without a key shows "The song has no key"; plant: the test hides the F# row and the used-row check fails
- [ ] T010 [US3] Add `scaleRows` to include/midigenesis/pianoroll/guides.h and src/pianoroll/guides.cpp
- [ ] T011 [US3] In src/gui/pianoroll_raster.cpp add the "Fold to scale" and "Snap to scale" view actions, `refreshScaleRows` beside `refreshDrumRows` (524-545; drum view takes precedence), and scale snap in draw and move

## Phase 5: Polish

- [ ] T012 After the shared build: run the regex and the MG-422, MG-1503 and MG-419 tests; record counts and the plant lines in this file
- [ ] T013 Converge: table of FR-001..FR-006, SC-001, SC-002 and AC-2, AC-3, AC-6 to code line and assertion, by hand

## Dependencies

T001 first; tests (T002, T003, T008, T009) before their implementation; T004 before T006; T005 before T006 and T007; T010 before T011; T012-T013 after the shared build. US3 is independent of US1-US2.
