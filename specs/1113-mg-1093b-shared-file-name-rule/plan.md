# Implementation Plan: One shared file-name rule for export and import (MG-1093b)

**Branch**: `round8/mg-1079b-followups` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1113-mg-1093b-shared-file-name-rule/spec.md`

## Summary

A small Qt-free name module in the core library (`include/midigenesis/core/file_names.h`, `src/core/file_names.cpp`)
holds the device-name rule of FR-001 and a whole-character UTF-8 cut. The export name rule (`exporter::safeFileName`,
`src/export/package.cpp`) uses both and also replaces DEL and invalid UTF-8 bytes; the archive import rule
(`deviceName` in `src/workspace/archive_import.cpp`) calls the shared device-name rule. The containment check
(`mg::isInsideDir`, `include/midigenesis/core/paths.h`) walks the target's components below the folder and answers outside
when one is a link whose chain ends at a missing target. MG-1093's reliability path cases turn their FINDING lines for
findings 1-4 into expectations and gain an export-then-import round-trip over every case input.

## Technical Context

**Language/Version**: C++20 (MSVC of record)

**Primary Dependencies**: mg_core only (`std::filesystem`); no Qt, no network

**Storage**: none (names only; the link case uses its own TEMP folder as in MG-1093)

**Testing**: `core.r8_reliability_paths_*` (`tests/reliability/paths/rel_paths.cpp`: device names, Unicode cut, links,
containment), `test_export` (unchanged expectations: SC-005), `core.r8_reliability_paths_round_trip` (new case in the
same program), workspace archive import tests (`ctest -R "archive"`), campaign id tests (`ctest -R "campaign"`)

**Target Platform**: Windows x64 (record), Linux, macOS (dev); links need no admin rights (Not Run when refused)

**Project Type**: core library

**Performance Goals**: names are at most a few hundred bytes; containment walks at most the target's component count
plus a 40-hop link bound

**Constraints**: names outside the changed forms are exported byte for byte as before (FR-009); Qt-free core

**Scale/Scope**: about 2.5 h

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| I Platforms | Windows outputs unchanged except the listed name forms; no new `_WIN32` blocks | PASS |
| II Offline core | mg_core only, no Qt, no network | PASS |
| V Test-first | MG-1093 findings become failing expectations first, then the rule changes | PASS |
| VI Honest claims | every behaviour change listed as user-visible in the spec | PASS |
| VII Privacy/safety | writes through a dangling link refused earlier; nothing outside test TEMP touched | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/core/file_names.h     (new: isReservedDeviceName, cutUtf8)
src/core/file_names.cpp                   (new)
src/export/package.cpp                    (safeFileName uses the shared rule)
src/workspace/archive_import.cpp          (deviceName delegates to the shared rule; header comment lists the forms)
include/midigenesis/core/paths.h          (isInsideDir: dangling link component -> outside)
tests/reliability/paths/rel_paths.cpp     (findings 1-4 as expectations; round_trip case)
tests/reliability/CMakeLists.txt          (paths_round_trip case name)
specs/1113-mg-1093b-shared-file-name-rule/evidence/targeted-tests.md
```

**Structure Decision**: the shared rule lives in `core` so both `export` and `workspace` (both mg_core modules) use it
without a new module edge between them.

## Complexity Tracking

No constitution violations.
