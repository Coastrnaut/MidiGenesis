# Implementation Plan: The not-tried line names every grammar item

**Branch**: `feat/mg-5364-not-tried-names-grammar` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5364-mg-5364-not-tried-line-names-all/spec.md`; follows MG-4184 and takes over the held-back commit 10a2539d9d.

## Summary

The fixed list grows from 18 to 32 names, a second form of it takes the plan and adds the PARAMs that no engine has, and the end of an energy ramp becomes one
more number to try. The test reads the page's rules instead of its keyword table.

## Technical Context

**Language/Version**: C++20.
**Primary Dependencies**: none new.
**Storage**: none.
**Testing**: CTest; cases in the two existing test programs of MG-4184.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: command line.
**Performance Goals**: none; a ramp costs up to 10 more compiles.
**Constraints**: the text is the owner's list W6; no join before his answer.
**Scale/Scope**: about 30 lines of code, 80 lines of tests.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ and a CMake test script. Pass. |
| II. Local-first, Qt-free core | the core stays free of Qt; no connection. Pass. |
| III. Safe optional integrations | not touched. Pass. |
| IV. MIDI correctness | the command only reads; no note changes. Pass. |
| V. Proportionate verification | tests first, in existing programs. Pass. |
| VI. Honest claims | this is the point of the feature: what wasn't tried is named. Pass. |
| VII. Privacy | nothing is stored or sent. Pass. |

Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5364-mg-5364-not-tried-line-names-all/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/output.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/mgl/value_ranges.h, src/mgl/value_ranges.cpp      # the list, its form for a plan, the ramp's end
src/cli/mgl_cli.cpp                                                   # the last line uses the plan
tests/core_standalone/value_ranges_register_check.cpp                 # reads the page's rules
tests/cli/value_ranges_register.cmake                                 # the printed line
```

**Structure Decision**: no new file outside the spec folder and no new test registration.

## Complexity Tracking

None.
