# Implementation Plan: MGL usage text equals the README block (MG-1719)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Docs and test only. docs/mgl/README.md's `### Commands` block becomes the `midigenesis mgl` usage text with the
two-space indent removed. A CMake script runs `midigenesis mgl` (exit 2), takes the stderr lines after `usage:`, removes
two leading spaces from each, reads the first fenced block after `### Commands`, and compares line for line; a planted
copy with one line changed must be reported.

## Technical Context

**Language/Version**: CMake script (cmake_minimum_required 3.25)
**Primary Dependencies**: midigenesis (built), docs/mgl/README.md
**Testing**: `backlog.cap_0262.ac02_mgl_usage_equals_readme` (tests/mgl/CMakeLists.txt), PASS "backlog.cap_0262.ac02: OK"
**Constraints**: usage text unchanged (FR-004); prose below the block unchanged (FR-005); offline
**Scale/Scope**: one script, one registration, one README block

## Constitution Check

- C++/CMake only, no Python: PASS. Offline: PASS. Spec folder: PASS. Post-design re-check: PASS.

## Project Structure

```text
docs/mgl/README.md                       (### Commands block replaced)
tests/cli/mgl_usage_readme_mg1719.cmake  (new)
tests/mgl/CMakeLists.txt                 (registration)
```

## Complexity Tracking

None.
