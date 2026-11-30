# Implementation Plan: MG-161 MGL CLI

**Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `midigenesis mgl <subcommand>` to the existing CLI in a new translation unit `src/cli/mgl_cli.cpp` (entry
`int runMgl(int argc, char** argv)` called from `main.cpp`), built on the core MGL API (parseAny/formatSource,
validate via previewCompile, compile, previewCompile, revisionOf/loadTransactionJson/applyTransaction/previewTransaction,
decompile/decompileMidi). Exit-code classification lives in core (`include/midigenesis/mgl/exit_codes.h`,
`src/mgl/exit_codes.cpp`, `cliExitCode(diagnostics)`) so it is unit-testable and Qt-free. Headless CTest tests drive the real
executable; exact exit codes are asserted by CMake scripts.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only (CLI links only `mg_core`; architecture rule `cli-core-only`, ADR 0006) — mgl
headers, `core/project.h` (`readText`, `writeTextAtomic`, `saveProject`, `loadProject`), `midi/smf.h` (`writeSmf`,
`compositionToSmf`, `readFileBytes`, `writeFileAtomic`).

**Testing**: CTest `cli.mgl_*` (validate ok/parse/semantic/missing/usage, format check ok/non-canonical/--json, compile twice +
compare_files, compile with source map, inspect JSON, decompile + validate, revision, patch flow incl. dry run and stale refusal,
unknown subcommand, bad seed, unwritable output); `tests/cli/mgl_expect.cmake` and `tests/cli/mgl_patch_flow.cmake`; fixtures
`tests/fixtures/mgl/cli/` (parse_error.mgl, semantic_error.mgl, loose.mgl, refused_compile.mgl); unit test of `cliExitCode` in
`tests/unit/test_mgl_cli.cpp`; Qt-free step in mgl_check.

**Target Platform**: Windows x64 (Debug, Release, core-only build includes the CLI)

**Project Type**: CLI + small core helper

**Performance Goals**: each CLI test < 10 s Debug

**Constraints**: no Qt, no network; existing CLI commands and tests unchanged; atomic writes

**Scale/Scope**: 1 CLI source, 1 core header/source, CMake additions, scripts, fixtures, contract §9.10

## Constitution Check

CLI links core only (PASS, ADR 0006); offline (PASS); deterministic outputs (PASS); typed refusals and no partial writes
(PASS); test-first (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/exit_codes.h   # NEW: CliExit enum, cliExitCode(diagnostics)
src/mgl/exit_codes.cpp                 # NEW
src/cli/mgl_cli.cpp                    # NEW: runMgl
src/cli/main.cpp                       # dispatch "mgl", usage lines
src/CMakeLists.txt                     # add cli/mgl_cli.cpp to the midigenesis target
tests/CMakeLists.txt                   # cli.mgl_* tests
tests/cli/mgl_expect.cmake             # NEW: exit code + regex runner
tests/cli/mgl_patch_flow.cmake         # NEW: scripted patch flow
tests/fixtures/mgl/cli/                # NEW fixtures
tests/unit/test_mgl_cli.cpp            # NEW: cliExitCode classification
tests/core_standalone/mgl_check.cpp    # + MG-161 step
specs/147-.../contracts/mgl-ast-v1.md   # + §9.10
```

## Complexity Tracking

No violations.
