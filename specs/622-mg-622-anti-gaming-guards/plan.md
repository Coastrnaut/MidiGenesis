# Implementation Plan: MG-622 Anti-gaming guards

**Branch**: `feat/mg-622-anti-gaming-guards` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

## Summary

Add a versioned, sourced melody guard table (`mg.melody_guards.v1`) to the Qt-free core evolution module, with a
region melody measure, region/song guard checks and a guarded ranking. Wire it into the MCP tools `evolve.search`,
`evolve.rank` and `evolve.refine` (guards on by default, `guards: false` restores the old semantics, optional
`require_gate`). Prove the acceptance with a core check (fixtures incl. lofi_rain_study), an in-process cookbook-style
lead sweep tool, and a design note with the band sources.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets; Python 3 only for existing governance checks.
**Primary Dependencies**: mg_core (analysis metrics, ranking, hard gate, evolution refinement), mg_mcp tools.
**Storage**: none (guards are pure functions; candidates use the existing workspace transaction path).
**Testing**: new Qt-free CTest `core.melody_guards` (mg_core_tests runner, links mg_mcp); updated QtTest
`test_mcp_evolution` for the `guards: false` library comparison; existing `mcp.*` catalog/interop tests.
**Target Platform**: Windows x64.
**Project Type**: native library + MCP tool service.
**Performance Goals**: guard check per individual < 5% of one metric computation (region measures are O(notes)); refine adds at most one extra metric computation per proposal.
**Constraints**: mg_core no Qt/network; deterministic; existing hard caps unchanged.
**Scale/Scope**: 3 MCP tools, 1 new core header/source, 1 core check, 1 sweep tool, 1 design note.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake; tests in CTest. |
| II Local-first, offline, deterministic | Pass: pure functions in mg_core; no network; seeds unchanged. |
| III Modular engines, safe integrations | Pass: guards are a separate module; tools opt out with `guards: false`. |
| IV Verified MIDI correctness | Not affected (no MIDI I/O change). |
| V Test-first, evidence-backed | Pass: red-phase log of `core.melody_guards` before implementation. |
| VI Honest quality, no unsupported claims | Pass: bands labelled heuristic; outputs say "guards on symbolic metrics, not quality". |
| VII Provenance, privacy, license | Pass: every band has a source; no copied music; lofi fixture is the existing original corpus song. |
| Studio 2.0 durability/human control | Pass: candidates only via the existing transaction path; locks enforced by the gate lock reference and transactions. |

Post-design re-check: unchanged.

## Design

### Core (mg_core, `include/midigenesis/evolution/melody_guards.h`, `src/evolution/melody_guards.cpp`)

See [data-model.md](data-model.md) and [contracts/melody-guards-core.md](contracts/melody-guards-core.md).

- `defaultGuardBands()`, `defaultGuardObjectives()` — the v1 table with sources.
- `measureMelodyLine(notes)` — stepwise ratio, interval entropy (same formulas as analysis.cpp), range, counts; `known` iff ≥ 8 intervals.
- `regionLine(track, from, to)` — notes starting in [from, to), highest note per onset.
- `isMelodicRole(role)` — Lead, Winds, Brass.
- `checkRegionGuards(after, before, regions, bands)` — region scope (hard entropy floor, hard range ceiling 36, soft stepwise ceiling, soft range 24, soft note ratio 0.5).
- `checkSongGuards(metrics, bands)` — song scope from `melody.interval_entropy`, `melody.stepwise_ratio`, `melody.range_usage` (alarm when range_usage ≥ 1, i.e. ≥ two octaves).
- `withGuardObjectives(user, enabled)` — appends guard objectives.
- `rankWithGuards(candidates, gatePassed, options, guardsOn, requireGate)` — library ranking on the extended objectives, then stable partition eligible first.
- `newHardFindings(start, now)` — set difference on band ids (refine constraint).

### MCP (`src/mcp/evolution_tools.cpp`)

See [contracts/evolve-tools.md](contracts/evolve-tools.md).

- search: guards check inside `evaluate` after a successful transaction; reject codes `evolve.guard.<measure>`, gate codes when `require_gate`; ranking objectives = `withGuardObjectives`; per-individual `guard_alarms`; stored entries `gate_passed`; top-level `guards` block.
- rank: `rankWithGuards`; per entry `eligible`, `guard_findings`, `gate_passed`; rank renumbered after partition.
- refine: score/vector on extended objectives; constraint = no new hard finding (+ gate when required); pre-check start gate → `mcp.evolve.gate_failed`.
- Gate configuration: default `GateConfig` plus `lockReference` = opened project when the target is a candidate (as `evaluate.gate`).

### Thread/transaction boundaries

Unchanged: tools run on the caller's thread over copies; only `createCandidate` mutates the session (existing
all-or-nothing). Guards are read-only on copies.

### Fixtures, oracles, migration

- Oracle: `measureMelodyLine` on the whole lead line equals `melody.stepwise_ratio`/`melody.interval_entropy` metric values (±1e-12).
- Synthetic fixtures: trill (entropy < 0.5 → reject), stepwise-heavy varied line (stepwise > 0.75, entropy ≥ 0.5 → alarm only), 5-octave sweep (range > 36 → reject).
- lofi_rain_study (tests/fixtures/mgl/corpus/songs) for the gate scenarios.
- Migration: no persisted data; tool input schemas gain optional fields (backward compatible). Changed generated docs/fixtures: docs/mcp/tool-catalog.md and the interop `tools/list` expected files — regenerated, hashes recorded in evidence.

### Proof of acceptance

- SC-001: `melody_guard_sweep` tool (tests/tools, not a CTest, ~minutes) full sweep log; CTest `core.melody_guards` reduced sweep.
- SC-002: `core.melody_guards` lofi steps, independent `evaluate.gate` call on the stored candidate.
- SC-003: synthetic alarm fixture.
- SC-004: `test_mcp_evolution` with `guards: false` equals library ranking; core check equality of guards-off search lineage with/without the new code path (same request run twice with guards false equals the result reconstructed from the library).
- SC-005: core check compares the design note table with `defaultGuardBands()`.

## Project Structure

```text
include/midigenesis/evolution/melody_guards.h     (new)
src/evolution/melody_guards.cpp                   (new, mg_core glob)
src/mcp/evolution_tools.cpp                       (guards wiring)
tests/core_standalone/melody_guards_check.cpp     (new, core.melody_guards)
tests/tools/melody_guard_sweep.cpp                (new measuring tool, mg_core_tests program)
tests/CMakeLists.txt                              (register)
tests/unit/test_mcp_evolution.cpp                 (guards:false in library comparisons + new guarded case)
docs/round5/research/anti-gaming-guards.md        (band sources)
docs/mcp/tool-catalog.md, tests/fixtures/mcp/interop/*.expected.jsonl (regenerated)
```

## Complexity Tracking

None.
