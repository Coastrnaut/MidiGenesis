# Implementation Plan: MG-1564 Initial-axis drag, keyboard reach in dense chords, open a finding in the roll

**Branch**: `spec/mg-1564-roll-interact-2` (spec ahead) | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

Three roll changes: a first-direction axis lock for move drags, a note-cursor order that includes locked notes as read-only stops, and a finding open that activates the track, scrolls and selects. AC-1/AC-2 are cited from backlog.cap_0192.ac03.

## Technical Context

**Language/Version**: C++20; Qt-free roll logic in src/pianoroll (mg_core side, no Qt), Qt widget in src/gui
**Primary Dependencies**:
- AC-3: `RollGesture` move drag (src/pianoroll/gesture.cpp:230-246, MG-421 `constrain_` re-evaluated per move; include/midigenesis/pianoroll/gesture.h:89-91, `Axis` at :51).
- AC-4: `selectable` (src/pianoroll/select.cpp:15-17: excludes `n.locked`), `scopeOrder` (select.cpp:83-94), `stepCursor` (select.h:31-39; gesture.cpp:420-426 sets the selection to the cursor note, Shift adds).
- AC-5: `LayeredRollWidget::selectFinding` (src/gui/pianoroll_raster.cpp:1822-1857), `switchActiveTrack` path (pianoroll_raster.h:268-270), the view's fit/scroll (`fitSelection`, pianoroll_raster.cpp:1512).
**Testing**: Qt-free checks in tests/core_standalone/ for the gesture and the order (registered in tests/pianoroll or tests/core_standalone CMake next to pianoroll_selection_check), and `mg_studio_tests` programs for the user's way: tests/gui/test_mg1564_axis_drag.cpp, test_mg1564_dense_keyboard.cpp, test_mg1564_open_finding.cpp (globbed, tests/qt/CMakeLists.txt:565; registered beside :985 with offscreen and TIMEOUT 300).
**Constraints**: mg_core stays Qt-free; no song change from navigation; planted faults are patch files outside the repository.
**Scale/Scope**: about 4 h; split proposed: part A = AC-3, part B = AC-4 + AC-5.

## Design

1. AC-3: `RollGesture::setFirstAxisLock(bool)`; when on, the move drag fixes `lockedAxis_` the first time |dx| or |dy| reaches 6 px (ties: time) and keeps it until release; `constrain_` is then ignored for moves. The widget gets a roll option "Keep the first drag direction" in its More menu (src/gui/roll_resize_bar.cpp), off at each start.
2. AC-4: new `cursorOrder(scene, scope, rows)` in select.cpp: as `scopeOrder` but keeps locked notes (still drops hidden pitches and tracks outside the scope). `stepCursor` uses it. When the cursor lands on a locked note, the selection becomes empty (not the locked note), the status and accessible text read "<note> (locked, read only)", and edit keys meet the existing refusals (`pianoroll.empty_selection`, or `pianoroll.note_locked` / `pianoroll.track_locked` for cursor-addressed keys). Shift-extension and Ctrl+Space keep using `selectable`, so a locked note is never selected. The note menu (`openNoteMenu`) makes the cursor's note the selection; on a locked stop it is refused with `pianoroll.note_locked`.
3. AC-5: `selectFinding` first makes the first note's track active (if visible and editable, else the existing refusal, which names the track), then resolves the pair in the new scope; a second note outside it is left out and named in the status line; then it scrolls, without changing the zoom, so that the finding's bar is in view and its note is above the list, and keeps the cursor on the first note. When the bar or both notes do not fit, the first note is in view (pianoroll_raster.cpp:1905-1921).
4. FR-006: More, "List voice-leading findings", runs `theory::checkVoiceLeading` over the visible single-line tracks and fills the MG-1565 list with the findings that name two notes.

## Constitution Check

- Qt-free core: AC-3 and AC-4 logic in src/pianoroll; only the option menu and status texts in src/gui. PASS
- No song change from navigation or opening a finding. PASS
- Planted faults outside the repository. PASS

## Project Structure

```text
include/midigenesis/pianoroll/gesture.h, src/pianoroll/gesture.cpp   (AC-3, AC-4)
include/midigenesis/pianoroll/select.h, src/pianoroll/select.cpp     (AC-4)
src/gui/roll_resize_bar.cpp                                          (the two menu entries)
src/gui/pianoroll_raster.cpp, src/gui/pianoroll_raster.h             (AC-3 option, AC-4 text, AC-5)
tests/core_standalone/pianoroll_mg1564_check.cpp, tests/gui/test_mg1564_*.cpp, CMake registrations
```
