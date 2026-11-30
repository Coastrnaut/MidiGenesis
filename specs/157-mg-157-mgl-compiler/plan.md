# Implementation Plan: MG-157 MGL compiler

**Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mgl/compiler.h` + `src/mgl/compiler.cpp`. `compile(doc, options)` runs the existing stages
(`validateSemantics`, `buildTimeline`, `compileArrangement`/`arrangementSkeleton`, `realizeHarmony`/`toChordEvents`/
`applyHarmony`, `resolveMotifs`), generates every active unmuted track × section cell with
`gen::GeneratorRegistry::run`, tiles themes on engine-less tracks, merges a locked base composition when given, applies
`applyPatches`, validates the score and returns the `mg::Composition` together with a source map (ids and paths only)
and diagnostics. `toComposeRequest(doc, seed)` projects a plan to the existing `gen::ComposeRequest` with loss notes.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — mgl stages above, `generators/math.h` (`GeneratorRegistry`, `StrategyInput`),
`generators/song.h` (`ComposeRequest`, `FormSection` via generators.h), `theory` (`findInstrument`, `defaultInstrumentFor`,
`pitchClassFromName`), `core/random.h`, `core/validate.h`, `core/project.h` (`sha256Hex`); tests use `midi/smf.h`
(`compositionToSmf`, `writeSmf`) for the canonical MIDI bytes.

**Storage**: N/A (in-memory; no I/O)

**Testing**: `tests/unit/test_mgl_compiler.cpp` (QtTest, slot bodies out of class): hand-computed generator-free fixture
(`tests/fixtures/mgl/compile/exact.mgl` + `oracle.json` with exact notes/chords/sections), reference plan
(`reference.mgl`) structure checks and recorded MIDI SHA-256, determinism (3 runs × 3 seeds, text vs JSON), source-map
coverage, unrealized notes, negative manifest `cases.json`, lock-preserving recompile, request projection oracle, seeded
property test over generated plans (deterministic, valid score, source map complete). Qt-free step in
`tests/core_standalone/mgl_check.cpp`.

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: reference plan (48 bars, 2 engine tracks) compiles < 1 s Debug

**Constraints**: no Qt/I/O/network; generators untouched; no second score model; historical fixtures unchanged

**Scale/Scope**: 1 header/source pair, tests and fixtures, contract §9.6

## Constitution Check

Qt-free core and offline (PASS); deterministic seeded generation with recorded provenance (PASS, reproducibility);
locks honoured with typed refusals and no partial writes (PASS); mg::Composition sole score of record (PASS); test-first
with independent hand-computed oracle (PASS); generators called not changed (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/compiler.h    # NEW: CompileOptions, CompileLimits, SourceMapEntry, SourceMap, CompileResult, compile, RequestProjection, toComposeRequest
src/mgl/compiler.cpp                  # NEW
tests/unit/test_mgl_compiler.cpp      # NEW
tests/fixtures/mgl/compile/           # exact.mgl, oracle.json, reference.mgl, reference.json, cases.json
tests/core_standalone/mgl_check.cpp   # + MG-157 step
specs/147-.../contracts/mgl-ast-v1.md  # + §9.6 compiler
```

## Design Notes

- Pipeline order: semantic → timeline → arrangement → skeleton → harmony (applyHarmony) → motifs → per-cell generation →
  base merge (locks) → id allocation → patches → validateComposition → metadata → source map.
- Engine context: `Context{timeMap, key (C major when absent), chords}`; `StrategyInput.startBar = timeline.scoreBar(section.startBar)`,
  `bars`, `role`, `low/high` = register pitches else instrument range, `params` = cell params plus `energy` from the section
  when the engine declares `energy` and the plan does not set it (clamped to the param range).
- Stream: `RandomStream(seed).substream("mgl/" + track + "/" + section)`; registry substreams by engine id.
- Clipping: keep notes with `start` in `[sectionStart, sectionEnd)`, cut `end` to `sectionEnd`.
- Ids: track ids from the skeleton (declaration order) or the locked base track's id; notes sorted per track by
  (start, pitch, duration, velocity) and numbered after all tracks; `nextId` continues; locked base notes keep ids and
  `nextId = max(nextId, base.nextId)`.
- Source map: entries `{kind, scorePath, astPath, location, origin, noteIds}`; kinds `track`, `section`, `chord`, `notes`.
  Patch-added notes map to `/patches/i` (detected as ids not present before patching).
- Codes: `mgl.compile.engine_failed`, `mgl.compile.too_large`, `mgl.compile.invalid_score`, `mgl.compile.timeline_mismatch`,
  `mgl.compile.locked_section`, `mgl.compile.locked_chord`, `mgl.compile.locked_track`; notes `mgl.compile.unrealized`,
  `mgl.compile.empty_track`, `mgl.compile.clipped`, `mgl.compile.no_sections`, `mgl.compile.request_lossy`.

## Complexity Tracking

No violations.
