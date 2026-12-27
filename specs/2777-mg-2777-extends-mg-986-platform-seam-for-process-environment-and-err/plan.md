# Implementation Plan: MG-2777 test names over work on main

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

All three asks are on main (spec "What is already on main"). The plan registers the ledger's six test names over the two
existing checks and adds one guard to the seam check, so a revert of the macOS bodies is caught; no product file changes.

## Technical Context

**Language/Version**: CMake/CTest only | **Primary Dependencies**: `core.r7_platform_seam` (`tests/core/CMakeLists.txt` lines 1958-1967, program `r7_platform_seam_check`, PASS `r7_platform_seam_check: OK`); `core.composer_quickstart` (`tests/composer.cmake` lines 14-18, program `composer_quickstart_check`, PASS `composer_quickstart_check: OK`) | **Storage**: none

**Testing**: CTest | **Target Platform**: Windows x64 of record; Linux and macOS CI prove the POSIX branches | **Project Type**: test registration

**Performance Goals**: none | **Constraints**: no product or check-program change; Windows outputs byte-identical. `r7_platform_seam_check` takes a fixed lock name (`MidiGenesisR7SeamCheck`, line 227) and, on macOS, a fixed `/tmp/mg-nofollow` folder, so two copies must not run at once: every registration of it carries `RESOURCE_LOCK r7_platform_seam`, including the existing `core.r7_platform_seam`

**Scale/Scope**: under 1 h; no split

## Constitution Check

II PASS (no output changes). V PASS (each test fails when its behaviour is reverted on the platform that has it; spec scenarios 2-4). Qt-free core PASS. Platform rule (Windows outputs byte-identical): PASS. Post-design PASS.

## Design

- `tests/core/CMakeLists.txt`, after line 1967: `foreach(_ac ac01 ac02 ac04 ac05)` add `backlog.r8_504.${_ac}` with `COMMAND mg_core_tests r7_platform_seam_check`, PASS `r7_platform_seam_check: OK`, TIMEOUT 300, `RESOURCE_LOCK r7_platform_seam`; add the same `RESOURCE_LOCK` to `core.r7_platform_seam`. Comment: ac01/ac04 prove the macOS bodies on macOS CI (the check requires source `task_info` there), ac02/ac05 the special names on every platform (the macOS early return on macOS CI).
- `tests/composer.cmake`, after line 18: `foreach(_ac ac03 ac06)` add `backlog.r8_504.${_ac}` with `COMMAND mg_core_tests composer_quickstart_check`, PASS `composer_quickstart_check: OK`, TIMEOUT 300. Comment: the POSIX acceptance is proven on Linux and macOS CI; on Windows the check proves a POSIX path is still refused.

- `tests/core_standalone/r7_platform_seam_check.cpp` line 192: `measured` becomes required on hosts with bodies (`platform::kWindows`, `__linux__`, `__APPLE__`), so an "unavailable" source there fails; on `__APPLE__` also `CHECK(platform::cpuBrand().has_value())`. Other POSIX hosts keep the "not available" branch.

## Files

| File | Change |
|------|--------|
| `tests/core/CMakeLists.txt` | four test names, `RESOURCE_LOCK` on five registrations |
| `tests/composer.cmake` | two test names |
| `tests/core_standalone/r7_platform_seam_check.cpp` | the guard above (test program only) |

## Tests and planted faults

- Feature regex `^backlog\.r8_504\.ac0[1-6]$` (6 pass on Windows; the same on Linux and macOS CI).
- Planted faults (run once by hand on a scratch branch, never committed; spec scenarios 2-4): on macOS, `processMemory` returning source "unavailable" fails `ac01`/`ac04`; on macOS, the special-name early return removed from `nofollow_macos.cpp` fails `ac02`/`ac05`; on Linux or macOS, `posixAbsolute` forced false in `checkLocation` fails `ac03`/`ac06`. Results named in the merge note.
- Regression: `^(core\.r7_platform_seam|core\.composer_quickstart|core\.r7_campaign_identity)$`.

## Proposed splits

None.

## Complexity Tracking

None.
