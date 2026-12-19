# Implementation Plan: Album loop panel (MG-1596)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module `composer/album_loop_view` holds (1) `albumRunRecords(song, sessions, log, n)`: the album session's
records of album run n (branch `auto-album/run-n`); (2) `albumLoopView(records)`: the shared view JSON; (3)
`runAlbumOnStore(store, ids, options)`: builds the services on one store and runs the loop (used by the studio's worker
thread). The CLI adds `studio auto album-status`. The studio adds `AlbumLoopPanel` (src/gui/album_loop_panel.*): brief
path, Run, a worker thread with its own store connection (`StudioDocument::workerStoreFactory`), a 250 ms timer that
reads the records through the screen's connection and refreshes the curve list, decision log and fault counts.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (Qt-free view), Qt 6 Widgets (panel) | **Storage**:
workspace store (existing decision log) | **Testing**: offscreen `test_album_loop_panel` registered as
`backlog.cap_0218.ac03_album_loop_panel_live` | **Target Platform**: Windows x64 | **Constraints**: offline only, draft
branches only, mg_core without Qt | **Scale/Scope**: 1 core module, 1 CLI command, 1 panel, 1 test

## Constitution Check

- Qt-free core: the view and runner live in mg_core without Qt. PASS.
- Offline default: offline provider only; nothing sent. PASS.
- Single durable workspace: the loop writes through the workspace services on draft branches; main unchanged. PASS.
- No invented progress: the panel draws only stored records. PASS.

## Project Structure

```text
include/midigenesis/composer/album_loop_view.h, src/composer/album_loop_view.cpp
src/cli/studio/studio_auto.cpp                (auto album-status)
src/gui/album_loop_panel.{h,cpp}
tests/gui/test_album_loop_panel.cpp, tests/composer.cmake
```

## Complexity Tracking

A worker thread with its own store connection is needed so the screen stays responsive and reads committed records.

## Test-only settings

`AlbumLoopPanel::setRefreshIntervalMs(int)` exists only for the offscreen test: the product never calls it, so the
panel refreshes every 250 ms as FR-003 states. The test sets 0 so that a short offline run (well under a second) is
still seen refreshing while it runs (SC-002). Worker exceptions are caught and reported in the status, so a failed
run never ends the studio.
