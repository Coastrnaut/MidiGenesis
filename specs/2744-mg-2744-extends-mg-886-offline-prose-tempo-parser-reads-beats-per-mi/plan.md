# Implementation Plan: A stated tempo is read, and a default tempo is announced

**Branch**: `feat/specs-done-b-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done as a fix to MG-064 and under MG-886 and is on main (89f1c1d619). This plan names the
code and the tests.

## Technical Context

**Language/Version**: C++20, Qt-free core

**Where it is**:

| Part | Place |
|---|---|
| Prompt reader: numbers, units, ranges | `tempoValueAt()`, `tempoUnitAt()` and `compilePrompt()` in `src/ai/ai.cpp` |
| The notice about the tempo used | `tempoAnnouncement()` and `planWithFallback()` in `src/ai/ai.cpp` |
| Brief reader (MG-886) | `tempoFromText()` in `src/composer/brief.cpp` |
| The checks | `prompt_tempo_check.cpp` and `r6_prose_tempo_units_check.cpp` in `tests/core_standalone/`, registered in `tests/core/CMakeLists.txt` |

**Testing**: `core.prompt_tempo`; for the predecessor `core.r6_prose_tempo_units`.

**Constraints**: offline; the check passes no provider to the planner.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the specs of
MG-064 and MG-886 and copies nothing from them. Passes before and after design.

## Project Structure

```text
specs/2744-mg-2744-extends-mg-886-offline-prose-tempo-parser-reads-beats-per-mi/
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
