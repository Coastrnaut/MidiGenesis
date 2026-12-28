# Implementation Plan: Songs in no index block the removal of a worktree

**Branch**: `feat/mg-4730-safe-removal` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4730-mg-4730-unindexed-songs-block-worktree-removal/spec.md`

## Summary

The guard's existing walk also collects song files, junctions and closed names. The cleanup script hands it the songs of the reachable commit; the guard compares their bytes itself. Everything
else needs a copy in the backup. The script gets a check-only mode, and every other place that removes a worktree calls it.

## Technical Context

**Language/Version**: C++20 (tools/repo_check, tools/evidence), CMake 3.25, two existing Python files

**Primary Dependencies**: none new

**Storage**: reads worktree and backup; a temporary list file outside both

**Testing**: CTest with real git in a temporary folder; the guard's own planted cases

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: repository tools

**Performance Goals**: 100,000 files in under 60 seconds without hashing (SC-004)

**Constraints**: the guard starts no program; never force in the cleanup; closed folders are never opened

**Scale/Scope**: 8 changed files, 2 new ones, 3 new tests and 3 extended ones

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
| FR-001, FR-003, FR-006 | tools/repo_check/checks/song_backup_guard.cpp, `guard()` | each entry is judged by `symlink_status().type()`; files by ending (lower case); one sorted set with the indexed rows; an error refuses |
| FR-001 | same | `--test-output`: these names are skipped directly below `build/<name>` when its cache names this worktree (`fs::equivalent`) |
| FR-002 | same | `--tracked`: Git's object ids; `sha1Hex` of release_util.h over header and bytes; CR LF only when it can be undone |
| FR-004, FR-005 | same | the name check stays before the entry; closed entries go into `--closed-out` |
| FR-002, FR-004 | cmake/worktree_cleanup.cmake | reachable commit (`for-each-ref --contains`, else the first boundary of `rev-list --boundary`); `git diff-tree -r -z` with the endings and `:(exclude,icase)` for the closed word |
| FR-005 | same | for each closed entry `git ls-files -v`, `git diff --quiet <commit>`, `git ls-files --others`; only empty or not is used |
| FR-007, FR-013 | same | exit codes as before; one advice line after exit 1 |
| FR-008 | same | `CHECK_ONLY`; `BACKUP` may be missing there |
| FR-008, FR-009 | new tools/evidence/worktree_check.cpp and .h | `std::vector<std::string> worktreeKept(root, worktree)`: empty means safe. Used by cleanroom.cpp and equiv_run.cpp |
| FR-008, FR-009 | tools/evidence/equiv_run.cpp | `Worktree::remove()` returns the lines; called in the normal way, by the destructor only after an error, and then printed. Songs that the run copies into its own folder are moved there |
| FR-008, FR-009 | scripts/experiments/evidence.py, e26/analysis.py | one function `worktree_kept(root, src)`, used by both |
| FR-010 | cmake/idle_builds.cmake, `_builds_walk` | collects song endings; one check before `_builds_remove` covers both removals |
| FR-010, FR-001 | new cmake/song_folders.cmake | the list of test output folders and of endings |
| FR-011 | new tools/repo_check/checks/worktree_removal_guarded.cpp | counts of removals in each file that speaks of worktrees, against the reviewed list in the same file |

The moved songs in `equiv run`: today the run copies the songs of each side into the run folder and then deletes the originals with the worktree. A move keeps the one set of songs, so the check has
nothing to refuse there. When a move isn't possible, the songs are copied as before and the check then keeps the worktree.

## Project Structure

```text
specs/4730-mg-4730-unindexed-songs-block-worktree-removal/   spec, plan, research, data-model, contracts, quickstart, tasks, checklists
tools/repo_check/checks/, tools/evidence/, cmake/, scripts/experiments/
tests/repo_check/song_backup/, tests/repo_check/batches/
```

**Structure Decision**: extend the guard; no second tool.

## Risks

- A worktree with songs in a build folder outside the test output folders is refused until somebody has looked. This is wanted; the lead is told.
- A new test that writes songs into a new folder of the build tree makes worktrees stay until the folder is added to the list. That is the safe side.
- The evidence tools have no backup folder as an argument. Without one, any song that isn't in Git keeps the worktree.
- An evidence build of an old commit has an old `mg_repo_check` that doesn't know the new arguments: exit 2, the worktree stays.
- Junctions in test output folders aren't seen by the guard; Git doesn't follow them, and the cleanup then reports `remove_incomplete`.

## Complexity Tracking

No violation.
