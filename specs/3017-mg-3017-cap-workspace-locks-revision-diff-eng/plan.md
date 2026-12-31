# Implementation Plan: Locked material and requested changes in the version diff (MG-3017)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3017-mg-3017-cap-workspace-locks-revision-diff-eng/spec.md`

## Summary

A Qt-free core function `ws::checkLocksAndRequest(const Composition& before, const Composition& after, const std::optional<DeclaredScope>& request)`
compares the two scores directly (by stable id for notes and tracks, multiset for controller events) and returns a lock
check per locked item of `before` and, when a request is given, a request check that reuses MG-655's `changedNoteIds` and
`outOfScopeNoteIds` (include/midigenesis/workspace/scope_check.h). `cmdBranchDiff` in src/cli/studio/studio_branch.cpp
resolves both sides with `resolveVersionRef` as today, calls the function on the two snapshots' scores and adds `locks`
(always) and `request` (only with `--request-tracks`/`--request-bars`) to its output; every existing field stays.

Added 2026-12-30 (research's sentences): one list of changed notes, `noteChanges(before, after)` in src/workspace/diff_locks.cpp, pairs
renumbered notes first; the locked tracks, notes, sections and the request all count from it. `changedNoteIds`, `outOfScopeNoteIds` and
`lockedSectionNoteChanges` of MG-655 aren't used here any more, because the commit path must keep comparing by id. The two versions are read
once in the command (MG-1789).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `resolveVersionRef`, `diffEnvelopes` (version_diff.h, MG-383); `DeclaredScope`, `validateDeclaredScope`, `changedNoteIds`, `outOfScopeNoteIds`, `lockedSectionNoteChanges` (scope_check.h, MG-655); `parseMergeBars` (merge_action.h, MG-3564); `lockedSectionRegions` (core/region_locks.h)

**Storage**: none

**Testing**: CTest; Qt-free check program `diff_locks_check` in tests/cli/studio/reports/ through `mg_reports_test`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library plus studio CLI command

**Performance Goals**: linear in notes and controller events of the two versions (one pass each, hashed by id)

**Constraints**: Qt-free, network-free, read-only; the `studio branch diff` output schema gains two properties, and `counts`, `summary`, `empty`, hashes and exit codes keep their values

**Scale/Scope**: one new header and source, one CLI command edit, one test program with three tests

## Constitution Check

- I Native toolchains: plain C++20. PASS.
- II Offline deterministic core: mg_core only, sorted output, no Qt or network. PASS.
- III No provider. PASS.
- IV Verified MIDI correctness: compares verified stored content (resolveVersionRef checks hashes). PASS.
- V/VI Honest verification: planted lock violation and planted no-op request are rejected by the oracle. PASS.
- VII Privacy: ids, counts, track numbers and bars only. PASS.
- Studio 2.0: one durable workspace service; read-only; no stored field; replay unchanged; the commit path's lock refusals are untouched and unchanged. PASS.

Re-check after design: PASS; no Complexity Tracking.

## Project Structure

### Documentation (this feature)

```text
specs/3017-mg-3017-cap-workspace-locks-revision-diff-eng/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/diff-locks.md, tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/diff_locks.h      # LockCheck, RequestCheck, DiffLocks, checkLocksAndRequest, diffLocksJson
src/workspace/diff_locks.cpp                    # picked up by the MG_CORE_MODULES glob (re-run configure)
src/cli/studio/studio_branch.cpp                # cmdBranchDiff: request options, "locks" and "request" in the output and its schema
tests/cli/studio/reports/diff_locks_check.cpp   # planted pairs and oracle
tests/cli/studio/reports/reports.cmake          # backlog.mg_3017.* registration
```

**Structure Decision**: the check takes two scores, so it is testable without a workspace and reusable by the commit path
later; the CLI resolves versions exactly as today.

## Complexity Tracking

None.
