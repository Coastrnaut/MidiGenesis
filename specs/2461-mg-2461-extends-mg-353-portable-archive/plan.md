# Implementation Plan: MG-2461 Extends MG-353 Portable archive

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`exportArchive` (src/workspace/archive.cpp) adds two entries to every new archive, listed in the mg.archive/1 manifest
like every entry: `description/archive.json` (schema `mg.archive.description/1`: entry roles and formats, open-formats
list, writer and versions, database schema version, tables and columns with one-line meanings) and
`description/README.txt` (plain reading guide). The entry allow list in `inspectArchive` (archive.cpp ~250-256) accepts
the two names. A new Qt-free `archiveRenderPresence` (archive_renders.h) compares the archived branch heads with the
render entries and index; the archive-open report gains a render section printed by `midigenesis_ws restore`
(src/cli_ws/ws_cli.cpp:776) after today's three lines. Older archives: no description entries -> "no description"; the
snapshot, its manifest and renders keep their bytes.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (workspace); tests also mg_workspace_qt (SQLite) ·
**Storage**: archive container (stored-only ZIP-compatible) · **Testing**: core check
`tests/core_standalone/archive_description_check.cpp` (description builder, render presence from a fake inspection) and
Qt test `tests/workspace_qt/test_archive_description.cpp` (real SQLite export/import) · **Target Platform**: Windows,
Linux, macOS · **Project Type**: library + CLI · **Performance Goals**: description < 64 KiB; no extra pass over
note data · **Constraints**: Qt-free core, offline, MG-354 refusals unchanged · **Scale/Scope**: ~3 h (split in spec)

## Constitution Check

- II/VII: offline; description holds no paths, keys or transcripts (names, formats, versions only). PASS
- IV: renders unchanged. V: planted cases per test. Studio 2.0 "portable archive" rule kept and extended. PASS
- New schema literal `mg.archive.description/1` -> interface index regenerated (governance.interface_index). PASS
Post-design: PASS.

## Project Structure

```text
include/midigenesis/workspace/archive.h            # kArchiveDescriptionEntry, kArchiveReadmeEntry, kArchiveDescriptionSchema
src/workspace/archive.cpp                          # write both entries in exportArchive; accept them in inspectArchive
include/midigenesis/workspace/archive_description.h  # new: buildArchiveDescription(...), archiveReadmeText(...)
src/workspace/archive_description.cpp              # new: entry roles, formats, open-formats list, table meanings
include/midigenesis/workspace/store.h               # WorkspaceStore::schemaCatalogue() (default not supported)
src/workspace_qt/sqlite_store.cpp                  # SQLite implementation of the catalogue
include/midigenesis/workspace/archive_renders.h    # RenderPresence, archiveRenderPresence(...)
src/workspace/archive_renders.cpp
src/cli_ws/ws_cli.cpp                              # print the render section and "no description" line
src/CMakeLists.txt (mg_core sources)               # add archive_description.cpp
tests/core_standalone/archive_description_check.cpp  # new
tests/workspace_qt/test_archive_description.cpp    # new: ac01, ac02, ac03 slots
tests/workspace_saving.cmake                       # registers the tests
```

## Test plan

- Feature regex: `^backlog\.r8_188\.ac0[1-3]$|^core\.archive_description_standalone$`
- Regression: `test_workspace_archive|^core\.workspace_archive_standalone$|archive_check|r6_archive|^cli\.ws`
- Planted cases: ac01 `no-description` (an archive written without the two entries, as MG-353 passed, fails the role
  check); ac02 `unlisted-format` (a description whose formats list omits SMF fails the open-format check) and
  `notes-mismatch` (a notes JSON altered against its MIDI fails the independent comparison); ac03 `no-render-section`
  (the report without the render section) and an altered description refused on import (MG-354 path).

## Splits

- Studio window slot: showing the render section in the studio's archive-open dialog (src/gui).

## Complexity Tracking

None.
