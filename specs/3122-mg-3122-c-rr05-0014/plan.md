# Implementation Plan: MG-3122 Previous view returns to bar 12

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test addition on top of MG-2211. New slot `barTwelveThenForty` in tests/gui/test_view_history.cpp, using the file's `song()` (3 tracks of 256 quarter notes = 64 bars of 4/4 at 480 ticks per quarter, 1920 per bar) and the same window setup as `backAndForward` (MainWindow, Professional level, Edit workspace, LayeredRollWidget focused). A local `set(den, rowHeight, bar, scrollY)` changes `roll->unfoldedViewport()` (zoom {1, den}, rowHeight, scrollX = absX((bar - 1) * 1920), scrollY), restores it with `restoreUnfoldedViewport`, and returns `s->captureViewSession()`. Steps: set bar 12 (den 4, rowHeight 12, scrollY 120), wait until `viewResting()` is over (at most 30 s; the first design waited 900 ms), record song JSON, `revisionToken()` and `canUndo()`; set bar 40 (den 16, rowHeight 6, scrollY 0) without rest; press Alt+Left on the roll; compare the captured session's zoomNum, zoomDen, rowHeight, scrollX and scrollY with bar 12's, and the song JSON, revision and canUndo with the recorded ones. A second Alt+Left with nothing earlier than the song's opening view is not asserted (out of scope).

Product path: `StudioShell::stepView` (src/gui/studio_shell.cpp:2347-2373) records the shown place when the rest timer is still running, then restores `ViewPlace` {activeTrack, zoomNum, zoomDen, rowHeight, scrollX, scrollY} (include/midigenesis/shell/view_history.h:17-23; `shownPlace` at studio_shell.cpp:2333). No product change is expected; if a value does not come back, the fix is in `stepView` under this id.

Registration: tests/qt/CMakeLists.txt after line 851, `add_test(NAME backlog.rr05_0014.ac01_view_back_bar12 COMMAND mg_studio_tests test_view_history barTwelveThenForty)` with RESOURCE_LOCK qt-offscreen, TIMEOUT 300 and the offscreen ENVIRONMENT, like backlog.cap_0570. The existing registration runs the whole program, so it also runs the new slot; its name and its own slot are unchanged.

## Edit path and song kinds

None: navigation only, no edit reaches roll::applyEdit, StudioDocument::apply or the workspace service. The view is never stored in a song workspace or a classic .mgproj song (MG-2211 contract). No lock or guard.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets test, offscreen
**Testing**: backlog.rr05_0014.ac01_view_back_bar12
**Constraints**: no provider; scratch QTemporaryDir only
**Scale/Scope**: about 1 h, no split

## Constitution Check

View state not persisted, song unchanged, offline. PASS. Re-check after design: PASS.

## Project Structure

```text
tests/gui/test_view_history.cpp
tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
