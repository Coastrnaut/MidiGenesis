# Tasks: MG-2777 test names over work on main

**Input**: [spec.md](spec.md), [plan.md](plan.md)

**Feature test regex**: `^backlog\.r8_504\.ac0[1-6]$`
**Regression regex**: `^(core\.r7_platform_seam|core\.composer_quickstart|core\.r7_campaign_identity)$`

**Splits**: none. **Product files changed**: none (one guard in a test program, T002a).

**Planted faults** (by hand on a scratch branch on the platform named, never committed; results go in the merge note):
1. macOS: `processMemory()` in `src/platform/host_info_macos.cpp` returns source "unavailable" -> `ac01`, `ac04` fail;
2. macOS: the special-name early return (line 20 of `src/platform/nofollow_macos.cpp`) removed -> `ac02`, `ac05` fail;
3. Linux or macOS: `posixAbsolute` forced false in `checkLocation` (`src/composer/quickstart.cpp` line 149) -> `ac03`, `ac06` fail.

## Phase 1: Setup

- [ ] T001 Read `tests/core/CMakeLists.txt` lines 1958-1967 and `tests/composer.cmake` lines 14-18 at the branch base and keep the existing test names and PASS patterns unchanged

## Phase 2: User Story 1 - The ledger's tests name the work that already exists (P1)

**Independent test**: the feature regex, 6 pass

- [ ] T002 [US1] In `tests/core/CMakeLists.txt` after line 1967, add `foreach(_ac ac01 ac02 ac04 ac05)` registering `backlog.r8_504.${_ac}` with `COMMAND mg_core_tests r7_platform_seam_check`, `PASS_REGULAR_EXPRESSION "r7_platform_seam_check: OK"`, `TIMEOUT 300`, `RESOURCE_LOCK r7_platform_seam`; add `RESOURCE_LOCK r7_platform_seam` to the existing `core.r7_platform_seam` properties; comment: ac01/ac04 prove the macOS bodies on macOS CI, ac02/ac05 the SQLite special names on every platform (the macOS fix on macOS CI), Windows runs its own bodies (FR-003, FR-004)
- [ ] T002a [US1] In `tests/core_standalone/r7_platform_seam_check.cpp` line 192, make `measured` true on `platform::kWindows`, `__linux__` and `__APPLE__` (hosts with seam bodies) instead of trusting the reported source, so an "unavailable" source there fails; under `#if defined(__APPLE__)` add `CHECK(platform::cpuBrand().has_value())`; other POSIX hosts keep the "not available" branch
- [ ] T003 [P] [US1] In `tests/composer.cmake` after line 18, add `foreach(_ac ac03 ac06)` registering `backlog.r8_504.${_ac}` with `COMMAND mg_core_tests composer_quickstart_check`, `PASS_REGULAR_EXPRESSION "composer_quickstart_check: OK"`, `TIMEOUT 300`; comment: POSIX acceptance proven on Linux and macOS CI, on Windows the check proves a POSIX path is still refused (FR-003)

## Phase 3: Polish

- [ ] T004 Re-run `cmake --preset windows-msvc-ninja`, build `r7_platform_seam_check` and `composer_quickstart_check` through the build token (`--target`), run the feature regex (6 pass) and the regression regex; run `ctest --preset agent-ninja-product` because CMake files changed
- [ ] T005 Run the three planted faults by hand on the named platforms (macOS CI or the Mac session via docs/lab/macos.md for 1-2, Linux CI for 3) and name the results in the merge note; no product file is committed

## Dependencies

T001 first; T002, T002a and T003 in parallel (different files); T004 after all three; T005 last.

## Implementation strategy

One increment.
