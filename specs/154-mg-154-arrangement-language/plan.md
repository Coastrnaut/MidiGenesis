# Implementation Plan: MG-154 Arrangement language

**Branch**: `worktree-agent-adefbcd3f17585aff` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend MGL v1 tracks with `INSTRUMENT`, `DENSITY` and section overrides (`IN <SECTION> { ... }`), and
sections with energy ramps (`ENERGY a TO b`); validate them (`mgl.arr.*` plus existing engine/parameter
rules) in the semantic pass; compile a validated plan into an `Arrangement` (section table with exact
ticks and seconds, track table with channels/programs, per-track-per-section cells, per-bar energy);
and build a note-free `mg::Composition` skeleton from it.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/timeline.h` (bar starts, `timeMap()`), `mgl/semantic.h` (`nearestName`), `generators` registry (`gen::GeneratorRegistry`: engines, parameter specs; read-only), `theory` instrument catalog (`instruments`, `findInstrument`, `defaultInstrumentFor`), `core/score.h` (`Composition`, `Section`, `Track`, `TrackRole`, `roleFromName`)

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_arrangement.cpp` (QtTest, out-of-line slots) — reference plan vs hand-computed oracle, overrides, energy curve, channel assignment, skeleton + composition JSON roundtrip, negative manifest, text/JSON equivalence, seeded parser fuzz; Qt-free smoke in `tests/core_standalone/mgl_check.cpp`

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: compiling a 1024-bar, 16-track plan < 100 ms Debug

**Constraints**: no Qt/I/O/network; registry read-only; exact integer ticks; historical fixtures byte-identical

**Scale/Scope**: 1 new header/source pair; edits to ast/json/lexer/parser/semantic; ~8 codes

## Constitution Check

Core Qt-free, offline (PASS); single score of record — the skeleton is an ordinary `Composition`, MGL stores no events (PASS); deterministic (PASS); test-first (PASS); no copied music (PASS); fixtures preserved (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h          # SectionOverride; TrackStmt += instrument, density, overrides; SectionStmt += energyTo
include/midigenesis/mgl/arrangement.h  # NEW: ArrangementSection/Track/Cell, Arrangement, ArrangementResult,
                                       #      checkArrangement, assignChannels, compileArrangement, arrangementSkeleton
src/mgl/ast_json.cpp                   # schema + canonical JSON
src/mgl/lexer.cpp                      # keywords DENSITY, IN, INSTRUMENT, MUTE, TO
src/mgl/parser.cpp                     # track items INSTRUMENT/DENSITY/IN block; section ENERGY a TO b
src/mgl/semantic.cpp                   # calls checkArrangement(doc, registry)
src/mgl/arrangement.cpp                # NEW
tests/unit/test_mgl_arrangement.cpp    # NEW
tests/fixtures/mgl/arrangement/        # five_minute.mgl, oracle.json, cases.json
tests/core_standalone/mgl_check.cpp    # + MG-154 smoke
specs/147-.../contracts/mgl-ast-v1.md   # §9.3
```

## Design Notes

- Sections in declaration order from MGL bar 1; start tick = `barStart(startBar)`, end tick = `barStart(startBar + bars)`; seconds via `timeline.timeMap().tickToSeconds`.
- Tracks: role = explicit ROLE, else the instrument's role, else `other`; instrument = explicit, else the role's default instrument; program = PROGRAM, else instrument program (drum roles 0); channel per spec clarification (`assignChannels`, shared by check and compile).
- Cells: for each track (declaration order) × section (order) where the track is active (no SECTIONS = all): engine = override.engine ?: track.engine ?: ""; density = override ?: track; params = track params overlaid by override params; variation likewise; muted = override.mute; energy = section start/end.
- Per-bar energy: linear ramp per section (spec clarification); `energyAtBar(bar)`.
- Validation (semantic pass, registry read-only): `mgl.arr.unknown_instrument` (nearest-name hint), `mgl.arr.instrument_role` (warning), `mgl.arr.inactive_section`, `mgl.arr.duplicate_override`, `mgl.arr.energy_to_without_energy`, `mgl.arr.too_many_tracks`, `mgl.arr.channel_conflict` (warning); reused `mgl.sem.unknown_reference`, `mgl.sem.unknown_engine`, `mgl.sem.unknown_param`, `mgl.sem.param_range`, `mgl.sem.params_without_engine`, `mgl.sem.range`.
- Skeleton: `Composition` with title, time map, key, `Section`s (label, type or "custom", score start bar, bars, energy start or 0.5, tension or 0.5), `Track`s (allocated ids, name, role, channel 0-based, program, engine); no notes.

## Complexity Tracking

No violations.
