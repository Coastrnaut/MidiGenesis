# Implementation Plan: Portable archives past 4 GiB (MG-1616, AC-2 first slice)

**Branch**: `feat/g-workspace` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Teach the stored-only ZIP container (src/workspace/archive_container.cpp, MG-353) the ZIP64 records: the writer emits
them only when an entry's size or position, or the directory's position or size, reaches the threshold (default
0xFFFFFFFF, lowered only by a test parameter), so smaller archives keep their bytes; the reader resolves them and refuses
inconsistent ones as `ws.archive.format`. The import limits (archive_import.cpp) do not change.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free)
**Primary Dependencies**: none new
**Storage**: archive files (`.mgarchive`); no workspace schema change, no migration
**Testing**: `core.archive_container_zip64` (planted threshold, Qt-free, mg_core_tests); `core.archive_container_zip64_large`
(real 4.2 GiB archive, `full` scope, skips under 8 GiB free)
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Constraints**: byte identity under the threshold; streaming writes (1 MiB chunks) as today
**Scale/Scope**: 2 source files, 1 test program, 2 test names, 1 gate-scope row

## Constitution Check

- II Qt-free core: the container stays in mg_core. PASS
- Privacy/offline: no network, no new data in archives. PASS
- Preserve formats: archives under the threshold are byte-identical; old archives read as before. PASS

## Project Structure

```text
include/midigenesis/workspace/archive_container.h   ContainerWriteOptions{maxBytes, zip64Threshold}; writeContainer overload; comment
src/workspace/archive_container.cpp                 ZIP64 writer and reader
tests/core_standalone/archive_zip64_check.cpp      planted + large modes
tests/workspace_saving.cmake                         two tests
tests/gate_scope.cmake                               core.archive_container_zip64_large in MG_GATE_FULL_TESTS
```

## Complexity Tracking

None.
