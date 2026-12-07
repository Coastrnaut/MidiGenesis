# Tasks: Linux configure, build and test presets (MG-983)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ in `specs/983-mg-983-linux-presets/`
**Tests**: requested by the spec (FR-009, FR-010): two governance CTests with planted self-tests.

## Phase 1: Setup

- [ ] T001 Record the base preset file for the append-only diff check: the preset file of the main revision last merged into the branch (`git show main:CMakePresets.json`; unchanged since f6a51b5d4) (SC-004)

## Phase 2: Foundational

- [ ] T002 Register `governance.r7_linux_presets` and `governance.r7_fp_flags` in tests/governance/CMakeLists.txt beside the L2 r7 loop (TIMEOUT 300, LABELS governance, PASS `r7_<name>: OK`, FAIL `(^|\n)FAIL `)

## Phase 3: User Story 1 - Linux presets (P1)

**Goal**: 22 Linux presets plus a hidden base. **Independent test**: `governance.r7_linux_presets`.

- [ ] T003 [US1] Write tests/governance/r7/linux_presets_test.cmake: parse with string(JSON); self-test with the 7 planted files of contracts/r7-l1-governance-tests.md written to WORK, each must fail; then the real CMakePresets.json must pass (FR-009)
- [ ] T004 [US1] Append to CMakePresets.json configurePresets: hidden `linux-base` (generator "Ninja Multi-Config", CMAKE_CONFIGURATION_TYPES "Debug;Release", condition hostSystemName equals Linux, MIDIGENESIS_BUILD_TESTS ON, MIDIGENESIS_WARNINGS_AS_ERRORS OFF, CMAKE_SUPPRESS_REGENERATION ON), `linux-gcc` (gcc/g++, Qt ON), `linux-gcc-core` (Qt OFF), `linux-clang` (clang/clang++), `linux-clang-core`; binaryDir `${sourceDir}/build/<name>`, installDir `${sourceDir}/out/install/<name>` (FR-001..003, FR-005)
- [ ] T005 [US1] Append to CMakePresets.json buildPresets `<family>-debug|-release|-core-debug|-core-release|-install` and testPresets `<family>-debug|-release|-core-debug|-core-release` for both families; core test presets filter exclude `^(governance|docs)\.`; execution {noTestsAction error, jobs 16, timeout 600}, output on failure (FR-004)
- [ ] T006 [US1] Run `cmake --list-presets` on Windows: parses, Windows list unchanged

## Phase 4: User Story 2 - fp flags (P1)

**Goal**: no contraction, no fast-math. **Independent test**: `governance.r7_fp_flags`.

- [ ] T007 [US2] Write tests/governance/r7/fp_flags_test.cmake: forbidden list (-ffast-math, -Ofast, -funsafe-math-optimizations, -march=native, -mtune=native, /fp:fast) outside `#` comments over CMakePresets.json, CMakeLists.txt, cmake/*.cmake, src|tools|tests/**/CMakeLists.txt and **/*.cmake; require -ffp-contract=off inside the non-MSVC branch of mg_apply_flags; 3 planted trees fail first (FR-010)
- [ ] T008 [US2] Add -ffp-contract=off to the else() branch of mg_apply_flags in cmake/MidiGenesisCompilerFlags.cmake; MSVC branch untouched (FR-006)
- [ ] T009 [US2] Remove the now-redundant target-level `-ffp-contract=off` lines for mg_platform and mg_core in src/CMakeLists.txt with a pointer comment; keep the portable_math.cpp per-file options

## Phase 5: User Story 3 - Windows unchanged (P1)

- [ ] T010 [US3] Top-level CMakeLists.txt: FATAL_ERROR on MINGW; warning only when neither Windows MSVC nor Linux GCC/Clang (FR-008); MSVC configure prints nothing new
- [ ] T011 [US3] Re-run `cmake --preset windows-msvc-ninja`, build agent-ninja-release through the token, run `ctest -R "^(governance\.r7_linux_presets|governance\.qt_free_core|governance\.r7_fp_flags)$"` (SC-001)
- [ ] T012 [US3] `git diff main -- CMakePresets.json` shows added lines only (SC-004)

## Phase 6: Polish

- [ ] T013 Note in plan/report: Linux configure/build, qt_free_core on Linux and GCC/Clang warnings unverified until MG-993 (SC-005)

## Dependencies

T002 before T003/T007 runs; T003 before T004/T005 (test first); T007 before T008; T011 after T004-T010. US1, US2, US3 touch different files except tests/governance/CMakeLists.txt (T002).

## Parallel example

T003 and T007 (different test files) can be written together; T004/T005 (presets) and T008/T009 (flags) are independent.

## Strategy

MVP = US1 (presets used by the L2 scripts); then US2 flags; US3 is the closing Windows identity proof.
