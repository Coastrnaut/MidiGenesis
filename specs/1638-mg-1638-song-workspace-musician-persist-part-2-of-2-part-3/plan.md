# Implementation Plan: A broken draft reopens as a draft

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free function `ws::draftReopenReport(service, branch)` reads the branch's latest checkpoint
(`WorkspaceService::latestCheckpoint`, `service.h:318`), parses its draft blob as a `DraftBundle`
(`plan_bridge.h:65`, `DraftBundle::parse`), takes the song-text draft `mgl.source` (the key the studio saves,
`src/gui/mgl_editor.cpp:267`, and restores, `src/gui/mainwindow.cpp:204`), and checks it read-only with
`mgl::parseText` then `mgl::compile` (`parser.h:29`, `compiler.h:191`). It reports the state (none, compiles, broken,
unreadable), the first error and the accepted head (`snapshot(branch)`: revision id and sequence). It never writes.
The acceptance check proves the audible song is the accepted head: `DocumentBridge::attach` after reopen gives a
`score()` equal to the accepted version's, and the history length is unchanged. The studio's sentence and editor label
are the GUI split MG-1638-gui.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; workspace service, checkpoints (MG-343), DraftBundle (MG-328), MGL parser/compiler
**Storage**: none new (reads the existing checkpoint draft)
**Testing**: Qt-free `tests/core_standalone/broken_draft_reopen_check.cpp` (mg_core_tests), registered in
`tests/workspace/CMakeLists.txt` as `backlog.cap_0229.ac03_broken_draft_reopens_as_draft`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + GUI split
**Performance Goals**: one draft compile per reopen (draft size is already capped by the draft limit)
**Constraints**: mg_core Qt-free; read-only; no network; stored records unchanged
**Scale/Scope**: about 100 lines and one test (under 3 h)

## Constitution Check

- Qt-free core: new files in `src/workspace/`. PASS
- Single durable Song Workspace Service: the report reads only through `WorkspaceService`; the song stays the head;
  nothing is committed. PASS
- Stored projects replay unchanged: no field added; a workspace without a checkpoint reports `none`. PASS
- Offline: no provider or network object is taken. PASS
- Locks: not touched (read-only). Song kinds: workspace songs only; a classic `.mgproj` has no checkpoint draft. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1638-mg-1638-song-workspace-musician-persist-part-2-of-2-part-3/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/draft-reopen-report.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/draft_reopen.h     DraftReopenState, DraftReopenReport, draftReopenReport, text
src/workspace/draft_reopen.cpp                   implementation
CMakeLists.txt (mg_core source list)             add src/workspace/draft_reopen.cpp beside src/workspace/plan_bridge.cpp
tests/core_standalone/broken_draft_reopen_check.cpp   the acceptance check (four cases)
tests/workspace/CMakeLists.txt                   registration
```

GUI split MG-1638-gui (studio window slot): `src/gui/document.cpp` `recoverySummary()` adds the report sentence,
`src/gui/mainwindow.cpp:203` marks the editor as holding a draft (state and first error), `tests/gui` check.

**Structure Decision**: the report sits in workspace next to `plan_bridge` (which owns `DraftBundle`), so the GUI only
displays it.

## Complexity Tracking

None.
