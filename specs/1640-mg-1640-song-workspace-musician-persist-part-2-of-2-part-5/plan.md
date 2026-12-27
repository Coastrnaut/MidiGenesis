# Implementation Plan: Revert an older edit and keep later non-overlapping edits

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free call `ws::revertVersion(DocumentBridge&, baseToken, versionId, caller)` reads the version and its single
parent (`WorkspaceService::snapshotAt`, `service.h:277`; `RevisionRecord::parents`, `store.h:72`), checks that the
version is on the branch's line (`history`/`historyFrom`, `service.h:308-311`), refuses unsupported song parts, then
merges the old change back out of the current head with the MG-1576 three-way merge `roll::scopedUndo(parent,
version, head, scope = every track in both, whole tracks)` (`include/midigenesis/pianoroll/scoped_undo.h`), and stores
the result through `DocumentBridge::edit(song, "Revert version N")` (`document_bridge.h:47`): one manual-edit version
by the person, base token and lock (including region lock) checks done by the service commit. The studio's history
command is the GUI split MG-1640-gui (studio window slot), which also lifts the "not available for a shared workspace
song yet" refusal at `src/gui/document.cpp:483`.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; workspace service and DocumentBridge, MG-1576 scoped undo (both in mg_core)
**Storage**: none new (one ordinary version)
**Testing**: Qt-free `tests/core_standalone/version_revert_check.cpp` (mg_core_tests, MemoryWorkspaceStore),
registered in `tests/workspace/CMakeLists.txt` as `backlog.cap_0229.ac05_revert_older_edit_keeps_later`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + GUI split
**Performance Goals**: one walk of at most the branch history to find the version (paged by 1000)
**Constraints**: mg_core Qt-free; stored versions never edited; no network
**Scale/Scope**: about 150 lines and one test (under 3 h)

## Constitution Check

- Qt-free core: `src/workspace/version_revert.cpp` includes only core, workspace and pianoroll headers. PASS
- Single durable Song Workspace Service, atomic validated commits, stale refusal: the revert is one
  `DocumentBridge::edit` → `WorkspaceService::commit`; the base token is checked first and again by the commit. PASS
- Locks: track and note locks are checked by `scopedUndo` (`pianoroll.track_locked`, `pianoroll.note_locked`, mapped
  to `ws.service.locked`) and region locks by the commit (`orch::lockViolations`). Song kinds: workspace songs only;
  classic songs keep MG-1576. PASS
- Agents propose, the person applies: a non-person caller is refused. PASS
- Stored projects replay unchanged: only a new version is written. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1640-mg-1640-song-workspace-musician-persist-part-2-of-2-part-5/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/version-revert.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/version_revert.h   RevertResult, revertVersion
src/workspace/version_revert.cpp                 implementation (module glob, no CMake edit)
tests/core_standalone/version_revert_check.cpp   the acceptance check
tests/workspace/CMakeLists.txt                   registration
```

**Structure Decision**: the call lives in workspace because it reads versions and commits; the merge is reused from
pianoroll so both song kinds share one overlap rule.

## Complexity Tracking

None.
