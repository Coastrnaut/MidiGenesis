# Implementation Plan: An unchanged plan works over every lock

**Branch**: `feat/unlanded-u7` (first `feat/mg-4818-song-data-kept`) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4841-mg-4841-region-lock-same-plan/spec.md`

## Summary

One check runs the real command over seven kinds of lock with the song's own plan. The refusal of a lock change names parts of
the same name by their number and id when the usual names say nothing.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none new

**Testing**: CTest: a Qt-free check of the rule, and the same check with the real command on a song folder of its own

**Target Platform**: Windows x64, Linux, macOS

**Project Type**: desktop application with command-line programs

**Performance Goals**: no change

**Constraints**: code and first words of the refusal stay

**Scale/Scope**: 1 function, 1 check program

## Constitution Check

- I, II: portable C++, no network. Pass.
- V: the fault of R284 is planted in the check. Pass.
- Studio 2.0: the one lock rule stays the only one. Pass. Re-checked after design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4841-mg-4841-region-lock-same-plan/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/lock-named.md
└── checklists/
```

### Source Code (repository root)

```text
src/workspace/lock_rule.cpp                              names for parts and sections of the same name
tests/core_standalone/mg4841_same_plan_check.cpp         rule, command, planted fault
tests/cli/CMakeLists.txt                           registration
```

**Structure Decision**: no new module.

## Complexity Tracking

No violations.
