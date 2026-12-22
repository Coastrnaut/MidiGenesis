# Implementation Plan: Album run log reload (MG-2833)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only: a new CMake script `tests/cli/studio/auto_album/auto_log_album_reload.cmake` (CTest `cli.auto_log_album_reload`)
drives the real `midigenesis_ws`: import main-01, `auto album` clean-4 offline, first `auto log --album-run N`, then the run
id from `studio album record` (place kind run) and `studio branch list`, then log reads on a folder copy and on the
original, `auto album-status` on the copy and the refusal of N + 1. No product change.

## Technical Context

**Language/Version**: CMake 3.25 script (`cmake -P`)

**Primary Dependencies**: `midigenesis_ws`; fixtures main-01.mgl and clean-4.json (MG-1137's inputs)

**Storage**: a work folder in the build tree

**Testing**: CTest `cli.auto_log_album_reload` beside `cli.auto_log_album_run` in `tests/cli/CMakeLists.txt` (exit code
only, like its siblings; registered only when `midigenesis_ws` is built)

**Target Platform**: Windows, Linux, macOS

**Project Type**: test addition

**Performance Goals**: under 900 s (one offline album run)

**Constraints**: offline only, no spend

**Scale/Scope**: one script, one registration

## Constitution Check

Offline, no provider, no product change, real binary. PASS.

## Project Structure

```text
tests/cli/studio/auto_album/auto_log_album_reload.cmake   # new
tests/cli/CMakeLists.txt                                  # registration
```

## Complexity Tracking

None.
