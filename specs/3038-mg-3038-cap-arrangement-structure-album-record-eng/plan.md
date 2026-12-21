# Implementation Plan: One album id wherever the album shows up (MG-3038)

**Branch**: `feat/g-reports` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`ws::albumRecord(service)` reads the current album and gives its id (the id of the workspace, the subject of every stored album revision), title,
revision number and tracks with their branches. The branch list, the version view, the album run history, the studio's inspector and the
album loop panel take the id from there. `studio album record` collects what those places show and `ws::checkAlbumPlaces` says whether it is one id.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the inspector and the album panel | **Primary Dependencies**: `AlbumService::head` (MG-629),
`albumLoopView` (MG-1596) | **Storage**: none; no schema change | **Testing**: CTest: Qt-free check program with an offline album run; the inspector
in the studio window | **Target Platform**: Windows x64 first, Linux and macOS build | **Project Type**: library, CLI and studio window |
**Performance Goals**: one album read per command | **Constraints**: outputs without an album byte-identical | **Scale/Scope**: one core file, one command,
three commands and two panels with added fields

## Constitution Check

- I Platforms: plain C++20 with no platform code. PASS.
- II Qt-free core: the rules live in mg_core; no Qt, no network. PASS.
- III/IV Honest evidence: the report says what it measured and what it cannot tell; every criterion has a planted case that must be rejected. PASS.
- Workspace: read-only; one durable song, no schema change, locks and the stale-revision refusal untouched. PASS.
- Offline default: no provider, nothing is sent. PASS.
- Re-check after design: no violation; Complexity Tracking is not needed.

## Project Structure

```text
include/midigenesis/workspace/album_record.h, src/workspace/album_record.cpp   # id, places, check, JSON
src/cli/studio/studio_branch.cpp      # "album" in branch list rows and in revision show
src/cli/studio/studio_auto.cpp        # "album_id" in auto album-status
src/cli/studio/studio_album_record.cpp  # studio album record
src/gui/context_inspector.cpp, src/gui/album_loop_panel.cpp   # text rows
tests/cli/studio/reports/album_record_check.cpp, tests/cli/studio/reports/reports.cmake, tests/gui/test_context_inspector.cpp   # tests
```

**Structure Decision**: a new file, so that album_store and the album check stay as they are.
