# Implementation Plan: Stable lane IDs

**Branch**: `feat/mg-3580-3584-lane-identity` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free lookup turns a lane reference (a name, or `id:<n>`) into exactly one track, or refuses with an ambiguity or unknown error. Three MCP tools use it instead of their own first/last-match loops. The lock refusal adds the lane ID where a name is shared or empty.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core only (Qt-free); the MCP tools library uses it

**Storage**: none new; the stable ID already exists on every track and is saved with the song

**Testing**: one Qt-free check program `lanes_check` (core part of MG-3580..3584) and one new slot in `test_mcp_evaluation`; written and compiled, not run (BUILD-1000 rules)

**Target Platform**: Windows x64, Linux, macOS alike; no platform code

**Project Type**: library

**Performance Goals**: one pass over the tracks per lookup (at most a few hundred tracks)

**Constraints**: unique-name songs unchanged; no MCP schema or catalogue change (shared registry, integration lane only)

**Scale/Scope**: one new file pair in src/core, four call sites

## Constitution Check

- I Platforms: no platform code. Pass.
- II Offline, deterministic: no network, clock or randomness; matches listed in stored order. Pass.
- III Modular, Qt-free core: the lookup is in src/core. Pass.
- V Tests: each MUST has a named test, written and compiled; the run is deferred to the one full test run. Pass with that note.
- VI Honest claims: the reports say "written, not run". Pass.

Checked again after the design: no change.

## Project Structure

```text
include/midigenesis/core/lanes.h          new: lane lookup (MG-3580), lane limits and layouts (MG-3581), lane locks (MG-3583)
src/core/lanes.cpp                        new
src/mcp/tools/evaluation_tools.cpp        evaluate.metrics scope uses the lookup
src/mcp/tools/inspection_tools.cpp        score.notes uses the lookup
src/mcp/tools/evolution_tools.cpp         evolve.search gene tracks checked with the lookup
src/orchestration/lock_check.cpp          the ID in refusals for shared or empty names
tests/core_standalone/lanes_check.cpp     new, one section per feature MG-3580..3584
tests/unit/test_mcp_evaluation.cpp        new slot laneReferenceByStableId
tests/arrangement.cmake                   registration of lanes_check beside region_locks_check
```

## Design

1. **Lookup** (FR-001..003). `findLane(const Composition&, std::string_view ref) -> Result<std::size_t>`. Pass 1: collect indices whose name equals `ref`; one → it; two or more → `lane.ambiguous` listing `'<name>' (id <n>)` joined by ", " and the hint "name it as id:<n>". Pass 2 (none by name): if `ref` is `id:` followed by digits (no sign, no leading zero, fits 64 bits), find tracks with that ID; exactly one and ID non-zero → it; two or more → `lane.unknown` with "the ID is held by more than one track". Otherwise `lane.unknown`.
2. **Label** (FR-005). `laneLabel(const Composition&, std::size_t)` → `'<name>'`, plus ` (id <n>)` when the name is empty or another track has it.
3. **MCP** (FR-004, FR-004a). Each tool maps `lane.ambiguous` to its own `mcp.<area>.ambiguous_track` and `lane.unknown` to its existing unknown code and message. `evolve.search` resolves each gene before any work: ambiguous → refuse; `id:<n>` of a unique name → the gene's track becomes that name; unknown → unchanged behaviour.
4. **Lock text** (FR-005). In `lock_check.cpp` the parts that name a locked track (`trackPart`) and the track of a locked note (`notePart`) use the label. Section parts keep their words (they name tracks that would change, not locks; unchanged by this feature).

## Complexity Tracking

Nothing to justify.
