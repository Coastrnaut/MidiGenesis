# Implementation Plan: agent_slot refuses to reset an existing branch with unmerged commits

**Branch**: `chore/mg-ledger-batch-amend` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Before any git change, `cmake/agent_slot.cmake` (prepare) classifies BRANCH: new (no such branch: create at BASE),
contained (BASE contains every commit: check out as it is), unmerged (commits outside BASE: refuse with the count unless
RESET_BRANCH=ON, which keeps the old reset to BASE). The slot test gains the planted unmerged-branch case.

## Technical Context

**Language/Version**: CMake script mode (3.25+), git
**Primary Dependencies**: git (`rev-parse --verify`, `merge-base --is-ancestor`, `rev-list --count`)
**Storage**: none
**Testing**: CTest `governance.r6_agent_slot_cmake`, `governance.r6_agent_slot_refusals` (private scratch repositories)
**Target Platform**: Windows x64, Linux, macOS (portable CMake only)
**Project Type**: repository tooling script
**Performance Goals**: three extra git calls per prepare
**Constraints**: portable rule of agent_slot.cmake (standard CMake, no shell); refusal before any git change
**Scale/Scope**: one script, one test file

## Constitution Check

- I (native toolchains, portable): CMake only, no platform branch. Pass.
- V (tests and evidence): FR-006 planted test. Pass.
- Development workflow (no destructive git operations): the feature removes a silent destructive reset. Pass.

## Project Structure

```text
specs/3441-mg-3441-agent-slot-no-branch-reset/  spec.md plan.md research.md data-model.md quickstart.md contracts/ tasks.md
cmake/agent_slot.cmake                          prepare: branch classification, refusal, RESET_BRANCH
tests/r6/agent_slot/slot_cmake_test.cmake       planted unmerged branch, contained branch, new branch, reset flag
```

## Complexity Tracking

None.
