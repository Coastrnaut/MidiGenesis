# Implementation Plan: MG-210 Counterpoint specialist

**Branch**: `worktree-agent-a5a5dbbd49e42b48b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/counterpoint_specialist.h` and the Qt-free
`src/orchestration/counterpoint_specialist.cpp`, reusing the private MG-206 helper (`specialist_util`).

- `counterpointStyle(name)` returns the `species` or `free` preset; `CpStyle` fields override any rule.
- One internal voice model serves review and generation:
  - `splitVoices(track notes)` separates a two-voice track by continuity (spec Clarifications);
  - `checkPair(upper, lower, style, timeMap)` builds simultaneities and returns findings plus measures
    (crossings, parallels, dissonance share, contrary share, rhythmic independence).
- `analyseCounterpoint(snapshot, options, ctx)` enumerates single-line track pairs and two-voice tracks and runs
  `checkPair` on each.
- `proposeCounterpoint(snapshot, request, ctx)` validates the request, orders the registered `counterpoint` and
  `canon` strategies supporting the track role, builds `adjust_track` engine + `regenerate_phrase` transactions,
  dry-runs each on a private copy (`detail::dryRun`, MG-202 lock invariant), splits the regenerated section into
  voices and keeps only candidates with zero style violations, distinct by Jaccard distance; scores and ranks them.
  Every candidate also carries the registry metric values `voice.crossing_rate` and `voice.parallel_perfect_rate`
  of its dry-run score (descriptive, whole composition), read through `analysis::computeExtendedMetrics`.
- `counterpointProposal(snapshot, candidate)` returns an MG-202 transaction request authored by
  `counterpoint_specialist`.
- `builtinRoleProfiles()` gains `counterpoint_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, `gen::GeneratorRegistry` (counterpoint `cpx_*`, `first_species_counterpoint`, canon `canon_*`/`cnf_*`), metric registry (MG-257+), `specialist_util`

**Storage**: none

**Testing**: QtTest `test_orch_counterpoint` with inline original MGL fixtures (C major, PPQ 96, 4/4; a STRINGS track
with a counterpoint engine, a LEAD and a BASS), hand-built two-track scores for every finding kind, an independent
oracle in the test that recounts crossings, parallel perfects and dissonance share from the note lists, lock
scenarios, a scripted mock provider, and a standalone step in `core.orchestration_standalone`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs; findings capped (default 500)

**Constraints**: deterministic; no Qt, no transport; no copied exercises or melodies

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no provider needed; seed-deterministic |
| III Modular engines, safe integrations | Pass: catalog strategies through the registry; no generator code changed |
| IV MIDI correctness | Pass: transactions through MGL; dry runs on private copies |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-210/red-phase-build.log` |
| VI Honest quality | Pass: rules are pedagogical defaults, not style claims; metrics descriptive |
| VII Provenance | Pass: S001, S002, S061 cited; nothing copied |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/counterpoint_specialist.h  # new
src/orchestration/counterpoint_specialist.cpp                # new
src/orchestration/role.cpp                                   # + counterpoint_specialist profile
tests/unit/test_orch_counterpoint.cpp                        # new
tests/core_standalone/orchestration_check.cpp                # + counterpoint step
docs/orchestration/counterpoint-specialist.md                # new
docs/research/round2-musical-intelligence.md                 # + MG-210 note
```

## Complexity Tracking

None.
