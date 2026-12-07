# Tasks: mg_core part 1 portable for GCC and Clang (MG-984)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/r7-linux-build-check.md
**Tests**: requested (FR-009): `core.r7_linux_build_part1` with planted self-test and pins.

## Phase 1: Setup

- [X] T001 Confirm the Windows Release build of the branch before any part 1 source edit is current (agent-ninja-release; MG-983 changes no MSVC flag) so pins come from the unchanged base (FR-010)

## Phase 2: Foundational

- [X] T002 Write the shared scanner tests/core_standalone/r7_portable_source.h: comment/literal stripping keeping newlines, include parsing and closure (quoted includes resolved under the file's folder, include/, src/; unresolved quoted ignored; angle includes not expanded), rules win-header, msvc-construct, ms-crt, platform-macro (allowlist + stale entry), std-header (token map with C-header equivalents; std::size_t, std::initializer_list, std::begin/end/size/data left out)
- [X] T003 Write tests/core_standalone/r7_linux_build_check.cpp per contracts/r7-linux-build-check.md (`part1|part2 <repo root> [<fixture dir>]`, exit 0/1/2, missing directory = exit 2) and register `core.r7_linux_build_part1` in tests/core/CMakeLists.txt (mg_test_program mg_core_tests, links mg_core, PASS `r7_linux_build_check: OK`, TIMEOUT 300)

## Phase 3: User Story 1 - no Windows/MSVC-only code (P1)

- [X] T004 [US1] Planted self-test texts for win-header, msvc-construct, ms-crt, platform-macro and a comment/literal-only text (not reported) in tests/core_standalone/r7_linux_build_check.cpp
- [X] T005 [US1] Part 1 allowlist: src/core/build_provenance.cpp, src/core/portable_math.cpp, src/export/package.cpp with reasons; seam header include/midigenesis/core/platform.h excluded (FR-001, FR-005)

## Phase 4: User Story 2 - standard headers (P1)

- [X] T006 [US2] Planted missing-header self-test text in tests/core_standalone/r7_linux_build_check.cpp
- [X] T007 [US2] Add the missing direct standard includes at the sites the scan reports among the review candidates in src/core (json.cpp, project.cpp, random.cpp, region_locks.cpp, score.cpp, time.cpp), src/midi/smf.cpp, src/mgl (coverage.cpp, format.cpp, grammar_export.cpp, grammar_fuzz.cpp, schema.cpp), src/theory (checkers_voice.cpp, fixtures_v1.cpp, harmony.cpp), src/export (package.cpp, production_midi.cpp, visual.cpp), include/midigenesis/core (json.h, random.h), include/midigenesis/export/package.h; added `#include` lines only (FR-007), until the scan reports 0 findings

## Phase 5: User Story 3 - Windows byte-identical (P1)

- [X] T008 [US3] Compute the 4 pins (exact.mgl, reference.mgl -> SMF; extended.loose.mgl, extended.canonical.mgl -> canonical MGL) with the build of T001 before T007 lands, write them between PINS-BEGIN/END in r7_linux_build_check.cpp with the base revision, add a determinism entry to tests/fixtures/pins-manifest.json (FR-010)
- [X] T009 [US3] Rebuild after T007; `ctest -R "^core\.r7_linux_build_part1$"` passes; `git diff` of part 1 sources shows added include lines only (SC-003, SC-004)

## Phase 6: Polish

- [ ] T010 Run `ctest -R "^(governance|docs)\."` (pin manifest and honesty checks) and record that the Linux build stays unverified until MG-993 (SC-005)

## Dependencies

T002 -> T003 -> T004/T005/T006 -> T008 (pins from base) -> T007 (fixes) -> T009 -> T010. US1 and US2 share the scanner; US3 must take pins before the fixes.

## Parallel example

T004 and T005 edit different parts of the test and can be drafted together; the include fixes in T007 are independent per file.

## Strategy

MVP = scanner + pins (proves Windows identity); then the include fixes until 0 findings.
