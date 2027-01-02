# Implementation Plan: A brief selects the preset of its own genre, offline

**Branch**: `feat/specs-done-b-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-634 and is on main (89f1c1d619). This plan names the code and the tests.

## Technical Context

**Language/Version**: C++20, Qt-free core

**Where it is**:

| Part | Place |
|---|---|
| Table of genre words and the choice of the preset | `resolvePromptPreset()` in `src/generators/preset_alias.cpp` |
| The brief reader that carries the choice | `compilePrompt()` in `src/ai/ai.cpp` |
| The offline planner and its notice | `planWithFallback()` in `src/ai/ai.cpp` |
| The check | `tests/core_standalone/preset_aliases_check.cpp`, registered in `tests/core/CMakeLists.txt` |

**Testing**: `core.preset_aliases`.

**Constraints**: offline; the check passes no provider to the planner.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the spec of
MG-634 and copies nothing from it. Passes before and after design.

## Project Structure

```text
specs/1450-mg-1450-build-gate-and-release-musician-measure/
├── spec.md
├── plan.md
├── research.md
├── quickstart.md
├── tasks.md
└── checklists/
```

No data model (no data) and no contract of its own.

## Complexity Tracking

None.
