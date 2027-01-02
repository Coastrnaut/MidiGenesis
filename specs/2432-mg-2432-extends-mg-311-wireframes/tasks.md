# Tasks: MG-2432 Extends MG-311 Wireframes

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder
**Tests**: required (FR-002, FR-006: tests on the user's way; the planted faults are patch files outside the repository)
**CTest regex**: `^backlog\.r8_159\.ac0[12]$` (2 tests; `ctest -N -R` must list both)
**Not touched**: the MG-311 wireframe drawings and their check; MG-2161's refusal; mg_core

## Phase 1: Setup

- [x] T001 Register backlog.r8_159.ac01 (`mg_studio_tests test_track_solo_compact`) and backlog.r8_159.ac02 (`mg_studio_tests test_layered_roll_drag_kept`) in tests/qt/CMakeLists.txt next to backlog.cap_0173.ac01_export_dialog_keyboard_only (lines 609-611: TIMEOUT 300 and the same PATH, QT_QPA_PLATFORM=offscreen and QT_PLUGIN_PATH environment); the two sources under tests/gui are picked up by the glob at line 565, which also registers them under their file names

## Phase 2: Foundational

None (the two stories touch disjoint files).

## Phase 3: User Story 1 - Solo at hand on a laptop screen (P1)

**Goal**: every Tracks dock row shows a usable Solo control at 1280x720 and 1920x1080.
**Independent test**: backlog.r8_159.ac01.

- [x] T002 [US1] Write tests/gui/test_track_solo_compact.cpp: studio window offscreen, default layout, a 13-track song; at 1280x720 and at 1920x1080, Tracks dock horizontal scroll at 0, for each row the Solo cell widget (TrackPanel::Solo) lies wholly inside the scroll area's viewport and is enabled; a pointer toggle and a keyboard toggle (row focus, Tab to the check box, Space) each solo the track and raise the revision by one; a failure names the row and the size
- [x] T003 (not run; decision 494: outside the risk areas a test or a reader's judgement is enough; closeout/reads-g43-six.md) [US1] Planted fault "solo-cut" as a patch file on src/gui/editors.cpp (the Track column 600 px wider): backlog.r8_159.ac01 must fail and name the row
- [x] T004 [US1] Run the test on the current build (shared round). If it fails, change only TrackPanel in src/gui/editors.cpp: Track column Interactive with a width cap and eliding, Mute, Solo and Lock ResizeToContents, no column removed or reordered, full name kept in the tooltip and the spoken description (MG-529); if it passes, record "test addition only" in the converge table

## Phase 4: User Story 2 - A drag is not lost to someone else's change (P1)

**Goal**: a held drag survives a change outside its scope and ends on any other change.
**Independent test**: backlog.r8_159.ac02.

- [x] T005 [US2] Write tests/gui/test_layered_roll_drag_kept.cpp: studio window offscreen; press and move a note of track A in focus mode, change a note of track B through StudioDocument::apply, check the drag is still pressed with its preview, release, check A's note moved and one undo restores it; from fresh presses, six ending cases (a note of A changed, A locked, another active track, multi-track mode, tempo map changed, bars isolated) each end the drag with the pre-press selection and an unchanged song; plus mute and rename of A keep the drag, a multi-track drag over A and C kept through a change of B and ended by a change of C, and an undo of B's change during the drag keeps it
- [x] T006 (not run; decision 494: outside the risk areas a test or a reader's judgement is enough; closeout/reads-g43-six.md) [US2] Planted fault "drag-always-ends" as a patch file on src/gui/pianoroll_edit.cpp (every change ends the drag): the kept case of backlog.r8_159.ac02 must fail
- [x] T007 [US2] In src/gui/pianoroll_raster.h/.cpp give `setScene` and `setEditScope` a `keepGesture` flag (default false); with it, `setScene` skips `cancelGesture`, keeps snap, shown rows and the preview, and `setEditScope` with an equal `token()` leaves the gesture alone; every existing caller is unchanged
- [x] T008 [US2] In src/gui/pianoroll_edit.h/.cpp `LayeredRollEditor::refresh`: keep the in-scope tracks (id, notes, locked), the scope token, the time map and the isolated bars of the song last shown; after `refuseGestureForTrackChange` (MG-2161, unchanged), compute keepDrag = a note is pressed && same token && same time map && same isolated bars && every in-scope track's items (compared in the scenes before and now, no copy of the song) and lock equal; pass it to `setScene`, `setLayerModel` (which ends the drag when the folded drum rows changed) and `setEditScope`, and skip `setDrawTrack`

## Phase 5: Polish

- [x] T011 [US2] Say in the piano-roll part of docs/guides/professional.md which song changes keep a held drag and which end it

- [x] T009 [P] Comments at the changed lines name MG-2432 and the rule (src/gui/pianoroll_raster.cpp at the old "MG-421: a song change ends a drag" line, src/gui/pianoroll_edit.cpp at refresh)
- [x] T010 (both tests Passed in C:/GIT/MidiGenesis-tmp/closeout/small-rest-t3.log and small-rest-t7.log; the two planted faults not run, decision 494; closeout/reads-g43-six.md) After the shared build: run the CTest regex through the test token, read both outputs against US1 and US2 and the two planted faults, and write the converge table (FR/SC/AC to file:line and assertion)

## Dependencies

T001 → (T002 → T003 → T004) and (T005 → T006 → T007 → T008), the two chains independent → T009 → T010.

## Implementation strategy

Tests first in each chain. AC-1 may end as a test only (T004). AC-2 can be built and recorded apart from AC-1.
