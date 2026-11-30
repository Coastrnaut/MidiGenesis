# Implementation Plan: MG-207 Rhythm specialist

**Branch**: `worktree-agent-a21d7b05ceeb0dad6` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/orchestration/rhythm_specialist.h` and the Qt-free `src/orchestration/rhythm_specialist.cpp`.
The new code reuses the MG-206 private helper (`specialist_util`: dry run, plan sections, engine lookup, provider
commentary). It provides:

- `metricGrid(numerator, denominator, ppq)` builds the US1 grid from the spec Clarifications. It is exposed so the
  weights can be tested against hand-written tables.
- `reviewRhythm(snapshot)` builds per-track, per-bar profiles on each bar's own grid (`TimeMap::meterAtBar`), the
  pairwise coincidence of tracks, and the findings (missing downbeat, accents against meter, density jump, off-grid,
  unison).
- `proposeRhythms(snapshot, request, ctx)` selects compatible strategies from `gen::GeneratorRegistry::builtin()`
  (category rhythm/groove, role match). It builds `adjust_track` (engine) + `regenerate_phrase` (section, seed)
  transactions and dry-runs them on private copies. It then extracts the section's onsets as (bar, position) pairs,
  measures them on each bar's grid, filters by Jaccard distance >= 0.2 against the current rhythm and accepted
  candidates, scores and ranks them.
- `rhythmProposal(snapshot, candidate)` returns the candidate's transaction as an MG-202 request authored by
  `rhythm_specialist`.
- `builtinRoleProfiles()` gains `rhythm_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, `TimeMap` (meter per bar), `gen::GeneratorRegistry`, `mgl::applyTransaction`, MG-206 `specialist_util`

**Storage**: none

**Testing**: QtTest `test_orch_rhythm`. Fixtures are inline MGL texts in four meters (4/4, 3/4, 6/8, 7/8), each with a lead track using a rhythm-grammar engine and a drums track. Independent oracles: hand-written weight tables, onset sets computed in the test from note start ticks, and note-by-note lock comparison. Hand-built scores for syncopation, accents and unison. Scripted mock provider. Standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs per request; findings capped at 500

**Constraints**: deterministic; no Qt, no transport; no named groove templates or recordings

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: candidates come from registry strategies; no generator code changed |
| IV MIDI correctness | Pass: notes change only through MGL transactions and the MG-202 lock invariant |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-207/red-phase-build.log` |
| VI Honest quality | Pass: syncopation and accent scores are descriptive measures, not perceptual claims |
| VII Provenance | Pass: S019, S020, S021 and S022 from the register; original weights |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/rhythm_specialist.h  # new
src/orchestration/rhythm_specialist.cpp                # new
src/orchestration/role.cpp                             # + rhythm_specialist profile
tests/unit/test_orch_rhythm.cpp                        # new
tests/core_standalone/orchestration_check.cpp          # + rhythm step
docs/orchestration/rhythm-specialist.md                # new
docs/research/round2-musical-intelligence.md           # + MG-207 note
```

## Complexity Tracking

None.
