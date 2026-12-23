# Implementation Plan: MG-2432 Extends MG-311 Wireframes

**Branch**: `spec/mg-2432-wireframes` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

AC-1 adds a studio test that every Tracks dock row shows a usable Solo control at 1280x720 and 1920x1080, and changes the Tracks dock layout only if that test fails on the current build. AC-2 lets the piano roll keep a held drag through a song change that leaves the edit scope, the notes and locks of the tracks in scope and the tempo and metre map unchanged; every other change still ends it (MG-421).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI layer only; mg_core unchanged)
**Primary Dependencies**:
- AC-1: `TrackPanel` (src/gui/editors.cpp:340-420; columns enum src/gui/editors.h:141), the dock helper in src/gui/mainwindow.cpp:447-480 (`PanelScrollArea`), the shell's left docks (src/gui/studio_shell.cpp:965-968: the Track manager is split under the Tracks dock).
- AC-2: `LayeredRollEditor::refresh` (src/gui/pianoroll_edit.cpp:339-372), `LayeredRollWidget::setScene` (src/gui/pianoroll_raster.cpp:318-330, `cancelGesture` at 322), `LayeredRollWidget::setEditScope` (pianoroll_raster.cpp:844-860, `cancelGesture` at 845), `cancelGesture` (1441-1449), `mouseReleaseEvent` (1451-1459: release is applied against the scene shown then), `refuseGestureForTrackChange` (1024-1040, MG-2161), `EditScope::token` (src/pianoroll/edit.cpp:27-31).
**Testing**: two new studio test programs under tests/gui (globbed onto `mg_studio_tests` by tests/qt/CMakeLists.txt:565), registered again as backlog.r8_159.ac01 and backlog.r8_159.ac02 (pattern of backlog.cap_0173.ac01_export_dialog_keyboard_only, lines 609-611), offscreen (QT_QPA_PLATFORM=offscreen), each with a planted copy selected by an environment variable of the test only.
**Constraints**: no change to MG-421's rule for any change outside FR-003; no change to MG-2161; the TrackPanel column ids stay (tests and accessibility names use them); Qt-free core untouched.
**Scale/Scope**: about 3 h; AC-1 and AC-2 touch disjoint files and can be built apart.

## Design

### AC-1 (test first)

1. Test `test_track_solo_compact` (new tests/gui/test_track_solo_compact.cpp): start the studio window offscreen, resize to 1280x720 and then 1920x1080 with the default layout, load a 13-track song, show the Tracks dock with horizontal scroll at 0. For each row: the Solo cell widget's rectangle mapped to the dock's scroll-area viewport lies wholly inside it; the widget is enabled; a pointer press toggles the track's solo and the song revision rises by one; the keyboard path (row focus, Tab to the cell's check box, Space) does the same. A failure names the row number and the size.
2. If the test fails on the current build, the fix stays inside `TrackPanel`: the Track column gets `QHeaderView::Interactive` with a width cap and eliding, the Mute, Solo and Lock columns `ResizeToContents`; no column is removed or reordered. The full track name stays in the tooltip and the spoken description (MG-529).
3. Planted copy (`MG_TEST_PLANT=solo-cut`, read by the test only): the test moves the Solo column to the last visual position with `QHeaderView::moveSection` and widens the Track column by the dock width, so the Solo control is outside the viewport; the test must report the row.

### AC-2

4. `LayeredRollEditor::refresh` computes `keepDrag` before it hands over the scene: the view reports a held gesture, the new scope's `token()` equals the shown one, the time map compares equal, and for every track in the scope the new song's notes and `locked` equal those the shown scene was built from (the exact track comparison `Scene::rebuild` already does; the editor keeps the in-scope tracks of the song it last showed).
5. `LayeredRollWidget::setScene` and `setEditScope` take a `keepGesture` flag (default false). With it, `setScene` skips `cancelGesture`, keeps the gesture's snap and shown rows, and keeps the preview; `setEditScope` with an equal token leaves the gesture alone. Every other caller keeps today's behaviour.
6. `refuseGestureForTrackChange` (MG-2161) still runs first; a changed active track never reaches the kept path.
7. Release is unchanged: it is applied against the scene shown at release, which holds the same in-scope notes, through the editor's one validated edit (one undo step).
8. Test `test_layered_roll_drag_kept` (new tests/gui/test_layered_roll_drag_kept.cpp), through the studio window offscreen: press on a note of track A, move, then change a note of track B through the document (`StudioDocument::apply`), check the drag is held (preview present, pressed state), release, check track A's note moved and one undo restores it. Ending cases, each from a fresh press: change a note of A; lock A; switch the active track; switch to multi-track mode; change the tempo map. Each must end the drag with the pre-press selection and an unchanged song. Planted copy (`MG_TEST_PLANT=drag-always-ends`): the test calls the editor's test-only setter `setKeepDragForTest(false)`, which makes `refresh` pass `keepGesture` false as before this feature, and the kept case must fail. Also covered: a multi-track drag (kept through a change of a track outside the scope, ended by a change inside it) and an undo during the drag.

## Constitution Check

- I/II: GUI layer only; mg_core and its Qt-free rule untouched; offline. PASS
- III (workspace): edits still go through one validated document edit; no second mutable score. PASS
- V: each AC has a test on the user's way and a planted copy that fails it. PASS

## Project Structure

```text
src/gui/editors.cpp                      (only if the AC-1 test fails on the current build)
src/gui/pianoroll_edit.cpp, src/gui/pianoroll_edit.h
src/gui/pianoroll_raster.cpp, src/gui/pianoroll_raster.h
tests/gui/test_track_solo_compact.cpp    (new)
tests/gui/test_layered_roll_drag_kept.cpp (new)
tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
