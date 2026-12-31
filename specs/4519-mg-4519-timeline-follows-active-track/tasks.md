# Tasks: Timeline and inspector follow the active track after Alt+Up/Down

**Input**: `specs/4519-mg-4519-timeline-follows-active-track/` (spec, plan, research, data-model, contracts/follow-roll-track.md, quickstart)

**Tests**: requested (FR-009). **Rule**: no build or test before the lead names a slot; a box is ticked only from a named log
under `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4519/`. Starts after MG-4489's T009 on the same branch (one part).

## Phase 1: Setup

- [x] T001 (`closeout/converge-small-g14.md` at df291d4928, from the build log of gate 12) Confirm MG-4489's change is on the branch (its T006-T008 commits); build `mg_qt_tests` only through the build token; log `mg-4519/build-base.log`. Log needed: that one was never kept; build-release.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) shows the build with 845ff38270 (MG-4489) in it. Open until a reader has confirmed it there

## Phase 2: Foundational

- [x] T002 (`closeout/small-g14-runs/E-run.log` at 9e52859469: the test runs, 14 of 14) Write tests/gui/test_mg4519_follow_active_track.cpp: an offscreen `MainWindow` with tracks Lead (program 79), Bass (37), Drums (channel 9) (counted from 0, as in the spec), each with notes; helpers to activate a track in the Tracks panel, send Alt+Up/Alt+Down to the shell's layered roll view and to the single-track roll, Ctrl+click a lane in the shell's timeline, read the shared selection (`shell->selection()`), the timeline's marked track, the Tracks panel's current row, and use the inspector's Set instrument, Rename and Lock

## Phase 3: User Story 1 - inspector and timeline follow (P1) 🎯 MVP

- [x] T003 (`closeout/small-g14-runs/`: red in A-run.log on 69ac74aed6; green in E-run.log at 9e52859469) [US1] Case `layeredMoveFollows`: Lead activated; Alt+Down in the layered roll → selection active Bass, timeline marks Bass, Tracks row Bass; Set instrument 33 → Bass program 33, Lead 79 (both counted from 0) (US1 AS1); run red on the old code, log `mg-4519/red-today.log`. Old code: 69ac74aed6 (gate 10), the last gated commit without MG-4489, MG-4519, MG-4986 and MG-5022; with this branch's tests/gui/test_mg4519_follow_active_track.cpp as it is, target `mg_studio_tests`, in one build with MG-4489's T003
- [x] T004 (`closeout/small-g14-runs/E-run.log` at 9e52859469, green; red in A-run.log on the old code) [US1] Case `singleMoveFollows`: the same through the single-track roll (US1 AS2)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; test_mg4519_follow_active_track green in gate 11, MG-1807 run 20261228T052659Z) [US1] Case `renameAndLockActOnNewTrack`: after Alt+Down, Rename and Lock change Bass, not Lead (US1 AS3)
- [x] T006 (`closeout/boxes-gate12.md` at 6ce317f03b; layeredMoveFollows and shiftSelectionKept in test_mg4519_follow_active_track, green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/studio_shell.h/.cpp: `void followRollTrack(StableId id)` with the rule of data-model.md ("0 (none): unchanged; a selected track: active; an unselected track: only it; the active track again: unchanged, no notice")
- [x] T007 (`closeout/converge-small-g14.md` at df291d4928, by reading) [US1] In src/gui/studio_shell.cpp: connect the layered view's `LayeredRollWidget::activeTrackChanged` and the single-track roll's `PianoRollWidget::activeTrackChanged` to `followRollTrack`; after a roll move, make the Tracks panel's current row the shared selection's active track without emitting `trackActivated` (TrackPanel::setCurrentCell). A click in the timeline doesn't move the row, as before this feature
- [ ] T008 [US1] Plants 01-no-layered-connection and 02-no-single-connection (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4519-plant-0N-*.patch`): each red on T003 or T004, green after revert; logs `mg-4519/plant-01-red.log`, `plant-01-green.log`, `plant-02-red.log`, `plant-02-green.log`

## Phase 4: User Story 2 - several selected tracks kept (P1)

- [x] T009 (`closeout/converge-small-g14.md` at df291d4928; green in gate 12, MG-1807 run 20261228T161514Z) [US2] Case `shiftSelectionKept`: Lead selected, Ctrl+click Bass in the timeline → {Lead, Bass}, active Bass (US2 AS1); Alt+Up to Lead → both kept, active Lead (AS2); Alt+Down to Bass then to Drums → {Drums} (AS3)
- [ ] T010 [US2] Plant 03-always-one-track (`followRollTrack` always `selectTrack(id)` and connected to the editor's `activeTrackShown`): red on T009 and on T012's song-open case; green after revert; logs `mg-4519/plant-03-red.log`, `plant-03-green.log`

## Phase 5: User Story 3 - other moves (P2)

- [x] T011 (`closeout/boxes-gate12.md` at 6ce317f03b; backForwardAndFindingFollow in test_mg4519_follow_active_track, green in gate 11, MG-1807 run 20261228T052659Z) [US3] In src/gui/studio_shell.cpp: call `followRollTrack(rollEditor_->layers().active())` after a successful `setActiveTrack` at the back/forward step (:2508) and at opening a finding (:2542)
- [x] T012 (`closeout/small-g14-runs/E-run.log` at 9e52859469: all eight cases green) [US3] Cases `backForwardAndFindingFollow`, `songOpenSelectsNothingNew` (selection empty after opening a song with nothing selected), `auxWindowOnlyMovesItself` (Alt+Down in a second editor window leaves the shared selection and main timeline), `movesAddNoUndo` (undo count and revision unchanged by every move), `lockedTrackCanBeActive`, `removedActiveTrackLeavesSelection`, `rangeAndNotesKept` (the bar range is unchanged by a move), `selectedNotesFollowTheRoll` (with notes of Lead selected, the inspector's table follows the roll's own note rule: they are dropped when the roll edits one track, kept when it edits both; Set instrument changes Bass, FR-004) (US3 AS1-AS4, edge cases)

## Phase 6: Polish

- [x] T013 (`closeout/small-g14-runs/`, on 69ac74aed6: B-run.log, MG-4489 alone, 12 of 12; C-run.log, this feature alone, 14 of 14) Run `test_mg4489_layered_key_sound` with this feature left out: green (MG-4489 SC-004). It is the run of MG-4489's T016 (845ff38270's program change alone on 69ac74aed6). The other way round, in the same tree: `C:/GIT/MidiGenesis-tmp/spec-handover/old-code-gate10/c-mg4519-only.patch` and `c2-mg4519-name-field.patch` (the program changes of 584bd91015 and fa83600197, without MG-4489), then `test_mg4519_follow_active_track`: green; log `mg-4519/mg4489-without-4519.log`
- [x] T014 (`closeout/converge-small-g14.md` at df291d4928, from the product run of gate 12) Run the GUI tests of the area (`-R "timeline|inspector|layered_roll|track_panel|test_mg4519|test_mg4489"`) and `ctest --preset agent-ninja-product` through the test token, offscreen; logs `mg-4519/targeted.log`, `mg-4519/product.log`. Log needed: these two were never kept; test-product.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) is the product run and holds the tests of the area. Open until a reader has confirmed it there
- [x] T015 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md is there) Run /speckit-converge through the Skill tool (no new person-visible text; say so in converge.md)
- [x] T016 (`closeout/converge-small-g14.md` at df291d4928, by its row) Renew the generated lists (tests/test-audit.tsv) in a separate last commit; log `mg-4519/lists.log`. That log was never kept. Proof (ruling 491): the row of test_mg4519_follow_active_track in tests/test-audit.tsv at the gated commit (AUDIT-06209 at c7e3200f22), checked by a reader. Open until a reader has confirmed it
- [x] T017 (`closeout/small-g14-runs/`: exactly these two cases red in D1-run.log, 9e52859469 with the older context_inspector.cpp; green in E-run.log at 9e52859469) [US1] Found while T012 was written: while notes or bars are shown, the inspector's Name field keeps the name of the track that the person left, although Rename acts on the new one (FR-002). In src/gui/context_inspector.cpp `refresh` take the name from the active track, as the program is. Red before it: `rangeAndNotesKept`, and `selectedNotesFollowTheRoll` with both tracks. The red run's code: this branch with src/gui/context_inspector.cpp from fa83600197^. Open until logs show both runs

## Dependencies

MG-4489 T009 → T001 → T002 → T003 (red) → T006-T007 → T004/T005 → T008 → US2 (T009-T010) → US3 (T011-T012) → T013-T016.

## Parallel opportunities

T003-T005, T009 and T012 are cases of one file, written together; T006 and T007 are one file and done in order.

## Implementation strategy

MVP: US1 with plants 01-02; US2 must join in the same part (its plant guards the naive build).
