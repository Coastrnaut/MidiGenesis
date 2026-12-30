# Implementation Plan: A new draft and its first version are always written together (MG-4256, first part)

**Branch**: fix/closeout-4256-4310 | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The register fix and the import with a recovery journal store the draft and its version(s) in one transaction, as MG-4109 does for proposals. A source check lists every place that creates a branch by itself. The draft of a paid run stays before its first request, and a test protects that order.

## Technical Context

**Language/Version**: C++20, CMake scripts
**Primary Dependencies**: none new
**Storage**: the song workspace store; no change of form
**Testing**: CTest, Qt-free programs over the memory store
**Target Platform**: Windows x64; Linux and macOS alike
**Project Type**: library and command line
**Performance Goals**: one transaction instead of two or three
**Constraints**: Qt-free core; unchanged refusal codes and authors
**Scale/Scope**: five source files, one new service function

## Constitution Check

- Qt-free core: only src/workspace and src/orchestration change. Pass.
- One durable path for changes: the new function uses the same checks and writes as commit and createBranch. Pass.
- No provider call in tests: a stand-in transport only. Pass.
- Named golden changes: none intended.

After design: unchanged.

## Project Structure

```text
include/midigenesis/workspace/service.h        new function commitSequenceOnNewBranch
include/midigenesis/workspace/plan_bridge.h    CompileRequest::newDraft
src/workspace/service.cpp, plan_bridge.cpp, legacy_import.cpp
src/orchestration/register_fix.cpp
tests/core_standalone/mg4256_draft_in_one_step_check.cpp
tests/core_standalone/mg4256/branch_places.cmake
tests/merge_faults_r7.cmake                    registers both tests
```

## Design

1. `commitSequenceOnNewBranch(name, kind, from, requests, creator, caller)`: one write transaction; the branch as `creator`, then each request against the version before it, as `commitSequence` does; any error rolls everything back.
2. `CompileRequest::newDraft {name, creator}`: `compilePlan` compiles against the bridge's version, refuses as stale when the base token isn't that version, and stores through function 1. Without it nothing changes.
3. `stageRegisterFix` attaches to the source branch and passes the free name.
4. `importLegacy` builds the recovered draft's change as before and stores it with `commitOnNewBranch`.
5. The check counts `createBranch(` and `createBranchFromVersion(` per file of src and compares with the list in [contracts/places.md](contracts/places.md). In the song command it also compares the position of the draft with that of the planner.

## Overlap

MG-4684 owns the reimport, automatic revision and the template alternative. feat/mg-4803-paid-answers-kept touches other functions of the sentence run. No line is shared.

## Results

Not built yet.
