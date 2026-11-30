# Implementation Plan: MG-188 Harmony tools

**Branch**: `worktree-agent-a1868057dddcdd166` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose the theory library's harmony operations as six MCP tools: `harmony.progression` (`theory::grammarFor` +
`generateProgression`), `harmony.voicing` (`theory::voiceLead`), `harmony.modulation` (`theory::planModulation`),
`harmony.substitute` (`theory::substitute` with locked indices), `harmony.cadence` (`generateProgression` with an end cadence,
verified with `classifyCadence`) — all read-only — and `harmony.apply`, a candidate write that turns bar revisions into MGL
`revise_chord` operations of one transaction through `WorkspaceSessions::createCandidate`, after refusing bars in plan lock
ranges. Reuses the MG-187 context module (key parsing, chord symbols/roman numerals) and MG-186 support (schemas, bounds).

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support, music context), `mg_core` theory (`grammarFor`,
`generateProgression`, `voiceLead`, `movementCost`, `planModulation`, `substitute`, `classifyCadence`, `romanToChord`,
`functionOf`, `spellPitchClass`), MGL (`Transaction`, `TxOpKind::ReviseChord`, `expandHarmonyBars` not needed)

**Storage**: none (candidates in session memory)

**Testing**: `tests/unit/test_mcp_harmony.cpp` (QtTest) with independent known-example oracles hard-coded from textbook
harmony (C major diatonic spellings; C→G pivot through C as IV of G and D7→G; C→F# direct C#7→F#; cadence shapes; voicing tone
content and ranges; substitutions never touch locked positions); lock refusal through `harmony.apply` (plan `LOCK BAR`, score
chord lock, stale revision, all-or-nothing); determinism; schema negatives. MG-188 step in `mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library (toolservice) + stdio executable

**Constraints**: read-only theory tools; apply only via the transaction engine; deterministic; bounded

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II offline/deterministic PASS. III toolservice only; theory/MGL reused unchanged (no src/mgl edits) PASS. IV chord locks
honoured (plan locks pre-checked, score locks by the engine), all-or-nothing, no file writes PASS. V test-first PASS. VI known
examples are textbook facts, no quality claims PASS. VII no copied progressions from works (grammars are the library's) PASS.
Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerHarmonyTools
src/mcp/harmony_tools.cpp               # NEW: six tools
src/mcp/tool_registry.cpp               # builtinRegistry() registers harmony tools
tests/unit/test_mcp_harmony.cpp         # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-188 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # harmony tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure.

## Fixtures and oracles

Known examples (independent of the code under test): diatonic triads of C major (I C, ii Dm, iii Em, IV F, V G, vi Am,
vii° Bdim); C→G modulation is pivot with a chord common to both keys functioning as pre-dominant in G and ends D7→G; C→F# is
direct ending C#7→F#; cadence endings: authentic V(7)→I, half …→V, plagal IV→I, deceptive V→vi; voicings contain only chord
tones with the root. Apply fixture: `mgtest::kSmallPlan` plus a plan with `HARMONY { C | F | G | C; LOCK BAR 2 }`.

## Negative tests

Unknown style/cadence (schema), bars not divisible by bars_per_chord, bad chord, impossible voicing ranges, same-key modulation,
locked index out of range, plan-locked bar, score-locked chord, stale revision, revision inside a repeat group / beyond the
progression (transaction refusal), schema bounds.

## Research citations

MG-021..MG-029 theory library contracts (grammars, voice leading, substitutions, modulation, cadence classification), MG-152
harmony intent (plan locks), MG-159 transaction contract (`revise_chord`, `mgl.tx.locked_chord`), P6 (tool errors as results).

## Gate

Known examples and lock refusal: `test_mcp_harmony`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release; Release + core-only
CTest `mcp|harmony`.

## Complexity Tracking

No violations.
