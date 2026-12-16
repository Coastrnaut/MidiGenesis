# Implementation Plan: No include loop between the arrange and analysis modules

**Branch**: `feat/b1000-workspace-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2009-mg-2009-build-gate-and-release-system-persist-part-2/spec.md`

## Summary

`src/analysis/findings.cpp` is the only analysis file that includes an arrange header. It uses three functions and one
struct of `arrange/register_planner.h`. They move, text for text, to a new unit of the theory module
(`theory/register_window.h/.cpp`). `register_planner.h` names them again with using-declarations, so every other caller
compiles unchanged. The findings file includes the theory header. The module edge table loses one row and one loop mark.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new
**Storage**: N/A
**Testing**: `core.register_planner` (one added block), `governance.r8_module_edges`
**Target Platform**: Windows x64 of record; Linux and macOS compile the same code
**Project Type**: library module inside `mg_core`
**Performance Goals**: none; same code in another file
**Constraints**: Qt-free; no result, text or hash may change
**Scale/Scope**: 2 new files, 3 edited source files, 1 table, 1 test

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the new unit uses only `core/score.h` and `theory/theory.h`.
- Evidence integrity: no golden, hash or frozen record is touched; tests are written and compiled, the run is deferred.
- No new dependency, network, provider or stored data.
- Scope: only the recorded two-module loop is removed.

No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/2009-mg-2009-build-gate-and-release-system-persist-part-2/
  spec.md plan.md research.md data-model.md quickstart.md tasks.md analysis.md
  contracts/register-window.md  checklists/
```

### Source Code (repository root)

```text
include/midigenesis/theory/register_window.h     new: RegisterBand, bandText, roleWindow, isPitchedTrack
src/theory/register_window.cpp                   new: the three bodies, moved unchanged
include/midigenesis/arrange/register_planner.h   the four declarations become using-declarations
src/arrange/register_planner.cpp                 the three bodies and the pitch-name helper removed
src/analysis/findings.cpp                        includes the theory header
tests/governance/repo_structure/module-edges.tsv one row removed, one loop mark removed
tests/core_standalone/register_planner_check.cpp same definition by both names; window per role
```

**Structure Decision**: sources are collected by pattern, so no build file changes.

## Complexity Tracking

None.
