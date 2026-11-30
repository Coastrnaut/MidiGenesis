# Implementation Plan: MG-211 Orchestrator role

**Branch**: `worktree-agent-a5a5dbbd49e42b48b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/orchestrator.h` and the Qt-free `src/orchestration/orchestrator.cpp`,
reusing `specialist_util` and the MG-030 instrument table (`theory::instruments`, `findInstrument`,
`defaultInstrumentFor`, `checkInstrument`).

- `resolveInstrument(plan, track)` returns the instrument assignment (spec Clarifications, resolution order).
- `orchestraLayer(role)` maps roles to the foreground / harmony / bass / rhythm layers.
- One internal `sectionReview(composition, plan, section, tracks)` computes balance, texture, masking, crowding,
  missing foreground and doubling; `instrumentFindings(track, instrument, tick range)` computes range, polyphony and
  articulation findings. Review and generation share both.
- `analyseOrchestration(snapshot, options, ctx)` builds assignments, per-section balance and findings.
- `proposeOrchestration(snapshot, request, ctx)` validates the request, resolves the target instrument (a requested
  instrument must share the track's role), orders registered `orchestration` / `idiom` / `voice_leading` strategies
  for the role, builds `adjust_track` (engine, program) + `regenerate_phrase` transactions, dry-runs each on a private
  copy (`detail::dryRun`), re-runs both checks on the result and keeps only clean, distinct candidates. Candidates also
  carry the registry metrics `arrangement.register_collisions` and `texture.register_occupancy` of the dry-run score.
- `orchestrationProposal(snapshot, candidate)` returns an MG-202 transaction request authored by `orchestrator`.
- `builtinRoleProfiles()` gains `orchestrator`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, MG-030 instrument table, `gen::GeneratorRegistry` (`ot_*`, `ii_*`, `vl_*`), metric registry, `specialist_util`

**Storage**: none

**Testing**: QtTest `test_orch_orchestrator`. The inline original fixture is C major, PPQ 96, 4/4, sections A and B of
4 bars, with these tracks: LEAD (lead melody), STRINGS (`ot_register_partition`, REGISTER C3..C6), PADS (pad), BASS
and DRUMS. Hand-built scores cover each finding kind. An independent oracle in the test uses literal range and
polyphony values copied from the instrument table: strings 28..103 with polyphony 8, violin 55..103 with polyphony 2,
synth_lead polyphony 2. The suite also covers lock scenarios, a mock provider and a standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs; findings capped (default 500)

**Constraints**: deterministic; no Qt, no transport; no artist imitation

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: catalog strategies through the registry; no generator or theory code changed |
| IV MIDI correctness | Pass: GM program set through MGL; dry runs on private copies |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-211/red-phase-build.log` |
| VI Honest quality | Pass: ranges are playable estimates; layer model and thresholds stated as defaults |
| VII Provenance | Pass: S060, S002 cited; MG-030 table limitation stated |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/orchestrator.h   # new
src/orchestration/orchestrator.cpp                 # new
src/orchestration/role.cpp                         # + orchestrator profile
tests/unit/test_orch_orchestrator.cpp              # new
tests/core_standalone/orchestration_check.cpp      # + orchestrator step
docs/orchestration/orchestrator.md                 # new
docs/research/round2-musical-intelligence.md       # + MG-211 note
```

## Complexity Tracking

None.
