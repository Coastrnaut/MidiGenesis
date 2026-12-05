# Implementation Plan: MG-639 Build cache and project count

**Branch**: `feat/mg-639-build-cache` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/639-mg-639-build-cache-and-project-count/spec.md`

## Summary

Two build-description changes and one measuring tool, with no product or test behaviour change:

1. **Project count**: every test program declared with `mg_test_program` starts with Qt code generation (AUTOMOC,
   AUTOUIC, AUTORCC) off; the programs that need moc already ask for it (`mg_add_qtest` and the three explicit
   `AUTOMOC ON` programs keep working unchanged). The three runners never get code generation. A configure-time guard
   refuses a Qt program without generation whose sources (or same-name headers) contain meta-object macros or include
   generated files, so a missing request fails early with a clear message. On the Qt build this removes the
   `<name>_autogen` and `<name>_autogen_timestamp_deps` helper projects of every program that does not need them.
2. **Compiler cache**: new module `cmake/MidiGenesisCompilerCache.cmake`, included after `project()`, locates an
   installed `sccache` with `find_program` (never downloads), and sets `CMAKE_C/CXX_COMPILER_LAUNCHER` only for
   generators that support launchers (Ninja, Makefile; S1124), plus embedded debug information for Debug and
   RelWithDebInfo when MSVC is the compiler and the developer did not choose a format (S1125, S1123). It records
   `MG_COMPILER_CACHE_STATUS`.
3. **Measurement**: `scripts/build_timing.ps1` times configure, clean, no-op and two incremental builds plus the
   ctest listing and run in a fresh directory, sampling host load; before/after JSON and logs go to the evidence dir.

## Technical Context

**Language/Version**: CMake 3.25+ (host CMake 4.4), MSVC (Visual Studio 18 2026 locally, VS 2022 on CI), PowerShell 5.1

**Primary Dependencies**: Qt 6 AUTOGEN (moc/uic/rcc); optional sccache (not installed on this host or CI)

**Storage**: Files only: CMake cache entry `MG_COMPILER_CACHE_STATUS`; timing JSON/logs under `.autonomy/evidence/MG-639/`

**Testing**: CTest script test `build.compiler_cache` (cmake -P scenarios over the module with labelled stub
programs), CTest script test `build.autogen_guard` (cmake -P over the moc-need scanner with fixture sources), the
full Release suite and the Qt-free core Release suite as the no-behaviour-change regression, `ctest -N` and
runner `--list` equality before/after

**Target Platform**: Native Windows x64

**Project Type**: Build system of a desktop application and libraries

**Performance Goals**: >= 20% fewer projects in the full build tree; lower no-op and clean build time under comparable load

**Constraints**: Registration helper signatures unchanged; no download; generator and CI unchanged; mg_core stays Qt-free

**Scale/Scope**: 732 test programs in 3 runners; 2305 VS projects in the full tree, 275 in the core tree (before)

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: MSVC + CMake presets unchanged; cache optional and only via supported launchers |
| II. Local-first, offline, deterministic core | Pass: the build never downloads; no network; no core change |
| III. Modular engines, safe integrations | Pass: optional tool detected only when installed, opt-out option |
| IV. Verified MIDI correctness | Pass: no product change; full suites rerun |
| V. Test-first | Pass: detection and guard tests written first, red-phase log recorded |
| VI. Honest quality, no unsupported claims | Pass: timings measured with host load recorded; the cache-present path is stub-tested and labelled; idle comparison left to the lead |
| VII. Provenance, privacy, license | Pass: no new dependency vendored; sources S1123-S1125 cited |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/639-mg-639-build-cache-and-project-count/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/build-interfaces.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
CMakeLists.txt                                  # include(MidiGenesisCompilerCache) after project()
cmake/MidiGenesisCompilerCache.cmake            # new: detection, status, launcher + debug format
tests/cmake/MidiGenesisTestRunners.cmake        # generation off by default, guard, runners without generation
tests/cmake/compiler_cache_test.cmake           # new: -P scenarios
tests/cmake/autogen_guard_test.cmake            # new: -P scanner scenarios
tests/fixtures/autogen_guard/*                  # new: scanner fixture sources
tests/build.cmake                               # new: registers the two build.* tests (included from tests/CMakeLists.txt)
scripts/build_timing.ps1                        # new: measuring script
docs/guides/build.md                            # cache option, statuses, limits, measuring
```

**Structure Decision**: Keep all changes in the build description and one script; `tests/CMakeLists.txt` gets one
`include()` line so other branches' registrations merge trivially.

## Design details

- **Guard scanner** `mg_sources_need_autogen(<out> <dir> <sources>...)`: for each source (relative to `<dir>`) and its
  same-basename `.h/.hpp` sibling, `file(STRINGS ... REGEX)` for
  `Q_OBJECT|Q_GADGET|Q_NAMESPACE|Q_PLUGIN_METADATA|#include *["<](moc_[^">]*|[^">]*\.moc|ui_[^">]*\.h)[">]`; returns
  TRUE on the first hit. Runs only for Qt programs (level >= 1) whose AUTOMOC is OFF, at finalize time.
- **Program defaults** in `mg_test_program`: `AUTOMOC OFF AUTOUIC OFF AUTORCC OFF` right after `add_library`, so a later
  `set_target_properties(<name> PROPERTIES AUTOMOC ON)` still wins (scoped to that program).
- **Runners**: same three properties OFF on `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` (only
  `mg_test_runner_main.cpp`, no meta-object code; programs' moc output lives in their own object libraries).
- **Cache module** decision order: option `MIDIGENESIS_COMPILER_CACHE` (default ON) → user launcher already set
  (`CMAKE_CXX_COMPILER_LAUNCHER` defined) → `find_program(MG_SCCACHE_PROGRAM sccache)` → generator supports launchers
  (`CMAKE_GENERATOR MATCHES "Ninja|Makefiles"`) → active. Statuses `disabled`, `user-launcher`, `absent`,
  `unsupported-generator`, `active`. Never executes the program at configure time.
- **Debug format**: only when active and MSVC and `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT` undefined:
  `$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>` (CMP0141 NEW under `cmake_minimum_required(VERSION 3.25)`). Release has no
  debug information, so Release output is unaffected even then. /Zi (shared PDB written by many compiler processes)
  cannot be cached; /Z7 puts debug info in each object, larger objects, same final PDB via the linker.
- **No thread/transaction/workspace boundaries**: build-time only; no runtime, durable-workspace, lock, revision,
  provider, network, privacy or UI surface changes (accessibility not applicable: no UI).

## Lead scope addition: parallel compile within projects

`mg_apply_flags` sets `VS_GLOBAL_UseMultiToolTask=true`, `VS_GLOBAL_EnforceProcessCountAcrossBuilds=true` and
optionally `VS_GLOBAL_CL_MPCount=<MIDIGENESIS_VS_COMPILE_PROCESSES>` on every target when the generator is Visual
Studio and `MIDIGENESIS_VS_PARALLEL_COMPILE` is ON (default). No /MP. `cmake/MidiGenesisAutogen.cmake` turns Qt code
generation off for all targets that link no Qt. Measurements follow the lead's 2026-12-03 policy (-j 8, below-normal).

## Proof of acceptance

- Before: tree at 0d8d4a91 measured with `scripts/build_timing.ps1` for both presets (fresh dirs `build/mg639-before-*`).
- After: same script and steps on the feature head (fresh dirs `build/mg639-after-*`).
- Equality: `ctest -N` output and each runner's `--list` diffed before/after (identical).
- Suites: full Release ctest and core Release ctest on the after tree.
- Recorded in `.autonomy/evidence/MG-639/` with a README summarising numbers, load and limitations.

## Complexity Tracking

None: no constitution violation.
