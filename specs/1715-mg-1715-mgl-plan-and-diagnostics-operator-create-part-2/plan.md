# Implementation Plan: Offline-lane song from the studio CLI (MG-1715)

**Branch**: `feat/g010-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Add `--lane offline` and `--out-dir DIR` to `studio song create`. The lane refuses any provider other than `offline` before anything is saved and adds a `lane` block to the result: the steps done, the three provider stages skipped with reasons, and `outbound_connections` 0. `--out-dir` writes `song.mid` and `song.mgl` (the reviewed generation plan) through the CLI's existing output writer. Without the new options nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: the studio CLI library `mg_studio_cli` (Qt-free), `mg_core`
**Storage**: the song's workspace (flow record on the draft branch, unchanged)
**Testing**: a Qt-free check in `mg_core_tests`, CTest name `backlog.cap_0259.ac03_offline_lane_song`
**Target Platform**: Windows x64 (Linux and macOS through CI)
**Project Type**: CLI command option
**Performance Goals**: none beyond the existing command
**Constraints**: offline by construction; no new network code; results without the new options are byte-identical
**Scale/Scope**: one command (src/cli/studio/studio_song.cpp), its schema, the CLI reference and one test

## Constitution Check

- Qt-free core: the change is in the Qt-free studio CLI library; mg_core is untouched. PASS
- Offline default, no silent fallback: the lane makes the offline path explicit and refuses a provider instead of switching. PASS
- Durable flow: the flow record and resume rules are unchanged; refusals happen before anything is saved. PASS
- Tests: a named CTest proves the acceptance with planted failures. PASS

## Project Structure

```text
src/cli/studio/studio_song.cpp            # --lane, --out-dir, lane block, schema entries
docs/cli/README.md                        # studio song create reference
tests/cli/studio/song/offline_lane_check.cpp   # new check
tests/core/CMakeLists.txt                 # registers backlog.cap_0259.ac03_offline_lane_song
```

**Structure Decision**: extend the existing command; no new files in src/.

## Complexity Tracking

None.
