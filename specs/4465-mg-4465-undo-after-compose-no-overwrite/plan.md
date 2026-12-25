# Implementation Plan: Undo back from a composer session's song never saves into the new song's file (MG-4465)

**Branch**: `spec/t1-parts` (part S) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

`StudioDocument::detachPath()` also remembers the file boundary: the classic undo history's position at that moment. `stepClassic` drops `path_` when
an Undo or Redo step crosses that position (in either direction), and the file never comes back by itself. The composer session is unchanged except that it
calls the new detach (it already calls `detachPath`, `src/gui/composer_session.cpp:826`).

## Code places (from the spec's gap)

The composer session's song is marked by `bringsOwnSong_` (src/gui/composer_session.cpp:654); its first approval calls `doc_->detachPath()` (:826). Save As sets
`path_ = path` (src/gui/document.cpp:831). Undo and Redo go through `stepClassic` (:797-810), which keeps `path_` for the same song. In song-folder mode Save
returns before `path_` is set (:825-827).

## Technical Context

**Language/Version**: C++20, Qt Widgets (src/gui/document.cpp, its header).
**Primary Dependencies**: none new. **Storage**: none (the boundary lives in the window).
**Testing**: `mg_studio_tests test_composer_session` new slots `sessionSongUndoAsksForAPlace` (both modes) and `sessionSongEditsKeepTheFile`, registered as
`backlog.mg_4465.ac01|ac02` beside `backlog.mg_4457.*` (tests/qt/CMakeLists.txt:1026), offscreen, offline engine.
**Constraints**: no question added, no AI request, the session keeps running; song-folder mode unchanged.

## Constitution Check

- Durable work (Round 3 rules: no lost musical output): a Save never writes another song's notes into a file without being asked. PASS.
- Qt-free core: untouched (gui only). PASS.

## Design

1. `UndoHistory` exposes its present position (index of the shown step) and a counter of dropped steps, so a position stays comparable after the byte cap
   (`history_.setByteCap`) drops old steps; a dropped boundary is forgotten (clarification 2).
2. `detachPath()` sets `fileBoundary_ = position()` before clearing `path_`.
3. `stepClassic` (document.cpp:797): compute the new position; if the step went from `>= boundary` to `< boundary` or from `< boundary` to `>= boundary`,
   clear `path_` (and keep it clear). Otherwise as today.
4. `load`, `saveAs` reset nothing about the boundary except File > Open (new history) and File > New, which forget it.
5. Song-folder mode (`ws_`): no change; `path_` is not used there for Save.

## Same place, other ids

MG-4457 (stepClassic other-song branch, loadSong), MG-4349, MG-4434, MG-4303, MG-4459.

## Project Structure

```text
src/gui/document.cpp, src/gui/document.h (or its include/ header)   boundary and crossing check
src/gui/undo_history.* (wherever UndoHistory lives)                 position and dropped-step counter
tests/gui/test_composer_session.cpp, tests/qt/CMakeLists.txt        the two slots and backlog.mg_4465.*
docs/guides/quickstart.md                                           "Compose and the file of your song" (:164, :517) gains the sentence of FR-008
```

## Complexity Tracking

None.
