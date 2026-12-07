# Implementation Plan: Linux configure, build and test presets (GCC and Clang, Ninja, Qt 6 for Linux)

**Branch**: `feat/mg-983-985-linux-build` (group L1) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

1. `CMakePresets.json`: append 4 configure presets (`linux-gcc`, `linux-gcc-core`, `linux-clang`, `linux-clang-core`;
   a hidden base `linux-base` carries the generator, configurations, host condition and the Qt/tests/warnings cache
   values), 10 build presets and 8 test presets. Entries are appended after the existing ones in each array, so the
   Windows entries stay byte-identical. See [contracts/linux-presets.md](contracts/linux-presets.md).
2. `cmake/MidiGenesisCompilerFlags.cmake`: the non-MSVC branch of `mg_apply_flags` adds `-ffp-contract=off`. The
   MSVC branch is untouched. The two target-level copies in `src/CMakeLists.txt` (mg_platform, mg_core) become
   redundant and are removed with a pointer comment; the per-file options of portable_math.cpp stay (they defend
   against `CXXFLAGS=-ffast-math`).
3. Top-level `CMakeLists.txt`: refuse `MINGW` with FATAL_ERROR; the warning names Windows MSVC as primary and
   Linux x64 GCC/Clang as the second platform and fires only for other toolchains. MSVC configure output unchanged.
4. Tests (CMake `-P` scripts, registered in tests/governance/CMakeLists.txt beside the L2 r7 tests):
   `tests/governance/r7/linux_presets_test.cmake` -> `governance.r7_linux_presets`;
   `tests/governance/r7/fp_flags_test.cmake` -> `governance.r7_fp_flags`. Contract:
   [contracts/r7-l1-governance-tests.md](contracts/r7-l1-governance-tests.md).

## Technical Context

**Language/Version**: CMake >= 3.25 (preset schema version 6; `string(JSON)` in script mode)
**Primary Dependencies**: none new (no download; Qt from the existing discovery order)
**Storage**: N/A
**Testing**: 2 new governance CTests with planted self-tests; full Windows Release ctest unchanged
**Target Platform**: Windows x64 (record, verified); Linux x64 GCC/Clang (presets defined, configure/build
**unverified** here: no Linux toolchain on this host, first exercised by the Linux CI job MG-993)
**Project Type**: build configuration
**Performance Goals**: governance tests under 60 s each
**Constraints**: Windows presets and MSVC flags byte-identical; no compiler version pin; no MinGW; Qt-free mg_core
**Scale/Scope**: 22 Linux presets + 1 hidden base, 1 flag line, 1 configure message block, 2 test scripts

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain primary; Linux second platform by owner amendment 2026-12-06; no MinGW | pass (MinGW refused) |
| II Deterministic core: no contraction, no fast-math, no host-specific codegen | pass (FR-006/007, tested) |
| III Qt-free mg_core | pass (guards unchanged and platform-neutral) |
| V Test-first evidence | pass (planted self-tests before real checks) |
| VI Honest claims | pass (Linux configure/build/warnings stated unverified, SC-005) |

Post-design re-check: unchanged, pass.

## Project Structure

```text
CMakePresets.json                               (append Linux presets)
CMakeLists.txt                                  (MinGW refusal, platform message)
cmake/MidiGenesisCompilerFlags.cmake            (-ffp-contract=off in the GCC/Clang branch)
src/CMakeLists.txt                              (drop the two redundant target-level -ffp-contract=off lines)
tests/governance/r7/linux_presets_test.cmake    (new)
tests/governance/r7/fp_flags_test.cmake         (new)
tests/governance/CMakeLists.txt                 (register both)
```

## Complexity Tracking

None.
