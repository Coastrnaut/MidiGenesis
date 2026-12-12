# Implementation Plan: Optional novelty guard in gate and ranking

**Branch**: `feat/mg-1230-1257-ranking-auto` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1256-mg-1256-optional-novelty-guard-in-gate-and-ranking/spec.md`

## Summary

`ArchiveSettings` (MG-764) gains `noveltyGuard` (default false). With it on, `buildArchive` reads each candidate's
`development.novelty_ratio` (through the public `computeDevelopmentDescriptors`; the metric code is not edited), sorts
equal-objective candidates by novelty (known first, higher first) before the incumbent and revision tie-breaks, and
marks each kept entry with its novelty and `noveltyDecided` (true when the entry was ordered ahead of, or chosen over,
an equal-objective candidate by novelty). `ArchiveSelector::select` stages an equal-objective pool candidate with
strictly higher known novelty, reason `better_novelty`. `studio auto run --novelty-guard on|off` wires the setting and,
when given, adds `archive`, `novelty_guard` and `selection_decided_by_novelty` to the result. Guard off: unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core `src/orchestration/autonomy/autonomy_select.cpp` + `include/midigenesis/orchestration/autonomy_select.h`;
mg_studio_cli `src/cli/studio/studio_auto.cpp`; reads `computeDevelopmentDescriptors` (metric_registry.h) only

**Storage**: N/A (the decision log records the select reason as before)

**Testing**: `core.r8_auto_novelty_guard` (tests/r6/autonomy/select/novelty_guard_check.cpp, select_common.h pools);
`cli.r8_auto_novelty_guard` (tests/r6/autonomy/cli/auto_novelty_guard.cmake); regression `core.r6_auto_select_*`,
`cli.r6_auto_*`, `core.r6_auto_loop*`

**Target Platform**: Windows x64 (record), Linux/macOS dev

**Project Type**: library + CLI

**Performance Goals**: one novelty computation per candidate, cached by revision with the fingerprints (guard on only)

**Constraints**: Qt-free core; offline/mock only; guard off byte-identical results

**Scale/Scope**: 2 core files, 1 CLI file, 2 checks

## Constitution Check

- I C++/CMake. PASS. II Qt-free deterministic core, offline. PASS. III optional, off by default. PASS.
- IV not touched. PASS. V planted pool + guard-off planted failure; CLI check. PASS.
- VI novelty reported as a measurement, not quality (FR-007). PASS. VII no external data. PASS.
- Autonomy rules (Round 3/MG-758): loop still never promotes; draft-only staging unchanged. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1256-mg-1256-optional-novelty-guard-in-gate-and-ranking/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/novelty-guard.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/autonomy_select.h   # ArchiveSettings::noveltyGuard, ArchiveEntry novelty fields
src/orchestration/autonomy/autonomy_select.cpp        # novelty order, noveltyDecided, better_novelty
src/cli/studio/studio_auto.cpp                        # --novelty-guard, result.archive
tests/r6/autonomy/select/novelty_guard_check.cpp      # core.r8_auto_novelty_guard
tests/r6/autonomy/cli/auto_novelty_guard.cmake        # cli.r8_auto_novelty_guard
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt   # registrations
```

**Structure Decision**: extend the MG-764 selector in place; CLI wiring in the existing auto group.

## Complexity Tracking

None.
