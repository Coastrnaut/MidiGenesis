# Implementation Plan: Tools, tests and research-tools build option split (MG-1013)

**Branch**: `round8/mg-1011-1014-buildci` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1013-mg-1013-tools-tests-research-tools-build/spec.md`

## Summary

1. Root CMakeLists.txt (S5, after MG-1012): options `MIDIGENESIS_BUILD_TOOLS` and `MIDIGENESIS_BUILD_RESEARCH_TOOLS`
   (default ON) beside the existing ones; a configure refusal when tests are ON and either is OFF;
   `add_subdirectory(tools)` moves out of the `if(MIDIGENESIS_BUILD_TESTS)` block under `if(MIDIGENESIS_BUILD_TOOLS)`,
   before `tests/` (same order as today, so target creation order and the MG_EVIDENCE loop are unchanged).
2. tools/CMakeLists.txt: `add_subdirectory(evidence)` under `if(MIDIGENESIS_BUILD_RESEARCH_TOOLS)`.
   src/CMakeLists.txt (S6) needs no change: no product target links a tool.
3. cmake/MidiGenesisCompilerFlags.cmake: a warning-only helper `mg_apply_warning_flags(<target>)` (MSVC `/W4` and
   `/WX` when MIDIGENESIS_WARNINGS_AS_ERRORS; GCC/Clang `-Wall -Wextra` and `-Werror`). mg_apply_flags keeps its own
   options exactly (its flags do not change; the helper is a separate function so product flags are byte-identical).
   cmake/MidiGenesisOracles.cmake: `mg_add_oracle_target` calls the helper (include guard: the oracle module includes
   MidiGenesisCompilerFlags if the function is not defined). Existing oracle warnings are fixed in the oracle sources.
4. New checks (cmake -P scripts in tests/cmake/, registered in tests/build.cmake):
   - `core_only_test.cmake` -> `build.core_only` (FR-005, FR-005a, FR-005c; full build with `-DFULL=ON`, FR-005b).
   - `oracle_warnings_test.cmake` -> `build.oracle_warnings` (FR-007), planted project in WORK using
     cmake/MidiGenesisOracles.cmake.
   - `incremental_graph_test.cmake` -> `build.incremental_graph` (FR-008, FR-009): (a) planted Ninja project and
     `ninja -n` plans (contract I1-I4); (b) link level: a configure-only run of the real tree (tests OFF, tools ON) in
     WORK with `--graphviz`, requiring that no product target (defined under src/) depends on mg_evidence_lib or
     mg_ledger_lib (G1); (c) header level: `mg_repo_check dep-graph --changed tools/evidence/canonjson.h` on the build's
     compile_commands.json, requiring only tools/ targets (G2).
   - `option_split_fp_test.cmake` -> `build.option_split_fp` (FR-010): planted trees run through
     tests/governance/r7/fp_flags_test.cmake's scan (its script is invoked, not edited).
5. cmake/MidiGenesisCompilerCache.cmake: no change needed (the cache launcher applies per target already); listed in
   the allocation as a possible file and left untouched.

## Technical Context

**Language/Version**: CMake 3.25+ script mode for checks (cmake_language(EXIT) where 3.29+), C++20 for planted sources
**Primary Dependencies**: CMake, Ninja (planted projects), the build's own C++ compiler, mg_repo_check (MG-1006 dep-graph)
**Storage**: files under each test's WORK directory only
**Testing**: CTest build.* tests; targeted runs through the test token
**Target Platform**: Windows x64 primary; the scripts are portable (Linux/macOS CI run them in their presets)
**Project Type**: build system
**Performance Goals**: configure-level checks; no timing taken (R8F28 is MG-1008)
**Unknowns**: none (NEEDS CLARIFICATION resolved in research.md R1-R6)
**Constraints**: default target set and product flags unchanged (FR-003); never read out/r6-evidence, out/r6-holdout,
the freeze worktree or the bin-root; no Python needed by the new checks
**Scale/Scope**: about 4 build options, 4 new check scripts, 7 planted negatives

## Constitution Check

- I Native toolchains, Windows of record: default options keep the target set; product flags untouched (the warning
  helper is a separate function); only oracle test programs, which are not release-folder files, gain warning options.
  PASS
- II Local-first, deterministic core: no network; the core-only check proves the Qt-free core builds without Qt,
  Python or (after MG-1018) docs. PASS
- III Modular engines: research tools become a separable option; no product target links a tool (checked, G1). PASS
- IV MIDI correctness: not affected (no MIDI code). PASS
- V Test-first: each check is written first and fails on its planted defect before the change it guards. PASS
- VI Honest quality: SKIPPED (no Ninja or compiler) is never a pass; the pending docs reads are printed; the full
  core-only build is reported only when run. PASS
- VII Provenance: no generated path or time enters product binaries; planted projects stay in WORK. PASS
- Re-check after design: no violation; no complexity justification needed.

## Project Structure

```text
CMakeLists.txt                              # options, refusal, tools placement
tools/CMakeLists.txt                        # research tools behind their option
cmake/MidiGenesisCompilerFlags.cmake        # mg_apply_warning_flags (new function)
cmake/MidiGenesisOracles.cmake              # oracle targets call it
tests/build.cmake                           # 4 registrations
tests/cmake/core_only_test.cmake            # new
tests/cmake/oracle_warnings_test.cmake      # new
tests/cmake/incremental_graph_test.cmake    # new
tests/cmake/option_split_fp_test.cmake      # new
tests/oracles/**                            # only if an oracle source warns (fix, no suppression)
```

## Phases

- Phase 0 research.md: decisions R1-R6.
- Phase 1 data-model.md (options, pending list, planted projects), contracts/build-options.md (options, refusals,
  check outputs, planted cases), quickstart.md.
