# Implementation Plan: Cleanup requires song backup

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two pieces, both tooling (no product code):
1. `mg_repo_check song-backup-guard --worktree DIR --backup DIR` in a new file
   `tools/repo_check/checks/song_backup_guard.cpp` (registered with `MG_REPO_CHECK(song_backup_guard,
   "song-backup-guard", ...)` like temp_cleanup.cpp, with a `--self-test`). It walks the worktree (deciding on each
   folder's path before entering it: "holdout" in any case and `.git` are skipped), reads each `<entry>/songs/index.csv`
   (header `path,sha256,bytes`), and checks `<backup>/<entry rel>/<row path>` for size and SHA-256. Output:
   `MISSING <rel> absent|sha256 differs` lines then exit 1; `song backup guard: OK <n> songs in <m> indexes` exit 0;
   `REFUSED <reason>` exit 2. Read-only, offline, no process start.
2. `cmake/worktree_cleanup.cmake -DWORKTREE=<dir> -DBACKUP=<dir> -DCHECK=<mg_repo_check path> -P`: runs the guard; only
   on exit 0 runs `git worktree remove <dir>` (never `--force`) from the main checkout; otherwise prints the guard's lines
   and stops with the guard's exit. Readers updated: `cmake/agent_slot.cmake` usage comment and the subcommand list
   `tests/governance/repo_structure/repo_check_subcommands.txt`.

## Technical Context

**Language/Version**: C++20 (mg_repo_check), CMake script
**Primary Dependencies**: mg_repo_check framework, its SHA-256 helper; git (already required)
**Storage**: none
**Testing**: `tests/repo_check/song_backup/song_backup.cmake` builds a temporary git repository with a worktree and
synthetic `.mid` files, runs the cleanup script per case; registered as `repo_check.cleanup_requires_song_backup`;
plus `governance.song_backup_guard_selftest` (the `--self-test`)
**Target Platform**: Windows x64, Linux, macOS
**Constraints**: read-only on the backup; holdout never entered; no network; temporary folders removed by the test
**Scale/Scope**: about 2-3 h

## Constitution Check

- C++/CMake tooling, no Python. PASS
- Holdout never read; paths decided before entering. PASS
- No destructive git: normal removal only, never forced. PASS
- No provider calls. PASS

## Project Structure

```text
tools/repo_check/checks/song_backup_guard.cpp
cmake/worktree_cleanup.cmake
tests/repo_check/song_backup/song_backup.cmake
tests/repo_check/CMakeLists.txt                       (registration)
tests/governance/repo_structure/repo_check_subcommands.txt
```

## Complexity Tracking

None.
