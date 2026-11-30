# Implementation Plan: MG-189 Melody tools

**Branch**: `worktree-agent-a1868057dddcdd166` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Expose the melody generators as MCP tools: `melody.motif` (`gen::makeMotif` + `placeMotif`), `melody.phrase`
(`generatePhrasePair`), `melody.constrained` (`constrainedMelody`), `melody.vary` (`vary`) and `melody.counterpoint`
(`theory::generateFirstSpecies` + `checkFirstSpecies`) — read-only — plus `melody.apply_motif` (MGL `replace_motif` through
`WorkspaceSessions::createCandidate`). One shared confinement step (span drop/shorten, register octave-fold or drop, reported
counts) guarantees exact spans and pitch range; every random draw comes from `RandomStream(seed)`. Context arguments reuse the
MG-187 music context module.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_mcp` (registry, workspace, support, music context), `mg_core` generators (`makeMotif`,
`placeMotif`, `generatePhrasePair`, `constrainedMelody`, `vary`), theory (`generateFirstSpecies`, `checkFirstSpecies`,
`spellPitchClass`), MGL (`Transaction`, `TxOpKind::ReplaceMotif`, `Duration::parse`, `isPitchName`)

**Storage**: none

**Testing**: `tests/unit/test_mcp_melody.cpp` (QtTest): span/register oracle recomputed from each request (5 tools × 5 seeds ×
3 settings incl. 3/4 and 6/8 meters, start bars > 1, narrow and wide registers); determinism and seed sensitivity; constrained
leap/ending checks; counterpoint violations empty and range; variation input validation; apply_motif candidate, locked track,
stale revision, unknown theme, mismatched lengths. MG-189 step in `mcp_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Constraints**: read-only previews; candidates only via the transaction engine; deterministic; bounded (<= 3 000 notes)

**Scale/Scope**: 1 source, 1 QtTest, docs, goldens

## Constitution Check

I PASS. II deterministic, offline PASS. III toolservice only, generators reused unchanged PASS. IV no file writes; locks and
revisions enforced by the engine for apply_motif PASS. V test-first PASS. VI confinement adjustments reported, never hidden PASS.
VII original algorithms, no copied melodies PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mcp/music_tools.h   # + registerMelodyTools
src/mcp/melody_tools.cpp                # NEW: six tools + confinement
src/mcp/tool_registry.cpp               # builtinRegistry() registers melody tools
tests/unit/test_mcp_melody.cpp          # NEW (QtTest)
tests/core_standalone/mcp_check.cpp     # + MG-189 step
tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl  # tools/list refreshed (reviewed)
docs/mcp/protocol.md                    # melody tools
```

## Migration

None. Goldens refreshed by the MG-184 D6 procedure.

## Fixtures and oracles

Span/register oracle: for each request the test computes the tick window from meter, PPQ 480, `start_bar` and `bars` itself (bar
length = numerator × 4/denominator × 480) and checks `start >= t0`, `end <= t1`, `low <= pitch <= high`. Constrained: adjacent
pitch differences <= `max_leap`, last pitch class == requested. Counterpoint: one note per cantus note, inside range,
`violations` empty. apply_motif fixture: reference plan (theme MAIN, LEAD plays it).

## Negative tests

Narrow register drop reporting; variation notes outside span/register; bad pitch names/durations; motif/rhythm length mismatch;
unknown theme; locked track; stale revision; cantus out of range (schema); schema bounds (length 1, bars 65, notes 513).

## Research citations

MG-031..MG-036 generator contracts (contour, motifs, phrase pairs, variation, constrained search), MG-029 counterpoint (first
species rules), MG-153/MG-159 theme and `replace_motif` transaction contracts, P6.

## Gate

Exact spans, pitch range and deterministic seed: `test_mcp_melody`, `core.mcp_standalone`, `mcp.stdio_*`; Debug/Release;
Release + core-only CTest `mcp|melody`.

## Complexity Tracking

No violations.
