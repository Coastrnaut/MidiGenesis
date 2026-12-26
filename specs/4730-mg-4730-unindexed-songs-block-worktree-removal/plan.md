# Implementation Plan: Songs in no index block the removal of a worktree

**Branch**: `spec/uncertain-sends` (MG-4730) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4730-mg-4730-unindexed-songs-block-worktree-removal/spec.md`

## Summary

The guard's existing walk also collects song files. The cleanup script hands it git's list of tracked songs and of tracked folders. Everything else needs a copy in the
backup. The other places that remove a worktree call the same guard.

## Technical Context

**Language/Version**: C++20 (tools/repo_check, tools/evidence), CMake 3.25, two existing Python files

**Primary Dependencies**: none new

**Storage**: reads worktree and backup; a temporary list file outside both

**Testing**: CTest with real git in a temporary folder; the guard's own planted cases

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: repository tools

**Performance Goals**: 100,000 files in under 60 seconds without hashing (SC-004)

**Constraints**: the guard starts no program; never force in the cleanup; closed folders are never opened

**Scale/Scope**: 7 changed files, 4 new tests

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake; the two Python files get only the call | pass |
| II Offline core | no network, no product code | pass |
| V Proportionate checks | one planted fault per point | pass |
| VI Honest quality | what can't be checked is refused, not called OK | pass |

Check after the design: unchanged.

## Design

| Requirement | Where | Change |
|---|---|---|
| FR-001, FR-003, FR-006 | tools/repo_check/checks/song_backup_guard.cpp, `guard()` | in the walk, collect files by ending (lower case); a file error refuses; one sorted set with the indexed rows |
| FR-002 | same | option `--tracked FILE` (paths separated by a zero byte); found and not in it → needs the backup, hashed on both sides |
| FR-004, FR-005 | same | the name check stays before the entry; a closed name is remembered only as "found"; option `--tracked-closed yes` when git tracks it |
| FR-004 | cmake/worktree_cleanup.cmake | `git ls-files -z` with the endings and an exclusion of the closed word in any letter case |
| FR-005 | same | `git ls-tree -d` for the exact folder names that the guard gives back by exit code only; it lists the folder's entry, never its content |
| FR-007 | same | exit codes as before; the self-test `no-index` keeps its case and gets the new success line |
| FR-008 | tools/evidence/cleanroom.cpp:301-307, tools/evidence/equiv_run.cpp:28-31, scripts/experiments/evidence.py:1748, scripts/experiments/e26/analysis.py:57 | call the guard first; on a refusal no removal and no `remove_all` |
| FR-009 | cmake/idle_builds.cmake:433,459 | the guard with `--list-only` on the build folder |
| FR-010 | new check in tools/repo_check/checks/ | text search for removals; a list of allowed places with their guard call |
| FR-011 | guard | the list comes from the script |
| FR-012 | cmake/worktree_cleanup.cmake | one advice line |

How the script learns of a closed folder without its name in the output: the guard writes the names into a file given by `--closed-out`, which the script reads for the
`git ls-tree` call and deletes. The names are never printed.

## Project Structure

```text
specs/4730-mg-4730-unindexed-songs-block-worktree-removal/   spec, plan, research, data-model, contracts, quickstart, tasks, checklists
tools/repo_check/checks/, tools/evidence/, cmake/, scripts/experiments/
tests/repo_check/song_backup/, tests/repo_check/batches/
```

**Structure Decision**: extend the guard; no second tool.

## Risks

- Old worktrees with test songs in build folders will be refused until the build folder is deleted. This is wanted, but it costs time; the lead is told.
- The evidence tools have no backup folder as an argument. Without one, any untracked song keeps the worktree.

## Complexity Tracking

No violation.
