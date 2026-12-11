# Implementation Plan: Paid program split into mg_real_run

**Branch**: `round8/mg-1078-1101-paidroute` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1081-mg-1081-paid-program-split/spec.md`

## Summary

1. **Option** in root `CMakeLists.txt`: `option(MIDIGENESIS_BUILD_REAL_RUN "Build the paid-run client mg_real_run (never a test)" ON)`, next to the MG-1013 options.
2. **Target** in `tests/qt/CMakeLists.txt`: replace `mg_test_program(mg_qt_tests real_validation tools/real_validation_main.cpp)` by
   `if(MIDIGENESIS_BUILD_REAL_RUN) add_executable(mg_real_run tools/real_validation_main.cpp)` linked to `mg_real_validation`
   with `mg_apply_flags`, AUTOMOC off, output in the same runtime folder as the runners. The library `mg_real_validation`
   stays unconditional (mock tests link it).
3. **Entry point** `tests/tools/real_validation_main.cpp`: a plain `main` that calls the same process set-up the test main
   does (error mode / crash handling: the platform seam `mg::platform` call used by `mg_test_main.h`), then
   `QCoreApplication` and `mgrv::run`.
4. **Tier check** `cmake/tier_manifest.cmake`: also refuse a test whose command's first element has base name
   `mg_real_run` / `mg_real_run.exe` ("paid program"); planted cases T8-T10 in `tests/cmake/tiers_test.cmake`.
5. **Runner listing guard**: a configure-time check in `mg_finalize_test_runners()` refusing a program named
   `real_validation` or one linking `mg_real_validation` while hosting an entry (keeps the paid program out of runners);
   the mock tests link the library but are `test_*` qtest programs, so the guard keys on the name `real_validation`.
6. **References**: `scripts/experiments/evidence.py` freeze list `mg_qt_tests` -> `mg_real_run` (comment updated);
   `tools/repo_check/checks/lab_bin.cpp` `kExes` adds `mg_real_run`; `tests/evidence/freeze_tools/freeze_tools.cmake`
   F1 expectations name `mg_real_run`.
7. **No install rule** for `mg_real_run` (`cmake/MidiGenesisInstall.cmake` unchanged); a test asserts no
   `install(TARGETS mg_real_run` exists.

## Technical Context

**Language/Version**: C++20, CMake 3.25+ | **Primary Dependencies**: Qt Core (tool), CMake test harness
**Storage**: N/A | **Testing**: `cmake.tiers` (planted T8-T10), `test_real_validation_connect`/`test_real_song_production`
(unchanged, mock), `research.freeze_tools` (or the current name of the freeze-tools test), `repo_check` lab_bin unit,
a new `build.real_run_split` CMake script test (runner program lists, no install rule, usage parity)
**Target Platform**: Windows x64 (record), Linux, macOS | **Project Type**: build system + tool entry point
**Performance Goals**: none | **Constraints**: frozen bin-root untouched; historical docs unchanged; Windows byte
identity of other programs (only `mg_qt_tests` loses one program)
**Scale/Scope**: ~2-3 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (CMake only; Python change limited to one line in the experiments pipeline) | PASS |
| III Safe integrations (paid program cannot run under CTest) | PASS |
| V Evidence (planted refusals, parity of usage output) | PASS |

Post-design: PASS.

## Project Structure

```text
CMakeLists.txt (option), tests/qt/CMakeLists.txt (target), tests/tools/real_validation_main.cpp (main)
cmake/tier_manifest.cmake, tests/cmake/tiers_test.cmake (refusal + planted cases)
tests/cmake/MidiGenesisTestRunners.cmake (runner guard)
tools/repo_check/checks/lab_bin.cpp, tests/evidence/freeze_tools/freeze_tools.cmake, scripts/experiments/evidence.py
tests/cmake/real_run_split_test.cmake (new)
```

## Complexity Tracking

None.
