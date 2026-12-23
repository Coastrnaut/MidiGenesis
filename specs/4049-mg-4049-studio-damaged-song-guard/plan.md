# Implementation Plan: Studio damaged-song guard (MG-4049)

**Branch**: `fix/recheck-studio-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`StudioDocument::attachImpl` gets one call, before the writable store is opened: `checkSongFile(dbPath, observer)`, a new
private function of its own. It opens a read-only store on a worker thread, runs the whole-history integrity report
(`integrityProblems()`: integrity check, foreign keys, every blob re-hashed, record checks) and waits while the window keeps
processing events (the open observer is called with the Database phase; without an observer `processEvents`). A problem, or a
check that cannot run, sets `damage_` and turns the open into the existing read-only open (`forceReadOnly`, the lock released),
which stores nothing. In that read-only open a head that does not read (damaged newest version) is replaced by the newest
version that reads intact, through a new Qt-free `DocumentBridge::attachNewestIntact` (read-only services only). `commitEdit`
refuses at once with `ws.health.corrupt` and the damage text, through a new function `damageRefusal()`. The window names the
damage once: `MainWindow::announceSongDamage()` (a function of its own) sets the status bar and posts one notice after the open.

## Technical Context

**Language/Version**: C++20; src/gui (Qt Widgets) and src/workspace (Qt-free core)
**Testing**: tests/gui/test_mg4049_damaged_song_guard.cpp (mg_studio_tests, offscreen): the test makes a song folder with three
versions, flips one byte of an older version's stored music (as tests/workspace_qt/test_fault_corruption.cpp:466-480), opens it
through `MainWindow::Options::workspaceDir`, reads the status bar and the notice center, tries an edit (`StudioDocument::apply`),
closes the window and compares the database file's bytes
**Constraints**: another agent edits src/gui/document.cpp (locks) and the mainwindow parts (MG-3940..3946): the change is in new
functions plus one call line each; no MGL, provider or network involvement

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| Qt-free core | `attachNewestIntact` in src/workspace uses only service calls | PASS |
| Durable workspace, refuse unsafe writes | damaged song read-only, edits refused with a reason | PASS |
| No silent outcomes | damage named in status bar and a notice | PASS |

## Files

- src/gui/document.h/.cpp: `checkSongFile`, `damageRefusal`, `songDamage()` accessor, `damage_` member, one call in attachImpl,
  one line in commitEdit, the read-only head fallback (one line calling `attachNewestIntact`)
- include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp: `attachNewestIntact`
- src/gui/mainwindow.h/.cpp: `announceSongDamage()`, called after the open
- tests/gui/test_mg4049_damaged_song_guard.cpp; tests/qt/CMakeLists.txt (ledger test names)
