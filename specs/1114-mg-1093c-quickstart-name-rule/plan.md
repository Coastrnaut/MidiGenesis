# Implementation Plan: Quick-start folder names follow the shared device-name rule (MG-1093c)

**Branch**: `round8/r8-small-fixes` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1114-mg-1093c-quickstart-name-rule/spec.md`

## Summary

`src/composer/quickstart.cpp` (MG-448) drops its private `reservedDeviceName` list and calls the shared rule
`mg::isReservedDeviceName` of MG-1093b (`include/midigenesis/core/file_names.h`, `src/core/file_names.cpp`, both in
mg_core like the composer module) at its three call sites: the folder proposal (`proposeFolderName`), the folder-name
check and the parent-component check in `checkLocation`. No message, code, length rule or other behaviour changes. The
quick-start check program gains the newly covered forms (spec User-visible changes table).

## Technical Context

**Language/Version**: C++20 (MSVC of record)

**Primary Dependencies**: mg_core only; no Qt, no network

**Storage**: none

**Testing**: `core.composer_quickstart` (`tests/core_standalone/composer_quickstart_check.cpp`), plus the MG-1093b
rule's own tests `core.r8_reliability_paths_*` as a regression check, and `^(governance|docs)\.`

**Target Platform**: Windows x64 (record), Linux, macOS (dev); the rule is platform-independent

**Project Type**: core library

**Performance Goals**: names of at most a few hundred bytes; no measurable change

**Constraints**: results for non-device names unchanged (FR-004); Qt-free core

**Scale/Scope**: about 1 h

## Constitution Check

| Principle | Check | Status |
|-----------|-------|--------|
| I Platforms | no new platform branches; Windows outputs change only for the listed name forms | PASS |
| II Offline core | mg_core only, no Qt, no network | PASS |
| V Test-first | new quick-start cases fail against the old list before the call sites change | PASS |
| VI Honest claims | every behaviour change listed as user-visible in the spec | PASS |
| VII Privacy/safety | stricter name refusal only; nothing written | PASS |

Post-design re-check: PASS.

## Project Structure

```text
src/composer/quickstart.cpp                       (remove reservedDeviceName; call mg::isReservedDeviceName)
tests/core_standalone/composer_quickstart_check.cpp (new cases: COM0, LPT0, CONIN$, CONOUT$ forms)
specs/1114-mg-1093c-quickstart-name-rule/         (this feature)
```

**Structure Decision**: edit in place; no new files in src/ or include/.

## Complexity Tracking

None.
