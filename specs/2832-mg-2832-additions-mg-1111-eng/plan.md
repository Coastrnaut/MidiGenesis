# Implementation Plan: Persisted album handoff (MG-2832)

**Branch**: `feat/r7-g144-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only: a new CMake script `tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake` (CTest
`cli.auto_album_persisted_handoff`) drives the real `midigenesis_ws` as separate processes: import main-01, run
`studio auto album` with clean-4 offline (MG-1111's inputs), then `album duplicates|check|export --album T1`, the same on a
copy of the project folder, a second run, and `--album T1` again. No product change.

## Technical Context

**Language/Version**: CMake 3.25 script (`cmake -P`)

**Primary Dependencies**: `midigenesis_ws`; fixtures `tests/fixtures/r6/main/songs/main-01.mgl`,
`tests/r6/autonomy/album/albums/clean-4.json`

**Storage**: a work folder in the build tree

**Testing**: CTest `cli.auto_album_persisted_handoff`, registered beside `cli.auto_album_saves_album` in
`tests/cli/CMakeLists.txt` (only when `midigenesis_ws` is built)

**Target Platform**: Windows, Linux, macOS (no Qt GUI)

**Project Type**: test addition

**Performance Goals**: under 900 s (two offline album runs)

**Constraints**: offline provider only, no spend; synthetic/frozen fixtures

**Scale/Scope**: one script, one registration, one honesty entry

## Constitution Check

Offline, no provider, no product change, real binary (no mock counted as a model). PASS.

## Project Structure

```text
tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake   # new
tests/cli/CMakeLists.txt                                         # registration
tests/r6/end_user_paths/honesty-reasons.json                     # cmake-scripts entry
```

## Complexity Tracking

None.
