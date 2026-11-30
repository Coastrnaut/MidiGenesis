# Implementation Plan: MG-158 MGL decompiler

**Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mgl/decompiler.h` + `src/mgl/decompiler.cpp`: `decompile(composition)` builds an MGL
`Document` (PPQ, tempos, meters, key, sections with fillers, per-section harmonies, engine-less tracks, one exact-note PATCH
per track) and reports every unsupported or dropped item; `decompileMidi(bytes)` imports MIDI with the existing reader first;
`roundtripProjection(composition)` gives the canonical comparable form of the supported events used by tests and by
MG-160/161.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/timeline.h` (`buildTimeline`, `tickToPosition`),
`mgl/semantic.h`, `mgl/lexer.h` (`isKeyword`), `mgl/patch.h` (articulation names), `theory` (`spellPitchClass`,
`keyPrefersFlats`, `parseChord` via chord symbol grammar), `midi/smf.h` (`readSmf`, `smfToComposition`).

**Testing**: `tests/unit/test_mgl_decompiler.cpp` (QtTest, out-of-line slots): hand-written fixture composition
`tests/fixtures/mgl/decompile/rich_composition.json` (meter + tempo change, sections with a gap, chords incl. a 2-bar chord,
tuplet-length notes, CC, bend, every unsupported kind) with hand-written expected report `expected_report.json` and expected
plan text `rich_composition.expected.mgl`; roundtrip `compile(decompile(c))` projection equality for the fixture, for
`composeSong` output of 3 presets and for the MG-157 compile fixtures; MIDI roundtrip via `writeSmf`/`decompileMidi`; malformed
MIDI refusal; name sanitizing; seeded random-composition property test. Qt-free step in mgl_check.

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: decompile + compile + checks of a 160-bar generated song < 5 s Debug (asserted; measured about 1.1 s)

**Constraints**: no Qt/I/O/network; no change to existing modules except additive declarations

**Scale/Scope**: 1 header/source pair, tests, fixtures, contract §9.7

## Constitution Check

Qt-free and offline (PASS); deterministic (PASS); honest reporting of every loss (PASS, principle VI); no copied music —
fixtures hand-written and songs generated (PASS); test-first (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/decompiler.h   # NEW: DecompileResult, decompile, decompileMidi, RoundtripProjection, roundtripProjection
src/mgl/decompiler.cpp                 # NEW
tests/unit/test_mgl_decompiler.cpp     # NEW
tests/fixtures/mgl/decompile/          # rich_composition.json, expected_report.json, rich_composition.expected.mgl
tests/core_standalone/mgl_check.cpp    # + MG-158 step
specs/147-.../contracts/mgl-ast-v1.md   # + §9.7 decompiler
```

## Design Notes

- Time: `ppq` set when != 480. Tempos: `TempoStmt{bpm = 60e6 / micros}` (`at` for tick > 0); check `microsFromBpm(bpm) == micros`.
  Meters: `MeterStmt{num, den, bar = scoreBar + 1}` (no bar at score bar 0). Positions via a timeline built from the partial plan.
- Sections tiled from score bar 0 with `GAP_<n>`/`TAIL`/`ALL` fillers; the last bar = max(section end, bar after the last event).
- Harmony per section from chords cut at bar lines; a bar is valid when its chords are back-to-back, cover the bar, are equal
  length and have MGL chord symbols; otherwise all harmony is dropped with `mgl.decompile.chord`.
- Tracks: name (sanitized), role, channel+1, program; no engine. PATCH `BARS 1..lastBar` with NOTE/CC/BEND ops in
  score order (notes before controls at the same tick does not matter: different kinds).
- Duration encoding per spec clarification; `Duration::value()` × 4·PPQ is checked to equal the ticks.
- Projection: sorted vectors of plain structs with `operator==`, plus `describe()` for test messages.

## Complexity Tracking

No violations.
