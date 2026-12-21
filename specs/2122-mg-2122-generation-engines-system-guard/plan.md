# Implementation Plan: Guard the evolve search against degenerate bass

**Branch**: `feat/g-engines` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A bass guard beside the MG-622 melody guards, in the Qt-free core (`include/midigenesis/evolution/melody_guards.h`,
`src/evolution/melody_guards.cpp`): a versioned two-band table (`mg.bass_guards.v1`: `bass_collapse` alarm,
`bass_note_floor` reject), a bass-line measure (lowest note per onset) and `checkBassRegionGuards(after, before,
regions)` returning the existing `GuardReport`. `checkRegionGuards` and the melody table stay unchanged (the existing
"bass track is not guarded" check keeps holding). evolve.search merges the bass report into its region guard step when
guards are on, so hard bass findings reject a version and collapse alarms land in `guard_alarms`. Guards off: the step
does not run, so the legacy guards-off digests stay identical. One new check program runs the planted core cases, a
guarded evolve.search with a bass gene, and the planted "skipped step" report.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `mg_core` (guard), `mg_mcp` (evolve.search) |
**Storage**: none | **Testing**: `bass_guard_check` (CTest `backlog.cap_0505.ac01_guard_evolve_search_against_degenera`,
`tests/core/CMakeLists.txt`, pass text `bass_guard_check: OK`) plus the existing `core.melody_guards` |
**Target Platform**: Windows x64 of record, Linux and macOS dev | **Project Type**: library + MCP tool |
**Performance Goals**: guard step O(notes in region) per version | **Constraints**: deterministic, Qt-free core,
guards-off responses byte-identical | **Scale/Scope**: one gene region per gene

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass: C++/CMake only |
| II. Local-first, deterministic core | Pass: pure functions, no random draws, no network, Qt-free |
| III. Modular engines | Pass: guard is a separate table; engines unchanged |
| IV. MIDI correctness | Pass: the guard only reads notes |
| V. Proportionate verification | Pass: one targeted check plus the existing melody guard check |
| VI. Honest claims | Pass: bands documented as heuristic guards, not quality judgements |
| VII. Provenance | Pass: each band carries a source |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/2122-mg-2122-generation-engines-system-guard/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/bass-guard.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/evolution/melody_guards.h   bass guard table, measure, checkBassRegionGuards
src/evolution/melody_guards.cpp                 implementation
src/mcp/tools/evolution_tools.cpp               evolve.search guard step merges the bass report; guards note
tests/core_standalone/bass_guard_check.cpp      new check program
tests/core/CMakeLists.txt                       registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row (backlog test outside the core filter)
```

**Structure Decision**: extend the existing guard module rather than a new library, so the evolution tools keep one
guard include.

## Complexity Tracking

None.
