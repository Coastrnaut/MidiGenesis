# Implementation Plan: MG-208 Bass specialist

**Branch**: `worktree-agent-a21d7b05ceeb0dad6` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/bass_specialist.h` and a Qt-free
`src/orchestration/bass_specialist.cpp`. It reuses the MG-206 private helper (`specialist_util`: dry run, plan
sections, engine lookup, plan register, provider commentary) and provides:

- `analyseBass(snapshot, options)` resolves the bass and kick tracks and the register. It measures:
  - register violations,
  - chord-change checks against the score's chord events,
  - kick alignment and flams,
  - low-register collisions with other pitched tracks.

  It produces bar-linked findings and the summary rates defined in the spec Clarifications. The measures live in
  one internal function, `measureBass(composition, bass, kick, register, tick range)`, which `proposeBassLines`
  also uses.
- `proposeBassLines(snapshot, request, ctx)` validates the request and refuses locked tracks and sections. It then
  draws compatible strategies from `gen::GeneratorRegistry::builtin()` (category bass, role bass) and builds
  `adjust_track` + `regenerate_phrase` transactions. Each transaction is dry-run on a private copy, which checks
  MGL and the MG-202 lock invariant. Candidates are measured in the section, filtered (register, collisions,
  distance of at least 0.1 over (tick, pitch) events), scored and ranked.
- `bassProposal(snapshot, candidate)` returns the candidate's transaction as an MG-202 request authored by
  `bass_specialist`.
- `builtinRoleProfiles()` gains `bass_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, `gen::GeneratorRegistry`, `theory::parseChordSymbol`, MG-206 `specialist_util`

**Storage**: none

**Testing**: QtTest `test_orch_bass`. The inline fixture is original: G major, PPQ 96, 4/4, sections A and B of 4 bars, harmony G | Em | C | D, BASS bass_root_fifth with REGISTER E1..G2, DRUMS drums_rock, PADS pad_voice_led. Hand-built scores provide the register, non-chord-tone, flam and collision cases. Independent recount oracles compute kick alignment and register from note lists. A lock scenario locks the bass notes of the first bar of section B. A scripted mock provider covers commentary. There is also a standalone step.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 4 x candidates (<= 32) dry runs per request; findings capped at 500

**Constraints**: deterministic; no Qt, no transport; no transcribed bass lines

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: catalog bass strategies through the registry; no generator code changed |
| IV MIDI correctness | Pass: changes only via MGL transactions; register and collision checks on dry runs |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-208/red-phase-build.log` |
| VI Honest quality | Pass: collisions are rule-of-thumb flags, not perceptual measurements |
| VII Provenance | Pass: S060, S061, S020, S025 from the register; original rules |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/bass_specialist.h  # new
src/orchestration/bass_specialist.cpp                # new
src/orchestration/role.cpp                           # + bass_specialist profile
tests/unit/test_orch_bass.cpp                        # new
tests/core_standalone/orchestration_check.cpp        # + bass step
docs/orchestration/bass-specialist.md                # new
docs/research/round2-musical-intelligence.md         # + MG-208 note
```

## Complexity Tracking

None.
