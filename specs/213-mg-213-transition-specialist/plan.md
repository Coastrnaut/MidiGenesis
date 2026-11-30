# Implementation Plan: MG-213 Transition specialist

**Branch**: `worktree-agent-a5a5dbbd49e42b48b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/transition_specialist.h` and the Qt-free
`src/orchestration/transition_specialist.cpp`. It reuses three existing components:

- `specialist_util` for dry runs;
- the MG-211 layers and instrument resolution (`orchestraLayer`, `resolveInstrument`);
- `theory::parseChordSymbol` for harmonic connections.

The implementation has these parts:

- **Shared detectors** (internal; the review and the candidate checks both use them):
  - `pickupOn(track)`;
  - `fillOn(track)`;
  - `generalPause()` and `trackSilent(track)`;
  - `connection(chordBefore, chordAfter)`;
  - `outOfRange(track, range)`.
- **`analyseTransitions(snapshot, options, ctx)`** builds one boundary profile per pair of consecutive sections and
  reports these findings:
  - abrupt;
  - harmonic gap;
  - hanging note;
  - out of range.
- **`proposeTransitions(snapshot, request, ctx)`**:
  1. Validates the request and maps the device to a catalog strategy.
  2. Builds `adjust_track` (engine) + `regenerate_phrase` (window bar) + `adjust_track` (planned engine restored).
  3. Dry-runs the result on a private copy (`detail::dryRun`, MG-202 lock invariant).
  4. Checks that the window notes are in range and inside the window, that all other notes are unchanged, and that the
     device is confirmed.
  5. Keeps distinct candidates and ranks them. Candidates carry the registry metrics `longform.transition_smoothness`
     and `form.boundary_novelty` when they are known.
- **`transitionProposal(snapshot, candidate)`** returns an MG-202 transaction request authored by
  `transition_specialist`.
- **`builtinRoleProfiles()`** gains `transition_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only. The pieces used are:

- MG-202 state and the MG-203 role contract;
- `gen::GeneratorRegistry` (the `tr_*` strategies);
- MG-211 layers and instruments;
- `theory` chords;
- the metric registry;
- `specialist_util`.

**Storage**: none

**Testing**: QtTest `test_orch_transition` covers:

- **MGL fixture**: an inline original plan in C major, PPQ 96, 4/4, with sections A (energy 0.3), B (0.8) and
  C (0.4) of 4 bars each. Its tracks are LEAD (`contour_arch`, REGISTER C5..C6), PAD, BASS and DRUMS (`drums_rock`).
- **Hand-built boundary scores** for each device and problem.
- **An independent oracle**, which recounts the window range, the unchanged notes outside the window and the engine
  restoration.
- **Lock scenarios**.
- **A mock provider**.
- **A standalone step**.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs

**Constraints**: deterministic; no Qt, no transport; no copied fills or patterns

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: catalog transition strategies through the registry; planned engine restored in the same transaction |
| IV MIDI correctness | Pass: window notes clipped to the boundary; GM keys for drums; register checks |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-213/red-phase-build.log` |
| VI Honest quality | Pass: detectors are symbolic rules; thresholds stated as defaults |
| VII Provenance | Pass: S017, S060 cited |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/transition_specialist.h  # new
src/orchestration/transition_specialist.cpp                # new
src/orchestration/role.cpp                                 # + transition_specialist profile
tests/unit/test_orch_transition.cpp                        # new
tests/core_standalone/orchestration_check.cpp              # + transition step
docs/orchestration/transition-specialist.md                # new
docs/research/round2-musical-intelligence.md               # + MG-213 note
```

## Complexity Tracking

None.
