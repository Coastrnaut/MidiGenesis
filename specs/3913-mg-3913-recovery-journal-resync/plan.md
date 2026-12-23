# Implementation Plan: Recovery journal resync and failed autosave notice (MG-3913)

**Branch**: `feat/recovery-and-rerun-confirm` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`RecoveryJournal::recoverLatest` scans forward and, at a record that does not verify, looks for the next "MGJ1 " text
instead of stopping; the newest verified record wins. `append` is unchanged. The main window's classic autosave timer
calls a new `MainWindow::runAutosave()` that reports a failed autosave once per streak in the status bar and keeps an
autosave status label.

## Technical Context

**Language**: C++20 | **Dependencies**: mg_core (Qt-free, journal) and Qt Widgets (main window) | **Storage**: the
classic journal file, format unchanged | **Testing**: `tests/unit/test_project.cpp` (journal cases), new GUI test
`tests/gui/test_autosave_failure_notice.cpp` (offscreen, timeout 300) | **Constraints**: mg_core stays Qt-free; journal
bytes unchanged; linear scan

## Constitution Check

I native C++/CMake: PASS. II local-first: no network. IV/V honest verification: planted damage and an unwritable path only.
VII no data lost: the change only widens what is recovered; nothing is deleted. Re-check after design: PASS.

## Design

1. `src/core/project.cpp` `recoverLatest`: loop over candidate positions. At `pos`, parse the header line; if the
   magic is "MGJ1", the length fits and the body hash verifies, keep it and move past body and its line break; otherwise
   search `s.find("MGJ1 ", pos + 1)` and continue there. Prefilter before hashing: the byte after the body must be '\n'
   (or the body must end the file). Each failed candidate advances by at least one byte past its header start; the scan
   is linear except for hashing, which runs only for candidates that end on a line break.
2. `src/gui/mainwindow.cpp/.h`: `runAutosave()` (public, used by the timer and tests): when dirty, call `doc_->autosave()`;
   on failure, if not already in a failure streak, `statusBar()->showMessage(...)` once; set the label text; on success,
   clear the label and end the streak. Label object name `autosaveStatusLabel`.
3. Tests: journal cases (five damage kinds, undamaged bytes golden-equal to a reference built by hand, all damaged);
   GUI test with the journal path pointing at a folder (unwritable as a file), then at a writable file.

## Project Structure

```text
src/core/project.cpp  src/gui/mainwindow.cpp  src/gui/mainwindow.h
tests/unit/test_project.cpp  tests/gui/test_autosave_failure_notice.cpp  tests/workspace_saving.cmake (timeout)
```

## Complexity Tracking

None.
