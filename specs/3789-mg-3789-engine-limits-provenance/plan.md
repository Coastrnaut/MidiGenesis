# Implementation Plan: Engine limits in two contexts, and a filled section with a named substitution

**Branch**: `feat/g-engines-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The probe of MG-636 takes its musical input as an argument. A second, fixed input describes a section inside a song. The command
`midigenesis catalog ID` and the generated page `engine-limits.md` show both measurements with their provenance. The replacement of
an engine is unchanged; a new test proves for the engines named by research that the section holds notes and that one warning names the change.

## Technical Context

**Language/Version**: C++20, no Qt

**Primary Dependencies**: none new

**Storage**: the generated page `tests/resources/generated/reference/catalog/engine-limits.md`

**Testing**: CTest `core.engine_limits_contexts` and `core.engine_substitution_filled` (new); `core.engine_robustness`, `catalog.engine_limits`, `cli.catalog_describe_limits`, `ai.prompt_kit_ranges` (existing)

**Target Platform**: Windows x64 first; Linux and macOS as they are

**Project Type**: core library, command line, generated reference

**Performance Goals**: the page check at most doubles (it runs inside a 600 s limit); `catalog ID` measures one engine twice, below 2 s

**Constraints**: the function used by the hint and the planner prompt keeps its result; existing output lines keep text and order

**Scale/Scope**: one core file, two readers, two test cases

## Constitution Check

| Rule | Result |
|---|---|
| Qt-free core | Pass: core only |
| Offline | Pass: no network |
| Old output unchanged | Pass: `measureEngineLimits(registry, engine)` is the first situation; compiler and prompt keep calling it |
| Generated records | Pass: the page is renewed with its own tool and checked by `catalog.engine_limits` |
| Plain tests with planted faults | Pass: a copied first situation and an announced but empty section are both caught |

Checked again after the design below: no change.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `quickstart.md`, `contracts/catalog-limits.md`, `checklists/`, `tasks.md`

### Source Code (repository root)

```text
include/midigenesis/generators/engine_limits.h, src/generators/engine_limits.cpp   the second situation and the provenance text
src/cli/main.cpp                                                                   two lines in `catalog ID`
tests/tools/catalog_tool.cpp                                                       the page
tests/core_standalone/engine_limits_contexts_check.cpp, tests/core/CMakeLists.txt  the new test
docs/guides/engines.md                                                             "Engine limits"
```

**Structure Decision**: extend existing files; one new test program with two cases.

## Complexity Tracking

None.
