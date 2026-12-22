# Implementation Plan: Portable archives over 4 GiB (MG-3850)

**Branch**: `feat/g-splits-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One shared limit constant (64 GiB) becomes the default of the container writer's cap, the container reader's archive
limit and the import's archive and total limits. The reader gains one consistency rule: a ZIP64 extra field must hold
exactly the values whose 32-bit fields carry the marker, which catches a planted truncated 32-bit field. The container
check's large mode is updated, a planted-field case is added to its every-run mode, and a new Qt test exports and imports
a real song workspace past 4 GiB with a free-space guard and full clean-up.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new (in-house ZIP64 container of MG-1616 slice 1)
**Storage**: portable archive files; the song's SQLite database (Qt SQL in the Qt test only)
**Testing**: `core.archive_container_zip64` (planted 32-bit fields, every run), `core.archive_container_zip64_large`
(full), new `test_workspace_archive_large` (full, serial, 3600 s), existing `test_workspace_archive`,
`test_workspace_archive_import`, `core.workspace_archive_import`, archive check tests unchanged
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Constraints**: mg_core stays Qt-free; archives under 4 GiB byte-identical; never fill the disk (14 GiB guard)
**Scale/Scope**: one 4.5 GiB real archive in the full set

## Constitution Check

- I Native toolchains: C++ only. PASS
- II Offline deterministic core: no network; the test makes its own data, downloads nothing. PASS
- IV Verified correctness: real round trip with revision hashes, assets SHA-256; planted fields refused. PASS
- V Proportionate verification: the 4.5 GiB test stays in `full`; the planted check is small and runs always. PASS
- VI Honest claims: 64 GiB is a ceiling, only ~4.5 GiB is tested for real (stated in the spec). PASS
- VII Privacy: the archive content rules (transcripts, drafts) are unchanged. PASS

## Project Structure

```text
include/midigenesis/workspace/archive_container.h   # kPortableArchiveMaxBytes; defaults of ContainerWriteOptions and ContainerLimits
include/midigenesis/workspace/archive_import.h      # ImportLimits.maxArchiveBytes and maxTotalBytes defaults
src/workspace/archive_container.cpp                 # too_large message; ZIP64 extra length rule (central and local)
tests/core_standalone/archive_zip64_check.cpp       # planted 32-bit size and position; large mode with the new defaults
tests/workspace_qt/test_workspace_archive_large.cpp # real export/import past 4 GiB
tests/workspace_saving.cmake                        # register the Qt test (full, RUN_SERIAL, TIMEOUT 3600)
```

## Complexity Tracking

None.
