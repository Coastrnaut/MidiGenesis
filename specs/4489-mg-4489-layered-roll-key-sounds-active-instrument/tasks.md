# Tasks: In the layered roll a key sounds with the active track's instrument

**Input**: `specs/4489-mg-4489-layered-roll-key-sounds-active-instrument/` (spec, plan, research, data-model, contracts/key-sound-track.md, quickstart)

**Tests**: requested (FR-007, FR-008). **Rule**: no build or test before the lead names a slot; a box is ticked only from a
named log under `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489/`. Built in one part with MG-4519, MG-4489 first.

## Phase 1: Setup

- [x] T001 (`closeout/converge-small-g14.md` at df291d4928, from the build log of gate 12) Merge current main into the branch when the lead names the slot; build `mg_qt_tests` only (`--target`, build token, -j 5); log `mg-4489/build-base.log`. Log needed: that one was never kept; build-release.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) shows the build with 845ff38270 (this feature) in it. Open until a reader has confirmed it there

## Phase 2: Foundational

- [x] T002 (`closeout/small-g14-runs/E-run.log` at 9e52859469: the test runs, 12 of 12) Write tests/gui/test_mg4489_layered_key_sound.cpp: a `MainWindow` (offscreen, `audioDevice = false`, as tests/gui/test_layered_roll_audition_bridge.cpp) with a song of track 1 program 0 channel 0, track 2 program 48 channel 1 and track 3 program 0 channel 9, each with four notes; helpers that make a track active by Alt+Down sent to the shell's layered roll view (never through the single-track roll's `setTrack`; no active track is set in the roll's editor, because no key leads there), press a key on the shell's keyboard, press a key on the single-track strip with that roll's tab in front, press a velocity bar, drag a note, and read the transport's loaded key text (`key:program:%1/channel:%2/...`)

## Phase 3: User Story 1 - the layered roll's keys (P1) 🎯 MVP

**Independent test**: `-R "^test_mg4489_layered_key_sound$"`; red today on the first case.

- [x] T003 (`closeout/small-g14-runs/`: red in A-run.log on 69ac74aed6 with a2, `program:0/channel:0`; green in E-run.log at 9e52859469) [US1] Case `layeredKeyUsesLayeredTrack`: track 1 in the single-track roll, track 2 active in the layered roll → key text has `program:48/channel:1` (US1 AS1); run it red on the old code and keep the log `mg-4489/red-today.log`. Old code: 69ac74aed6 (gate 10), the last gated commit without MG-4489, MG-4519, MG-4986 and MG-5022; with this branch's tests/gui/test_mg4489_layered_key_sound.cpp and `C:/GIT/MidiGenesis-tmp/spec-handover/old-code-gate10/a2-mg4489-test-without-retrigger-case.patch` (`otherTrackRetriggers` names a track in the call, which the old code can't), target `mg_studio_tests`. The same build serves T003 of MG-4519, MG-4986 and MG-5022
- [x] T004 (`closeout/boxes-gate12.md` at 6ce317f03b; test_mg4489_layered_key_sound green in gate 11, MG-1807 run 20261228T052659Z) [US1] Cases `velocityLaneUsesLayeredTrack` and `dragSoundUsesLayeredTrack` (drag sound switched on, MG-1560): `program:48/channel:1` (US1 AS2)
- [x] T005 (`closeout/boxes-gate12.md` at 6ce317f03b; test_mg4489_layered_key_sound green in gate 11, MG-1807 run 20261228T052659Z) [US1] Case `drumTrackGivesDrums`: track 3 active → `channel:9` and the pressed pitch (US1 AS3)
- [x] T006 (`closeout/boxes-gate12.md` at 6ce317f03b; otherTrackRetriggers in test_mg4489_layered_key_sound, green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/key_audition.h/.cpp: `press(int pitch, QString* error, int velocity, std::optional<StableId> track = std::nullopt)`; an absent track asks the constructor's question, as today; the early return for "same pitch and velocity" also needs the same track, else `finish("retrigger", true)` and a new sound (contract point 5)
- [x] T007 (`closeout/boxes-gate12.md` at 6ce317f03b; layeredKeyUsesLayeredTrack in test_mg4489_layered_key_sound, green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/roll_audition_bridge.h/.cpp: `TransportAuditionOutput(KeyAuditioner*, std::function<StableId()> track = {})`; `noteOn` passes `track()` when given, nothing otherwise
- [x] T008 (`closeout/boxes-gate12.md` at 6ce317f03b; test_mg4489_layered_key_sound green in gate 11, MG-1807 run 20261228T052659Z) [US1] In src/gui/studio_shell.cpp: build `audition_` with `[this] { return rollEditor_ ? rollEditor_->activeTrack() : StableId{0}; }` (the keyboard, the roll and the velocity lane share it, studio_shell.cpp:562-573)
- [x] T009 (independent reader, by reading, the fault was not run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 1966 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US1] Write `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489-plant-01-single-roll-asked.patch` (T008's output made without a track question), apply, build, run: red on T003; revert, green; logs `mg-4489/plant-01-red.log`, `mg-4489/plant-01-green.log`

## Phase 4: User Story 2 - the single-track strip keeps its track (P1)

- [x] T010 (`closeout/small-g14-runs/E-run.log` at 9e52859469, green; the diff of 845ff38270 has no src/gui/mainwindow.cpp) [US2] Case `singleStripKeepsItsTrack`: track 1 in the single-track roll, track 2 in the layered roll, a key on the single-track strip → `program:0/channel:0` (US2 AS1); src/gui/mainwindow.cpp stays unchanged
- [x] T011 (independent reader, by reading, the fault was not run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 1966 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) [US2] Write `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489-plant-02-one-common-track.patch` (the auditioner's own question in mainwindow.cpp asks the layered roll), apply, build, run: red on T010; revert, green; logs `mg-4489/plant-02-red.log`, `mg-4489/plant-02-green.log`

## Phase 5: User Story 3 - edges (P2)

- [x] T012 (`closeout/small-g14-runs/E-run.log` at 9e52859469: noActiveTrackIsPiano, removedTrackIsNotHeard and lockedOrMutedTrackStillSounds green) [US3] Case `noActiveTrackIsPiano`: no active track in the layered roll → `program:0/channel:0` while the single-track roll has track 2 (US3 AS1); the active track removed by an edit → the track that the roll makes active then (its first one that is shown and editable; in the test it has program 24, so it can't be taken for the piano; plant `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4489-plant-03-first-track-remembered.patch`, not run), never the removed one; a locked or muted active track still gives its own program (spec edge cases)
- [x] T013 (`closeout/boxes-gate12.md` at 6ce317f03b; test_mg4489_layered_key_sound green in gate 11, MG-1807 run 20261228T052659Z) [US3] Case `otherTrackRetriggers`: a held key for track 1, then the same pitch and velocity for track 2 → the key text changes to track 2's (US3 AS2)
- [x] T014 (`closeout/small-g14-runs/E-run.log` at 9e52859469, green) [US3] Case `keyChangesNothing`: the notes, the document's revision, whether there is a step to undo and whether there is something to save are equal before and after a key of the shell's keyboard, a velocity bar, a dragged note (both left with Escape) and a key of the single-track strip (US3 AS3, FR-006)

## Phase 6: Polish

- [x] T015 (`closeout/converge-small-g14.md` at df291d4928, from the product run of gate 12) Run the GUI tests of the touched area (`-R "audition|key_|layered_roll|test_mg4489"`) and `ctest --preset agent-ninja-product` through the test token (-j 8, --timeout 900), offscreen; logs `mg-4489/targeted.log`, `mg-4489/product.log`. Log needed: these two were never kept; test-product.log of MG-1807 run 20261228T161514Z (gate 12, c7e3200f22) is the product run and holds the tests of the area. Open until a reader has confirmed it there
- [x] T016 (`closeout/small-g14-runs/B-run.log`: 69ac74aed6 with b-mg4489-only.patch, 12 of 12) Run this test with MG-4519's change left out: green (SC-004). In the tree of T003, take a2 back and apply `C:/GIT/MidiGenesis-tmp/spec-handover/old-code-gate10/b-mg4489-only.patch` (the program change of 845ff38270, this feature alone), then build `mg_studio_tests` again; the same run is MG-4519's T013; log `mg-4489/without-4519.log`
- [x] T017 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md is there) Run /speckit-converge through the Skill tool (no new person-visible text expected; say so in converge.md)
- [x] T018 (`closeout/converge-small-g14.md` at df291d4928, by its row) Renew the generated lists (tests/test-audit.tsv row of the new test) in a separate last commit; log `mg-4489/lists.log`. That log was never kept. Proof (ruling 491): the row of test_mg4489_layered_key_sound in tests/test-audit.tsv at the gated commit (AUDIT-06208 at c7e3200f22), checked by a reader. Open until a reader has confirmed it

## Dependencies

T001 → T002 → T003 (red) → T006-T008 → T004/T005 → T009; US2 (T010-T011) and US3 (T012-T014) after T006-T008; T015-T018 last. MG-4519 starts after T009.

## Parallel opportunities

T006 and T007 touch different files. T004, T005, T010 and T012-T014 are cases of one test file, written together.

## Implementation strategy

MVP: US1 with plant 01. US2 must join in the same part (the naive fix breaks it).
