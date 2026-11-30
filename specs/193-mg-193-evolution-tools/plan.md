# Implementation Plan: MG-193 Evolution tools

**Branch**: `worktree-agent-aff244ded4e2b1d4b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose evolution as MCP tools: `evolve.operators` (MG-277 catalog, MG-278 kinds, MG-280 methods), `evolve.rank`
(`analysis::rankCandidates` over the project and candidates), previews on copies `evolve.mutate` (`evo::applyMutation`),
`evolve.recombine` (`evo::crossoverWithProvenance`) and `evolve.refine` (`evo::refine`), and the candidate-writing
`evolve.search`: a bounded, seeded multiobjective search over transaction genomes (per gene a strategy and a seed for a region
regeneration), evaluated by `mgl::applyTransaction` on project copies, ranked with MG-274, varied by mutation and uniform
recombination, with full lineage, a hard evaluation cap, MG-279 descriptor diversity of the final population, and the best genomes
stored through `WorkspaceSessions::createCandidate` with their transaction JSON for exact replay.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support), `mg_core` MGL (`Transaction`, `applyTransaction`,
`transactionToJson`), generators (`GeneratorRegistry::builtin`), analysis (`computeSymbolicMetrics`, `objectiveValue`,
`rankCandidates`), evolution (`mutationCatalog`, `applyMutation`, `crossoverKinds`, `crossoverWithProvenance`, `refine`,
`refinementMethodFromName`, `descriptorDistance`)

**Storage**: none (candidates in session memory)

**Testing**: `tests/unit/test_mcp_evolution.cpp` (QtTest): budget caps (evaluations ≤ max, ≤ population × (generations + 1),
stop reasons), lineage integrity (parents earlier, operations), deterministic replay (two fresh fixtures, identical results and
candidate revisions; `candidate.create` with the returned transaction reproduces each revision), locks (locked part → all
rejected, nothing stored), stale revision, rank equals `rankCandidates`, mutate/recombine/refine previews equal library calls on
copies and keep locked material and the project revision; schema caps. MG-193 step in `tests/core_standalone/mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: hard caps (see spec clarifications); deadline check between evaluations; deterministic per seed

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II offline, deterministic (explicit seeds; deadline stop flagged) PASS. III toolservice only; libraries reused unchanged
PASS. IV candidates only via the transaction engine; previews never change sessions; locks honoured PASS. V test-first PASS. VI
ranking is on stated objectives only, no quality claims PASS. VII original operators, no corpora PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerEvolutionTools
src/mcp/evolution_tools.cpp             # NEW: seven tools
src/mcp/tool_registry.cpp               # builtinRegistry() registers evolution tools
tests/unit/test_mcp_evolution.cpp       # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-193 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # evolution tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure (only added tools change).

## Fixtures and oracles

Two-part plan (BASS bass_octave following harmony, LEAD contour_arch; sections A and B, 4 bars each). Oracles: library calls on the
stored scores with the same seeds; lineage checked structurally; replay via a second fixture and via `candidate.create`.

## Negative tests

Locked part (all evaluations rejected with `mgl.tx.locked_track`, no candidate); stale revision; unknown strategy; strategy list
> 8, population 17, max_evaluations 65 (schema); unknown mutation op; crossover between versions of different projects; refine
iterations 101.

## Research citations

MG-274 ranking (Deb et al. 2002, register S111), MG-277 mutation catalog, MG-278 crossover catalog, MG-279 diversity
(descriptor distance), MG-280 local refinement (Kirkpatrick et al. 1983 for annealing), MG-159 transactions, MG-187 generator apply.

## Gate

Budget caps, lineage and deterministic replay: `test_mcp_evolution`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release;
Release + core-only CTest `mcp|evolution`.

## Complexity Tracking

No violations.
