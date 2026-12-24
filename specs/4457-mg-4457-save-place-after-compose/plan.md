# Implementation Plan: Save after Compose never writes over the old song's file

**Branch**: `fix/mg-4457-4458-save-place` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4457-mg-4457-save-place-after-compose/spec.md`

## Summary

The document forgets the project file in the one function that every way to another song passes, so Compose is covered like an import. Undo and Redo
forget it too when they reach another song. A composer session from a brief drops it at its first approval.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (studio only)

**Storage**: `.mgproj` files; no format change

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen), new slots in `tests/gui/test_save_keeps_the_song.cpp` and `tests/gui/test_composer_session.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none new

**Constraints**: `mg_core` untouched and Qt-free; no request to a provider; no new question

**Scale/Scope**: 4 files in `src/gui`, 2 test files, 1 guide page

## Constitution Check

- I, II: no new tool, no network, no change to the core. Pass.
- III: no provider call; jobs and sessions in the tests are offline. Pass.
- IV: no music is changed; tests compare whole files. Pass.
- V: tests go the person's way (menu, close, question, file window); a planted fault shows that they can fail. Pass.
- VI, VII: no new claim, no record changed. Pass.
- Studio 2.0: a song folder has no project file; nothing changes there. Pass.

After the design: no change, no violation.

## Design

- `StudioDocument::loadSong` (src/gui/document.cpp), outside a song folder: `path_.clear()` before the new song is taken, so no view shows the old file
  with the new song. Compose, "Use the composed song", imports, library bundles and File > New all pass here (`MainWindow::replaceSong`).
- `StudioDocument::stepClassic` (Undo and Redo without a folder): `path_.clear()` when the step belongs to another song (it knows this since MG-1562).
- The four `detachPath()` calls behind `replaceSong` in src/gui/mainwindow.cpp go; the document does it now.
- `ComposerSessionService` (src/gui/composer_session.{h,cpp}): a flag set by `startFromBrief`; after the first approval that the song took, `detachPath()`,
  and the flag ends. Later approvals of the session edit the song shown and keep its file.
- FR-004 needs no code: the file window is opened without a name (`askSavePath`).

## Project Structure

### Documentation (this feature)

```text
specs/4457-mg-4457-save-place-after-compose/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/file-of-the-song-shown.md
└── checklists/requirements.md, checklists/no-lost-file.md
```

### Source Code (repository root)

```text
src/gui/document.{h,cpp}
src/gui/mainwindow.cpp
src/gui/composer_session.{h,cpp}
tests/gui/test_save_keeps_the_song.cpp
tests/gui/test_composer_session.cpp
tests/qt/CMakeLists.txt
docs/guides/quickstart.md
```

**Structure Decision**: the rule sits in the document, because the document owns the path and knows which song a step belongs to.

## Complexity Tracking

None.
