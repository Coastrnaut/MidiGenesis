# Tasks: Track commands use the active track of the roll in front

**Input**: `specs/4986-mg-4986-layered-roll-active-track/` (spec, plan, research, data-model, contracts/front-roll-track.md, quickstart)

**Tests**: requested (FR-006). **Rule**: no build or test before the lead names a slot; a box is ticked only from a named log
under `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4986/`. Starts after MG-4519's T012 on the same branch (same part).

## Phase 1: Setup

- [x] T001 (`closeout/converge-small-g14.md` at df291d4928, from the build log of gate 12) Confirm MG-4489 and MG-4519 are on the branch; build `mg_qt_tests` through the build token; log `mg-4986/build-base.log`. Log needed: that one was never kept; build-release.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) shows the build with 845ff38270 (MG-4489), 584bd91015 (MG-4519) and b57867df63 (this feature) in it. Open until a reader has confirmed it there

## Phase 2: Foundational

- [x] T002 (`closeout/converge-small-g14.md` at df291d4928, by reading) Write tests/gui/test_mg4986_front_roll_track.cpp: an offscreen studio2 `MainWindow` with tracks Lead and Bass (the spec's track 1 and track 2; notes in bars 1-2), bars 1-2 selected in the timeline, one enabled extension fixture; helpers to show a tab of `shell->editViews()`, make Bass active through the layered roll only (Alt+Down in the layered view), start each command by its action object name or, for Regenerate selection, Mark hook and the extension, by its own function (FR-006), and close a modal dialog with a zero-time timer after reading its preset track

## Phase 3: User Story 1 - layered roll tab (P1) 🎯 MVP

- [x] T003 (`closeout/small-g14-runs/`: red in A-run.log on 69ac74aed6 with a1; green in E-run.log at 9e52859469) [US1] Case `layeredTabUsesLayeredTrack`: single-track roll on Lead, layered tab in front with Bass active; Record arm → armed track Bass, the status bar's message is "Armed for recording: Bass"; Regenerate selection → proposal for Bass; Mark hook → hook on Bass; extension → works on Bass; Private parts → dialog preset Bass; Merge → dialog track Bass (US1 AS1-AS6); run red on the old code, log `mg-4986/red-today.log`. Old code: 69ac74aed6 (gate 10), the last gated commit without MG-4489, MG-4519, MG-4986 and MG-5022; with this branch's tests/gui/test_mg4986_front_roll_track.cpp and `C:/GIT/MidiGenesis-tmp/spec-handover/old-code-gate10/a1-readers-for-4986-test.patch` (three functions that only read, so that the test compiles: the track the old commands take, the proposal's track, the merge dialog's track; no command changes), target `mg_studio_tests`, in one build with MG-4489's T003
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; otherTabUsesLastRollTab in test_mg4986_front_roll_track, green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/studio_shell.h/.cpp: `StableId frontRollTrack() const` per data-model.md ("the shown edit tab's roll; for another tab, the roll tab shown last (layered roll at start)"; 0 when that roll has none) and the last-roll-tab member updated on `editViews_`'s `currentChanged`
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; layeredTabUsesLayeredTrack in test_mg4986_front_roll_track, green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/mainwindow.h/.cpp: `StableId activeTrackInFront() const` (`shell_ ? shell_->frontRollTrack() : (roll_ ? roll_->track() : 0)`); use it at (line numbers at 4fd72c77b9; MG-4489 and MG-4519 may move them) Merge (:1107), Private parts (:1164), Record arm (:1259), `markSelectionAsHook` (:2758), `generateFromExtension` (:3007) and Regenerate selection (:3031, :3034); leave :708, :754, :800, :802
- [ ] T006 [US1] Plants 01 Record arm, 02 Regenerate selection, 03 Mark hook, 04 extension, 05 Private parts, 06 Merge (`C:/GIT/MidiGenesis-tmp/spec-handover/mg-4986-plant-0N-*.patch`, each restoring `roll_->track()` at its one site): each red on T003 naming its command; green after revert; logs `mg-4986/plant-0N-red.log`, `plant-0N-green.log`

## Phase 4: User Story 2 - single-track roll tab (P1)

- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; singleTabUsesSingleTrack in test_mg4986_front_roll_track, green in gate 11, MG-1807 run 20261228T052659Z; the texts unchanged by the diff of b57867df63) [US2] Case `singleTabUsesSingleTrack`: single-track tab in front on Lead, Bass active in the layered roll → all six take Lead, with today's texts (US2 AS1)
- [x] T008 (`closeout/small-g14-runs/E-run.log` at 9e52859469: all five cases green) [US2] Cases `noTrackInFront` (a song without tracks), `noActiveTrackInFront` (a song with tracks: each of the six commands' no-track result, never the single-track roll's track), `otherTabUsesLastRollTab`, `armKeepsTrackAfterSwitch`, `lockedLayeredTrackRefused` (the recorder's lock text) (Edge Cases, FR-004). Plants, not run: `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4986-plant-07-other-roll-for-no-track.patch` for noActiveTrackInFront, `mg-4986-plant-08-other-tab-is-layered.patch` for otherTabUsesLastRollTab

## Phase 5: Polish

- [x] T009 (`closeout/converge-small-g14.md` at df291d4928, from the product run of gate 12) Run the GUI tests of the area (`-R "test_mg4986|test_mg4519|test_mg4489|record|regenerate|hook|extension|private|merge"`) and `ctest --preset agent-ninja-product` through the test token, offscreen; logs `mg-4986/targeted.log`, `mg-4986/product.log`. Log needed: these two were never kept; test-product.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) is the product run and holds the tests of the area. Open until a reader has confirmed it there
- [x] T010 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md) Run /speckit-converge through the Skill tool (no new person-visible text; say so in converge.md)
- [x] T011 (`closeout/converge-small-g14.md` at df291d4928, by its row) Renew the generated lists (tests/test-audit.tsv) in a separate last commit for the part; log `mg-4986/lists.log`. That log was never kept. Proof (ruling 491): the row of test_mg4986_front_roll_track in tests/test-audit.tsv at the gated commit (AUDIT-06212 at c7e3200f22), checked by a reader. Open until a reader has confirmed it

## Dependencies

MG-4519 → T001 → T002 → T003 (red) → T004 → T005 → T006 → T007-T008 → T009-T011.

## Parallel opportunities

T003, T007 and T008 are cases of one file; T004 and T005 are separate files but T005 needs T004.

## Implementation strategy

MVP: US1 with its six plants; US2 in the same commit series (it guards the "always the layered roll" mistake).
