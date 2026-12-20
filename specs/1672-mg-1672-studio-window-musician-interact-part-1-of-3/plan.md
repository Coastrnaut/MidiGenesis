# Implementation Plan: New song asks before replacing unsaved changes

**Branch**: `feat/g-studio-window` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`MainWindow::newSongCommand` (File > New) gains, in its own block before the existing empty-song step, a question for a
dirty song that is not in a song workspace. The answer comes from a replaceable decider,
`MainWindow::setNewSongDecider(std::function<int()>)` (0 Save, 1 Discard, 2 Cancel), the same answer scheme as the close
decider. The default decider shows a message box `newSongUnsavedBox` ("The song has unsaved changes.") with Save
(default), Discard and Cancel (Escape). Save runs `saveCommand()` and continues only when it returns true. Workspace
mode keeps its own question unchanged.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Primary Dependencies**: `src/gui/mainwindow.*` (StudioDocument dirty state, saveCommand)
**Storage**: the project file written by the normal save
**Testing**: new `tests/gui/test_new_song_unsaved.cpp` (picked up by the tests/gui glob into mg_studio_tests);
`backlog.cap_0240.ac01_new_song_asks_to_save` = `mg_studio_tests test_new_song_unsaved newSongAsksToSave`
(QT_QPA_PLATFORM=offscreen, timeout 300)
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Constraints**: additive, separate block in mainwindow.* (sibling branch feat/w1-export-owner also edits it);
no change to the workspace path.

## Constitution Check

- Studio 2.0 durable composition: no musical work is lost without the musician's answer; no new storage. Pass.
- Qt-free core: no core change. Pass.
- Proportionate verification: one offscreen test of the three answers plus the clean case. Pass.

## Project Structure

```text
src/gui/mainwindow.h/.cpp            # setNewSongDecider, the question block in newSongCommand
tests/gui/test_new_song_unsaved.cpp  # newSongAsksToSave
tests/qt/CMakeLists.txt              # registers the acceptance test
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
