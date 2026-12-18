# Implementation Plan: Each failure, cancel and recovery path names its test

**Branch**: `feat/mg-3532-3535` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add tests/docs/failure_paths/failure-paths.tsv (one row per studio, song command-line and tool-server failure, cancel
and recovery path, with tests and guide section) and tests/docs/failure_paths/failure_paths.cmake, a CMake script that
registers docs.failure_paths and, in script mode, checks every row against the build's `ctest -N` list and the guide
headings, then proves itself on four planted copies. Register it from tests/repo_check/CMakeLists.txt and add it to the
gate's docs list (tests/gate_scope.cmake).

## Technical Context

**Language/Version**: CMake 3.25 script mode (as docs.soundfont_limits)
**Primary Dependencies**: `ctest -N` of the build tree (CMAKE_CTEST_COMMAND), the guide files
**Storage**: tests/docs/failure_paths/failure-paths.tsv (tab separated, `#` comment lines, header row)
**Testing**: docs.failure_paths itself (real table plus planted copies); build.tiers (gate lists); agent-ninja-product
**Target Platform**: Windows, Linux, macOS (script mode only; no platform calls)
**Project Type**: repository check
**Performance Goals**: under 60 s (one `ctest -N` call; SC-004)
**Constraints**: no Python, no network; no `;` or square brackets in the table (CMake list syntax); Qt-free core untouched
**Scale/Scope**: about 35 rows

## Constitution Check

- Tooling in C++/CMake, no new Python. Pass.
- Qt-free core: no product code. Pass.
- Docs cap: a .tsv and a .cmake file are not counted documents. Pass.
- Test honesty: the OK line prints only after the real table and every planted case pass; failures end with
  message(FATAL_ERROR) (non-zero exit), so no PASS_REGULAR_EXPRESSION and no honesty-reasons entry is needed. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
tests/docs/failure_paths/failure-paths.tsv     # the table
tests/docs/failure_paths/failure_paths.cmake   # registration + check
tests/repo_check/CMakeLists.txt                # include line
tests/gate_scope.cmake                         # MG_GATE_DOCS gains failure_paths
```

**Structure Decision**: same layout as tests/docs/soundfont_limits (MG-3530).
