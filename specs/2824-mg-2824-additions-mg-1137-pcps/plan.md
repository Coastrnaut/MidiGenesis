# Implementation Plan: auto log --run compatibility (MG-2824)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only: a new CMake script `tests/cli/studio/auto_album/auto_log_run_compat.cmake` (CTest `cli.auto_log_run_compat`)
drives the real `midigenesis_ws`: import main-01, `auto run` offline (song run 1), capture `auto log --run 1` as JSON and
text, `auto album` clean-4 offline, capture again and compare bytes, then the album route and catalogue assertions. No
product change.

## Technical Context

**Language/Version**: CMake 3.25 script (`cmake -P`)

**Primary Dependencies**: `midigenesis_ws`; MG-1137's inputs (main-01.mgl, clean-4.json)

**Storage**: a work folder in the build tree

**Testing**: CTest `cli.auto_log_run_compat` beside `cli.auto_log_album_reload` in `tests/cli/CMakeLists.txt` (exit
code only; registered only when `midigenesis_ws` is built)

**Target Platform**: Windows, Linux, macOS

**Project Type**: test addition

**Performance Goals**: under 900 s

**Constraints**: offline only, no spend

**Scale/Scope**: one script, one registration

## Constitution Check

Offline, no provider, no product change, real binary. PASS.

## Project Structure

```text
tests/cli/studio/auto_album/auto_log_run_compat.cmake   # new
tests/cli/CMakeLists.txt                                # registration
```

## Complexity Tracking

None.
