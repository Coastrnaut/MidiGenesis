# Implementation Plan: MG-209 Percussion specialist

**Branch**: `worktree-agent-a21d7b05ceeb0dad6` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/percussion_specialist.h` and the Qt-free
`src/orchestration/percussion_specialist.cpp`, reusing the MG-206 private helper (`specialist_util`).

- `analysePercussion(snapshot, options)` finds the drum tracks and runs one internal `playability(composition,
  track, tick range)` check covering:
  - channel, GM key range, timing tolerance, duplicates, limbs and hi-hat;
  - per-bar hit profiles;
  - section-end fills.

  `proposeGrooves` reuses the same check.
- `proposeGrooves(snapshot, request, ctx)` runs in four steps:
  1. Validates the request and resolves the genre through `gen::findGenreProfile`.
  2. Orders the catalog drum strategies with the genre's strategy first.
  3. Builds the transaction: `adjust_track` engine, `channel` 10 when needed, then `regenerate_phrase`. It dry-runs
     the transaction on a private copy.
  4. Filters out playability failures, density outside the range, missing fills and near duplicates, then scores and
     ranks what remains.
- `percussionProposal(snapshot, candidate)` returns an MG-202 request authored by `percussion_specialist`.
- `builtinRoleProfiles()` gains `percussion_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, `gen::GeneratorRegistry`, `gen::findGenreProfile` (MG-250), MG-206 `specialist_util`

**Storage**: none

**Testing**:

- **Suite**: QtTest `test_orch_percussion`, run with an inline original fixture.
- **Fixture**: G major, PPQ 96, 4/4, sections A and B of 4 bars, DRUMS drums_rock on channel 10, BASS, PADS.
- **Hand-built scores**: one per finding kind, plus a clean groove that produces no findings.
- **Independent oracles**: GM key range, grid offset, per-tick limb count and hits per bar, all recomputed in the
  test from the note lists.
- **Genre comparison**: techno and drum_and_bass.
- **Other**: lock scenarios, a scripted mock provider, and a standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs; findings capped at 500

**Constraints**: deterministic; no Qt, no transport; no recordings or named patterns

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: genre profiles and catalog drum strategies through the registry; no generator code changed |
| IV MIDI correctness | Pass: GM channel 10, key range and timing checked on every candidate |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-209/red-phase-build.log` |
| VI Honest quality | Pass: playability is a simplified limb model, not a performance study; GM map limitation from S086 stated |
| VII Provenance | Pass: S086 (GM page, limitation recorded), S021 and S020 for grid and groove motivation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/percussion_specialist.h  # new
src/orchestration/percussion_specialist.cpp                # new
src/orchestration/role.cpp                                 # + percussion_specialist profile
tests/unit/test_orch_percussion.cpp                        # new
tests/core_standalone/orchestration_check.cpp              # + percussion step
docs/orchestration/percussion-specialist.md                # new
docs/research/round2-musical-intelligence.md               # + MG-209 note
```

## Complexity Tracking

None.
