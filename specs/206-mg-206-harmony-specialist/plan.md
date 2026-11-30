# Implementation Plan: MG-206 Harmony specialist

**Branch**: `worktree-agent-a21d7b05ceeb0dad6` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/orchestration/harmony_specialist.h` and the Qt-free
`src/orchestration/harmony_specialist.cpp`, plus a small private helper shared by the MG-206..MG-209 specialists
(`src/orchestration/specialist_util.h/.cpp`: dry run of a transaction on a private project copy, bar/section lookup,
plan-track helpers, symbolic provider commentary).

- `reviewHarmonyPlan` lists chords (bar from the score time map, section, key, lock), per-section harmonic rhythm,
  key changes, and voicing checks on every non-muted harmony-role track (pad, piano, chords, strings) using the
  FR-002 rule (`voicingProblem`, exposed so the rule is testable on its own).
- `planProgressions` realizes the plan harmony (`mgl::realizeHarmony`), marks kept bars (locked chord occurrence,
  locked section, MGL lock range, repeat group), runs `gen::prog::harmonicMap` for hp_* strategies taken from
  `gen::GeneratorRegistry::builtin()` (defaults filled from the registry's `StrategyInfo`, substream named by id),
  spells spans as chord symbols, builds the transaction (revise_chord per changed bar, optional adjust_track engine,
  regenerate_phrase per affected unlocked section and harmony track) and dry-runs it with `mgl::applyTransaction` on a
  copy, then voicing-checks the result and the independent `lockViolations` invariant (a candidate violating it is
  dropped).
- `harmonyProposal` wraps a candidate's transaction as an MG-202 request authored by `harmony_specialist`.
- `modulationProposal` uses `theory::planModulation` for the pivot, edits a copy of the plan (MODULATE, pivot, V, I,
  optional voicing style) and returns an MG-202 plan revision.
- Provider commentary follows the MG-204 pattern (`askProvider`, symbolic findings only).
- `builtinRoleProfiles()` gains `harmony_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: MG-202 state, MG-203 role contract, `mgl::realizeHarmony/expandHarmonyBars/applyTransaction/buildTimeline`, `gen::GeneratorRegistry`, `gen::prog::harmonicMap` (MG-227), `theory::chordQualities/makeChord/planModulation/romanToChord`

**Storage**: none

**Testing**: QtTest `test_orch_harmony` with an original fixture `tests/fixtures/orchestration/harmony_project.mgl`
(voice-leading harmony track, pad track, bass); independent oracles: bar = start tick / 384, chord-tone membership from
`theory::parseChordSymbol`, note-by-note lock comparison; hand-built scores for invalid voicings; scripted mock
provider; standalone step in `orchestration_check.cpp`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 2 x candidates (<= 16) strategy runs and dry runs per request; findings capped (500)

**Constraints**: deterministic; no Qt, no transport, no filesystem; no copied progressions

**Scale/Scope**: 2 headers (1 public, 1 private), 2 sources, 1 suite, 1 fixture, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no provider needed; provider optional and bounded |
| III Modular engines, safe integrations | Pass: uses registry strategies and MGL operations; no generator or MGL source changed |
| IV MIDI correctness | Pass: notes only change through MGL transactions; locks checked by the MG-202 invariant |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-206/red-phase-build.log` |
| VI Honest quality | Pass: voicing validity is a rule check, not a listening claim |
| VII Provenance | Pass: S014, S002, S016, S008 from the register; original rules |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/harmony_specialist.h  # new
src/orchestration/harmony_specialist.cpp                # new
src/orchestration/specialist_util.h/.cpp                # new (private, shared by MG-206..209)
src/orchestration/role.cpp                              # + harmony_specialist profile
tests/unit/test_orch_harmony.cpp                        # new
tests/fixtures/orchestration/harmony_project.mgl        # new (original)
tests/core_standalone/orchestration_check.cpp           # + harmony step
docs/orchestration/harmony-specialist.md                # new
docs/research/round2-musical-intelligence.md            # + MG-206 note
```

## Complexity Tracking

None.
