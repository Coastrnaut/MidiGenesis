# Implementation Plan: MG-190 Rhythm tools

**Branch**: `worktree-agent-aff244ded4e2b1d4b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose the rhythm generators as MCP tools: `rhythm.drums` (`gen::generateDrums`), `rhythm.groove` (`gen::applyGroove` over
`grooveTemplates()` or `groovealg::applyGrooveAlgorithm` over the live `gv_*` ids), `rhythm.accent` (velocity-only accent
patterns using the metric hierarchy and `gen::euclidean`), `rhythm.polyrhythm` (`gen::polyrhythm`) and `rhythm.fill`
(`gen::generateTransition` kind `fill`) — read-only — plus `rhythm.apply` (MGL `adjust_track` + `regenerate_phrase` through
`WorkspaceSessions::createCandidate`, strategies restricted to the live Drums/Percussion catalog). One shared passage guard
(drop outside, shorten past end, counts) and one preservation record make "meter and duration preserved" checkable; context
arguments reuse the MG-187 music context module.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support, music context), `mg_core` generators (`generateDrums`,
`drumStyles`, `grooveTemplates`, `applyGroove`, `groovealg::applyGrooveAlgorithm`, `euclidean`, `polyrhythm`,
`generateTransition`, `GeneratorRegistry::builtin()`), MGL (`Transaction`, `TxOpKind::AdjustTrack|RegeneratePhrase`)

**Storage**: none

**Testing**: `tests/unit/test_mcp_rhythm.cpp` (QtTest): passage oracle recomputed from each request (5 read-only tools × 3 seeds ×
4 meters 4/4, 3/4, 6/8, 5/4, start bars > 1); determinism; accent identity of start/duration/pitch; template groove same bar and
pitch; feel pitch/duration kept and counts; polyrhythm onsets exact and inexact refusal; fill window; `rhythm.apply` candidate
with meters/sections/bars unchanged, project unchanged, locked track, stale revision, non-rhythm strategy. MG-190 step in
`tests/core_standalone/mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: read-only previews; candidates only via the transaction engine; deterministic; bounded (<= 3 000 notes, input
lines <= 1 024 notes)

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I native toolchain PASS. II offline, deterministic (explicit seeds) PASS. III toolservice only; generators reused unchanged PASS.
IV MIDI correctness: ticks exact, velocities clamped 1..127, nothing written to disk; locks and revisions enforced by the engine
PASS. V test-first with red log PASS. VI preservation counts reported, no feel or quality claim PASS. VII original rules, no copied
grooves or recordings PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerRhythmTools
src/mcp/rhythm_tools.cpp                # NEW: six tools + passage guard + preservation record
src/mcp/tool_registry.cpp               # builtinRegistry() registers rhythm tools
tests/unit/test_mcp_rhythm.cpp          # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-190 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # rhythm tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure (only the added tools change in `tools/list`).

## Fixtures and oracles

Passage oracle: bar length = numerator × (4 / denominator) × 480 ticks; t0 = (start_bar − 1) × bar, t1 = t0 + bars × bar; each
note `t0 <= start`, `end <= t1`; `passage.bars == bars`, `passage.meter == request`. Accent oracle: input vs output start,
duration, pitch identical. Groove template oracle: same count, `start / bar` unchanged, pitch unchanged. Polyrhythm oracle: layer r
onsets at t0 + c × cycle + i × cycle / r. Fill oracle: every event in [t1 − w × beat, t1). Apply fixture: plan with a DRUMS track
(`drums_four_on_floor`) and a BASS track over sections A (4 bars) and B (4 bars) in 3/4.

## Negative tests

Groove notes outside the passage; `template` and `feel` both or neither; feel with one bar; polyrhythm inexact (ratio 7 over a 3/4
bar), bars not a multiple of `cycle_bars`; fill window longer than passage; accent euclidean pulses > steps; apply with locked
track, stale revision, melody strategy; schema bounds.

## Research citations

MG-038..MG-041 and MG-048 rhythm/drum/transition contracts, MG-231/MG-232/MG-233 rhythm grammar, groove algorithms and
percussion catalog; register sources S019 (metrical hierarchy), S020/S025 (groove), S021 (pulse grid, euclidean rotation);
MG-159 transaction contract.

## Gate

Meter and duration preserved: `test_mcp_rhythm`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release; Release + core-only CTest
`mcp|rhythm`.

## Complexity Tracking

No violations.
